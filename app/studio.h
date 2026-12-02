#ifndef LC_STUDIO_H
#define LC_STUDIO_H
#include "catalog.h"
#include "lc_widgets.h"
#include <SDL3/SDL.h>
typedef struct LcRenderer LcRenderer;
typedef struct {
    float x, y, w, h;
} Box;
typedef enum { LC_PROJECT, LC_PRESET, LC_PACK, LC_ART, LC_SCENE } LcFile;
typedef struct {
#ifdef LC_TEST_DRIVER
    struct {
        char label[64];
        struct nk_rect rect;
    } controls[128];
    int control_count;
    char dialog_path[1280];
#endif
    SDL_AudioStream *audio;
    Uint8 *sound;
    Uint32 sound_size;
    double tilt_x, tilt_y;
    SDL_Window *window;
    SDL_GLContext gl;
    LcRenderer *renderer;
    struct nk_context nk;
    struct nk_font *body, *small, *title;
    LcSheet sheet;
    LcHistory history;
    LcCatalog *pack, *builtin, *local_pack;
    unsigned pack_revision, advance_ticks;
    char root[1024], user[1024], status[180], preset_name[LC_NAME], number[48];
    int group, param, advanced, drawer, menu, file_kind, preset_edit, number_for;
    bool more_supplies, drop_next, drop_stroke, kit_menu;
    int inspect;
    double inspect_x, inspect_y, view_angle, view_azimuth, inspect_span, inspect_scale;
    Box inspect_plot;
    bool inspect_refresh;
    bool mobile, touch_mode, dragging, pen_down, pen_near, nav, quit, modified, preview, move_cap, unit;
    bool touch_ui, touch_scroll;
    float touch_start_y, touch_last_y;
    int w, h, output, active_contacts;
    SDL_FingerID fingers[2];
    float fx[2], fy[2], pinch, mid_x, mid_y, zoom, pan_x, pan_y;
    double last_x, last_y, force, tilt, accum, last_stamp, idle_seconds;
    Box board, paper;
    LcBytes pending;
} Studio;
bool lc_render_init(Studio *a);
void lc_render_close(Studio *a);
void lc_render_frame(Studio *a);
bool lc_render_png(Studio *a, const char *path, bool scene);
int lc_sheet_texture(const Studio *a);
void lc_ui(Studio *a);
#ifdef __EMSCRIPTEN__
void lc_soft_editor(Studio *a, int param);
#endif
bool lc_studio_init(Studio *a, const char *root, const char *user, int resolution);
void lc_studio_close(Studio *a);
void lc_layout(Studio *a, int w, int h);
void lc_event(Studio *a, const SDL_Event *e);
void lc_advance(Studio *a, double seconds);
void lc_select(Studio *a, int group, int index);
bool lc_edit(Studio *a, int param, double value);
bool lc_action(Studio *a, const char *action);
bool lc_file_load(Studio *a, LcFile type, const char *path);
bool lc_file_save(Studio *a, LcFile type, const char *path);
void lc_dialog(Studio *a, LcFile type, bool save);
void lc_file_result(Studio *a, int type, const char *path, bool save);
void lc_sync_user(Studio *a);
void lc_update_view(Studio *a);
#endif
