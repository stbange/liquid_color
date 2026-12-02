#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "liquid.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

/* LCW2 adds carrier activity, fluidity and color-specific binding to the little-endian LCW1 records.
   The final checksum covers everything preceding it, including format version. */
typedef struct {
    unsigned char *p;
    size_t len, cap;
    bool bad;
} Writer;
typedef struct {
    const unsigned char *p;
    size_t len, pos;
    bool bad;
} Reader;
static void put(Writer *w, const void *p, size_t n) {
    if (w->bad)
        return;
    const size_t limit = 256u * 1024 * 1024;
    if (n > limit - w->len) {
        w->bad = true;
        return;
    }
    if (w->len + n > w->cap) {
        size_t cap = 2 * (w->len + n) + 512;
        if (cap > limit)
            cap = limit;
        void *grown = realloc(w->p, cap);
        if (!grown) {
            w->bad = true;
            return;
        }
        w->p = grown;
        w->cap = cap;
    }
    memcpy(w->p + w->len, p, n);
    w->len += n;
}
static void get(Reader *r, void *out, size_t n) {
    if (n > r->len - r->pos) {
        r->bad = true;
        memset(out, 0, n);
        return;
    }
    memcpy(out, r->p + r->pos, n);
    r->pos += n;
}
static void u32w(Writer *w, uint32_t a) {
    unsigned char b[4];
    for (int i = 0; i < 4; i++)
        b[i] = (unsigned char)(a >> (8 * i));
    put(w, b, 4);
}
static uint32_t u32r(Reader *r) {
    unsigned char b[4];
    get(r, b, 4);
    return b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}
static void u64w(Writer *w, uint64_t a) {
    u32w(w, (uint32_t)a);
    u32w(w, (uint32_t)(a >> 32));
}
static uint64_t u64r(Reader *r) {
    uint64_t lo = u32r(r);
    return lo | ((uint64_t)u32r(r) << 32);
}
static void dw(Writer *w, double x) {
    uint64_t a;
    memcpy(&a, &x, 8);
    u64w(w, a);
}
static double dr(Reader *r) {
    uint64_t a = u64r(r);
    double x;
    memcpy(&x, &a, 8);
    return x;
}
static double amount(Reader *r) {
    double x = dr(r);
    if (!isfinite(x) || x < 0 || x > 1e14)
        r->bad = true;
    return x;
}
static void fw(Writer *w, float x) {
    uint32_t a;
    memcpy(&a, &x, 4);
    u32w(w, a);
}
static float fr(Reader *r) {
    uint32_t a = u32r(r);
    float x;
    memcpy(&x, &a, 4);
    if (!isfinite(x) || x < 0 || x > 1e14f)
        r->bad = true;
    return x;
}
static void name(Reader *r, char *s) {
    get(r, s, LC_NAME);
    if (!s[0] || !memchr(s, 0, LC_NAME))
        r->bad = true;
}
static uint32_t hash(const unsigned char *p, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++)
        h = (h ^ p[i]) * 16777619u;
    return h;
}
void lc_free_bytes(LcBytes *b) {
    free(b->data);
    *b = (LcBytes){0};
}
static bool encode_pen(const LcSheet *s, LcBytes *out) {
    Writer w = {0};
    put(&w, "LCW2", 4);
    u32w(&w, (uint32_t)s->w);
    u32w(&w, (uint32_t)s->h);
    dw(&w, s->width_mm);
    u32w(&w, s->seed);
    u64w(&w, s->tick);
    u32w(&w, s->paused);
    const LcSettings *p = &s->settings;
    u32w(&w, LC_BRUSH_WIDTH);
    for (int i = 0; i < LC_BRUSH_WIDTH; i++)
        dw(&w, p->v[i]);
    u32w(&w, p->ink);
    put(&w, p->ids, sizeof p->ids);
    put(&w, p->pack, LC_NAME);
    put(&w, p->name, LC_NAME);
    const LcLedger *l = &s->ledger;
    dw(&w, l->cartridge);
    dw(&w, l->feed);
    dw(&w, l->pen_concentration);
    u32w(&w, l->pen_ink);
    dw(&w, l->introduced);
    dw(&w, l->evaporated);
    dw(&w, l->backing);
    dw(&w, l->waste);
    for (int k = 0; k < LC_COLORS; k++) {
        dw(&w, l->supplied[k]);
        dw(&w, l->discarded[k]);
    }
    dw(&w, s->max_fluidity);
    for (int i = 0; i < s->w * s->h; i++) {
        const LcCell *c = &s->cells[i];
        if (!c->surface && !c->pore && !c->bound[0] && !c->bound[1] && !c->bound[2] && !c->mobile[0] &&
            !c->mobile[1] && !c->mobile[2])
            continue;
        u32w(&w, (uint32_t)i);
        fw(&w, c->surface);
        fw(&w, c->pore);
        for (int k = 0; k < LC_COLORS; k++) {
            fw(&w, c->mobile[k]);
            fw(&w, c->bound[k]);
        }
        fw(&w, c->fluidity);
        fw(&w, c->activity);
        for (int k = 0; k < LC_COLORS; k++)
            fw(&w, c->binding[k]);
        u32w(&w, c->order);
    }
    u32w(&w, hash(w.p, w.len));
    if (w.bad) {
        free(w.p);
        return false;
    }
    *out = (LcBytes){w.p, w.len};
    return true;
}
static bool decode_pen(LcSheet *target, const void *data, size_t size) {
    if (!data || size < 32 || size > 256u * 1024 * 1024 ||
        (memcmp(data, "LCW1", 4) && memcmp(data, "LCW2", 4)))
        return false;
    bool version2 = !memcmp(data, "LCW2", 4);
    Reader tail = {(const unsigned char *)data + size - 4, 4, 0, false};
    if (u32r(&tail) != hash(data, size - 4))
        return false;
    Reader r = {data, size - 4, 4, false};
    uint32_t w = u32r(&r), h = u32r(&r);
    double width = dr(&r);
    LcSheet s = {0};
    if (w > LC_MAX_DIM || h > LC_MAX_DIM || !lc_init(&s, (int)w, (int)h, width))
        return false;
    s.seed = u32r(&r);
    s.tick = u64r(&r);
    uint32_t paused = u32r(&r);
    s.paused = paused != 0;
    uint32_t count = u32r(&r);
    if (paused > 1 || (count != LC_BRUSH_WIDTH && count != LC_DWELL && count != LC_ACTIVITY)) {
        lc_destroy(&s);
        return false;
    }
    LcSettings *p = &s.settings;
    for (uint32_t i = 0; i < count; i++)
        p->v[i] = dr(&r);
    p->ink = u32r(&r);
    for (int i = 0; i < 3; i++)
        name(&r, p->ids[i]);
    name(&r, p->pack);
    name(&r, p->name);
    LcLedger *l = &s.ledger;
    l->cartridge = amount(&r);
    l->feed = amount(&r);
    l->pen_concentration = amount(&r);
    l->pen_ink = u32r(&r);
    l->introduced = amount(&r);
    l->evaporated = amount(&r);
    l->backing = amount(&r);
    l->waste = amount(&r);
    for (int k = 0; k < LC_COLORS; k++) {
        l->supplied[k] = amount(&r);
        l->discarded[k] = amount(&r);
    }
    s.max_fluidity = version2 ? dr(&r) : fmax(1., 3.8 / p->v[LC_VISCOSITY]);
    if (!isfinite(s.max_fluidity) || s.max_fluidity < 1 || s.max_fluidity > 7.60001)
        r.bad = true;
    if (l->pen_ink >= LC_COLORS || !lc_valid_settings(p) || (r.len - r.pos) % (version2 ? 60 : 40))
        r.bad = true;
    uint32_t next = 0;
    while (!r.bad && r.pos < r.len) {
        uint32_t idx = u32r(&r);
        if (idx < next || idx >= w * h) {
            r.bad = true;
            break;
        }
        next = idx + 1;
        LcCell *c = &s.cells[idx];
        c->surface = fr(&r);
        c->pore = fr(&r);
        for (int k = 0; k < LC_COLORS; k++) {
            c->mobile[k] = fr(&r);
            c->bound[k] = fr(&r);
        }
        if (version2) {
            c->fluidity = fr(&r);
            c->activity = fr(&r);
            for (int k = 0; k < LC_COLORS; k++) {
                c->binding[k] = fr(&r);
                if (c->binding[k] > 3)
                    r.bad = true;
            }
            if (c->fluidity > 7.60001 || c->activity > 1)
                r.bad = true;
        } else {
            c->fluidity = (float)(3.8 / p->v[LC_VISCOSITY]);
            c->activity = 1;
            for (int k = 0; k < LC_COLORS; k++)
                c->binding[k] = (float)p->v[LC_STAIN];
        }
        c->order = u32r(&r);
        if (c->order > 63)
            r.bad = true;
    }
    if (r.bad) {
        lc_destroy(&s);
        return false;
    }
    lc_restore_bounds(&s);
    lc_destroy(target);
    *target = s;
    return true;
}
/* LCW3 stores the earlier pen stream and extends it with a resolved brush,
   sparse watercolor cells, chronological glaze stacks and settled flake orientations. */
static void write_pigment(Writer *w, LcPigment p) {
    fw(w, p.mass);
    fw(w, p.loose);
    fw(w, p.grain);
    for (int i = 0; i < 3; i++) {
        fw(w, p.absorption[i]);
        fw(w, p.scattering[i]);
    }
}
static LcPigment read_pigment(Reader *r) {
    LcPigment p;
    p.mass = fr(r);
    p.loose = fr(r);
    p.grain = fr(r);
    for (int i = 0; i < 3; i++) {
        p.absorption[i] = fr(r);
        p.scattering[i] = fr(r);
        if (p.absorption[i] > 20.01 * p.mass + 1e-6 || p.scattering[i] > 20.01 * p.mass + 1e-6)
            r->bad = true;
    }
    if (p.loose > p.mass * 1.0001f + 1e-8f || p.grain > p.mass * 1.0001f + 1e-8f)
        r->bad = true;
    return p;
}
static void write_flakes(Writer *w, LcFlakes f) {
    fw(w, f.mass);
    fw(w, f.size);
    fw(w, f.rate);
    fw(w, f.tilt);
    fw(w, f.spread);
}
static LcFlakes read_flakes(Reader *r) {
    LcFlakes f;
    f.mass = fr(r);
    f.size = fr(r);
    f.rate = fr(r);
    f.tilt = fr(r);
    f.spread = fr(r);
    if (f.size > 80.01 * f.mass + 1e-6 || f.rate > 32.01 * f.mass + 1e-6 ||
        f.tilt > 60.01 * f.mass + 1e-6 || f.spread > 45.01 * f.mass + 1e-6)
        r->bad = true;
    return f;
}
static void store_tools(Writer *w, const LcPaintTools *t) {
    dw(w, t->water);
    u32w(w, t->mode);
    for (int k = 0; k < 3; k++) {
        write_pigment(w, t->color[k]);
        dw(w, t->supplied[k]);
        dw(w, t->waste[k]);
    }
    dw(w, t->flake_cartridge);
    dw(w, t->flake_feed);
    dw(w, t->flake_retained);
    dw(w, t->flake_supplied);
    dw(w, t->flake_waste);
    dw(w, t->pen_flake_size);
    dw(w, t->pen_flake_rate);
    dw(w, t->pen_flake_tilt);
    dw(w, t->pen_flake_spread);
}
static void read_tools(Reader *r, LcPaintTools *t) {
    t->water = amount(r);
    uint32_t mode = u32r(r);
    if (mode > LC_RINSE || t->water > 300.01)
        r->bad = true;
    t->mode = (LcBrushLoad)mode;
    for (int k = 0; k < 3; k++) {
        t->color[k] = read_pigment(r);
        t->supplied[k] = amount(r);
        t->waste[k] = amount(r);
    }
    t->flake_cartridge = amount(r);
    t->flake_feed = amount(r);
    t->flake_retained = amount(r);
    t->flake_supplied = amount(r);
    t->flake_waste = amount(r);
    t->pen_flake_size = amount(r);
    t->pen_flake_rate = amount(r);
    t->pen_flake_tilt = amount(r);
    t->pen_flake_spread = amount(r);
    if (t->pen_flake_size > 80 || t->pen_flake_rate > 32 || t->pen_flake_tilt > 60 ||
        t->pen_flake_spread > 45)
        r->bad = true;
}
static bool encode_wash(const LcSheet *s, LcBytes *out) {
    bool extended = s->settings.medium || s->settings.has_relief || s->wash ||
                    s->tools.flake_supplied > 0 || s->tools.water > 0 || s->tools.mode != LC_LOAD_PAINT;
    for (int k = LC_BRUSH_WIDTH; k < LC_SOLIDS; k++)
        extended |= s->settings.v[k] != lc_parameters[k].initial;
    if (!extended)
        return encode_pen(s, out);
    LcBytes pen = {0};
    if (!encode_pen(s, &pen))
        return false;
    Writer w = {0};
    put(&w, "LCW3", 4);
    u32w(&w, (uint32_t)pen.size);
    put(&w, pen.data, pen.size);
    lc_free_bytes(&pen);
    for (int k = LC_BRUSH_WIDTH; k < LC_SOLIDS; k++)
        dw(&w, s->settings.v[k]);
    u32w(&w, s->settings.medium != LC_PEN);
    u32w(&w, s->settings.has_relief);
    if (s->settings.has_relief)
        put(&w, s->settings.relief, 64);
    store_tools(&w, &s->tools);
    u32w(&w, s->wash != NULL);
    u32w(&w, s->layer_count);
    for (uint32_t n = 0; n < s->layer_count; n++) {
        const LcGlaze *l = &s->layers[n];
        u32w(&w, l->older);
        for (int k = 0; k < 3; k++)
            write_pigment(&w, l->pigment[k]);
    }
    for (int i = 0; s->wash && i < s->w * s->h; i++) {
        const LcWashCell *c = &s->wash[i];
        if (!c->top && !c->moving.mass && !c->flakes.mass && !c->mobile[0].mass && !c->mobile[1].mass &&
            !c->mobile[2].mass)
            continue;
        u32w(&w, (uint32_t)i);
        u32w(&w, c->top);
        u32w(&w, c->open);
        for (int k = 0; k < 3; k++)
            write_pigment(&w, c->mobile[k]);
        write_flakes(&w, c->moving);
        write_flakes(&w, c->flakes);
    }
    u32w(&w, hash(w.p, w.len));
    if (w.bad || w.len > 256u * 1024 * 1024) {
        free(w.p);
        return false;
    }
    *out = (LcBytes){w.p, w.len};
    return true;
}
static bool decode_wash(LcSheet *target, const void *data, size_t size) {
    if (!data || size < 4 || memcmp(data, "LCW3", 4))
        return decode_pen(target, data, size);
    if (size < 12 || size > 256u * 1024 * 1024)
        return false;
    Reader tail = {(const unsigned char *)data + size - 4, 4, 0, false};
    if (u32r(&tail) != hash(data, size - 4))
        return false;
    Reader r = {data, size - 4, 4, false};
    uint32_t base = u32r(&r);
    LcSheet s = {0};
    if (base > r.len - r.pos || !decode_pen(&s, r.p + r.pos, base))
        return false;
    r.pos += base;
    for (int k = LC_BRUSH_WIDTH; k < LC_SOLIDS; k++)
        if (!lc_set(&s.settings, k, dr(&r)))
            r.bad = true;
    uint32_t brush = u32r(&r), tile = u32r(&r);
    s.settings.medium = brush ? LC_WATERCOLOR : LC_PEN;
    s.settings.has_relief = tile != 0;
    if (tile)
        get(&r, s.settings.relief, 64);
    read_tools(&r, &s.tools);
    uint32_t has_wash = u32r(&r), count = u32r(&r);
    if (brush > 1 || tile > 1 || has_wash > 1 || count > 8388608 || count > (r.len - r.pos) / 112 ||
        (!has_wash && count) || (has_wash && !lc_enable_wash(&s)))
        r.bad = true;
    unsigned char *used = NULL;
    if (count && !r.bad) {
        s.layers = calloc(count, sizeof *s.layers);
        used = calloc(count, 1);
        if (!s.layers || !used)
            r.bad = true;
        s.layer_count = s.layer_capacity = count;
    }
    for (uint32_t n = 0; n < count && !r.bad; n++) {
        LcGlaze *l = &s.layers[n];
        l->older = u32r(&r);
        if (l->older > n || (l->older && used[l->older - 1]++))
            r.bad = true;
        for (int k = 0; k < 3; k++)
            l->pigment[k] = read_pigment(&r);
    }
    uint32_t next = 0;
    while (!r.bad && r.pos < r.len) {
        uint32_t i = u32r(&r);
        if (!has_wash || i < next || i >= (uint32_t)(s.w * s.h)) {
            r.bad = true;
            break;
        }
        next = i + 1;
        LcWashCell *c = &s.wash[i];
        c->top = u32r(&r);
        uint32_t open = u32r(&r);
        c->open = open != 0;
        if (c->top > count || (c->top && used[c->top - 1]++) || open > 1 || (open && !c->top))
            r.bad = true;
        for (int k = 0; k < 3; k++)
            c->mobile[k] = read_pigment(&r);
        c->moving = read_flakes(&r);
        c->flakes = read_flakes(&r);
    }
    for (uint32_t n = 0; n < count && !r.bad; n++)
        if (!used[n])
            r.bad = true;
    free(used);
    if (r.bad) {
        lc_destroy(&s);
        return false;
    }
    lc_destroy(target);
    *target = s;
    return true;
}
static void write_mix(Writer *w, const LcAcrylicMix *m) {
    dw(w, m->water);
    dw(w, m->polymer);
    for (int k = 0; k < 3; k++) {
        dw(w, m->pigment[k]);
        dw(w, m->absorption[k]);
        dw(w, m->scattering[k]);
    }
    dw(w, m->viscosity);
    dw(w, m->drying);
    dw(w, m->mfft);
    dw(w, m->formation);
    dw(w, m->gloss);
}
static LcAcrylicMix read_mix(Reader *r) {
    LcAcrylicMix m = {0};
    m.water = amount(r);
    m.polymer = amount(r);
    double total = 0;
    for (int k = 0; k < 3; k++) {
        m.pigment[k] = amount(r);
        m.absorption[k] = amount(r);
        m.scattering[k] = amount(r);
        total += m.pigment[k];
    }
    for (int k = 0; k < 3; k++)
        if (m.absorption[k] > 20.0001 * total + 1e-8 || m.scattering[k] > 20.0001 * total + 1e-8)
            r->bad = true;
    m.viscosity = amount(r);
    m.drying = amount(r);
    m.mfft = amount(r);
    m.formation = amount(r);
    m.gloss = amount(r);
    if (m.viscosity > 150.001 * m.polymer + 1e-8 || m.drying > 2.00001 * m.polymer + 1e-8 ||
        m.mfft > 25.001 * m.polymer + 1e-8 || m.formation > 60.001 * m.polymer + 1e-8 ||
        m.gloss > 1.00001 * m.polymer + 1e-8)
        r->bad = true;
    return m;
}
static bool encode_film(const LcSheet *s, LcBytes *out) {
    const LcFilm *f = &s->film;
    bool extended = s->settings.medium == LC_ACRYLIC || f->count || f->polymer_in || f->brush.water;
    for (int k = LC_SOLIDS; k < LC_OIL_BINDER; k++)
        extended |= s->settings.v[k] != lc_parameters[k].initial;
    if (!extended)
        return encode_wash(s, out);
    LcBytes base = {0};
    if (!encode_wash(s, &base))
        return false;
    Writer w = {0};
    put(&w, "LCW4", 4);
    u32w(&w, (uint32_t)base.size);
    put(&w, base.data, base.size);
    lc_free_bytes(&base);
    u32w(&w, s->settings.medium == LC_OIL ? LC_WATERCOLOR : s->settings.medium);
    for (int k = LC_SOLIDS; k < LC_OIL_BINDER; k++)
        dw(&w, s->settings.v[k]);
    write_mix(&w, &f->brush);
    dw(&w, f->polymer_in);
    dw(&w, f->polymer_waste);
    for (int k = 0; k < 3; k++) {
        dw(&w, f->pigment_in[k]);
        dw(&w, f->pigment_waste[k]);
    }
    u32w(&w, f->count);
    for (uint32_t n = 0; n < f->count; n++) {
        const LcAcrylicLayer *l = &f->layers[n];
        u32w(&w, l->cell);
        write_mix(&w, &l->mix);
        dw(&w, l->surface_water);
        dw(&w, l->ground_water);
        dw(&w, l->skin);
        dw(&w, l->core);
        dw(&w, l->age);
    }
    u32w(&w, hash(w.p, w.len));
    if (w.bad) {
        free(w.p);
        return false;
    }
    *out = (LcBytes){w.p, w.len};
    return true;
}
static bool decode_film(LcSheet *target, const void *data, size_t size) {
    if (!data || size < 4 || memcmp(data, "LCW4", 4))
        return decode_wash(target, data, size);
    if (size < 12 || size > 256u * 1024 * 1024)
        return false;
    Reader tail = {(const unsigned char *)data + size - 4, 4, 0, false};
    if (u32r(&tail) != hash(data, size - 4))
        return false;
    Reader r = {data, size - 4, 4, false};
    uint32_t base = u32r(&r);
    LcSheet s = {0};
    if (base > r.len - r.pos || !decode_wash(&s, r.p + r.pos, base))
        return false;
    r.pos += base;
    uint32_t medium = u32r(&r);
    if (medium > LC_ACRYLIC || (s.settings.medium != LC_PEN) != (medium != LC_PEN))
        r.bad = true;
    s.settings.medium = (LcMedium)medium;
    for (int k = LC_SOLIDS; k < LC_OIL_BINDER; k++)
        if (!lc_set(&s.settings, k, dr(&r)))
            r.bad = true;
    LcFilm *f = &s.film;
    f->brush = read_mix(&r);
    if (lc_acrylic_volume(&f->brush) > 300.001)
        r.bad = true;
    f->polymer_in = amount(&r);
    f->polymer_waste = amount(&r);
    for (int k = 0; k < 3; k++) {
        f->pigment_in[k] = amount(&r);
        f->pigment_waste[k] = amount(&r);
    }
    uint32_t count = u32r(&r);
    if (count > 2000000 || (size_t)count * 172 != r.len - r.pos)
        r.bad = true;
    for (uint32_t n = 0; n < count && !r.bad; n++) {
        if (!lc_acrylic_layer(&s, u32r(&r))) {
            r.bad = true;
            break;
        }
        LcAcrylicLayer *l = &f->layers[n];
        l->mix = read_mix(&r);
        l->surface_water = amount(&r);
        l->ground_water = amount(&r);
        l->skin = amount(&r);
        l->core = amount(&r);
        l->age = amount(&r);
        if (l->surface_water > l->mix.water + 1e-9 || (l->older && l->ground_water) || l->skin > 1 ||
            l->core > 1)
            r.bad = true;
    }
    if (r.bad) {
        lc_destroy(&s);
        return false;
    }
    lc_destroy(target);
    *target = s;
    return true;
}
static void write_oil(Writer *w, const LcOilMix *m) {
    dw(w, m->binder);
    dw(w, m->solvent);
    dw(w, m->oxygen);
    for (int k = 0; k < 3; k++) {
        dw(w, m->pigment[k]);
        dw(w, m->absorption[k]);
        dw(w, m->scattering[k]);
    }
    dw(w, m->yield);
    dw(w, m->consistency);
    dw(w, m->power);
    dw(w, m->days);
    dw(w, m->oxygen_limit);
    dw(w, m->solvent_rate);
}
static LcOilMix read_oil(Reader *r) {
    LcOilMix m = {0};
    m.binder = amount(r);
    m.solvent = amount(r);
    m.oxygen = amount(r);
    double p = 0;
    for (int k = 0; k < 3; k++) {
        m.pigment[k] = amount(r);
        p += m.pigment[k];
        m.absorption[k] = amount(r);
        m.scattering[k] = amount(r);
    }
    m.yield = amount(r);
    m.consistency = amount(r);
    m.power = amount(r);
    m.days = amount(r);
    m.oxygen_limit = amount(r);
    m.solvent_rate = amount(r);
    for (int k = 0; k < 3; k++)
        if (m.absorption[k] > 20.0001 * p + 1e-8 || m.scattering[k] > 20.0001 * p + 1e-8)
            r->bad = true;
    if (m.oxygen > m.oxygen_limit + 1e-7 || m.oxygen_limit > 372.001 * m.binder + 1e-7 ||
        m.yield > 500.001 * m.binder + 1e-8 || m.consistency > 500.001 * m.binder + 1e-8 ||
        m.power > 1.00001 * m.binder + 1e-8 || m.days > 100.001 * m.binder + 1e-8 ||
        m.consistency + 1e-8 < .5 * m.binder || m.power + 1e-8 < .25 * m.binder ||
        m.days + 1e-8 < .25 * m.binder || m.oxygen_limit + 1e-7 < 18.6 * m.binder ||
        m.solvent_rate > .011553 * m.solvent + 1e-8)
        r->bad = true;
    return m;
}
bool lc_encode(const LcSheet *s, LcBytes *out) {
    const LcOils *o = &s->oil;
    bool use =
        s->settings.medium == LC_OIL || o->count || lc_oil_volume(&o->supply) > 0 || s->beads.count;
    for (int k = LC_OIL_BINDER; k < LC_PARAMS; k++)
        use |= s->settings.v[k] != lc_parameters[k].initial;
    if (!use)
        return encode_film(s, out);
    LcBytes base = {0};
    if (!encode_film(s, &base))
        return false;
    Writer w = {0};
    put(&w, "LCW5", 4);
    u32w(&w, (uint32_t)base.size);
    put(&w, base.data, base.size);
    lc_free_bytes(&base);
    u32w(&w, s->settings.medium);
    for (int k = LC_OIL_BINDER; k < LC_PARAMS; k++)
        dw(&w, s->settings.v[k]);
    write_oil(&w, &o->brush);
    write_oil(&w, &o->supply);
    write_oil(&w, &o->waste);
    dw(&w, o->evaporated);
    dw(&w, o->absorbed_oxygen);
    dw(&w, o->last_slope);
    dw(&w, o->last_weave);
    u32w(&w, o->mobile);
    u32w(&w, o->count);
    for (uint32_t n = 0; n < o->count; n++) {
        u32w(&w, o->cells[n].cell);
        write_oil(&w, &o->cells[n].mix);
    }
    u32w(&w, s->beads.count);
    for (unsigned n = 0; n < s->beads.count; n++) {
        const LcBead *b = &s->beads.items[n];
        dw(&w, b->x);
        dw(&w, b->y);
        dw(&w, b->radius);
        dw(&w, b->water);
        for (int k = 0; k < 3; k++) {
            dw(&w, b->color[k]);
            dw(&w, b->binding[k]);
        }
        dw(&w, b->activity);
        dw(&w, b->fluidity);
        dw(&w, b->tension);
        dw(&w, b->advance);
        dw(&w, b->recede);
    }
    u32w(&w, hash(w.p, w.len));
    if (w.bad) {
        free(w.p);
        return false;
    }
    *out = (LcBytes){w.p, w.len};
    return true;
}
bool lc_decode(LcSheet *target, const void *data, size_t size) {
    if (!data || size < 4 || memcmp(data, "LCW5", 4))
        return decode_film(target, data, size);
    if (size < 12 || size > 256u * 1024 * 1024)
        return false;
    Reader tail = {(const unsigned char *)data + size - 4, 4, 0, false};
    if (u32r(&tail) != hash(data, size - 4))
        return false;
    Reader r = {data, size - 4, 4, false};
    uint32_t base = u32r(&r);
    LcSheet s = {0};
    if (base > r.len - r.pos || !decode_film(&s, r.p + r.pos, base))
        return false;
    r.pos += base;
    uint32_t medium = u32r(&r);
    if (medium >= LC_MEDIA || (s.settings.medium != LC_PEN) != (medium != LC_PEN))
        r.bad = true;
    s.settings.medium = (LcMedium)medium;
    for (int k = LC_OIL_BINDER; k < LC_PARAMS; k++)
        if (!lc_set(&s.settings, k, dr(&r)))
            r.bad = true;
    LcOils *o = &s.oil;
    o->brush = read_oil(&r);
    o->supply = read_oil(&r);
    o->waste = read_oil(&r);
    o->evaporated = amount(&r);
    o->absorbed_oxygen = amount(&r);
    o->last_slope = dr(&r);
    o->last_weave = amount(&r);
    uint32_t mobile = u32r(&r), count = u32r(&r);
    if (mobile > 1 || !isfinite(o->last_slope) || fabs(o->last_slope) > 35 || o->last_weave > .35 ||
        lc_oil_volume(&o->brush) > 300.001 || count > 1500000 || count > (r.len - r.pos) / 148)
        r.bad = true;
    for (uint32_t n = 0; n < count && !r.bad; n++) {
        uint32_t i = u32r(&r);
        LcOilMix mix = read_oil(&r);
        if (i >= (uint32_t)(s.w * s.h) || !lc_oil_layer(&s, (int)i))
            r.bad = true;
        else
            o->cells[n].mix = mix;
    }
    o->mobile = mobile != 0;
    uint32_t beads = u32r(&r);
    if (beads > 1024 || (size_t)beads * 120 != r.len - r.pos)
        r.bad = true;
    for (uint32_t n = 0; n < beads && !r.bad; n++) {
        LcBead b = {0};
        b.x = amount(&r);
        b.y = amount(&r);
        b.radius = amount(&r);
        b.water = amount(&r);
        for (int k = 0; k < 3; k++) {
            b.color[k] = amount(&r);
            b.binding[k] = amount(&r);
        }
        b.activity = amount(&r);
        b.fluidity = amount(&r);
        b.tension = amount(&r);
        b.advance = amount(&r);
        b.recede = amount(&r);
        if (b.x >= s.width_mm || b.y >= s.width_mm * s.h / s.w || b.radius <= 0 ||
            b.radius > s.width_mm || b.water <= 0 || b.activity > 1.00001 || b.fluidity > 7.601 ||
            b.tension < 19.99999 || b.tension > 80.00001 || b.advance > 89 || b.recede < 1 ||
            b.recede >= b.advance)
            r.bad = true;
        if (!r.bad) {
            double h = lc_cap_height(b.radius, b.water),
                   angle = 2 * atan(h / b.radius) * 57.29577951308232;
            b.height = h;
            s.max_fluidity = fmax(s.max_fluidity, b.fluidity);
            if (angle < b.recede - 1e-6 || angle > b.advance + 1e-6 || !lc_bead_append(&s, &b))
                r.bad = true;
        }
    }
    if (r.bad) {
        lc_destroy(&s);
        return false;
    }
    lc_destroy(target);
    *target = s;
    return true;
}
static void clear_stack(LcBytes *stack, int *len) {
    while (*len > 0)
        lc_free_bytes(&stack[--*len]);
}
void lc_history_clear(LcHistory *h) {
    clear_stack(h->undo, &h->nu);
    clear_stack(h->redo, &h->nr);
}
static void push(LcBytes *stack, int *len, LcBytes b) {
    size_t total = b.size;
    for (int i = 0; i < *len; i++)
        total += stack[i].size;
    while (*len && (*len == 16 || total > 64u * 1024 * 1024)) {
        total -= stack[0].size;
        lc_free_bytes(&stack[0]);
        --*len;
        memmove(stack, stack + 1, (size_t)*len * sizeof *stack);
    }
    stack[(*len)++] = b;
}
void lc_commit_snapshot(LcHistory *h, LcBytes b) {
    push(h->undo, &h->nu, b);
    clear_stack(h->redo, &h->nr);
}
bool lc_checkpoint(LcHistory *h, const LcSheet *s) {
    LcBytes b = {0};
    if (!lc_encode(s, &b))
        return false;
    lc_commit_snapshot(h, b);
    return true;
}
bool lc_history_move(LcHistory *h, LcSheet *s, bool redo) {
    LcBytes *from = redo ? h->redo : h->undo, *to = redo ? h->undo : h->redo;
    int *nf = redo ? &h->nr : &h->nu, *nt = redo ? &h->nu : &h->nr;
    if (!*nf)
        return false;
    LcBytes current = {0}, *previous = &from[*nf - 1];
    if (!lc_encode(s, &current))
        return false;
    if (!lc_decode(s, previous->data, previous->size)) {
        lc_free_bytes(&current);
        return false;
    }
    lc_free_bytes(previous);
    --*nf;
    push(to, nt, current);
    return true;
}
bool lc_read_file(const char *path, size_t limit, LcBytes *out) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    long n = -1;
    if (fseek(f, 0, SEEK_END) == 0)
        n = ftell(f);
    if (n < 0 || (size_t)n > limit || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return false;
    }
    unsigned char *p = malloc((size_t)n + 1);
    bool ok = p && fread(p, 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    if (!ok) {
        free(p);
        return false;
    }
    p[n] = 0;
    *out = (LcBytes){p, (size_t)n};
    return true;
}
bool lc_save_file(const char *path, const void *data, size_t size) {
    size_t n = strlen(path);
    char *tmp = malloc(n + 16);
    if (!tmp)
        return false;
    snprintf(tmp, n + 16, "%s.XXXXXX", path);
#ifdef _WIN32
    FILE *f = NULL;
    if (_mktemp_s(tmp, n + 16) == 0)
        f = fopen(tmp, "wbx");
#else
    int fd = mkstemp(tmp);
    FILE *f = fd < 0 ? NULL : fdopen(fd, "wb");
    if (fd >= 0 && !f)
        close(fd);
#endif
    bool ok = false;
    if (f) {
        bool written = fwrite(data, 1, size, f) == size && fflush(f) == 0;
        ok = fclose(f) == 0 && written;
#ifdef _WIN32
        if (ok)
            ok = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        if (ok)
            ok = rename(tmp, path) == 0;
#endif
    }
    if (!ok)
        remove(tmp);
    free(tmp);
    return ok;
}
