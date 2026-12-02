#include "catalog.h"
#include <math.h>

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
bool lc_bench_watercolor(LcSheet *s, const LcCatalog *pack) {
    const char *ids[] = {"mop", "ultramarine", "cold-cotton"};
    for (int g = 0; g < 3; g++)
        if (!lc_choose(pack, &s->settings, g, lc_find_preset(pack, g, ids[g])))
            return false;
    if (!lc_enable_wash(s))
        return false;
    lc_load_brush(s, LC_LOAD_PAINT);
    for (int i = 0; i < s->w * s->h; i++)
        if (s->cells[i].surface > 0) {
            LcPigment *p = &s->wash[i].mobile[1];
            p->mass = .02f;
            p->grain = p->mass * (float)s->settings.v[LC_GRANULATION];
            p->loose = p->mass * (float)s->settings.v[LC_LIFTABLE];
            for (int k = 0; k < 3; k++) {
                p->absorption[k] = p->mass * (float)s->settings.v[LC_KR + k];
                p->scattering[k] = p->mass * (float)s->settings.v[LC_SR + k];
            }
            s->tools.supplied[1] += p->mass;
        }
    return true;
}
bool lc_bench_acrylic(LcSheet *s, const LcCatalog *pack) {
    const char *ids[] = {"filbert", "oxide-red", "gesso-board"};
    for (int g = 0; g < 3; g++)
        if (!lc_choose(pack, &s->settings, g, lc_find_preset(pack, g, ids[g])))
            return false;
    lc_load_brush(s, LC_LOAD_PAINT);
    const LcAcrylicMix *load = &s->film.brush;
    double cell = s->width_mm / s->w, portion = .1524 * cell * cell / lc_acrylic_volume(load);
    for (int i = 0; i < s->w * s->h; i++)
        if (s->cells[i].surface) {
            if (!lc_acrylic_add(s, i, load, portion))
                return false;
            s->ledger.introduced += portion * load->water - s->cells[i].surface;
            s->ledger.supplied[0] -= s->cells[i].mobile[0];
            s->cells[i] = (LcCell){0};
            s->film.polymer_in += portion * load->polymer;
            s->film.pigment_in[0] += portion * load->pigment[0];
        }
    lc_restore_bounds(s);
    return true;
}
bool lc_bench_oil(LcSheet *s, const LcCatalog *pack) {
    const char *ids[] = {"hog-bristle", "oil-ultramarine", "primed-canvas"};
    for (int g = 0; g < 3; g++)
        if (!lc_choose(pack, &s->settings, g, lc_find_preset(pack, g, ids[g])))
            return false;
    lc_load_brush(s, LC_LOAD_PAINT);
    double cell = s->width_mm / s->w;
    for (int i = 0; i < s->w * s->h; i++)
        if (s->cells[i].surface) {
            double ridge = .3 + .045 * cos((i % s->w) * cell * 8.37758);
            double f = ridge * cell * cell / lc_oil_volume(&s->oil.brush);
            if (!lc_oil_add(s, i, &s->oil.brush, f))
                return false;
            lc_oil_mix(&s->oil.supply, &s->oil.brush, f);
            s->ledger.introduced -= s->cells[i].surface;
            s->ledger.supplied[0] -= s->cells[i].mobile[0];
            s->cells[i] = (LcCell){0};
        }
    lc_restore_bounds(s);
    return true;
}
void lc_bench_stroke(LcSheet *sheet, int frame) {
    double x = 70 + frame * .09;
    lc_line(sheet, x, 48, x + .09, 48, .5, 0, 1. / 60);
}
