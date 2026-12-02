#include "liquid.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
int main(int argc, char **argv) {
    if (argc != 3)
        return 1;
    LcSheet s = {0};
    LcBytes b = {0};
    bool ok = false;
    if (!strcmp(argv[1], "write") && lc_init(&s, 384, 256, 148)) {
        s.seed = 9182;
        s.settings.v[LC_TIP] = .72;
        lc_line(&s, 30, 30, 45, 33, .6, 0, .4);
        for (int i = 0; i < 73; i++)
            lc_step(&s);
        s.paused = true;
        ok = lc_encode(&s, &b) && lc_save_file(argv[2], b.data, b.size);
    } else if (!strcmp(argv[1], "write-oil") && lc_init(&s, 96, 64, 48)) {
        s.seed = 51632;
        s.settings.medium = LC_OIL;
        s.settings.v[LC_OIL_SOLVENT] = .12;
        s.settings.v[LC_OIL_YIELD] = 38;
        s.settings.v[LC_BRUSH_CAP] = 70;
        strcpy(s.settings.ids[0], "oil-filbert");
        strcpy(s.settings.ids[1], "oil-ultramarine");
        strcpy(s.settings.ids[2], "sized-writing");
        lc_load_brush(&s, LC_LOAD_PAINT);
        lc_line(&s, 4, 8, 17, 8, .6, 0, .55);
        lc_advance_seconds(&s, 12 * 86400);
        s.settings.medium = LC_PEN;
        s.settings.v[LC_ADVANCING] = 75;
        s.settings.v[LC_RECEDING] = 25;
        lc_mark(&s, 9.25, 18.25, .6, 0, 3, 0);
        s.settings.medium = LC_OIL;
        s.paused = true;
        ok = s.beads.count == 1 && s.oil.count && lc_encode(&s, &b) &&
             lc_save_file(argv[2], b.data, b.size);
    } else if (!strcmp(argv[1], "verify-oil") && lc_read_file(argv[2], 256u * 1024 * 1024, &b) &&
               lc_decode(&s, b.data, b.size) && s.oil.count && s.beads.count == 1) {
        double right = 0;
        for (uint32_t n = 0; n < s.oil.count; n++)
            if (s.oil.cells[n].cell % s.w > (unsigned)s.w / 2)
                right += s.oil.cells[n].mix.binder;
        const LcBead *bead = &s.beads.items[0];
        LcBalance totals = lc_balance(&s);
        ok = !memcmp(b.data, "LCW5", 4) && s.seed == 51632 && s.paused &&
             s.tick == 12 * 86400 * LC_HZ && s.settings.medium == LC_OIL &&
             s.settings.v[LC_OIL_SOLVENT] == .12 && s.settings.v[LC_OIL_YIELD] == 38 &&
             s.oil.absorbed_oxygen > 0 && s.oil.evaporated > 0 && right > .01 && bead->x == 9.25 &&
             bead->y == 18.25 && fabs(bead->water - .12) < 1e-8 && bead->height > .3 &&
             fabs(totals.water - s.ledger.introduced) < 1e-7 &&
             fabs(totals.oil.binder - s.oil.supply.binder) < 1e-7 &&
             fabs(totals.oil.solvent - s.oil.supply.solvent) < 1e-7 &&
             fabs(totals.oil.oxygen - s.oil.absorbed_oxygen) < 1e-7 &&
             fabs(totals.oil.pigment[0] - s.oil.supply.pigment[0]) < 1e-7;
    } else if (!strcmp(argv[1], "write-acrylic") && lc_init(&s, 96, 64, 48)) {
        s.seed = 48171;
        s.settings.medium = LC_ACRYLIC;
        s.settings.v[LC_BINDER] = .68;
        strcpy(s.settings.ids[0], "filbert");
        strcpy(s.settings.ids[1], "oxide-red");
        strcpy(s.settings.ids[2], "gesso-board");
        s.settings.v[LC_KG] = 1.45;
        s.settings.v[LC_KB] = 1.8;
        s.settings.v[LC_SR] = .55;
        s.settings.v[LC_HUMIDITY] = 30;
        s.settings.v[LC_TEMP] = 21;
        lc_load_brush(&s, LC_LOAD_PAINT);
        LcAcrylicMix load = s.film.brush;
        lc_acrylic_contact(&s, 3 * s.w + 4, &load, .1524 * .25 / lc_acrylic_volume(&load), 0, 0);
        lc_line(&s, 5, 7, 18, 8, .6, 0, .7);
        lc_advance_seconds(&s, 300);
        s.paused = true;
        ok = lc_encode(&s, &b) && lc_save_file(argv[2], b.data, b.size);
    } else if (!strcmp(argv[1], "verify-acrylic") && lc_read_file(argv[2], 256u * 1024 * 1024, &b) &&
               lc_decode(&s, b.data, b.size) && s.film.count > 0) {
        double right = 0;
        for (uint32_t n = 0; n < s.film.count; n++)
            if (s.film.layers[n].cell % s.w > (unsigned)s.w / 2)
                right += s.film.layers[n].mix.polymer;
        LcBalance totals = lc_balance(&s);
        ok = s.settings.medium == LC_ACRYLIC && s.settings.v[LC_BINDER] == .68 && s.seed == 48171 &&
             s.paused && s.tick == 300 * LC_HZ && right > .01 && s.film.layers[0].skin > 0 &&
             s.film.layers[0].skin < 1 && fabs(totals.polymer - s.film.polymer_in) < 1e-5 &&
             fabs(totals.water - s.ledger.introduced) < 1e-4 &&
             fabs(totals.acrylic_pigment[0] - s.film.pigment_in[0]) < 1e-4;
    } else if (!strcmp(argv[1], "write-materials") && lc_init(&s, 192, 128, 60)) {
        s.seed = 41863;
        strcpy(s.settings.ids[1], "gold-flake");
        s.settings.ink = 2;
        s.settings.v[LC_FLAKE_LOAD] = 6;
        s.settings.v[LC_FLAKE_TILT] = 25;
        lc_refill(&s);
        lc_line(&s, 5, 7, 18, 8, .7, 0, .7);
        s.settings.medium = true;
        strcpy(s.settings.ids[0], "round-brush");
        strcpy(s.settings.ids[1], "ultramarine");
        s.settings.ink = 1;
        s.settings.v[LC_FLAKE_LOAD] = 0;
        s.settings.v[LC_CONCENTRATION] = 8;
        s.settings.v[LC_KR] = .86;
        s.settings.v[LC_KG] = .86;
        s.settings.v[LC_KB] = .06;
        s.settings.v[LC_SR] = .005;
        s.settings.v[LC_SG] = .005;
        s.settings.v[LC_SB] = .09;
        lc_load_brush(&s, LC_LOAD_PAINT);
        lc_line(&s, 5, 18, 19, 19, .65, 0, .75);
        for (int i = 0; i < 32; i++)
            lc_step(&s);
        s.paused = true;
        ok = lc_encode(&s, &b) && lc_save_file(argv[2], b.data, b.size);
    } else if (!strcmp(argv[1], "verify-materials") && lc_read_file(argv[2], 192u * 1024 * 1024, &b) &&
               lc_decode(&s, b.data, b.size) && s.wash) {
        double right = 0;
        for (int j = 0; j < s.h; j++)
            for (int i = s.w / 2; i < s.w; i++) {
                const LcWashCell *c = &s.wash[j * s.w + i];
                right += c->mobile[1].mass;
                for (uint32_t n = c->top; n; n = s.layers[n - 1].older)
                    right += s.layers[n - 1].pigment[1].mass;
            }
        LcBalance balance = lc_balance(&s);
        ok = s.seed == 41863 && s.paused && s.tick == 32 && s.settings.medium && right > .01 &&
             s.layer_count && s.tools.color[1].mass > 0 && s.tools.flake_retained > 0 &&
             fabs(balance.flakes - s.tools.flake_supplied) < .001 * s.tools.flake_supplied &&
             fabs(balance.pigment[1] - s.tools.supplied[1]) < .001 * s.tools.supplied[1];
    } else if (!strcmp(argv[1], "verify-wash") && lc_read_file(argv[2], 192u * 1024 * 1024, &b) &&
               lc_decode(&s, b.data, b.size)) {
        LcBalance balance = lc_balance(&s);
        ok = s.settings.medium && s.layer_count && s.tools.water > 0 && s.tools.supplied[1] > 0 &&
             fabs(balance.pigment[1] - s.tools.supplied[1]) < .001 * s.tools.supplied[1] &&
             !memcmp(b.data, "LCW3", 4);
    } else if (!strcmp(argv[1], "verify") && lc_read_file(argv[2], 192u * 1024 * 1024, &b) &&
               lc_decode(&s, b.data, b.size)) {
        /* The native fixture occupies x=30..45; the browser adds a separate stroke to its right. */
        double right = 0;
        for (int y = 0; y < s.h; y++)
            for (int x = s.w / 2; x < s.w; x++)
                right += s.cells[y * s.w + x].mobile[0];
        ok = s.seed == 9182 && s.tick == 73 && s.paused && s.settings.v[LC_TIP] == .72 && right > .001;
    }
    lc_free_bytes(&b);
    lc_destroy(&s);
    if (!ok)
        fprintf(stderr, "Cross-target wet project check failed.\n");
    return ok ? 0 : 1;
}
