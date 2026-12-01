/* Reproduce the observable definitions and splits in docs/reference-bench.md. */
#include "catalog.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void setup(LcSheet *s, const LcCatalog *pack, int n, int p, int ink, int w, int h, double mm) {
    if (!lc_init(s, w, h, mm))
        exit(2);
    lc_choose(pack, &s->settings, 0, n);
    lc_choose(pack, &s->settings, 1, ink);
    lc_choose(pack, &s->settings, 2, p);
    lc_refill(s);
}
static double front(const LcSheet *s, bool blot) {
    double area = 0, width = 0, cell = s->width_mm / s->w;
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            const LcCell *c = &s->cells[y * s->w + x];
            if ((c->mobile[0] + c->bound[0]) / (cell * cell) < .008)
                continue;
            area += cell * cell;
            if (x == s->w / 2)
                width += cell;
        }
    return blot ? sqrt(area / 3.14159265359) : width * .5;
}
static double kim(const LcCatalog *pack, bool blot, int grid, double wick) {
    LcSheet s;
    setup(&s, pack, 1, 1, 0, grid, grid / 2, 16);
    s.settings.v[LC_TIP] = .10;
    s.settings.v[LC_ASPECT] = 1;
    s.settings.v[LC_WICK] = wick;
    s.settings.v[LC_FIBRE] = 1;
    s.settings.v[LC_STAIN] = .10;
    for (int i = 0; i < 60; i++) {
        if (blot)
            lc_mark(&s, 8, 4, .5, 0, 1. / LC_HZ, 0);
        else
            lc_line(&s, 3 + 5. * i / LC_HZ, 4, 3 + 5. * (i + 1) / LC_HZ, 4, .5, 0, 1. / LC_HZ);
        lc_step(&s);
    }
    double v = front(&s, blot);
    lc_destroy(&s);
    return v;
}
static double volume(const LcCatalog *pack, int nib, bool restricted) {
    LcSheet s;
    setup(&s, pack, nib, 0, 0, 100, 50, 100);
    if (restricted)
        s.settings.v[LC_FEED] = .16;
    double start = s.ledger.cartridge + s.ledger.feed;
    /* A 1 m trace at 20 mm/s across the sheet in alternating directions. */
    for (int i = 0; i < 1500; i++) {
        double x = 10 + fabs(40 - fmod(i * 2. / 3, 80)),
               nx = 10 + fabs(40 - fmod((i + 1) * 2. / 3, 80));
        lc_line(&s, x, 20, nx, 20, .5, 0, 1. / LC_HZ);
        lc_step(&s);
    }
    double used = start - s.ledger.cartridge - s.ledger.feed;
    lc_destroy(&s);
    return used;
}
static double dry(const LcCatalog *pack, int nib, int paper, int ink) {
    LcSheet s;
    setup(&s, pack, nib, paper, ink, 160, 64, 32);
    for (int i = 0; i < 15; i++) {
        lc_line(&s, 8 + i * (2. / 3), 6, 8 + (i + 1) * (2. / 3), 6, .5, 0, 1. / LC_HZ);
        lc_step(&s);
    }
    int t = 0;
    while (lc_smudge_mass(&s) > .002 && t < 90 * LC_HZ) {
        lc_step(&s);
        t++;
    }
    lc_destroy(&s);
    return (double)t / LC_HZ;
}
static void row(const char *id, const char *split, double expected, double actual) {
    printf("%s,%s,%.5f,%.5f,%.2f\n", id, split, expected, actual, 100 * (actual / expected - 1));
}
int main(int argc, char **argv) {
    if (argc < 2)
        return 2;
    LcBytes script = {0};
    LcCatalog *pack = NULL;
    char err[160];
    if (!lc_read_file(argv[1], 256 * 1024, &script) ||
        !lc_catalog_load(&pack, (char *)script.data, script.size, err))
        return 2;
    double wick = argc > 2 ? strtod(argv[2], NULL) : .085;
    puts("case,split,observed,predicted,error_percent");
    row("rice-blot-radius-mm", "fit", 1.3, kim(pack, true, 320, wick));
    row("rice-line-half-width-mm", "holdout", .7, kim(pack, false, 320, wick));
    row("rice-blot-refined-mm", "refinement", 1.3, kim(pack, true, 480, wick));
    row("rice-line-refined-mm", "refinement", .7, kim(pack, false, 480, wick));
    row("oxford-fine-uL-per-m", "fit", 400. / 47, volume(pack, 1, false));
    row("oxford-wet-stub-uL-per-m", "holdout", 400. / 22, volume(pack, 2, false));
    row("oxford-restricted-stub-uL-per-m", "sensitivity", 400. / 49, volume(pack, 2, true));
    row("rhodia-medium-smudge-s", "fit", 20, dry(pack, 0, 0, 0));
    row("life-medium-smudge-s", "fit", 11, dry(pack, 0, 1, 0));
    row("rhodia-fine-smudge-s", "holdout", 15, dry(pack, 1, 0, 0));
    row("life-fine-smudge-s", "holdout", 8, dry(pack, 1, 1, 0));
    row("carbon-medium-smudge-s", "ink-series-fit", 32, dry(pack, 0, 0, 1));
    row("carbon-fine-smudge-s", "ink-series-holdout", 26, dry(pack, 1, 0, 1));
    row("amber-medium-smudge-s", "ink-series-fit", 16, dry(pack, 0, 0, 2));
    row("amber-fine-smudge-s", "ink-series-holdout", 13, dry(pack, 1, 0, 2));
    lc_free_bytes(&script);
    lc_catalog_free(pack);
    return 0;
}
