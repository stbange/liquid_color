#include "catalog.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x)                                                                                       \
    do {                                                                                               \
        if (!(x)) {                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                    \
            exit(1);                                                                                   \
        }                                                                                              \
    } while (0)
static LcCatalog *pack;
static FILE *report;
static void choose(LcSheet *s, int g, const char *id) {
    CHECK(lc_choose(pack, &s->settings, g, lc_find_preset(pack, g, id)));
}
static void setup(LcSheet *s) {
    CHECK(lc_init(s, 24, 16, 24));
    choose(s, LC_NIB, "filbert");
    choose(s, LC_INK, "oxide-red");
    choose(s, LC_PAPER, "gesso-board");
    CHECK(s->settings.medium == LC_ACRYLIC && s->settings.has_relief);
    s->settings.v[LC_TEMP] = 21;
    s->settings.v[LC_HUMIDITY] = 30;
    lc_load_brush(s, LC_LOAD_PAINT);
}
static void balance(const LcSheet *s) {
    LcBalance b = lc_balance(s);
    CHECK(fabs(b.water - s->ledger.introduced) < 1e-6 * fmax(1, s->ledger.introduced));
    CHECK(fabs(b.polymer - s->film.polymer_in) < 1e-8 * fmax(1, s->film.polymer_in));
    for (int k = 0; k < 3; k++)
        CHECK(fabs(b.acrylic_pigment[k] - s->film.pigment_in[k]) <
              1e-8 * fmax(1, s->film.pigment_in[k]));
}
static void drawdown(LcSheet *s, int i, double thickness) {
    LcAcrylicMix load = s->film.brush;
    double area = pow(s->width_mm / s->w, 2);
    lc_acrylic_contact(s, i, &load, area * thickness / lc_acrylic_volume(&load), 0, 0);
}
static void copy_sheet(const LcSheet *s, LcSheet *target) {
    LcBytes bytes = {0};
    CHECK(lc_encode(s, &bytes) && !memcmp(bytes.data, "LCW4", 4));
    CHECK(lc_decode(target, bytes.data, bytes.size));
    LcBytes again = {0};
    CHECK(lc_encode(target, &again) && bytes.size == again.size &&
          !memcmp(bytes.data, again.data, bytes.size));
    lc_free_bytes(&bytes);
    lc_free_bytes(&again);
}
static double pickup(const LcSheet *s, int i) {
    LcSheet copy = {0};
    copy_sheet(s, &copy);
    double before = copy.film.layers[copy.film.top[i] - 1].mix.pigment[0];
    lc_load_brush(&copy, LC_LOAD_LIFT);
    LcAcrylicMix load = copy.film.brush;
    lc_acrylic_contact(&copy, i, &load, 0, 10, .5);
    double fraction = copy.film.brush.pigment[0] / before;
    balance(&copy);
    lc_load_brush(&copy, LC_RINSE);
    balance(&copy);
    lc_destroy(&copy);
    return fraction;
}
static void timing(void) {
    LcSheet s = {0}, mid = {0};
    setup(&s);
    int sites[] = {123, 127};
    double h[] = {.1524, .3048};
    double wet[2] = {0}, work[2] = {0}, touch[2] = {0}, fresh[2];
    for (int j = 0; j < 2; j++) {
        drawdown(&s, sites[j], h[j]);
        CHECK(fabs(lc_acrylic_volume(&s.film.layers[j].mix) - h[j]) < 1e-12);
        fresh[j] = pickup(&s, sites[j]);
        CHECK(fabs(fresh[j] - .5) < 1e-8);
    }
    for (int sec = 1; sec <= 7200; sec++) {
        lc_advance_seconds(&s, 1);
        for (int j = 0; j < 2; j++) {
            LcAcrylicLayer *l = &s.film.layers[j];
            double mob = lc_acrylic_mobility(l);
            if (!wet[j] && mob < .90)
                wet[j] = sec;
            if (!work[j] && mob < .20)
                work[j] = sec;
            if (!touch[j] && l->skin >= .9 && l->surface_water < .001)
                touch[j] = sec;
            if (sec == 60 || sec == 300 || sec == 600 || sec == 1800 || sec == 3600) {
                unsigned char px[4];
                lc_acrylic_pixel(&s, sites[j], px);
                double rgb[] = {1, 1, 1};
                lc_acrylic_color(&s, sites[j], 1, rgb);
                fprintf(report, "sample,%.4f,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f\n", h[j], sec,
                        l->mix.water, l->skin, l->core, pickup(&s, sites[j]),
                        lc_acrylic_volume(&l->mix), px[1] / 255., rgb[0], l->ground_water);
            }
        }
        if (sec == 300)
            copy_sheet(&s, &mid);
        if (sec > 300 && sec <= 600)
            lc_advance_seconds(&mid, 1);
        if (sec == 600) {
            LcBytes a = {0}, b = {0};
            CHECK(lc_encode(&s, &a) && lc_encode(&mid, &b) && a.size == b.size &&
                  !memcmp(a.data, b.data, a.size));
            lc_free_bytes(&a);
            lc_free_bytes(&b);
            lc_destroy(&mid);
        }
    }
    for (int j = 0; j < 2; j++)
        fprintf(report, "endpoints,%.4f,%.0f,%.0f,%.0f\n", h[j], wet[j], work[j], touch[j]);
    CHECK(wet[0] > 0 && work[0] > wet[0] && touch[0] > work[0]);
    CHECK(wet[0] < 300 && work[0] >= 480 && work[0] <= 720 && touch[0] >= 1440 && touch[0] <= 2160);
    CHECK(work[1] > work[0] && work[1] >= 600 && work[1] <= 1500);
    CHECK(touch[1] > touch[0] && touch[1] >= 1500 && touch[1] <= 3000);
    LcAcrylicLayer *formed = &s.film.layers[0];
    CHECK(formed->skin > .99 && formed->core > .99);
    double fixed = formed->mix.polymer;
    CHECK(lc_water_drop(&s, 3.55, 5.50, 2));
    CHECK(pickup(&s, sites[0]) < .001 && formed->mix.polymer == fixed);
    choose(&s, LC_INK, "acrylic-blue");
    lc_load_brush(&s, LC_LOAD_PAINT);
    drawdown(&s, sites[0], .10);
    CHECK(s.film.top[sites[0]] == 3 && s.film.layers[2].older == 1 &&
          s.film.layers[0].mix.polymer == fixed);
    lc_advance_seconds(&s, 12);
    balance(&s);
    lc_destroy(&s);
}
static void temperature_and_aging(void) {
    LcSheet s = {0}, coarse = {0}, humid = {0};
    setup(&s);
    drawdown(&s, 24, .1524);
    copy_sheet(&s, &coarse);
    copy_sheet(&s, &humid);
    humid.settings.v[LC_HUMIDITY] = 75;
    for (int i = 0; i < 300 * LC_HZ; i++)
        lc_step(&s);
    lc_advance_seconds(&coarse, 300);
    lc_advance_seconds(&humid, 300);
    CHECK(fabs(coarse.film.layers[0].skin - s.film.layers[0].skin) < .003);
    CHECK(humid.film.layers[0].mix.water > coarse.film.layers[0].mix.water);
    LcSheet cold = {0};
    setup(&cold);
    cold.settings.v[LC_TEMP] = 8;
    drawdown(&cold, 22, .1524);
    lc_advance_seconds(&cold, 1800);
    CHECK(cold.film.layers[0].skin == 0 && cold.film.layers[0].mix.water < .0762);
    cold.settings.v[LC_TEMP] = 21;
    lc_advance_seconds(&cold, 900);
    CHECK(cold.film.layers[0].skin > .5);
    balance(&cold);
    balance(&humid);
    balance(&coarse);
    balance(&s);
    lc_destroy(&cold);
    lc_destroy(&humid);
    lc_destroy(&coarse);
    lc_destroy(&s);
}
static unsigned field32(const unsigned char *p) {
    return p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}
static void reject_field(LcSheet *s, const LcBytes *source, size_t offset) {
    unsigned char *data = malloc(source->size);
    CHECK(data && offset + 4 <= source->size - 4);
    memcpy(data, source->data, source->size);
    memset(data + offset, 255, 4);
    uint32_t hash = 2166136261u;
    for (size_t n = 0; n < source->size - 4; n++)
        hash = (hash ^ data[n]) * 16777619u;
    for (int k = 0; k < 4; k++)
        data[source->size - 4 + k] = (unsigned char)(hash >> (8 * k));
    LcAcrylicLayer *original = s->film.layers;
    CHECK(!lc_decode(s, data, source->size) && s->film.layers == original);
    free(data);
}
static void previous_release(const char *file) {
    LcBytes original = {0}, again = {0};
    LcSheet s = {0};
    CHECK(lc_read_file(file, 65536, &original) && !memcmp(original.data, "LCW3", 4));
    CHECK(lc_decode(&s, original.data, original.size) && s.tick == 3 && s.paused && s.seed == 1324);
    CHECK(s.settings.medium == LC_WATERCOLOR && s.wash && s.layer_count && !s.film.top);
    CHECK(lc_encode(&s, &again) && again.size == original.size &&
          !memcmp(again.data, original.data, again.size));
    choose(&s, LC_NIB, "filbert");
    choose(&s, LC_INK, "ochre");
    lc_load_brush(&s, LC_LOAD_PAINT);
    lc_mark(&s, 12, 8, .6, 0, .1, 10);
    LcSheet mixed = {0};
    copy_sheet(&s, &mixed);
    CHECK(mixed.film.count && mixed.wash && mixed.layer_count);
    lc_free_bytes(&again);
    lc_free_bytes(&original);
    lc_destroy(&s);
    lc_destroy(&mixed);
}
static void tools_and_documents(void) {
    LcSheet s = {0};
    setup(&s);
    CHECK(s.settings.v[LC_BRUSH_WIDTH] == 6 && s.settings.v[LC_BRUSH_LENGTH] == 14);
    CHECK(!lc_acrylic_layer(&s, 10000000) && !lc_acrylic_add(&s, -1, &s.film.brush, 1));
    CHECK(!lc_acrylic_water(&s, 0, 1));
    unsigned char px[4];
    lc_acrylic_pixel(&s, 0, px);
    CHECK(px[3] == 0);
    lc_line(&s, 3, 7, 18, 8, .55, 0, .7);
    CHECK(s.film.count && lc_acrylic_volume(&s.film.brush) < s.settings.v[LC_BRUSH_CAP]);
    CHECK(!lc_acrylic_water(&s, -1, 1) && !lc_acrylic_water(&s, s.w * s.h, 1));
    CHECK(!lc_acrylic_water(&s, 7 * s.w + 10, NAN) && !lc_acrylic_water(&s, 7 * s.w + 10, -1));
    unsigned char rgb[4];
    lc_ink_pixel(&s, 10, 7, rgb);
    CHECK(rgb[0] > rgb[2]);
    choose(&s, LC_INK, "acrylic-blue");
    lc_load_brush(&s, LC_LOAD_PAINT);
    lc_line(&s, 3, 7, 18, 8, .55, 0, .7);
    bool mixed = false;
    for (uint32_t n = 0; n < s.film.count; n++) {
        LcAcrylicMix *m = &s.film.layers[n].mix;
        mixed |= m->pigment[0] > 0 && m->pigment[1] > 0;
    }
    CHECK(mixed);
    CHECK(lc_set(&s.settings, LC_BINDER, .66));
    LcHistory history = {0};
    CHECK(lc_checkpoint(&history, &s));
    lc_advance_seconds(&s, 60);
    CHECK(lc_history_move(&history, &s, false) && s.tick == 0 && s.settings.v[LC_BINDER] == .66);
    CHECK(lc_history_move(&history, &s, true) && s.tick == 60 * LC_HZ);
    lc_history_clear(&history);
    lc_load_brush(&s, LC_LOAD_LIFT);
    lc_line(&s, 5, 7, 15, 8, .7, 0, 1);
    CHECK(s.film.brush.pigment[0] + s.film.brush.pigment[1] > 0);
    lc_load_brush(&s, LC_RINSE);
    CHECK(lc_acrylic_volume(&s.film.brush) == 0);
    lc_load_brush(&s, LC_LOAD_WATER);
    lc_line(&s, 3, 12, 16, 12, .5, 20, .8);
    choose(&s, LC_NIB, "round-brush");
    choose(&s, LC_INK, "rose");
    lc_load_brush(&s, LC_LOAD_PAINT);
    lc_line(&s, 4, 3, 8, 3, .4, 10, .2);
    lc_advance_seconds(&s, 1);
    balance(&s);
    LcSheet copy = {0};
    copy_sheet(&s, &copy);
    LcBytes a = {0};
    CHECK(lc_encode(&s, &a));
    size_t settings = 8 + field32(a.data + 4);
    size_t brush = settings + 4 + 8 * (LC_OIL_BINDER - LC_SOLIDS), count = brush + 128 + 64;
    reject_field(&s, &a, 4);
    reject_field(&s, &a, settings);
    reject_field(&s, &a, settings + 8);
    reject_field(&s, &a, brush + 4);
    reject_field(&s, &a, brush + 92);
    reject_field(&s, &a, count);
    reject_field(&s, &a, count + 4);
    reject_field(&s, &a, count + 4 + 152);
    a.data[a.size - 1] ^= 1;
    CHECK(!lc_decode(&copy, a.data, a.size) && copy.tick == s.tick);
    CHECK(!lc_decode(&copy, "LCW4", 4));
    lc_free_bytes(&a);
    lc_destroy(&copy);
    lc_destroy(&s);
}
int main(int argc, char **argv) {
    CHECK(argc >= 2 && argc <= 4);
    report = argc >= 3 ? fopen(argv[2], "w") : stdout;
    CHECK(report);
    LcBytes script = {0};
    char error[160];
    CHECK(lc_read_file(argv[1], 256 * 1024, &script) &&
          lc_catalog_load(&pack, (char *)script.data, script.size, error));
    lc_free_bytes(&script);
    LcSheet perf = {0};
    CHECK(lc_bench_seed(&perf, 60, false) && lc_bench_acrylic(&perf, pack));
    lc_bench_stroke(&perf, 0);
    lc_step(&perf);
    balance(&perf);
    lc_destroy(&perf);
    timing();
    temperature_and_aging();
    tools_and_documents();
    if (argc == 4)
        previous_release(argv[3]);
    if (report != stdout)
        CHECK(fclose(report) == 0);
    lc_catalog_free(pack);
    return 0;
}
