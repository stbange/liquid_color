#include "catalog.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(v)                                                                                       \
    do {                                                                                               \
        if (!(v)) {                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #v);                                    \
            exit(1);                                                                                   \
        }                                                                                              \
    } while (0)
static const double pi = 3.14159265358979323846;
static LcCatalog *pack;
static FILE *report;
static void select_preset(LcSheet *s, int g, const char *id) {
    CHECK(lc_choose(pack, &s->settings, g, lc_find_preset(pack, g, id)));
}
static void setup(LcSheet *s, int grid) {
    CHECK(lc_init(s, grid, grid * 2 / 3, 24));
    select_preset(s, LC_NIB, "hog-bristle");
    select_preset(s, LC_INK, "oil-ultramarine");
    select_preset(s, LC_PAPER, "primed-canvas");
    s->settings.v[LC_TEMP] = 20;
    s->settings.v[LC_HUMIDITY] = 40;
    lc_load_brush(s, LC_LOAD_PAINT);
}
static void balance(const LcSheet *s) {
    LcBalance b = lc_balance(s);
    CHECK(fabs(b.oil.binder - s->oil.supply.binder) < 1e-8 * fmax(1, s->oil.supply.binder));
    CHECK(fabs(b.oil.solvent - s->oil.supply.solvent) < 1e-8 * fmax(1, s->oil.supply.solvent));
    CHECK(fabs(b.oil.oxygen - s->oil.absorbed_oxygen) < 1e-8 * fmax(1, s->oil.absorbed_oxygen));
    for (int k = 0; k < 3; k++) {
        CHECK(fabs(b.oil.pigment[k] - s->oil.supply.pigment[k]) <
              1e-8 * fmax(1, s->oil.supply.pigment[k]));
        CHECK(fabs(b.color[k] - s->ledger.supplied[k]) < 1e-5 * fmax(1, s->ledger.supplied[k]));
    }
    CHECK(fabs(b.water - s->ledger.introduced) < 1e-5 * fmax(1, s->ledger.introduced));
}
static void deposit(LcSheet *s, int i, double volume) {
    LcOilMix m = s->oil.brush;
    lc_oil_contact(s, i, i, &m, volume / lc_oil_volume(&m), 0, 0, 0);
}
static void copy(const LcSheet *s, LcSheet *dst) {
    LcBytes a = {0}, b = {0};
    CHECK(lc_encode(s, &a) && !memcmp(a.data, "LCW5", 4) && lc_decode(dst, a.data, a.size));
    CHECK(lc_encode(dst, &b) && a.size == b.size && !memcmp(a.data, b.data, a.size));
    lc_free_bytes(&a);
    lc_free_bytes(&b);
}
static double pickup(const LcSheet *s, int site) {
    LcSheet c = {0};
    copy(s, &c);
    lc_load_brush(&c, LC_LOAD_LIFT);
    LcOilMix empty = c.oil.brush;
    double initial = c.oil.cells[c.oil.index[site] - 1].mix.pigment[0];
    lc_oil_contact(&c, site, site, &empty, 0, 100, .5, 0);
    double f = c.oil.brush.pigment[0] / initial;
    balance(&c);
    lc_destroy(&c);
    return f;
}
static void cure(void) {
    LcSheet s = {0}, resumed = {0}, fast = {0}, normal = {0};
    setup(&s, 24);
    s.settings.v[LC_WEAVE_MM] = 0;
    int a = 5 * s.w + 6, b = a + 8;
    deposit(&s, a, .4);
    deposit(&s, b, .8);
    CHECK(fabs(lc_surface_height(&s, 6.5, 5.5) - .4) < 1e-10);
    CHECK(fabs(pickup(&s, a) - .5) < 1e-12 && s.oil.brush.solvent == 0);
    copy(&s, &fast);
    copy(&s, &normal);
    for (int i = 0; i < 60 * LC_HZ; i++)
        lc_step(&normal);
    lc_advance_seconds(&fast, 60);
    CHECK(fabs(normal.oil.absorbed_oxygen - fast.oil.absorbed_oxygen) < 1e-12);
    lc_destroy(&fast);
    lc_destroy(&normal);
    for (int day = 1; day <= 44; day++) {
        lc_advance_seconds(&s, 86400);
        if (day == 12)
            copy(&s, &resumed);
        if (day > 12 && day <= 24)
            lc_advance_seconds(&resumed, 86400);
        if (day == 24) {
            LcBytes old = {0}, now = {0};
            CHECK(lc_encode(&s, &now) && lc_encode(&resumed, &old));
            CHECK(now.size == old.size && !memcmp(now.data, old.data, now.size));
            lc_free_bytes(&now);
            lc_free_bytes(&old);
            lc_destroy(&resumed);
        }
        if (day == 10 || day == 20 || day == 21 || day == 22 || day == 23 || day == 27 || day == 40) {
            fprintf(report, "cure,%d,%.8f,%.8f,%.8f,%.8f\n", day, lc_oil_cure(&s.oil.cells[0].mix),
                    lc_oil_cure(&s.oil.cells[1].mix), pickup(&s, a), pickup(&s, b));
        }
        /* Independent plot readouts from the unmodified UB triangles, Ranquet et al., Fig. 6c.
           Maximum absolute discrepancy in percentage points of initial oil mass. */
        static const struct {
            int day;
            double percent;
        } reference[] = {{21, 4.0}, {23, 8.9}, {27, 10.0}};
        for (unsigned j = 0; j < sizeof reference / sizeof *reference; j++)
            if (day == reference[j].day) {
                const LcOilMix *sample = &s.oil.cells[0].mix;
                double percent = 100 * sample->oxygen / (930 * sample->binder);
                CHECK(fabs(percent - reference[j].percent) < 1.6);
            }
        if (day == 22)
            CHECK(fabs(lc_oil_cure(&s.oil.cells[0].mix) - .5) < 1e-6 &&
                  lc_oil_cure(&s.oil.cells[1].mix) < .01);
    }
    CHECK(s.oil.evaporated == 0 && pickup(&s, a) < 1e-9);
    double fixed = s.oil.cells[0].mix.binder, baseline = lc_surface_height(&s, 6.5, 5.5);
    select_preset(&s, LC_INK, "oil-earth");
    lc_load_brush(&s, LC_LOAD_PAINT);
    deposit(&s, a, .15);
    CHECK(s.oil.cells[s.oil.index[a] - 1].older == 1 &&
          fabs(lc_surface_height(&s, 6.5, 5.5) - baseline - .15) < 1e-10);
    lc_load_brush(&s, LC_LOAD_LIFT);
    LcOilMix empty = s.oil.brush;
    lc_oil_contact(&s, a, a, &empty, 0, 10, .5, 0);
    CHECK(s.oil.brush.pigment[0] == 0 && s.oil.brush.pigment[1] > 0 &&
          s.oil.cells[0].mix.binder == fixed);
    unsigned char px[4];
    lc_ink_pixel(&s, 6, 5, px);
    CHECK(px[0] > px[2]);
    lc_advance_seconds(&s, 300);
    copy(&s, &resumed);
    lc_destroy(&resumed);
    balance(&s);
    lc_destroy(&s);
}
static void solvents(void) {
    LcSheet thin = {0}, cool = {0}, low = {0};
    setup(&thin, 24);
    CHECK(lc_set(&thin.settings, LC_OIL_SOLVENT, .25) && lc_set(&thin.settings, LC_OIL_YIELD, 100));
    lc_load_brush(&thin, LC_LOAD_PAINT);
    thin.settings.v[LC_WEAVE_MM] = 0;
    deposit(&thin, 32, .4);
    deposit(&thin, 40, .8);
    copy(&thin, &cool);
    copy(&thin, &low);
    cool.settings.v[LC_TEMP] = 12;
    low.settings.v[LC_PRESSURE] = 65;
    lc_advance_seconds(&thin, 3600);
    lc_advance_seconds(&cool, 3600);
    lc_advance_seconds(&low, 3600);
    double f = thin.oil.cells[0].mix.solvent / .1, g = thin.oil.cells[1].mix.solvent / .2;
    CHECK(f > 0 && f < g && g < 1 && thin.oil.absorbed_oxygen > 0);
    CHECK(cool.oil.evaporated < thin.oil.evaporated && low.oil.evaporated > thin.oil.evaporated);
    fprintf(report, "solvent,1h,%.8f,%.8f,%.8f\n", f, g, thin.oil.absorbed_oxygen);
    lc_load_brush(&thin, LC_LOAD_WATER);
    CHECK(thin.oil.brush.solvent > 0 && !thin.oil.brush.binder);
    lc_line(&thin, 6, 6, 10, 7, .6, 0, .4);
    lc_advance_seconds(&thin, 5);
    lc_load_brush(&thin, LC_RINSE);
    CHECK(!lc_oil_volume(&thin.oil.brush));
    balance(&thin);
    balance(&cool);
    balance(&low);
    lc_destroy(&thin);
    lc_destroy(&cool);
    lc_destroy(&low);
}
static double bristles(int grid) {
    LcSheet s = {0};
    setup(&s, grid);
    double cell = s.width_mm / s.w;
    s.settings.v[LC_ANGLE] = 90;
    s.settings.v[LC_WEAVE_MM] = 0;
    /* A lightly loaded brush leaves a shallow reference track. */
    lc_oil_mix(&s.oil.waste, &s.oil.brush, .90);
    LcOilMix initial = s.oil.brush;
    lc_oil_mix(&s.oil.brush, &initial, -.90);
    lc_line(&s, 2, 8, 22, 8, .50, 0, .60);
    lc_advance_seconds(&s, 60);
    double min = 10, max = 0;
    for (int k = 0; k <= 64; k++) {
        double h = lc_surface_height(&s, 12, 7.25 + 1.50 * k / 64.);
        min = fmin(min, h);
        max = fmax(max, h);
    }
    fprintf(report, "brush,%d,%.5f,%.7f,%.7f,%.7f\n", grid, cell, min, max, max - min);
    CHECK(max > min + .001 && max < 2);
    select_preset(&s, LC_INK, "oil-earth");
    lc_load_brush(&s, LC_LOAD_PAINT);
    lc_line(&s, 12, 3, 12, 13, .85, 0, .7);
    CHECK(s.oil.brush.pigment[0] > 0 && s.oil.brush.pigment[1] > 0);
    lc_load_brush(&s, LC_LOAD_LIFT);
    lc_line(&s, 9, 8, 15, 8, .7, 0, .5);
    CHECK(s.oil.brush.binder > 0);
    unsigned char rgba[4];
    lc_surface_pixel(&s, 8 * (int)(1 / cell) * s.w + 12 * (int)(1 / cell), rgba);
    CHECK(rgba[3]);
    balance(&s);
    lc_destroy(&s);
    return max - min;
}
static void leveling(void) {
    LcSheet s = {0};
    setup(&s, 24);
    s.settings.v[LC_WEAVE_MM] = 0;
    int i = 8 * s.w + 10;
    deposit(&s, i, .4);
    lc_advance_seconds(&s, 60);
    CHECK(s.oil.count == 1 && !s.oil.mobile);
    s.settings.v[LC_OIL_YIELD] = .05;
    lc_load_brush(&s, LC_LOAD_PAINT);
    deposit(&s, i + 4, 2);
    double old = lc_surface_height(&s, 14.5, 8.5);
    s.settings.v[LC_SLOPE] = 22;
    lc_advance_seconds(&s, 60);
    CHECK(s.oil.count > 2 && lc_surface_height(&s, 14.5, 8.5) < old);
    fprintf(report, "level,60s,%.8f,%.8f,%u\n", old, lc_surface_height(&s, 14.5, 8.5), s.oil.count);
    CHECK(!lc_oil_add(&s, -1, &s.oil.brush, 1) && !lc_oil_add(&s, 0, &s.oil.brush, NAN));
    LcHistory history = {0};
    CHECK(lc_checkpoint(&history, &s));
    int64_t tick = (int64_t)s.tick;
    lc_advance_seconds(&s, 600);
    CHECK(lc_history_move(&history, &s, false) && s.tick == (uint64_t)tick);
    CHECK(lc_history_move(&history, &s, true) && s.tick == (uint64_t)tick + 600 * LC_HZ);
    lc_history_clear(&history);
    balance(&s);
    lc_destroy(&s);
}
static void caps(void) {
    LcBead b = {.radius = 1, .water = 1, .advance = 75, .recede = 25};
    lc_bead_shape(&b);
    CHECK(fabs(b.height - .573884) < .001 && b.radius == 1);
    double vol = 0;
    for (int n = 0; n < 2000; n++) {
        double r = (n + .5) / 2000.;
        vol += 2 * pi * r * lc_bead_height(&b, r, 0) / 2000.;
    }
    CHECK(fabs(vol - 1) < 1e-6 && lc_bead_height(&b, 2, 0) == 0 && lc_cap_height(0, 1) == 0);
    b.water = 1.25;
    lc_bead_shape(&b);
    CHECK(b.radius == 1 && b.height > .68 && b.height < .70);
    b.water = 3;
    lc_bead_shape(&b);
    CHECK(fabs(2 * atan(b.height / b.radius) * 180 / pi - 75) < 1e-8);
    double wide = b.radius;
    b.water = 1;
    lc_bead_shape(&b);
    CHECK(b.radius == wide);
    b.water = .1;
    lc_bead_shape(&b);
    CHECK(b.radius < wide && fabs(2 * atan(b.height / b.radius) * 180 / pi - 25) < 1e-8);
    LcSheet s = {0};
    CHECK(lc_init(&s, 96, 64, 24));
    select_preset(&s, LC_PAPER, "sized-writing");
    double applied = 0;
    for (int j = 0; j < 90; j++) {
        applied += lc_mark(&s, 8, 8, .6, 0, 1. / LC_HZ, 0);
        lc_step(&s);
    }
    CHECK(s.beads.count == 1 && s.beads.items[0].water > 0 && lc_balance(&s).pore > 0);
    CHECK(!lc_bead_grow(&s, 0, 0, 1) && !lc_bead_grow(&s, 8, 8, NAN));
    fprintf(report, "bead,3s,%.8f,%.8f,%.8f,%.8f\n", applied, s.beads.items[0].water,
            s.beads.items[0].height, 2 * s.beads.items[0].radius);
    double r = s.beads.items[0].radius;
    unsigned char rgba[4];
    lc_surface_pixel(&s, 32 * s.w + 32, rgba);
    CHECK(rgba[3] > 0);
    lc_ink_pixel(&s, 32, 32, rgba);
    CHECK(rgba[0] < 10);
    bool blue = false;
    for (int y = 27; y < 37; y++)
        for (int x = 27; x < 37; x++) {
            lc_ink_pixel(&s, x, y, rgba);
            blue |= rgba[2] > rgba[0] + 2;
        }
    CHECK(blue);
    CHECK(lc_mark(&s, 8 + 1.05 * r, 8, .8, 0, .12, 0) > 0 && s.beads.count == 1);
    LcSheet resumed = {0};
    copy(&s, &resumed);
    balance(&resumed);
    lc_destroy(&resumed);
    CHECK(lc_surface_height(&s, NAN, 0) == 0 && lc_surface_height(&s, -1, 0) == 0);
    s.settings.v[LC_SLOPE] = 35;
    s.beads.items[0].advance = 64;
    s.beads.items[0].recede = 63.99;
    lc_bead_shape(&s.beads.items[0]);
    double x = s.beads.items[0].x;
    lc_step(&s);
    CHECK(s.beads.items[0].x > x);
    s.settings.v[LC_HUMIDITY] = 5;
    s.settings.v[LC_TEMP] = 45;
    for (int j = 0; j < 12000 && s.beads.count; j++)
        lc_step(&s);
    CHECK(s.beads.count == 0);
    balance(&s);
    lc_destroy(&s);
}
static void emptied_brush(void) {
    LcSheet s = {0}, restored = {0};
    setup(&s, 96);
    /* A long stationary contact can discharge an entire brush across many cells. */
    CHECK(lc_mark(&s, 12, 8, .7, 0, 1800, 0) > 0);
    CHECK(lc_oil_volume(&s.oil.brush) < 1e-8);
    copy(&s, &restored);
    balance(&s);
    lc_destroy(&restored);
    lc_destroy(&s);
}

static void merging_caps(void) {
    LcSheet s = {0};
    CHECK(lc_init(&s, 96, 64, 24));
    select_preset(&s, LC_PAPER, "sized-writing");
    s.settings.v[LC_VISCOSITY] = 1.9;
    CHECK(lc_bead_grow(&s, 8, 8, .10) && lc_bead_grow(&s, 9.2, 8, .10));
    CHECK(s.beads.count == 2 && s.max_fluidity == 2);
    s.ledger.pen_ink = 1;
    s.settings.v[LC_TENSION] = 40;
    CHECK(lc_bead_grow(&s, 8.6, 8, .12) && s.beads.count == 1);
    const LcBead *b = &s.beads.items[0];
    CHECK(fabs(b->water - .32) < 1e-12 && fabs(b->x - 8.6) < 1e-9);
    CHECK(fabs(b->tension - (.20 * 63 + .12 * 40) / .32) < 1e-8);
    CHECK(fabs(b->color[0] - .20 * s.ledger.pen_concentration) < 1e-8);
    CHECK(fabs(b->color[1] - .12 * s.ledger.pen_concentration) < 1e-8);
    LcSheet restored = {0};
    copy(&s, &restored);
    CHECK(restored.beads.items[0].tension == b->tension && restored.max_fluidity == 2);
    lc_destroy(&restored);
    lc_destroy(&s);
}

static uint32_t hash(const unsigned char *p, size_t n) {
    uint32_t h = 2166136261u;
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
static void files_and_bench(const char *legacy) {
    LcSheet s = {0}, prior = {0};
    LcBytes a = {0}, b = {0};
    setup(&s, 24);
    deposit(&s, 44, .4);
    CHECK(lc_read_file(legacy, 1000000, &a) && !memcmp(a.data, "LCW4", 4) &&
          lc_decode(&prior, a.data, a.size));
    CHECK(prior.tick == 9000 && prior.seed == 48171 && prior.film.count && !prior.oil.count);
    CHECK(lc_encode(&prior, &b) && a.size == b.size && !memcmp(a.data, b.data, a.size));
    lc_free_bytes(&a);
    lc_free_bytes(&b);
    CHECK(lc_encode(&s, &a));
    uint32_t base = (uint32_t)a.data[4] | ((uint32_t)a.data[5] << 8) | ((uint32_t)a.data[6] << 16) |
                    ((uint32_t)a.data[7] << 24);
    a.data[8 + base] = 250;
    CHECK(!lc_decode(&prior, a.data, a.size));
    uint32_t sum = hash(a.data, a.size - 4);
    for (int k = 0; k < 4; k++)
        a.data[a.size - 4 + k] = (unsigned char)(sum >> (k * 8));
    CHECK(!lc_decode(&prior, a.data, a.size) && prior.seed == 48171);
    CHECK(!lc_decode(&prior, "LCW5", 4));
    lc_free_bytes(&a);
    lc_destroy(&prior);
    CHECK(lc_bench_seed(&s, 60, false) && lc_bench_oil(&s, pack));
    CHECK(s.oil.count > 0 && lc_rect_empty(s.active));
    lc_bench_stroke(&s, 1);
    lc_step(&s);
    balance(&s);
    lc_destroy(&s);
}
int main(int argc, char **argv) {
    CHECK(argc == 4);
    LcBytes lua = {0};
    char error[160];
    CHECK(lc_read_file(argv[1], 256000, &lua) &&
          lc_catalog_load(&pack, (const char *)lua.data, lua.size, error));
    lc_free_bytes(&lua);
    report = fopen(argv[2], "w");
    CHECK(report);
    cure();
    solvents();
    double coarse = bristles(96), fine = bristles(192);
    CHECK(fine >= .053 && fine <= .065 && fabs(fine - coarse) < .012);
    leveling();
    caps();
    merging_caps();
    emptied_brush();
    files_and_bench(argv[3]);
    CHECK(fclose(report) == 0);
    lc_catalog_free(pack);
    puts("Oil films, raised drops and interchange passed.");
    return 0;
}
