#include "studio.h"
#include <emscripten.h>
#include <string.h>

extern void __gcov_dump(void);
extern int lc_browser_edit(int, const char *);
extern int lc_browser_file(int, const char *);
extern int lc_browser_benchmark(int, int);
extern void lc_browser_sync(int);
extern void lc_browser_visibility(int);
extern void lc_browser_resize(int, int);
extern double lc_browser_metric(int);
extern void lc_soft_editor(Studio *, int);

int lc_app_test(Studio *, const char *, void (*)(void *));
int lc_web_components(Studio *app, void (*run_frame)(void *)) {
    app->touch_mode = false;
    app->unit = true;
    lc_layout(app, 1160, 780);
    if (lc_app_test(app, "unit", run_frame))
        return 0;
    app->quit = false;
    if (!lc_browser_edit(LC_TIP, "0.77") || lc_browser_edit(LC_TIP, "invalid") ||
        !lc_browser_edit(-1, "Web kit") || lc_browser_edit(-1, ""))
        return 0;
    for (int k = -1; k <= 25; k++)
        lc_browser_metric(k);
    if (lc_browser_file(LC_PROJECT, "/missing"))
        return 0;
    lc_browser_sync(0);
    strcpy(app->status, "Saving wet sheet...");
    lc_browser_sync(1);
    lc_browser_resize(390, 800);
    app->modified = true;
    lc_browser_visibility(1);
    lc_browser_visibility(0);
    lc_dialog(app, LC_PROJECT, false);
    lc_dialog(app, LC_PRESET, true);
    lc_soft_editor(app, LC_TIP);
    EM_ASM({ document.getElementById('entry').close(); });
    lc_soft_editor(app, -1);
    EM_ASM({ document.getElementById('entry').close(); });
    app->drawer = app->advanced = true;
    lc_layout(app, 390, 800);
    lc_ui(app);
    lc_render_frame(app);
    if (!lc_browser_benchmark(0, 0) || !lc_browser_benchmark(1, 1))
        return 0;
    lc_browser_benchmark(-1, 0);
    __gcov_dump();
    return 1;
}
