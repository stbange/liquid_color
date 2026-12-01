#include "studio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static bool local_path(const Studio *a, const char *name, char path[1280]) {
    return snprintf(path, 1280, "%s%s", a->user, name) < 1280;
}
static void message(Studio *a, const char *s) {
    SDL_strlcpy(a->status, s, sizeof a->status);
}
static void defaults_from_pack(Studio *a) {
    for (int g = 0; g < 3; g++)
        lc_choose(a->pack, &a->sheet.settings, g, 0);
    lc_refill(&a->sheet);
}
static bool use_pack(Studio *a, LcBytes b, bool persist) {
    LcCatalog *pack = NULL;
    char error[160], path[1280];
    if (!lc_catalog_load(&pack, (char *)b.data, b.size, error)) {
        message(a, error);
        return false;
    }
    if (!strcmp(pack->id, a->builtin->id)) {
        lc_catalog_free(pack);
        message(a, "Give a local pack its own id.");
        return false;
    }
    if (persist && (!local_path(a, "active.lua", path) || !lc_save_file(path, b.data, b.size))) {
        lc_catalog_free(pack);
        message(a, "Could not store the local pack.");
        return false;
    }
    lc_catalog_free(a->local_pack);
    a->local_pack = pack;
    a->pack_revision++;
    a->pack = pack;
    defaults_from_pack(a);
    lc_history_clear(&a->history);
    if (persist)
        lc_sync_user(a);
    message(a, "Local studio pack loaded.");
    return true;
}
bool lc_studio_init(Studio *a, const char *root, const char *user, int resolution) {
    SDL_strlcpy(a->root, root, sizeof a->root);
    SDL_strlcpy(a->user, user, sizeof a->user);
    a->output = resolution;
    a->zoom = 1;
    a->number_for = -1;
    a->force = -1;
    int grid = resolution >= 2048 ? 768 : 512;
    if (!lc_init(&a->sheet, grid, grid * 2 / 3, 148))
        return false;
    char path[1280], err[160];
    LcBytes data = {0};
    snprintf(path, sizeof path, "%sscripts/studio.lua", root);
    if (!lc_read_file(path, 256 * 1024, &data)) {
        message(a, "Missing scripts/studio.lua");
        return false;
    }
    bool ok = lc_catalog_load(&a->builtin, (char *)data.data, data.size, err);
    lc_free_bytes(&data);
    if (!ok) {
        message(a, err);
        return false;
    }
    a->pack = a->builtin;
    a->sheet.ledger = (LcLedger){0};
    defaults_from_pack(a);
    message(a, "Ready to write");
    local_path(a, "active.lua", path);
    if (lc_read_file(path, 256 * 1024, &data)) {
        use_pack(a, data, false);
        lc_free_bytes(&data);
    }
    local_path(a, "current.lcw", path);
    if (SDL_GetPathInfo(path, NULL))
        lc_file_load(a, LC_PROJECT, path);
    SDL_strlcpy(a->preset_name, a->sheet.settings.name, sizeof a->preset_name);
    return true;
}
void lc_studio_close(Studio *a) {
    lc_history_clear(&a->history);
    lc_free_bytes(&a->pending);
    lc_destroy(&a->sheet);
    lc_catalog_free(a->local_pack);
    a->local_pack = NULL;
    lc_catalog_free(a->builtin);
    a->pack = a->builtin = NULL;
}
void lc_update_view(Studio *a) {
    Box b = a->board;
    float ratio = (float)a->sheet.h / a->sheet.w;
    float w = fminf(b.w * .90f, b.h * .83f / ratio), h = w * ratio;
    w *= a->zoom;
    h *= a->zoom;
    a->pan_x = SDL_clamp(a->pan_x, -w * .65f, w * .65f);
    a->pan_y = SDL_clamp(a->pan_y, -h * .65f, h * .65f);
    a->paper = (Box){b.x + (b.w - w) * .5f + a->pan_x, b.y + (b.h - h) * .5f + a->pan_y, w, h};
}
void lc_layout(Studio *a, int w, int h) {
    a->w = SDL_max(w, 1);
    a->h = SDL_max(h, 1);
    a->mobile = w < 740 || a->touch_mode;
    float sidebar = a->mobile ? 0 : SDL_clamp(w * .245f, 254.f, 312.f);
    a->board = (Box){0, 60, (float)SDL_max(1, w - sidebar), (float)SDL_max(1, h - 90)};
    lc_update_view(a);
}
void lc_select(Studio *a, int g, int i) {
    if (lc_choose(a->pack, &a->sheet.settings, g, i)) {
        if (g == LC_INK)
            lc_refill(&a->sheet);
        a->modified = true;
        a->number_for = -1;
        snprintf(a->status, sizeof a->status, "%s selected", a->pack->presets[g][i].label);
    }
}
bool lc_edit(Studio *a, int k, double value) {
    if (!lc_set(&a->sheet.settings, k, value)) {
        message(a, "Value outside the supported range.");
        return false;
    }
    if (k == LC_CONCENTRATION)
        lc_refill(&a->sheet);
    a->modified = true;
    message(a, "Studio settings updated");
    return true;
}
bool lc_file_load(Studio *a, LcFile type, const char *path) {
    LcBytes b = {0};
    size_t limit = type == LC_PROJECT ? 256u * 1024 * 1024 : type == LC_PACK ? 256u * 1024 : 6000;
    if (!lc_read_file(path, limit, &b)) {
        message(a, "Could not read the file.");
        return false;
    }
    bool ok = false;
    if (type == LC_PROJECT) {
        LcSheet loaded = {0};
        if (lc_decode(&loaded, b.data, b.size)) {
            LcCatalog *pack =
                !strcmp(loaded.settings.pack, a->builtin->id) ? a->builtin : a->local_pack;
            bool known = pack && !strcmp(loaded.settings.pack, pack->id);
            for (int g = 0; known && g < 3; g++)
                known = lc_find_preset(pack, g, loaded.settings.ids[g]) >= 0;
            if (known) {
                a->pack = pack;
                a->pack_revision++;
                lc_destroy(&a->sheet);
                a->sheet = loaded;
                loaded = (LcSheet){0};
                lc_history_clear(&a->history);
                a->accum = 0;
                a->dragging = false;
                a->modified = false;
                a->number_for = -1;
                lc_update_view(a);
                message(a, "Wet sheet reopened");
                ok = true;
            } else
                message(a, "Import this sheet's Lua pack before opening it.");
            lc_destroy(&loaded);
        } else
            message(a, "Unsupported or incomplete wet sheet.");
    } else if (type == LC_PRESET) {
        char err[160];
        ok = lc_preset_read(a->pack, &a->sheet.settings, b.data, b.size, err);
        if (ok) {
            lc_refill(&a->sheet);
            a->number_for = -1;
            a->modified = true;
            message(a, "Personal preset loaded");
        } else
            message(a, err);
    } else if (type == LC_PACK) {
        ok = use_pack(a, b, true);
    }
    if (ok)
        SDL_strlcpy(a->preset_name, a->sheet.settings.name, sizeof a->preset_name);
    lc_free_bytes(&b);
    return ok;
}
bool lc_file_save(Studio *a, LcFile type, const char *path) {
    bool ok = false;
    LcBytes b = {0};
    if (type == LC_ART || type == LC_SCENE)
        ok = lc_render_png(a, path, type == LC_SCENE);
    else {
        if (type == LC_PROJECT)
            ok = lc_encode(&a->sheet, &b);
        if (type == LC_PRESET)
            ok = lc_preset_write(&a->sheet.settings, &b);
        if (ok)
            ok = lc_save_file(path, b.data, b.size);
        lc_free_bytes(&b);
    }
    if (ok && type == LC_PROJECT)
        a->modified = false;
    message(a, ok ? "File saved" : "Could not save this file.");
    return ok;
}
void lc_file_result(Studio *a, int type, const char *path, bool save) {
    if (path && *path) {
        if (save)
            lc_file_save(a, (LcFile)type, path);
        else
            lc_file_load(a, (LcFile)type, path);
    }
}
void lc_sync_user(Studio *a) {
#ifdef __EMSCRIPTEN__
    EM_ASM({ Module['studioSync'](); });
#else
    (void)a;
#endif
}
bool lc_action(Studio *a, const char *action) {
    char p[1280];
    LcSheet *s = &a->sheet;
    LcSettings *v = &s->settings;
    if (!strcmp(action, "undo") || !strcmp(action, "redo")) {
        if (!lc_history_move(&a->history, s, !strcmp(action, "redo")))
            return false;
        a->modified = true;
        a->number_for = -1;
        lc_update_view(a);
        message(a, action[0] == 'u' ? "Stroke undone" : "Stroke restored");
    } else if (!strcmp(action, "pause")) {
        s->paused = !s->paused;
        a->accum = 0;
        message(a, s->paused ? "Drying paused" : "Drying resumed");
    } else if (!strcmp(action, "advance")) {
        for (int i = 0; i < LC_HZ; i++)
            lc_step(s);
        a->modified = true;
        message(a, "Advanced one second");
    } else if (!strcmp(action, "refill")) {
        lc_refill(s);
        a->modified = true;
        message(a, "Pen refilled");
    } else if (!strcmp(action, "fit")) {
        a->zoom = 1;
        a->pan_x = a->pan_y = 0;
        lc_update_view(a);
    } else if (!strcmp(action, "save")) {
        local_path(a, "current.lcw", p);
        if (!lc_file_save(a, LC_PROJECT, p))
            return false;
#ifdef __EMSCRIPTEN__
        message(a, "Saving wet sheet...");
#else
        message(a, "Sheet saved in this studio");
#endif
        lc_sync_user(a);
    } else if (!strcmp(action, "reopen")) {
        local_path(a, "current.lcw", p);
        return lc_file_load(a, LC_PROJECT, p);
    } else if (!strcmp(action, "copy")) {
        if (!a->preset_name[0]) {
            message(a, "Enter a name for your preset.");
            return false;
        }
        SDL_strlcpy(v->name, a->preset_name, sizeof v->name);
        local_path(a, "personal.lcpreset", p);
        if (!lc_file_save(a, LC_PRESET, p))
            return false;
        message(a, "Personal preset saved");
        lc_sync_user(a);
    } else if (!strcmp(action, "personal")) {
        local_path(a, "personal.lcpreset", p);
        return lc_file_load(a, LC_PRESET, p);
    } else if (!strcmp(action, "original") || !strcmp(action, "local")) {
        LcCatalog *pack = !strcmp(action, "original") ? a->builtin : a->local_pack;
        if (!pack)
            return false;
        a->pack = pack;
        a->pack_revision++;
        defaults_from_pack(a);
        a->number_for = -1;
        a->modified = true;
        lc_history_clear(&a->history);
        message(a, pack == a->builtin ? "Original writing kit loaded" : "Local writing kit loaded");
    } else if (!strcmp(action, "reset")) {
        if (a->group < 3)
            lc_select(a, a->group, lc_find_preset(a->pack, a->group, v->ids[a->group]));
        else
            for (int i = 0; i < LC_PARAMS; i++)
                if (lc_parameters[i].group == LC_ROOM)
                    v->v[i] = lc_parameters[i].initial;
        a->number_for = -1;
        message(a, "Group defaults restored");
    } else if (!strcmp(action, "compare")) {
        if (!lc_checkpoint(&a->history, s))
            return false;
        LcSettings edited = *v;
        double y = s->width_mm * s->h / s->w * .70;
        for (int g = 0; g < 3; g++)
            lc_choose(a->pack, v, g, lc_find_preset(a->pack, g, edited.ids[g]));
        for (int line = 0; line < 2; line++) {
            if (line)
                *v = edited;
            lc_refill(s);
            for (int j = 0; j < 100; j++) {
                double x = s->width_mm * (.25 + .003 * j), nx = x + s->width_mm * .003;
                double yy = y + line * 4.5;
                lc_line(s, x, yy + sin(j * .065) * 1.3, nx, yy + sin((j + 1) * .065) * 1.3, .5, 0, .03);
                lc_step(s);
            }
        }
        a->modified = true;
        message(a, "Source above, edited pen below");
    } else if (!strcmp(action, "cap")) {
        a->move_cap = !a->move_cap;
        a->drawer = false;
        message(a, a->move_cap ? "Drag on the sheet to place the pen cap" : "Ready to write");
    } else
        return false;
    return true;
}
