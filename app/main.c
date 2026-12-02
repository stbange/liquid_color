#define SDL_MAIN_HANDLED
#include "studio.h"
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/heap.h>
static bool measuring, wash_benchmark, acrylic_benchmark, oil_benchmark;
#endif

static Studio studio;
#ifdef LC_WEB_UNIT
static void frame(void *unused);
int lc_web_components(Studio *app, void (*run_frame)(void *));
EMSCRIPTEN_KEEPALIVE int lc_run_web_unit(void) {
    return lc_web_components(&studio, frame);
}
#endif
static Uint64 previous;
static bool background;
#ifdef LC_TEST_DRIVER
int lc_app_test(Studio *app, const char *mode, void (*run_frame)(void *));
#endif

#ifndef __EMSCRIPTEN__
static const SDL_DialogFileFilter filters[] = {{"Wet sheet", "lcw"},
                                               {"Artist preset", "lcpreset"},
                                               {"Studio definitions", "lua"},
                                               {"PNG image", "png"},
                                               {"PNG image", "png"}};
static void SDLCALL chosen(void *userdata, const char *const *files, int filter) {
    (void)filter;
    if (!files || !files[0])
        return;
    SDL_Event e = {0};
    e.type = SDL_EVENT_USER;
    e.user.code = (int)(intptr_t)userdata;
    e.user.data1 = SDL_strdup(files[0]);
    if (!SDL_PushEvent(&e))
        SDL_free(e.user.data1);
}
#endif
void lc_dialog(Studio *a, LcFile type, bool save) {
#ifdef __EMSCRIPTEN__
    if (save) {
        const char *path = "/tmp/export";
        if (lc_file_save(a, type, path))
            EM_ASM({ Module['studioDownload']($0); }, type);
    } else
        EM_ASM({ Module['studioOpen']($0); }, type);
#else
    void *tag = (void *)(intptr_t)(type + (save ? 8 : 0));
#ifdef LC_TEST_DRIVER
    if (a->unit) {
        const char *paths[] = {a->dialog_path[0] ? a->dialog_path : NULL, NULL};
        chosen(tag, paths, 0);
        return;
    }
#endif
    if (save)
        SDL_ShowSaveFileDialog(chosen, tag, a->window, &filters[type], 1, NULL);
    else
        SDL_ShowOpenFileDialog(chosen, tag, a->window, &filters[type], 1, NULL, false);
#endif
}
#ifdef __EMSCRIPTEN__
void lc_soft_editor(Studio *a, int k) {
    const char *label = k < 0 ? "Preset name" : lc_parameters[k].label;
    const char *value = k < 0 ? a->preset_name : a->number;
    EM_ASM({ Module['studioEdit']($0, UTF8ToString($1), UTF8ToString($2)); }, k, label, value);
}
EMSCRIPTEN_KEEPALIVE int lc_browser_edit(int k, const char *value) {
    if (k < 0) {
        if (!value[0] || strlen(value) >= sizeof studio.preset_name)
            return 0;
        SDL_strlcpy(studio.preset_name, value, sizeof studio.preset_name);
        return 1;
    }
    char *end = NULL;
    double v = strtod(value, &end);
    bool ok = end != value && !*end && lc_edit(&studio, k, v);
    studio.number_for = -1;
    return ok;
}
EMSCRIPTEN_KEEPALIVE int lc_browser_benchmark(int scene, int frame_number) {
    if (!measuring)
        return 0;
    if (scene < 0) {
        background = true;
        return 1;
    }
    if (frame_number == 0) {
        if (!lc_bench_seed(&studio.sheet, studio.output == 2048 ? 768 : 512, scene != 0))
            return 0;
        if (oil_benchmark && !lc_bench_oil(&studio.sheet, studio.builtin))
            return 0;
        if (acrylic_benchmark && !lc_bench_acrylic(&studio.sheet, studio.builtin))
            return 0;
        if (wash_benchmark && !lc_bench_watercolor(&studio.sheet, studio.builtin))
            return 0;
        studio.accum = 0;
        lc_update_view(&studio);
    }
    lc_bench_stroke(&studio.sheet, frame_number);
    lc_advance(&studio, 1. / 60);
    return 1;
}
EMSCRIPTEN_KEEPALIVE int lc_browser_file(int type, const char *path) {
    return lc_file_load(&studio, (LcFile)type, path);
}
EMSCRIPTEN_KEEPALIVE void lc_browser_sync(int ok) {
    if (!ok) {
        studio.modified = true;
        SDL_strlcpy(studio.status, "Local storage unavailable. Export your sheet from File.",
                    sizeof studio.status);
    } else if (!strcmp(studio.status, "Saving wet sheet...")) {
        SDL_strlcpy(studio.status, "Sheet saved in this studio", sizeof studio.status);
    }
}
EMSCRIPTEN_KEEPALIVE void lc_browser_resize(int w, int h) {
    if (studio.window)
        SDL_SetWindowSize(studio.window, w, h);
}
EMSCRIPTEN_KEEPALIVE double lc_browser_metric(int k) {
    const Studio *a = &studio;
    const LcSheet *s = &a->sheet;
    switch (k) {
    case 0:
        return a->renderer != NULL;
    case 1:
        return s->tick;
    case 2:
        return s->ledger.introduced - s->ledger.waste - s->ledger.cartridge - s->ledger.feed -
               s->tools.water - s->film.brush.water;
    case 3:
        return a->history.nu;
    case 4:
        return a->zoom;
    case 5:
        return a->mobile;
    case 6:
        return a->advanced;
    case 7:
        return a->paper.x;
    case 8:
        return a->paper.y;
    case 9:
        return a->paper.w;
    case 10:
        return a->paper.h;
    case 11:
        return s->settings.v[LC_TIP];
    case 12:
        return s->paused;
    case 13:
        return a->drawer;
    case 14:
        return a->menu;
    case 15:
        return s->settings.v[LC_CAP_X];
    case 16:
        return s->settings.ink;
    case 17:
        return a->output;
    case 18:
        return (double)emscripten_get_heap_size();
    case 19:
        return s->settings.medium;
    case 20:
        return s->settings.medium == LC_OIL       ? lc_oil_volume(&s->oil.brush)
               : s->settings.medium == LC_ACRYLIC ? lc_acrylic_volume(&s->film.brush)
                                                  : s->tools.water;
    case 21: {
        double deposited = 0;
        for (int p = 0; p < 3; p++)
            deposited += s->tools.supplied[p] - s->tools.waste[p] - s->tools.color[p].mass;
        return deposited;
    }
    case 22:
        return s->tools.mode;
    case 23:
        return s->tools.flake_supplied - s->tools.flake_waste - s->tools.flake_retained -
               s->tools.flake_cartridge - s->tools.flake_feed;
    case 24:
        return s->layer_count;
    case 25:
        return a->drop_next;
    case 26:
        return s->film.polymer_in - s->film.polymer_waste - s->film.brush.polymer;
    case 27:
        return s->film.count;
    case 28:
        return a->advance_ticks;
    case 29:
        return s->settings.v[LC_BINDER];
    case 30:
        return s->oil.supply.binder - s->oil.waste.binder - s->oil.brush.binder;
    case 31:
        return s->oil.absorbed_oxygen;
    case 32:
        return s->beads.count;
    case 33:
        return a->inspect;
    case 34:
        return lc_surface_height(s, a->inspect_x, a->inspect_y);
    case 35:
        return a->kit_menu;
    case 36:
        return s->beads.count ? s->beads.items[0].water : 0;
    case 37:
        return a->view_angle;
    default:
        return -1;
    }
}
EMSCRIPTEN_KEEPALIVE void lc_browser_visibility(int hidden) {
    if (!studio.renderer)
        return;
    if (hidden && studio.modified)
        lc_action(&studio, "save");
    background = hidden != 0;
    previous = SDL_GetTicksNS();
}
#endif
static void advance_to(Studio *a, Uint64 stamp) {
#ifdef __EMSCRIPTEN__
    if (measuring)
        return;
#endif
    if (stamp > previous) {
        if (!background)
            lc_advance(a, (stamp - previous) * 1e-9);
        previous = stamp;
    }
}
static void frame(void *unused) {
    (void)unused;
    Studio *a = &studio;
    SDL_Event e;
    nk_input_begin(&a->nk);
    while (SDL_PollEvent(&e)) {
        advance_to(a, e.common.timestamp);
        if (e.type == SDL_EVENT_WINDOW_MINIMIZED)
            background = true;
        if (e.type == SDL_EVENT_WINDOW_RESTORED)
            background = false;
        lc_event(a, &e);
    }
    nk_input_end(&a->nk);
    advance_to(a, SDL_GetTicksNS());
    if (!background) {
        lc_ui(a);
        lc_render_frame(a);
    }
#ifndef __EMSCRIPTEN__
    else
        SDL_Delay(16);
#endif
}
static void shutdown_app(Studio *a) {
    if (a->audio)
        SDL_DestroyAudioStream(a->audio);
    SDL_free(a->sound);
    lc_render_close(a);
    lc_studio_close(a);
    if (a->gl)
        SDL_GL_DestroyContext(a->gl);
    if (a->window)
        SDL_DestroyWindow(a->window);
    SDL_Quit();
}
int main(int argc, char **argv) {
    Studio *a = &studio;
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_PEN_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_PEN_TOUCH_EVENTS, "0");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        SDL_Log("%s", SDL_GetError());
        return 1;
    }
    int w = 1160, h = 780, res = 2048;
    const char *root = SDL_GetBasePath();
    char *user = NULL;
#ifdef __EMSCRIPTEN__
    (void)argc;
    (void)argv;
    oil_benchmark = EM_ASM_INT({ return Module["oilBenchmark"] ? 1 : 0; });
    acrylic_benchmark = EM_ASM_INT({ return Module["acrylicBenchmark"] ? 1 : 0; });
    wash_benchmark = EM_ASM_INT({ return Module["washBenchmark"] ? 1 : 0; });
    w = EM_ASM_INT({ return window.innerWidth; });
    h = EM_ASM_INT({ return window.innerHeight; });
    a->touch_mode =
        EM_ASM_INT({ return matchMedia('(pointer:coarse)').matches && navigator.maxTouchPoints > 0; });
    res = a->touch_mode || w < 740 ? 1024 : 2048;
    root = "/";
    measuring = EM_ASM_INT({ return !!Module['benchmark']; });
    user = SDL_strdup(measuring ? "/tmp/" : "/user/");
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    const char *test_storage = SDL_getenv("LC_TEST_STORAGE");
    user = test_storage ? SDL_strdup(test_storage) : SDL_GetPrefPath("Liquid Color", "Ink Studio");
#ifdef LC_TEST_DRIVER
    a->unit = argc == 2 && (!SDL_strcmp(argv[1], "--unit") || !SDL_strcmp(argv[1], "--replay") ||
                            !SDL_strcmp(argv[1], "--benchmark"));
    if (a->unit && !test_storage) {
        SDL_free(user);
        user = SDL_GetPrefPath("Liquid Color Tests", argv[1] + 2);
    }
#endif
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    a->window = SDL_CreateWindow(
        "Liquid Color", w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    bool ok = a->window && (a->gl = SDL_GL_CreateContext(a->window)) && root && user;
    if (ok)
        ok = lc_studio_init(a, root, user, res);
    SDL_free(user);
    if (ok)
        ok = lc_render_init(a);
    if (!ok) {
        SDL_Log("Could not start Liquid Color. %s %s", a->status, SDL_GetError());
#ifdef __EMSCRIPTEN__
        EM_ASM({ Module['onAbort'](UTF8ToString($0) || UTF8ToString($1)); }, a->status, SDL_GetError());
#endif
        shutdown_app(a);
        return 1;
    }
    SDL_GetWindowSize(a->window, &w, &h);
    lc_layout(a, w, h);
    char path[1280];
    SDL_AudioSpec format;
    snprintf(path, sizeof path, "%sassets/sounds/contact.wav", root);
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) && SDL_LoadWAV(path, &format, &a->sound, &a->sound_size)) {
        a->audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, NULL, NULL);
        if (a->audio)
            SDL_ResumeAudioStreamDevice(a->audio);
    }
    SDL_GL_SetSwapInterval(a->unit ? 0 : 1);
    previous = SDL_GetTicksNS();
#ifdef LC_TEST_DRIVER
    if (a->unit) {
        int rc = lc_app_test(a, argv[1] + 2, frame);
        if (rc) {
            shutdown_app(a);
            return rc;
        }
        a->quit = false;
        SDL_Event end = {0};
        end.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&end);
    }
#endif
    SDL_StartTextInput(a->window);
#ifdef __EMSCRIPTEN__
    EM_ASM({ Module['studioReady'](); });
    emscripten_set_main_loop_arg(frame, NULL, 0, 1);
#else
    while (!a->quit)
        frame(NULL);
    if (a->modified)
        lc_action(a, "save");
    shutdown_app(a);
#endif
    return 0;
}
