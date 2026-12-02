#include "studio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REQUIRE(x)                                                                                     \
    do {                                                                                               \
        if (!(x)) {                                                                                    \
            fprintf(stderr, "%s:%d: %s (%s)\n", __FILE__, __LINE__, #x, a->status);                    \
            return 1;                                                                                  \
        }                                                                                              \
    } while (0)
static void draw(Studio *a) {
    lc_ui(a);
    lc_render_frame(a);
}
static void batch(Studio *a, SDL_Event *e, int count) {
    for (int i = 0; i < count; i++)
        SDL_PushEvent(e + i);
    nk_input_begin(&a->nk);
    SDL_Event item;
    while (SDL_PollEvent(&item))
        lc_event(a, &item);
    nk_input_end(&a->nk);
    draw(a);
}
static SDL_Event mouse(int kind, float x, float y) {
    SDL_Event e = {0};
    e.type = (SDL_EventType)kind;
    if (kind == SDL_EVENT_MOUSE_MOTION) {
        e.motion.x = x;
        e.motion.y = y;
    } else {
        e.button.x = x;
        e.button.y = y;
        e.button.button = SDL_BUTTON_LEFT;
    }
    return e;
}
static void tap(Studio *a, float x, float y) {
    SDL_Event down = mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y),
              up = mouse(SDL_EVENT_MOUSE_BUTTON_UP, x, y);
    batch(a, &down, 1);
    batch(a, &up, 1);
    batch(a, NULL, 0);
}
static bool click(Studio *a, const char *label) {
    for (int i = 0; i < a->control_count; i++)
        if (!strcmp(a->controls[i].label, label)) {
            struct nk_rect r = a->controls[i].rect;
            tap(a, r.x + r.w / 2, r.y + r.h / 2);
            return true;
        }
    fprintf(stderr, "Missing control: %s\n", label);
    return false;
}
static SDL_Event finger(int kind, int id, float x, float y) {
    SDL_Event e = {0};
    e.type = (SDL_EventType)kind;
    e.tfinger.fingerID = id;
    e.tfinger.touchID = 5;
    e.tfinger.x = x;
    e.tfinger.y = y;
    return e;
}
static void cleanup(Studio *a) {
    const char *names[] = {"current.lcw", "active.lua", "personal.lcpreset",
                           "clean.png",   "scene.png",  "transfer.lcw",
                           "bad",         "local.lua",  "copy.lcpreset"};
    char buf[1280];
    for (int i = 0; i < 9; i++) {
        snprintf(buf, sizeof buf, "%s%s", a->user, names[i]);
        remove(buf);
    }
}
static int shimmer_render(Studio *a) {
    lc_history_clear(&a->history);
    lc_destroy(&a->sheet);
    REQUIRE(lc_init(&a->sheet, 144, 96, 60));
    a->output = 768;
    LcSheet *s = &a->sheet;
    LcSettings *p = &s->settings;
    lc_select(a, LC_NIB, lc_find_preset(a->pack, LC_NIB, "stub"));
    lc_select(a, LC_INK, lc_find_preset(a->pack, LC_INK, "amber"));
    for (int pass = 0; pass < 6; pass++) {
        lc_refill(s);
        lc_line(s, 8, 10, 20, 10, .65, 0, .8);
    }
    lc_select(a, LC_INK, lc_find_preset(a->pack, LC_INK, "gold-flake"));
    for (int pass = 0; pass < 6; pass++) {
        lc_refill(s);
        lc_line(s, 8, 20, 20, 20, .65, 0, .8);
    }
    p->v[LC_TEMP] = 38;
    p->v[LC_HUMIDITY] = 15;
    p->v[LC_CAP_HEIGHT] = 0;
    for (int tick = 0; tick < 9000; tick++) {
        lc_step(s);
        if (tick % 120 == 0 && lc_balance(s).surface < 1e-8)
            break;
    }
    unsigned char best[4] = {0};
    int pos = 0;
    for (int i = 0; i < s->w * s->h; i++) {
        unsigned char f[4];
        lc_flake_pixel(s, i, f);
        if (f[3] > best[3] && f[1] > 40) {
            memcpy(best, f, 4);
            pos = i;
        }
    }
    printf("Dry reference flake alpha %u, surface %.6g uL.\n", best[3], s->cells[pos].surface);
    REQUIRE(best[3] > 30 && s->cells[pos].surface < 1e-8);
    double angle = best[0] * 360. / 255, tilt = best[1] * 90. / 255;
    p->v[LC_ELEVATION] = fmin(86, fmax(12, 90 - 2 * tilt));
    p->v[LC_INTENSITY] = 1;
    s->paused = true;
    uint64_t clock = s->tick;
    double mass = s->wash[pos].flakes.mass;
    char path[1280];
    snprintf(path, sizeof path, "%sscene.png", a->user);
    int readings[2][2];
    for (int view = 0; view < 2; view++) {
        p->v[LC_LAMP] = fmod(angle + view * 180 + 180, 360) - 180;
        REQUIRE(lc_render_png(a, path, true));
        SDL_Surface *im = SDL_LoadPNG(path);
        REQUIRE(im);
        int px = (int)((.05 + .9 * ((pos % s->w) + .5) / s->w) * im->w);
        for (int strip = 0; strip < 2; strip++) {
            int py = (int)((.06 + .88 * ((pos / s->w) + .5 - strip * 24) / s->h) * im->h);
            Uint8 r, g, b, al;
            SDL_ReadSurfacePixel(im, px, py, &r, &g, &b, &al);
            readings[view][strip] = r;
        }
        SDL_DestroySurface(im);
    }
    printf("Dry lamp reversal, shimmer %d to %d, dye %d to %d.\n", readings[0][0], readings[1][0],
           readings[0][1], readings[1][1]);
    REQUIRE((readings[0][0] - readings[1][0]) - (readings[0][1] - readings[1][1]) > 10);
    REQUIRE(clock == s->tick && mass == s->wash[pos].flakes.mass);
    return 0;
}
static int paint_session(Studio *a) {
    lc_action(a, "original");
    lc_history_clear(&a->history);
    lc_destroy(&a->sheet);
    REQUIRE(lc_init(&a->sheet, 144, 96, 60));
    a->touch_mode = a->menu = a->drawer = a->advanced = a->more_supplies = false;
    a->zoom = 1;
    a->pan_x = a->pan_y = 0;
    lc_layout(a, 1160, 900);
    draw(a);
    REQUIRE(click(a, "Watercolor") && a->sheet.settings.medium);
    REQUIRE(click(a, "Mop") && click(a, "Cold press") && a->sheet.settings.has_relief);
    REQUIRE(click(a, "Clean water") && a->sheet.tools.mode == LC_LOAD_WATER);
    float x = a->paper.x + a->paper.w * .35f, y = a->paper.y + a->paper.h * .5f;
    tap(a, x, y);
    REQUIRE(a->history.nu == 1);
    double water = a->sheet.tools.water;
    REQUIRE(lc_edit(a, LC_DROP_VOLUME, 9) && a->sheet.tools.water == water &&
            a->sheet.tools.mode == LC_LOAD_WATER);
    REQUIRE(click(a, "Ultramarine") && click(a, "Load paint"));
    SDL_Event stroke[] = {mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y),
                          mouse(SDL_EVENT_MOUSE_MOTION, x + 65, y + 5),
                          mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 65, y + 5)};
    batch(a, stroke, 3);
    REQUIRE(a->sheet.tools.color[1].mass > 0);
    for (int i = 0; i < 6; i++)
        lc_step(&a->sheet);
    REQUIRE(a->sheet.layer_count > 0);
    REQUIRE(click(a, "Water drop") && a->drop_next);
    tap(a, x + 35, y + 2);
    REQUIRE(!a->drop_next && click(a, "Undo") && click(a, "Redo"));
    REQUIRE(click(a, "Damp lift"));
    tap(a, x + 22, y + 1);
    REQUIRE(a->sheet.tools.color[1].mass > 0 && click(a, "Rinse") && a->sheet.tools.water == 0);
    REQUIRE(click(a, "Load paint") && click(a, "Advanced settings  +") && click(a, "Paint"));
    a->param = LC_KR;
    draw(a);
    REQUIRE(click(a, "Apply   1/coat"));
    REQUIRE(lc_action(a, "copy") && lc_action(a, "personal"));
    REQUIRE(lc_action(a, "save") && lc_action(a, "reopen") && a->sheet.settings.medium);
    a->advanced = false;
    draw(a);
    REQUIRE(click(a, "Fountain pen") && !a->sheet.settings.medium);
    REQUIRE(click(a, "More nibs & shimmer") && click(a, "Gold shimmer") &&
            a->sheet.tools.flake_feed > 0);
    REQUIRE(lc_edit(a, LC_FLAKE_LOAD, 7.25) && lc_action(a, "copy"));
    REQUIRE(lc_edit(a, LC_FLAKE_LOAD, 2) && lc_action(a, "personal"));
    REQUIRE(a->sheet.settings.v[LC_FLAKE_LOAD] == 7.25);
    lc_mark(&a->sheet, 18, 8, .8, 0, .5, 0);
    REQUIRE(a->sheet.wash);
    draw(a);
    return 0;
}
static int relief_reversal(Studio *a, bool oil) {
    LcSheet *s = &a->sheet;
    lc_destroy(s);
    REQUIRE(lc_init(s, 48, 32, 24));
    lc_choose(a->pack, &s->settings, LC_NIB,
              lc_find_preset(a->pack, LC_NIB, oil ? "hog-bristle" : "filbert"));
    lc_choose(a->pack, &s->settings, LC_INK,
              lc_find_preset(a->pack, LC_INK, oil ? "oil-earth" : "oxide-red"));
    lc_choose(a->pack, &s->settings, LC_PAPER,
              lc_find_preset(a->pack, LC_PAPER, oil ? "primed-canvas" : "gesso-board"));
    s->settings.v[LC_CAP_HEIGHT] = 0;
    s->settings.v[LC_ELEVATION] = 16;
    lc_load_brush(s, LC_LOAD_PAINT);
    /* The raised rectangular drawdown has two opposite edges under the same lamp. */
    for (int y = 10; y < 18; y++)
        for (int x = 17; x <= 28; x++) {
            if (oil) {
                int site = y * s->w + x;
                LcOilMix m = s->oil.brush;
                lc_oil_contact(s, site, site, &m, .3048 * .25 / lc_oil_volume(&m), 0, 0, 0);
                continue;
            }
            LcAcrylicMix load = s->film.brush;
            lc_acrylic_contact(s, y * s->w + x, &load, .3048 * .25 / lc_acrylic_volume(&load), 0, 0);
        }
    a->output = 480;
    int red[2][2];
    char path[1280];
    double original = oil ? lc_balance(s).oil.binder : lc_balance(s).polymer;
    for (int view = 0; view < 2; view++) {
        s->settings.v[LC_LAMP] = view ? 180 : 0;
        snprintf(path, sizeof path, "%s%s-ridge-%d.png", a->user, oil ? "oil" : "acrylic", view);
        REQUIRE(lc_render_png(a, path, true));
        SDL_Surface *im = SDL_LoadPNG(path);
        REQUIRE(im);
        for (int edge = 0; edge < 2; edge++) {
            int px = (int)((.05 + .9 * ((edge ? 28 : 17) + .5) / s->w) * im->w);
            int py = (int)((.06 + .88 * 14.5 / s->h) * im->h);
            Uint8 r, g, b, al;
            REQUIRE(SDL_ReadSurfacePixel(im, px, py, &r, &g, &b, &al));
            red[view][edge] = r;
        }
        SDL_DestroySurface(im);
    }
    printf("%s ridge left/right red: %d/%d and %d/%d after lamp reversal.\n", oil ? "Oil" : "Acrylic",
           red[0][0], red[0][1], red[1][0], red[1][1]);
    REQUIRE((red[0][0] - red[0][1]) * (red[1][0] - red[1][1]) < -100);
    REQUIRE(s->tick == 0 && original == (oil ? lc_balance(s).oil.binder : lc_balance(s).polymer));
    return 0;
}
static int acrylic_session(Studio *a) {
    lc_history_clear(&a->history);
    lc_destroy(&a->sheet);
    REQUIRE(lc_init(&a->sheet, 96, 64, 48));
    a->touch_mode = a->menu = a->drawer = a->advanced = a->more_supplies = false;
    a->pan_x = a->pan_y = 0;
    a->zoom = 1;
    lc_layout(a, 1160, 900);
    draw(a);
    REQUIRE(click(a, "Acrylic") && a->sheet.settings.medium == LC_ACRYLIC);
    REQUIRE(click(a, "Gesso board") && click(a, "Filbert"));
    a->sheet.paused = true;
    float x = a->paper.x + a->paper.w * .3f, y = a->paper.y + a->paper.h * .40f;
    SDL_Event stroke[] = {mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y),
                          mouse(SDL_EVENT_MOUSE_MOTION, x + 55, y + 6),
                          mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 55, y + 6)};
    batch(a, stroke, 3);
    REQUIRE(a->sheet.film.count && a->history.nu == 1);
    REQUIRE(click(a, "Inspect surface"));
    tap(a, x + 27, y + 3);
    REQUIRE(a->inspect == 2 && click(a, "Side section") && click(a, "Return to sheet"));
    REQUIRE(click(a, "Undo") && !a->sheet.film.count && click(a, "Redo") && a->sheet.film.count);
    REQUIRE(click(a, "Advance 1 min"));
    while (a->advance_ticks)
        lc_advance(a, 1. / 60);
    REQUIRE(a->sheet.tick == 60 * LC_HZ);
    draw(a);
    REQUIRE(click(a, "Advance 10 min") && lc_action(a, "stop-time") && !a->advance_ticks);
    REQUIRE(lc_action(a, "save") && lc_action(a, "reopen"));
    REQUIRE(a->sheet.tick == 60 * LC_HZ && a->sheet.paused && a->sheet.settings.medium == LC_ACRYLIC);
    REQUIRE(click(a, "Blue") && click(a, "Flat brush") && click(a, "Load paint"));
    batch(a, stroke, 3);
    REQUIRE(click(a, "Damp lift"));
    tap(a, x + 30, y + 3);
    REQUIRE(a->sheet.film.brush.pigment[0] + a->sheet.film.brush.pigment[1] > 0);
    REQUIRE(click(a, "Rinse") && lc_acrylic_volume(&a->sheet.film.brush) == 0);
    REQUIRE(click(a, "Advanced settings  +") && click(a, "Paint"));
    a->param = LC_BINDER;
    draw(a);
    REQUIRE(lc_edit(a, LC_BINDER, .67) && lc_action(a, "copy") && lc_action(a, "personal"));
    REQUIRE(a->sheet.settings.v[LC_BINDER] == .67);
    a->advanced = false;
    char path[1280];
    snprintf(path, sizeof path, "%sacrylic-lit.png", a->user);
    REQUIRE(lc_render_png(a, path, true));
    SDL_Surface *im = SDL_LoadPNG(path);
    REQUIRE(im && im->w == a->output);
    SDL_DestroySurface(im);
    draw(a);
    REQUIRE(!relief_reversal(a, false));
    draw(a);
    REQUIRE(click(a, "Watercolor") && a->sheet.settings.medium == LC_WATERCOLOR);
    REQUIRE(click(a, "Fountain pen") && a->sheet.settings.medium == LC_PEN);
    return 0;
}
static int oil_and_bead_session(Studio *a) {
    lc_history_clear(&a->history);
    lc_destroy(&a->sheet);
    REQUIRE(lc_init(&a->sheet, 96, 64, 48));
    a->inspect = a->kit_menu = a->more_supplies = a->advanced = a->menu = a->drawer = a->touch_mode = 0;
    a->zoom = 1;
    a->pan_x = a->pan_y = 0;
    lc_layout(a, 1160, 900);
    draw(a);
    REQUIRE(click(a, "Media") && a->kit_menu && click(a, "Oil") && a->sheet.settings.medium == LC_OIL);
    REQUIRE(click(a, "Primed canvas") && click(a, "Oil filbert"));
    a->sheet.paused = true;
    float x = a->paper.x + a->paper.w * .40f, y = a->paper.y + a->paper.h * .48f;
    SDL_Event stroke[] = {mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y),
                          mouse(SDL_EVENT_MOUSE_MOTION, x + 58, y),
                          mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 58, y)};
    batch(a, stroke, 3);
    REQUIRE(a->sheet.oil.count && click(a, "Undo") && !a->sheet.oil.count && click(a, "Redo") &&
            a->sheet.oil.count);
    REQUIRE(click(a, "Dry brush"));
    tap(a, x + 8, y);
    REQUIRE(a->sheet.oil.brush.binder > 0);
    REQUIRE(click(a, "Thinner") && a->sheet.oil.brush.solvent > 0 && click(a, "Wipe brush") &&
            !lc_oil_volume(&a->sheet.oil.brush));
    REQUIRE(click(a, "Red earth") && click(a, "Hog bristle"));
    batch(a, stroke, 3);
    REQUIRE(click(a, "Advance 1 hour"));
    while (a->advance_ticks)
        lc_advance(a, 1. / 60);
    REQUIRE(a->sheet.tick == 3600 * LC_HZ);
    draw(a);
    REQUIRE(click(a, "Advance 1 day"));
    while (a->advance_ticks)
        lc_advance(a, 1. / 60);
    REQUIRE(a->sheet.oil.absorbed_oxygen > 0 && lc_action(a, "save") && lc_action(a, "reopen"));
    REQUIRE(a->sheet.tick == 90000 * LC_HZ && a->sheet.paused);
    draw(a);
    REQUIRE(click(a, "Inspect surface") && a->inspect == 1);
    tap(a, x + 30, y);
    REQUIRE(a->inspect == 2);
    uint64_t time = a->sheet.tick;
    double h = lc_surface_height(&a->sheet, a->inspect_x, a->inspect_y);
    REQUIRE(h > 0 && click(a, "Side section") && click(a, "Rotate lamp") && click(a, "Rotate view"));
    lc_advance(a, 2);
    REQUIRE(a->sheet.tick == time && lc_surface_height(&a->sheet, a->inspect_x, a->inspect_y) == h);
    REQUIRE(click(a, "Oblique view") && click(a, "Zoom in") && click(a, "Zoom out") &&
            click(a, "Return to sheet"));
    REQUIRE(click(a, "Advanced settings  +") && click(a, "Paint"));
    a->param = LC_OIL_YIELD;
    draw(a);
    REQUIRE(lc_edit(a, LC_OIL_YIELD, 14));
    REQUIRE(fabs(a->sheet.oil.brush.yield / a->sheet.oil.brush.binder - 14) < 1e-9);
    a->advanced = false;
    draw(a);
    REQUIRE(click(a, "Fountain pen") && click(a, "Ink drop study"));
    a->sheet.paused = false;
    SDL_Event down = mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y);
    batch(a, &down, 1);
    for (int q = 0; q < 45; q++)
        lc_advance(a, 1. / 30);
    SDL_Event up = mouse(SDL_EVENT_MOUSE_BUTTON_UP, x, y);
    batch(a, &up, 1);
    REQUIRE(a->sheet.beads.count && click(a, "Inspect surface"));
    tap(a, x, y);
    REQUIRE(a->inspect == 2 && click(a, "Side section"));
    LcBead bead = a->sheet.beads.items[0];
    time = a->sheet.tick;
    lc_advance(a, 1);
    REQUIRE(a->sheet.tick == time && bead.water == a->sheet.beads.items[0].water);
    REQUIRE(click(a, "Return to sheet") && lc_action(a, "save") && lc_action(a, "reopen") &&
            a->sheet.beads.count && a->sheet.oil.count);
    REQUIRE(!relief_reversal(a, true));
    return 0;
}
static int game(Studio *a) {
    batch(a, NULL, 0);
    REQUIRE(!a->advanced && !a->sheet.paused);
    REQUIRE(click(a, "Stub 1.1") && a->sheet.settings.v[LC_TIP] == 1.1);
    Box p = a->paper;
    float x = p.x + p.w * .3f, y = p.y + p.h * .3f;
    SDL_Event stroke[] = {mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y),
                          mouse(SDL_EVENT_MOUSE_MOTION, x + 75, y + 7),
                          mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 75, y + 7)};
    batch(a, stroke, 3);
    REQUIRE(a->history.nu == 1 && lc_smudge_mass(&a->sheet) > 0);
    REQUIRE(click(a, "Undo") && lc_smudge_mass(&a->sheet) == 0);
    REQUIRE(click(a, "Redo") && lc_smudge_mass(&a->sheet) > 0);
    REQUIRE(click(a, "Advanced settings  +") && a->advanced);
    REQUIRE(click(a, "Room & light"));
    REQUIRE(a->group == LC_ROOM);
    REQUIRE(lc_edit(a, LC_LAMP, 80));
    REQUIRE(lc_action(a, "cap"));
    tap(a, x, y);
    REQUIRE(fabs(a->sheet.settings.v[LC_CAP_X] - 30) < 1);
    lc_action(a, "cap");
    REQUIRE(click(a, "File"));
    REQUIRE(click(a, "Pause drying") && a->sheet.paused);
    uint64_t saved_tick = a->sheet.tick;
    REQUIRE(lc_action(a, "save"));
    lc_action(a, "advance");
    REQUIRE(lc_action(a, "reopen") && saved_tick == a->sheet.tick);
    REQUIRE(lc_edit(a, LC_FEED, .005));
    lc_mark(&a->sheet, 20, 20, .8, 0, 3, 200);
    REQUIRE(a->sheet.ledger.feed < .001);
    REQUIRE(click(a, "Refill") && a->sheet.ledger.feed > .1);
    char path[1280];
    snprintf(path, sizeof path, "%sclean.png", a->user);
    REQUIRE(lc_file_save(a, LC_ART, path));
    SDL_Surface *art = SDL_LoadPNG(path);
    snprintf(path, sizeof path, "%sscene.png", a->user);
    REQUIRE(lc_file_save(a, LC_SCENE, path));
    SDL_Surface *scene = SDL_LoadPNG(path);
    REQUIRE(art && scene && art->w == a->output && scene->w == art->w);
    Uint8 ar, ag, ab, aa, sr, sg, sb, sa;
    SDL_ReadSurfacePixel(art, 2, 2, &ar, &ag, &ab, &aa);
    SDL_ReadSurfacePixel(scene, 2, 2, &sr, &sg, &sb, &sa);
    REQUIRE(ar > sr + 30);
    SDL_DestroySurface(art);
    SDL_DestroySurface(scene);
    double stored = lc_smudge_mass(&a->sheet);
    saved_tick = a->sheet.tick;
    lc_edit(a, LC_LAMP, 90);
    lc_edit(a, LC_ELEVATION, 45);
    lc_edit(a, LC_CAP_HEIGHT, 7);
    lc_edit(a, LC_CAP_X, 60);
    lc_edit(a, LC_CAP_Y, 40);
    a->output = 768;
    REQUIRE(lc_file_save(a, LC_SCENE, path));
    scene = SDL_LoadPNG(path);
    REQUIRE(scene);
    int sx = (int)((.05 + .9 * .60) * scene->w);
    double height = a->sheet.width_mm * a->sheet.h / a->sheet.w;
    int sy = (int)((.06 + .88 * (.40 - 7 / height)) * scene->h);
    SDL_ReadSurfacePixel(scene, sx, sy, &sr, &sg, &sb, &sa);
    SDL_DestroySurface(scene);
    lc_edit(a, LC_LAMP, -90);
    REQUIRE(lc_file_save(a, LC_SCENE, path));
    scene = SDL_LoadPNG(path);
    REQUIRE(scene);
    SDL_ReadSurfacePixel(scene, sx, sy, &ar, &ag, &ab, &aa);
    SDL_DestroySurface(scene);
    REQUIRE(ar > sr + 30 && a->sheet.tick == saved_tick && lc_smudge_mass(&a->sheet) == stored);
    LcBytes before = {0}, after = {0};
    lc_encode(&a->sheet, &before);
    SDL_Event nav[] = {
        finger(SDL_EVENT_FINGER_DOWN, 101, .28, .40), finger(SDL_EVENT_FINGER_DOWN, 102, .46, .4),
        finger(SDL_EVENT_FINGER_MOTION, 102, .61, .4), finger(SDL_EVENT_FINGER_UP, 101, .28, .40),
        finger(SDL_EVENT_FINGER_UP, 102, .61, .40)};
    batch(a, nav, 5);
    lc_encode(&a->sheet, &after);
    REQUIRE(a->zoom > 1 && before.size == after.size && !memcmp(before.data, after.data, before.size));
    lc_free_bytes(&before);
    lc_free_bytes(&after);
    REQUIRE(!paint_session(a));
    REQUIRE(!acrylic_session(a));
    REQUIRE(!oil_and_bead_session(a));
    REQUIRE(!shimmer_render(a));
    puts("Native writing session passed, including wet state, shadow placement, pinch rollback and "
         "PNGs.");
    return 0;
}
/* Feed the same timestamped writer through two display cadences. */
static bool replay_ticks(Studio *a, int frames, LcBytes *out) {
    lc_history_clear(&a->history);
    lc_destroy(&a->sheet);
    lc_init(&a->sheet, 192, 128, 48);
    a->accum = 0;
    a->idle_seconds = 0;
    a->force = -1;
    a->sheet.paused = false;
    lc_layout(a, 1160, 780);
    float x = a->paper.x + a->paper.w * .2f, y = a->paper.y + a->paper.h * .3f;
    nk_input_begin(&a->nk);
    SDL_Event e = mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y);
    e.common.timestamp = 1000000000;
    lc_event(a, &e);
    for (int tick = 0; tick < 6; tick++) {
        for (int f = 0; f < frames; f++)
            lc_advance(a, 1. / (frames * LC_HZ));
        e = mouse(SDL_EVENT_MOUSE_MOTION, x + (tick + 1) * 6.f, y + tick);
        e.common.timestamp = 1000000000 + (Uint64)(tick + 1) * 33333333;
        lc_event(a, &e);
    }
    e = mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 36, y + 5);
    lc_event(a, &e);
    nk_input_end(&a->nk);
    return lc_encode(&a->sheet, out);
}
static int components(Studio *a) {
    batch(a, NULL, 0);
    LcBytes at30 = {0}, at60 = {0};
    REQUIRE(replay_ticks(a, 1, &at30) && replay_ticks(a, 2, &at60));
    REQUIRE(at30.size == at60.size && !memcmp(at30.data, at60.data, at30.size));
    lc_free_bytes(&at30);
    lc_free_bytes(&at60);
    lc_history_clear(&a->history);
    a->output = 320;
    char p[1280], source[1280];
    snprintf(p, sizeof p, "%sbad", a->user);
    REQUIRE(!lc_file_load(a, LC_PROJECT, p));
    REQUIRE(lc_save_file(p, "invalid", 7));
    REQUIRE(!lc_file_load(a, LC_PROJECT, p) && !lc_file_load(a, LC_PRESET, p) &&
            !lc_file_load(a, LC_PACK, p));
    REQUIRE(!lc_file_save(a, LC_PACK, p));
    lc_file_result(a, LC_PROJECT, NULL, false);
    REQUIRE(!lc_edit(a, LC_TIP, 999));
    REQUIRE(lc_edit(a, LC_CONCENTRATION, 30));
    lc_select(a, LC_INK, 1);
    lc_select(a, LC_PAPER, 1);
    REQUIRE(lc_action(a, "reset") && lc_action(a, "pause") && lc_action(a, "pause"));
    REQUIRE(!lc_action(a, "unknown") && !lc_action(a, "undo"));
    REQUIRE(lc_action(a, "compare") && lc_action(a, "undo") && lc_action(a, "redo"));
    a->preset_name[0] = 0;
    REQUIRE(!lc_action(a, "copy"));
    strcpy(a->preset_name, "Personal stub");
    REQUIRE(lc_action(a, "copy") && lc_action(a, "personal"));
    REQUIRE(lc_action(a, "save") && lc_action(a, "reopen"));
    snprintf(p, sizeof p, "%scopy.lcpreset", a->user);
    lc_file_result(a, LC_PRESET, p, true);
    lc_file_result(a, LC_PRESET, p, false);
    snprintf(p, sizeof p, "%stransfer.lcw", a->user);
    REQUIRE(lc_file_save(a, LC_PROJECT, p));
    snprintf(source, sizeof source, "%sscripts/studio.lua", a->root);
    LcBytes raw = {0};
    REQUIRE(lc_read_file(source, 256 * 1024, &raw));
    REQUIRE(!lc_file_load(a, LC_PACK, source));
    char *id = strstr((char *)raw.data, "\"studio\"");
    REQUIRE(id);
    memcpy(id + 1, "custom", 6);
    char local[1280];
    snprintf(local, sizeof local, "%slocal.lua", a->user);
    REQUIRE(lc_save_file(local, raw.data, raw.size));
    lc_free_bytes(&raw);
    REQUIRE(lc_file_load(a, LC_PACK, local));
    REQUIRE(lc_action(a, "original") && a->pack == a->builtin);
    REQUIRE(lc_action(a, "local") && a->pack == a->local_pack);
    REQUIRE(lc_file_load(a, LC_PROJECT, p));
    REQUIRE(!strcmp(a->pack->id, "studio"));
    Studio fresh = {0};
    REQUIRE(lc_studio_init(&fresh, a->root, a->user, 1024));
    lc_studio_close(&fresh);
    LcSheet other = {0};
    REQUIRE(lc_init(&other, 24, 16, 24));
    strcpy(other.settings.ids[LC_PAPER], "cold-cotton");
    other.settings.v[LC_TOOTH] = .31;
    LcBytes encoded = {0};
    REQUIRE(lc_encode(&other, &encoded) && !memcmp(encoded.data, "LCW2", 4));
    REQUIRE(lc_save_file(p, encoded.data, encoded.size) && lc_file_load(a, LC_PROJECT, p));
    REQUIRE(a->sheet.settings.has_relief && a->sheet.settings.v[LC_TOOTH] == .31);
    lc_free_bytes(&encoded);
    strcpy(other.settings.pack, "absent");
    lc_encode(&other, &encoded);
    REQUIRE(lc_save_file(p, encoded.data, encoded.size));
    REQUIRE(!lc_file_load(a, LC_PROJECT, p));
    lc_free_bytes(&encoded);
    lc_destroy(&other);
    REQUIRE(!lc_studio_init(&fresh, "missing-contents/", a->user, 1024));
    lc_studio_close(&fresh);
    a->mobile = false;
    lc_layout(a, 1160, 1100);
    a->advanced = true;
    for (int g = 0; g < 4; g++) {
        a->group = g;
        a->param = -1;
        lc_action(a, "reset");
        draw(a);
        REQUIRE(click(a, ">"));
        REQUIRE(click(a, "<"));
    }
    a->group = LC_ROOM;
    a->param = LC_TEMP;
    lc_edit(a, LC_TEMP, 25);
    draw(a);
    REQUIRE(click(a, "Apply   C"));
    REQUIRE(click(a, "Reset group"));
    a->group = 0;
    draw(a);
    REQUIRE(click(a, "Compare strokes"));
    REQUIRE(click(a, "Save copy"));
    REQUIRE(click(a, "Load copy"));
    a->group = LC_ROOM;
    draw(a);
    REQUIRE(click(a, "Move pen cap"));
    lc_action(a, "cap");
    a->mobile = false;
    a->advanced = false;
    a->menu = false;
    lc_layout(a, 420, 780);
    draw(a);
    REQUIRE(click(a, "Tools"));
    REQUIRE(a->drawer);
    REQUIRE(click(a, "Close"));
    REQUIRE(click(a, "File"));
    REQUIRE(click(a, "Fit sheet"));
    REQUIRE(!a->menu);
    lc_layout(a, 1160, 780);
    float x = a->paper.x + a->paper.w * .3f, y = a->paper.y + a->paper.h * .4f;
    SDL_Event e = mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y);
    e.button.which = SDL_PEN_MOUSEID;
    batch(a, &e, 1);
    REQUIRE(!a->dragging);
    SDL_Event pen[10] = {0};
    pen[0].type = SDL_EVENT_PEN_PROXIMITY_IN;
    pen[1].type = SDL_EVENT_PEN_AXIS;
    pen[1].paxis.axis = SDL_PEN_AXIS_PRESSURE;
    pen[1].paxis.value = .7f;
    pen[2] = pen[1];
    pen[2].paxis.axis = SDL_PEN_AXIS_XTILT;
    pen[2].paxis.value = 24;
    pen[3] = pen[2];
    pen[3].paxis.axis = SDL_PEN_AXIS_YTILT;
    pen[4].type = SDL_EVENT_PEN_DOWN;
    pen[4].ptouch.x = x;
    pen[4].ptouch.y = y;
    pen[5] = finger(SDL_EVENT_FINGER_DOWN, 7, .3, .3);
    pen[6].type = SDL_EVENT_PEN_MOTION;
    pen[6].pmotion.x = x + 25;
    pen[6].pmotion.y = y + 3;
    pen[7].type = SDL_EVENT_PEN_UP;
    pen[7].ptouch.x = x + 25;
    pen[7].ptouch.y = y + 3;
    pen[8].type = SDL_EVENT_PEN_PROXIMITY_OUT;
    batch(a, pen, 9);
    REQUIRE(!a->active_contacts && !a->pen_down && a->history.nu > 0);
    SDL_Event touches[] = {finger(SDL_EVENT_FINGER_DOWN, 51, .24, .4),
                           finger(SDL_EVENT_FINGER_MOTION, 51, .26, .4),
                           finger(SDL_EVENT_FINGER_CANCELED, 51, .26, .4)};
    batch(a, touches, 3);
    REQUIRE(!a->dragging);
    touches[0].tfinger.touchID = SDL_PEN_TOUCHID;
    batch(a, touches, 1);
    REQUIRE(!a->dragging);
    SDL_Event nav[] = {finger(SDL_EVENT_FINGER_DOWN, 8, .2, .4),
                       finger(SDL_EVENT_FINGER_DOWN, 9, .4, .4),
                       finger(SDL_EVENT_FINGER_MOTION, 9, .6, .4),
                       finger(SDL_EVENT_FINGER_UP, 8, .2, .4), finger(SDL_EVENT_FINGER_UP, 9, .6, .4)};
    batch(a, nav, 5);
    REQUIRE(a->zoom > 1);
    lc_action(a, "fit");
    e = mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y);
    batch(a, &e, 1);
    a->last_stamp = 0;
    lc_advance(a, .2);
    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    batch(a, &e, 1);
    e = (SDL_Event){0};
    e.type = SDL_EVENT_MOUSE_WHEEL;
    e.wheel.mouse_x = x;
    e.wheel.mouse_y = y;
    e.wheel.y = 1;
    batch(a, &e, 1);
    e.wheel.mouse_x = 1157;
    batch(a, &e, 1);
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = SDLK_S;
    e.key.mod = SDL_KMOD_CTRL;
    batch(a, &e, 1);
    e.key.key = SDLK_Z;
    batch(a, &e, 1);
    e.key.key = SDLK_Y;
    batch(a, &e, 1);
    e.key.key = SDLK_ESCAPE;
    batch(a, &e, 1);
    e.key.key = SDLK_LEFT;
    batch(a, &e, 1);
    e.type = SDL_EVENT_KEY_UP;
    batch(a, &e, 1);
    e.type = SDL_EVENT_TEXT_INPUT;
    e.text.text = "0.5";
    batch(a, &e, 1);
    e = (SDL_Event){0};
    e.type = SDL_EVENT_USER;
    e.user.code = LC_PROJECT + 8;
    e.user.data1 = SDL_strdup(p);
    batch(a, &e, 1);
    char out[1280];
    snprintf(out, sizeof out, "%sclean.png", a->user);
    REQUIRE(lc_file_save(a, LC_ART, out) && lc_file_save(a, LC_SCENE, out));
    a->touch_mode = false;
    a->drawer = a->menu = 0;
    a->advanced = false;
    lc_layout(a, 1160, 780);
    draw(a);
    REQUIRE(click(a, "Round fine") && click(a, "Refill") && click(a, "Advanced settings  +"));
    REQUIRE(click(a, "Room & light") && click(a, "Save") && click(a, "Undo") && click(a, "Redo"));
    a->sheet.paused = false;
    lc_action(a, "advance");
    const char *commands[] = {"Open sheet",    "Export sheet",  "Artwork",      "Lit studio",
                              "Import preset", "Export preset", "Open Lua pack"};
    for (int j = 0; j < 7; j++) {
        SDL_strlcpy(a->dialog_path, j == 6 ? local : p, sizeof a->dialog_path);
        REQUIRE(click(a, "File") && click(a, commands[j]));
    }
    a->dialog_path[0] = 0;
    lc_dialog(a, LC_PROJECT, false);
    a->menu = a->drawer = false;
    lc_action(a, "cap");
    tap(a, x, y);
    lc_action(a, "cap");
    SDL_Event finger_menu[] = {finger(SDL_EVENT_FINGER_DOWN, 61, .96, .35),
                               finger(SDL_EVENT_FINGER_MOTION, 61, .96, .2),
                               finger(SDL_EVENT_FINGER_UP, 61, .96, .2)};
    a->drawer = true;
    batch(a, finger_menu, 3);
    a->drawer = false;
    SDL_Event palm[] = {finger(SDL_EVENT_FINGER_DOWN, 63, .3, .4), {0}};
    palm[1].type = SDL_EVENT_PEN_PROXIMITY_IN;
    batch(a, palm, 2);
    palm[1].type = SDL_EVENT_PEN_PROXIMITY_OUT;
    batch(a, palm + 1, 1);
    lc_action(a, "original");
    a->touch_mode = a->advanced = a->menu = a->drawer = false;
    lc_layout(a, 1160, 780);
    int extra_index = a->builtin->count[LC_INK];
    LcPreset *extra = &a->builtin->presets[LC_INK][extra_index];
    *extra = a->builtin->presets[LC_INK][0];
    strcpy(extra->id, "umber");
    strcpy(extra->label, "Umber dye");
    a->builtin->count[LC_INK] = extra_index + 1;
    draw(a);
    REQUIRE(click(a, "Umber dye"));
    REQUIRE(!strcmp(a->sheet.settings.ids[LC_INK], "umber"));
    a->builtin->count[LC_INK] = extra_index;
    lc_select(a, LC_INK, 0);
    REQUIRE(!paint_session(a));
    REQUIRE(!acrylic_session(a));
    REQUIRE(!oil_and_bead_session(a));
    e.type = SDL_EVENT_QUIT;
    batch(a, &e, 1);
    REQUIRE(a->quit);
    puts("Application components passed.");
    return 0;
}
static int cmp(const void *p, const void *q) {
    double a = *(const double *)p, b = *(const double *)q;
    return (a > b) - (a < b);
}
static int benchmark(Studio *a) {
    for (int small = 0; small < 2; small++) {
        a->output = small ? 1024 : 2048;
        int n = small ? 512 : 768;
        lc_destroy(&a->sheet);
        lc_init(&a->sheet, n, n * 2 / 3, 148);
        int width = small ? 1024 : 2048, height = width * 2 / 3;
        SDL_SetWindowSize(a->window, width, height);
        SDL_SyncWindow(a->window);
        lc_layout(a, width, height);
        for (int scene = 0; scene < 8; scene++) {
            bool stress = (scene % 2) != 0;
            REQUIRE(lc_bench_seed(&a->sheet, n, stress));
            if (scene >= 6)
                REQUIRE(lc_bench_oil(&a->sheet, a->builtin));
            else if (scene >= 4)
                REQUIRE(lc_bench_acrylic(&a->sheet, a->builtin));
            else if (scene >= 2)
                REQUIRE(lc_bench_watercolor(&a->sheet, a->builtin));
            double ms[100];
            uint64_t t0 = a->sheet.tick;
            for (int i = 0; i < 105; i++) {
                Uint64 t = SDL_GetPerformanceCounter();
                lc_bench_stroke(&a->sheet, i);
                lc_advance(a, 1. / 60);
                draw(a);
                if (i >= 5)
                    ms[i - 5] =
                        (SDL_GetPerformanceCounter() - t) * 1000. / SDL_GetPerformanceFrequency();
            }
            qsort(ms, 100, sizeof *ms, cmp);
            printf("medium=%s scene=%s output=%d grid=%dx%d viewport=%dx%d ticks=%llu p50=%.3f ms "
                   "p95=%.3f ms "
                   "p99=%.3f ms\n",
                   scene >= 6   ? "oil"
                   : scene >= 4 ? "acrylic"
                   : scene >= 2 ? "watercolor"
                                : "ink",
                   stress ? "whole-sheet" : "10-percent", a->output, n, a->sheet.h, width, height,
                   (unsigned long long)(a->sheet.tick - t0), ms[49], ms[94], ms[98]);
        }
    }
    return 0;
}
int lc_app_test(Studio *a, const char *mode, void (*run_frame)(void *)) {
    cleanup(a);
    lc_history_clear(&a->history);
    lc_destroy(&a->sheet);
    lc_init(&a->sheet, 768, 512, 148);
    int rc = !strcmp(mode, "benchmark") ? benchmark(a)
             : !strcmp(mode, "replay")  ? game(a)
                                        : components(a);
    if (!strcmp(mode, "unit") && !rc) {
        SDL_Event w = {0};
        w.type = SDL_EVENT_WINDOW_MINIMIZED;
        SDL_PushEvent(&w);
        run_frame(NULL);
        w.type = SDL_EVENT_WINDOW_RESTORED;
        SDL_PushEvent(&w);
        run_frame(NULL);
    }
    cleanup(a);
    /* The test owns its storage. The normal shutdown must leave it clear for the next replay. */
    a->modified = false;
    a->sheet.paused = true;
    return rc;
}
