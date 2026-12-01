#include "liquid.h"

/* Identical wet rectangles and moving contact for native and browser measurements. */
bool lc_bench_seed(LcSheet *sheet, int grid, bool full) {
    LcSheet next = {0};
    if (!lc_init(&next, grid, grid * 2 / 3, 148))
        return false;
    int w = full ? grid : grid / 3, h = full ? next.h : next.h * 3 / 10;
    int x0 = (grid - w) / 2, y0 = (next.h - h) / 2;
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++) {
            LcCell *c = &next.cells[y * grid + x];
            c->surface = .001f;
            c->mobile[0] = .02f;
            c->fluidity = c->activity = 1;
            c->binding[0] = .23f;
        }
    next.ledger.introduced += (double)w * h * .001;
    next.ledger.supplied[0] += (double)w * h * .02;
    lc_restore_bounds(&next);
    lc_destroy(sheet);
    *sheet = next;
    return true;
}
void lc_bench_stroke(LcSheet *sheet, int frame) {
    double x = 70 + frame * .09;
    lc_line(sheet, x, 48, x + .09, 48, .5, 0, 1. / 60);
}
