#include "catalog.h"
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *limited(void *ud, void *ptr, size_t old, size_t n) {
    LcCatalog *p = ud;
    if (!ptr)
        old = 0;
    if (!n) {
        free(ptr);
        p->allocated -= old;
        return NULL;
    }
    if (n > 4u * 1024 * 1024 || p->allocated - old + n > 4u * 1024 * 1024)
        return NULL;
    void *result = realloc(ptr, n);
    if (result)
        p->allocated = p->allocated - old + n;
    return result;
}
static void budget(lua_State *l, lua_Debug *unused) {
    (void)unused;
    luaL_error(l, "Script exceeded its instruction allowance");
}
static bool text_field(lua_State *l, const char *field, char *dst, bool identifier) {
    lua_getfield(l, -1, field);
    size_t n = 0;
    const char *v = lua_tolstring(l, -1, &n);
    bool ok = v && n > 0 && n < LC_NAME && !memchr(v, 0, n);
    for (size_t i = 0; ok && i < n; i++) {
        unsigned char c = (unsigned char)v[i];
        if (c < 32 || (identifier && !isalnum(c) && c != '_' && c != '-'))
            ok = false;
    }
    if (ok) {
        memcpy(dst, v, n);
        dst[n] = 0;
    }
    lua_pop(l, 1);
    return ok;
}
int lc_first_preset(const LcCatalog *p, int group, LcMedium medium) {
    if (group < LC_NIB || group > LC_PAPER)
        return -1;
    for (int i = 0; i < p->count[group]; i++)
        if (p->presets[group][i].medium == medium)
            return i;
    return -1;
}
int lc_find_preset(const LcCatalog *p, int g, const char *id) {
    if (g < 0 || g > 2)
        return -1;
    for (int i = 0; i < p->count[g]; i++)
        if (!strcmp(p->presets[g][i].id, id))
            return i;
    return -1;
}
static bool entries(lua_State *l, LcCatalog *p, int g, const char *field, char err[160]) {
    lua_getfield(l, -1, field);
    if (!lua_istable(l, -1))
        return false;
    size_t count = lua_rawlen(l, -1);
    if (!count || count > LC_PRESETS)
        return false;
    LcSettings temp;
    lc_defaults(&temp);
    for (size_t i = 0; i < count; i++) {
        lua_rawgeti(l, -1, (lua_Integer)i + 1);
        LcPreset *e = &p->presets[g][i];
        if (!lua_istable(l, -1) || !text_field(l, "id", e->id, true) ||
            !text_field(l, "name", e->label, false) || lc_find_preset(p, g, e->id) >= 0)
            return false;
        lua_getfield(l, -1, "paint");
        if (!lua_isnil(l, -1) && !lua_isboolean(l, -1))
            return false;
        e->medium = lua_toboolean(l, -1) ? LC_WATERCOLOR : LC_PEN;
        lua_pop(l, 1);
        lua_getfield(l, -1, "medium");
        if (!lua_isnil(l, -1)) {
            const char *kind = lua_tostring(l, -1);
            if (!kind || (strcmp(kind, "acrylic") && strcmp(kind, "oil")))
                return false;
            e->medium = !strcmp(kind, "oil") ? LC_OIL : LC_ACRYLIC;
        }
        lua_pop(l, 1);
        lua_getfield(l, -1, "extra");
        if (!lua_isnil(l, -1) && !lua_isboolean(l, -1))
            return false;
        e->extra = lua_toboolean(l, -1);
        lua_pop(l, 1);
        lua_getfield(l, -1, "color");
        if (g == LC_INK &&
            (!lua_isinteger(l, -1) || lua_tointeger(l, -1) < 0 || lua_tointeger(l, -1) >= 3))
            return false;
        e->ink = (uint32_t)lua_tointeger(l, -1);
        lua_pop(l, 1);
        lua_getfield(l, -1, "values");
        if (!lua_istable(l, -1))
            return false;
        lua_pushnil(l);
        while (lua_next(l, -2)) {
            const char *key = lua_type(l, -2) == LUA_TSTRING ? lua_tostring(l, -2) : "";
            int k = lc_param(key);
            if (k < 0 || (int)lc_parameters[k].group != g || !lua_isnumber(l, -1) ||
                !lc_set(&temp, k, lua_tonumber(l, -1))) {
                snprintf(err, 160, "Invalid %s parameter: %.72s", field, key);
                return false;
            }
            e->has[k] = true;
            e->v[k] = temp.v[k];
            lua_pop(l, 1);
        }
        lua_pop(l, 1);
        lua_getfield(l, -1, "tile");
        if (!lua_isnil(l, -1)) {
            if (g != LC_PAPER || !lua_istable(l, -1) || lua_rawlen(l, -1) != 64)
                return false;
            e->has_tile = true;
            for (int j = 0; j < 64; j++) {
                lua_rawgeti(l, -1, j + 1);
                lua_Integer n = lua_tointeger(l, -1);
                if (!lua_isinteger(l, -1) || n < 0 || n > 255)
                    return false;
                e->tile[j] = (unsigned char)n;
                lua_pop(l, 1);
            }
        }
        lua_pop(l, 2);
        p->count[g]++;
    }
    lua_pop(l, 1);
    return true;
}
void lc_catalog_free(LcCatalog *p) {
    if (p) {
        if (p->lua)
            lua_close(p->lua);
        free(p);
    }
}
bool lc_catalog_load(LcCatalog **slot, const char *script, size_t size, char err[160]) {
    snprintf(err, 160, "Invalid pack. Expected API 1 and valid nib, ink and paper definitions.");
    if (!script || size > 256 * 1024)
        return false;
    LcCatalog *p = calloc(1, sizeof *p);
    if (!p)
        return false;
    lua_State *l = p->lua = lua_newstate(limited, p);
    if (!l) {
        free(p);
        return false;
    }
    luaL_requiref(l, "math", luaopen_math, 1);
    lua_pop(l, 1);
    lua_sethook(l, budget, LUA_MASKCOUNT, 100000);
    if (luaL_loadbufferx(l, script, size, "pack", "t") != LUA_OK || lua_pcall(l, 0, 1, 0) != LUA_OK) {
        snprintf(err, 160, "Script: %.146s", lua_tostring(l, -1));
        goto fail;
    }
    if (!lua_istable(l, -1) || !text_field(l, "id", p->id, true))
        goto fail;
    lua_getfield(l, -1, "api");
    bool version = lua_isinteger(l, -1) && lua_tointeger(l, -1) == 1;
    lua_pop(l, 1);
    if (!version || !entries(l, p, 0, "nibs", err) || !entries(l, p, 1, "inks", err) ||
        !entries(l, p, 2, "papers", err))
        goto fail;
    for (LcMedium family = LC_PEN; family < LC_MEDIA; family++) {
        if (lc_first_preset(p, LC_NIB, family) >= 0 && lc_first_preset(p, LC_INK, family) < 0) {
            snprintf(err, 160, "Each tool family needs a compatible ink or watercolor.");
            goto fail;
        }
    }
    lua_getfield(l, -1, "pressure");
    if (!lua_isfunction(l, -1))
        goto fail;
    p->response = luaL_ref(l, LUA_REGISTRYINDEX);
    lua_pop(l, 1);
    lc_catalog_free(*slot);
    *slot = p;
    err[0] = 0;
    return true;
fail:
    lc_catalog_free(p);
    return false;
}
bool lc_choose(const LcCatalog *p, LcSettings *s, int g, int index) {
    if (g < 0 || g > 2 || index < 0 || index >= p->count[g])
        return false;
    const LcPreset *e = &p->presets[g][index];
    for (int k = 0; k < LC_PARAMS; k++)
        if ((int)lc_parameters[k].group == g)
            s->v[k] = e->has[k] ? e->v[k] : lc_parameters[k].initial;
    strcpy(s->ids[g], e->id);
    strcpy(s->pack, p->id);
    if (g == LC_PAPER) {
        s->has_relief = e->has_tile;
        memcpy(s->relief, e->tile, 64);
    }
    if (g == LC_NIB)
        s->medium = e->medium;
    if (g == LC_INK)
        s->ink = e->ink;
    return true;
}
double lc_response(LcCatalog *p, double pressure, double tilt) {
    lua_State *l = p->lua;
    lua_rawgeti(l, LUA_REGISTRYINDEX, p->response);
    lua_pushnumber(l, pressure);
    lua_pushnumber(l, tilt);
    lua_sethook(l, budget, LUA_MASKCOUNT, 10000);
    int status = lua_pcall(l, 2, 1, 0);
    double v = status == LUA_OK && lua_isnumber(l, -1) ? lua_tonumber(l, -1) : pressure;
    lua_pop(l, 1);
    return fmax(0, fmin(1, isfinite(v) ? v : pressure));
}
bool lc_preset_write(const LcSettings *s, LcBytes *out) {
    if (!lc_valid_settings(s) || strpbrk(s->name, "\t\r\n") || !s->name[0])
        return false;
    char buf[6000];
    int n = snprintf(buf, sizeof buf, "LCP1\n%s\n%s\n%s\n%s\n%s\n", s->name, s->pack, s->ids[0],
                     s->ids[1], s->ids[2]);
    for (int i = 0; i < LC_PARAMS; i++)
        n += snprintf(buf + n, sizeof buf - (size_t)n, "%s\t%.17g\t%s\n", lc_parameters[i].key, s->v[i],
                      lc_parameters[i].unit);
    out->data = malloc((size_t)n + 1);
    if (!out->data)
        return false;
    memcpy(out->data, buf, (size_t)n + 1);
    out->size = (size_t)n;
    return true;
}
static char *line(char **pos) {
    char *start = *pos, *end = strchr(start, '\n');
    if (!end)
        return NULL;
    *end = 0;
    *pos = end + 1;
    if (end > start && end[-1] == '\r')
        end[-1] = 0;
    return start;
}
bool lc_preset_read(const LcCatalog *p, LcSettings *dst, const void *data, size_t size, char err[160]) {
    strcpy(err, "Invalid preset file or unavailable content pack.");
    if (!data || size > 5999 || memchr(data, 0, size))
        return false;
    char buf[6000];
    memcpy(buf, data, size);
    buf[size] = 0;
    char *pos = buf, *v = line(&pos);
    if (!v || strcmp(v, "LCP1"))
        return false;
    LcSettings s;
    lc_defaults(&s);
    v = line(&pos);
    if (!v || !*v || strlen(v) >= LC_NAME || strchr(v, '\t'))
        return false;
    strcpy(s.name, v);
    v = line(&pos);
    if (!v || strcmp(v, p->id))
        return false;
    for (int g = 0; g < 3; g++) {
        v = line(&pos);
        if (!v || !lc_choose(p, &s, g, lc_find_preset(p, g, v)))
            return false;
    }
    bool seen[LC_PARAMS] = {false};
    for (int i = 0; i < LC_PARAMS; i++) {
        if ((i == LC_DWELL || i == LC_ACTIVITY || i == LC_BRUSH_WIDTH || i == LC_SOLIDS ||
             i == LC_OIL_BINDER) &&
            !*pos) {
            for (int j = 0; j < i; j++)
                if (!seen[j])
                    return false;
            break;
        }
        v = line(&pos);
        if (!v)
            return false;
        char *num = strchr(v, '\t');
        if (!num)
            return false;
        *num++ = 0;
        char *unit = strchr(num, '\t');
        if (!unit)
            return false;
        *unit++ = 0;
        int k = lc_param(v);
        char *end = NULL;
        double value = strtod(num, &end);
        if (k < 0 || seen[k] || end == num || *end || strcmp(unit, lc_parameters[k].unit) ||
            !lc_set(&s, k, value)) {
            snprintf(err, 160, "Invalid value, unit or duplicate parameter: %.80s", v);
            return false;
        }
        seen[k] = true;
    }
    if (*pos)
        return false;
    *dst = s;
    err[0] = 0;
    return true;
}
