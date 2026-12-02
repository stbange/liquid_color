#include "catalog.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(t)                                                                                       \
    do {                                                                                               \
        if (!(t)) {                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #t);                                    \
            exit(1);                                                                                   \
        }                                                                                              \
    } while (0)
static int close_to(double a, double b, double e) {
    return fabs(a - b) <= e;
}
static void settings(void) {
    LcSettings p;
    lc_defaults(&p);
    CHECK(lc_valid_settings(&p));
    CHECK(lc_param("no-such-value") == -1);
    for (int k = 0; k < LC_PARAMS; k++) {
        CHECK(lc_param(lc_parameters[k].key) == k);
        CHECK(lc_set(&p, k, lc_parameters[k].low));
        CHECK(lc_set(&p, k, lc_parameters[k].high));
        CHECK(!lc_set(&p, k, NAN));
    }
    CHECK(!lc_set(&p, -1, 0));
    CHECK(!lc_set(&p, LC_PARAMS, 10));
    p.v[0] = -1;
    CHECK(!lc_valid_settings(&p));
    lc_defaults(&p);
    lc_set(&p, LC_HUMIDITY, 40);
    double dry = lc_evaporation(&p);
    /* Independent ideal-gas density using NIST's rounded 20 C vapour pressure. */
    double tabulated = 2.5e-5 / .0012 * (2340. * .01801528 / (8.314462618 * 293.15)) * .60;
    CHECK(close_to(dry, tabulated, tabulated * .006));
    lc_set(&p, LC_HUMIDITY, 70);
    CHECK(close_to(dry / lc_evaporation(&p), 2, 1e-10));
    lc_set(&p, LC_PRESSURE, 80);
    CHECK(close_to(lc_evaporation(&p), dry * .5 * 101.325 / 80, 1e-10));
    lc_set(&p, LC_TEMP, 30);
    CHECK(lc_evaporation(&p) > dry * .9);
}
static double width_at(const LcSheet *s, int at) {
    double lo = s->h, hi = -1;
    for (int y = 0; y < s->h; y++) {
        const LcCell *c = &s->cells[y * s->w + at];
        if (c->mobile[0] + c->bound[0] > 1e-5) {
            lo = fmin(lo, y);
            hi = fmax(hi, y);
        }
    }
    return hi - lo + 1;
}
static void geometry(void) {
    LcSheet a, b;
    CHECK(lc_init(&a, 280, 120, 28));
    CHECK(lc_init(&b, 280, 120, 28));
    a.settings.v[LC_TIP] = b.settings.v[LC_TIP] = 1.1;
    a.settings.v[LC_ASPECT] = b.settings.v[LC_ASPECT] = .2;
    a.settings.v[LC_ANGLE] = 0;
    b.settings.v[LC_ANGLE] = 90;
    for (int j = 0; j < 20; j++) {
        lc_line(&a, 8 + j * .5, 5, 8 + (j + 1) * .5, 5, .5, 0, .1);
        lc_step(&a);
        lc_line(&b, 8 + j * .5, 5, 8 + (j + 1) * .5, 5, .5, 0, .1);
        lc_step(&b);
    }
    CHECK(width_at(&b, 175) > width_at(&a, 175));
    lc_destroy(&a);
    lc_destroy(&b);
    CHECK(lc_init(&a, 180, 120, 18));
    CHECK(lc_init(&b, 180, 120, 18));
    a.settings.v[LC_FLEX] = b.settings.v[LC_FLEX] = 1.4;
    lc_mark(&a, 5, 5, .05, 0, .1, 1);
    lc_mark(&b, 5, 5, .95, 0, .1, 1);
    CHECK(width_at(&b, 50) > width_at(&a, 50));
    lc_destroy(&a);
    lc_destroy(&b);
}
static void transport(void) {
    LcSheet s = {0};
    CHECK(!lc_init(&s, 1, 16, 20));
    CHECK(!lc_init(&s, 20, 20, NAN));
    CHECK(lc_init(&s, 128, 64, 32));
    lc_step(&s);
    CHECK(s.tick == 1);
    CHECK(!lc_mark(&s, -1, 0, 1, 0, 1, 0));
    lc_line(&s, 0, NAN, 4, 4, .5, 0, 1);
    s.settings.v[LC_FEED] = .005;
    s.settings.v[LC_SLOPE] = 30;
    s.settings.v[LC_BACKING] = .1;
    double gave = lc_mark(&s, 16, 8, .95, 0, 4, 500);
    CHECK(gave > .10);
    CHECK(!lc_mark(&s, 16, 8, 1, 0, 4, 50));
    lc_step(&s);
    CHECK(s.ledger.feed > 0 && s.ledger.feed < .001);
    for (int i = 0; i < 1000; i++) {
        if (i == 100) {
            s.settings.ink = 1;
            lc_refill(&s);
        }
        if (i == 150) {
            s.settings.ink = 2;
            lc_refill(&s);
        }
        if (i < 220)
            lc_line(&s, 16, 8, 16.3, 8.2, .7, -15, 1. / LC_HZ);
        lc_step(&s);
    }
    LcBalance b = lc_balance(&s);
    CHECK(close_to(b.water, s.ledger.introduced, 2e-6));
    for (int i = 0; i < 3; i++)
        CHECK(close_to(b.color[i], s.ledger.supplied[i], .001));
    CHECK(s.ledger.backing > 0 && s.ledger.evaporated > 0);
    CHECK(lc_smudge_mass(&s) >= 0);
    for (int i = 0; i < s.w * s.h; i++) {
        CHECK(s.cells[i].surface >= 0 && s.cells[i].pore >= 0);
        for (int k = 0; k < 3; k++)
            CHECK(s.cells[i].mobile[k] >= 0 && s.cells[i].bound[k] >= 0);
    }
    unsigned char blank[4], ink[4];
    lc_ink_pixel(&s, 0, 0, blank);
    lc_ink_pixel(&s, 64, 32, ink);
    CHECK(blank[0] == 255 && blank[3] == 0 && ink[1] < blank[1]);
    lc_restore_bounds(&s);
    CHECK(s.dirty.x1 == 128);
    lc_destroy(&s);
    CHECK(lc_init(&s, 101, 41, 20));
    s.settings.v[LC_SLOPE] = 35;
    lc_mark(&s, 10, 4, .5, 0, 2, 1);
    for (int i = 0; i < 25; i++)
        lc_step(&s);
    double sum = 0, moment = 0;
    for (int i = 0; i < s.w * s.h; i++) {
        sum += s.cells[i].surface;
        moment += s.cells[i].surface * (i % s.w + .5) * 20 / 101;
    }
    CHECK(moment / sum > 10.005);
    lc_destroy(&s);
}
static unsigned checksum(const unsigned char *p, size_t n) {
    unsigned h = 2166136261u;
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
static void rehash(LcBytes b) {
    unsigned h = checksum(b.data, b.size - 4);
    for (int k = 0; k < 4; k++)
        b.data[b.size - 4 + k] = (unsigned char)(h >> (8 * k));
}
/* V1 stored 27 parameters, followed by 40-byte material records. */
static void read_legacy(LcBytes current, const LcSheet *source) {
    const size_t common = 40, tail = 352;
    size_t old_header = common + LC_DWELL * 8 + tail;
    size_t header = common + LC_BRUSH_WIDTH * 8 + tail + 8;
    size_t records = (current.size - 4 - header) / 60;
    LcBytes legacy = {calloc(1, old_header + 40 * records + 4), old_header + 40 * records + 4};
    CHECK(legacy.data);
    memcpy(legacy.data, current.data, common + LC_DWELL * 8);
    memcpy(legacy.data, "LCW1", 4);
    legacy.data[36] = LC_DWELL;
    memcpy(legacy.data + common + LC_DWELL * 8, current.data + common + LC_BRUSH_WIDTH * 8, tail);
    for (size_t i = 0; i < records; i++) {
        unsigned char *dst = legacy.data + old_header + 40 * i, *src = current.data + header + 60 * i;
        memcpy(dst, src, 36);
        memcpy(dst + 36, src + 56, 4);
    }
    rehash(legacy);
    LcSheet restored = {0};
    CHECK(lc_decode(&restored, legacy.data, legacy.size));
    CHECK(restored.tick == source->tick &&
          restored.settings.v[LC_DWELL] == lc_parameters[LC_DWELL].initial);
    CHECK(close_to(lc_smudge_mass(&restored), lc_smudge_mass(source), 1e-8));
    lc_destroy(&restored);
    lc_free_bytes(&legacy);
}
static void ink_memory(void) {
    LcSheet a = {0}, b = {0};
    CHECK(lc_init(&a, 128, 64, 32));
    lc_mark(&a, 12, 8, .7, 0, 1.2, 0);
    LcBytes snapshot = {0};
    CHECK(lc_encode(&a, &snapshot) && lc_decode(&b, snapshot.data, snapshot.size));
    b.settings.ink = 1;
    b.settings.v[LC_ACTIVITY] = .58;
    b.settings.v[LC_VISCOSITY] = 12;
    b.settings.v[LC_STAIN] = 2;
    lc_refill(&b);
    for (int i = 0; i < 100; i++) {
        lc_step(&a);
        lc_step(&b);
    }
    CHECK(!memcmp(a.cells, b.cells, (size_t)a.w * a.h * sizeof *a.cells));
    CHECK(lc_mark(&b, 12, 8, .7, 0, 1.1, 0) > 0);
    lc_step(&b);
    const LcCell *mixture = &b.cells[32 * b.w + 48];
    CHECK(mixture->activity < 1 && mixture->activity > .58);
    CHECK(mixture->binding[1] > mixture->binding[0]);
    lc_set(&b.settings, LC_HUMIDITY, 90);
    CHECK(lc_evaporation(&b.settings) == 0);
    LcCell *cell = &a.cells[0];
    memset(cell, 0, sizeof *cell);
    cell->bound[1] = .03f;
    cell->bound[2] = .04f;
    unsigned char carbon_on_top[4], glaze_on_top[4];
    cell->order = 1 | (2 << 2);
    lc_ink_pixel(&a, 0, 0, carbon_on_top);
    cell->order = 2 | (1 << 2);
    lc_ink_pixel(&a, 0, 0, glaze_on_top);
    CHECK(glaze_on_top[2] < carbon_on_top[2]);
    lc_free_bytes(&snapshot);
    lc_destroy(&b);
    lc_destroy(&a);
}
static void docs(const char *dir) {
    LcSheet s = {0}, t = {0};
    LcHistory h = {0};
    CHECK(lc_init(&s, 70, 50, 35));
    LcBytes b = {0}, c = {0}, file = {0};
    for (int i = 0; i < 18; i++) {
        CHECK(lc_checkpoint(&h, &s));
        lc_mark(&s, 2 + i, 4, .9, 32, .05, 2);
        lc_step(&s);
    }
    CHECK(h.nu == 16);
    CHECK(lc_history_move(&h, &s, false) && h.nr == 1);
    CHECK(lc_history_move(&h, &s, true));
    CHECK(!lc_history_move(&h, &s, true));
    s.paused = true;
    CHECK(lc_encode(&s, &b));
    read_legacy(b, &s);
    CHECK(lc_decode(&t, b.data, b.size));
    CHECK(lc_encode(&t, &c));
    CHECK(c.size == b.size && !memcmp(b.data, c.data, b.size));
    char path[1100];
    snprintf(path, sizeof path, "%s/test-wet.lcw", dir);
    CHECK(lc_save_file(path, b.data, b.size) && lc_read_file(path, b.size, &file));
    CHECK(!memcmp(file.data, b.data, b.size));
    CHECK(!lc_read_file(path, 4, &file));
    CHECK(!lc_read_file("/unavailable/place/file", 100, &c));
    CHECK(!lc_save_file("/unavailable/place/file", "x", 1));
    CHECK(!lc_decode(&t, NULL, 0));
    b.data[5] ^= 1;
    CHECK(!lc_decode(&t, b.data, b.size));
    rehash(b);
    CHECK(!lc_decode(&t, b.data, b.size) || t.w != s.w);
    memcpy(b.data, c.data, b.size);
    b.data[0] = '?';
    CHECK(!lc_decode(&t, b.data, b.size));
    memcpy(b.data, c.data, b.size);
    for (size_t offset = 4; offset < 100; offset += 4) {
        memset(b.data + offset, 255, 4);
        rehash(b);
        lc_decode(&t, b.data, b.size);
        memcpy(b.data, c.data, b.size);
    }
    b.data[b.size - 8] = 255;
    rehash(b);
    CHECK(!lc_decode(&t, b.data, b.size));
    memcpy(b.data, c.data, b.size);
    memset(b.data + 604, 255, 4);
    rehash(b);
    lc_decode(&t, b.data, b.size);
    h.undo[h.nu - 1].data[0] = 'x';
    CHECK(!lc_history_move(&h, &s, false));
    lc_history_clear(&h);
    remove(path);
    lc_free_bytes(&file);
    lc_free_bytes(&b);
    lc_free_bytes(&c);
    lc_destroy(&t);
    lc_destroy(&s);
}
static char *replace_first(const char *text, const char *from, const char *to) {
    const char *hit = strstr(text, from);
    CHECK(hit != NULL);
    size_t start = (size_t)(hit - text);
    char *result = malloc(strlen(text) + strlen(to) + 2);
    CHECK(result);
    memcpy(result, text, start);
    strcpy(result + start, to);
    strcat(result, hit + strlen(from));
    return result;
}
static void catalogs(const char *root) {
    LcCatalog *pack = NULL;
    LcSettings s;
    lc_defaults(&s);
    char err[160], path[1100];
    snprintf(path, sizeof path, "%s/scripts/studio.lua", root);
    LcBytes raw = {0}, b = {0};
    CHECK(lc_read_file(path, 300000, &raw));
    const char *base = (const char *)raw.data;
    CHECK(lc_catalog_load(&pack, base, raw.size, err));
    CHECK(!strcmp(pack->id, "studio"));
    const char *from[] = {"api = 1",
                          "nibs = {",
                          "id=\"fine\"",
                          "id=\"fine\"",
                          "tip=0.48",
                          "color=0",
                          "pressure = function",
                          "values={tip=0.48",
                          "pressure = function(force, tilt)",
                          "api = 1"};
    const char *to[] = {"api = 2",
                        "nibs = false, unused = {",
                        "id=\"medium\"",
                        "id=\"bad/\"",
                        "tip=-1",
                        "color=8",
                        "unused = function",
                        "tile={1}, values={tip=0.48",
                        "pressure = function(force, tilt) while true do end",
                        "api = 1"};
    for (size_t i = 0; i < sizeof from / sizeof from[0]; i++) {
        char *modified = replace_first(base, from[i], to[i]);
        bool ok = lc_catalog_load(&pack, modified, strlen(modified), err);
        if (i < 8)
            CHECK(!ok);
        else {
            CHECK(ok);
            CHECK(close_to(lc_response(pack, .4, 0), .4, 1e-6));
        }
        free(modified);
    }
    char values[300] = "tile={";
    for (int i = 0; i < 64; i++)
        strcat(values, i ? ",130" : "130");
    strcat(values, "}, id=\"laid\"");
    char *tile = replace_first(base, "id=\"laid\"", values);
    CHECK(lc_catalog_load(&pack, tile, strlen(tile), err));
    CHECK(pack->presets[2][1].has_tile);
    free(tile);
    CHECK(!lc_catalog_load(&pack, NULL, 0, err));
    CHECK(!lc_catalog_load(&pack, "while true do end", 17, err));
    CHECK(!lc_catalog_load(&pack, "invalid lua", 11, err));
    CHECK(lc_first_preset(pack, -1, true) == -1 && lc_first_preset(pack, LC_ROOM, false) == -1);
    CHECK(!lc_choose(pack, &s, 4, 0) && lc_find_preset(pack, 3, "x") == -1);
    for (int g = 0; g < 3; g++)
        for (int i = 0; i < pack->count[g]; i++) {
            CHECK(lc_choose(pack, &s, g, i));
            CHECK(lc_find_preset(pack, g, s.ids[g]) == i);
        }
    CHECK(lc_response(pack, 1, 30) == 1);
    strcpy(s.name, "Artist's stub");
    CHECK(lc_preset_write(&s, &b));
    LcSettings original = s;
    lc_defaults(&s);
    CHECK(lc_preset_read(pack, &s, b.data, b.size, err));
    CHECK(!memcmp(s.v, original.v, sizeof s.v));
    CHECK(!strcmp(s.name, original.name));
    const char *bad_from[] = {"LCP1",  "Artist's stub", "studio", original.ids[0],
                              "tip\t", "aspect\t",      "\tmm\n", "\tratio\n"};
    const char *bad_to[] = {"LCP0", "", "other", "missing", "tip!", "tip\t", "missing newline", ""};
    for (int i = 0; i < 8; i++) {
        char *bad = replace_first((char *)b.data, bad_from[i], bad_to[i]);
        CHECK(!lc_preset_read(pack, &s, bad, strlen(bad), err));
        free(bad);
    }
    CHECK(!lc_preset_read(pack, &s, b.data, b.size - 1, err));
    CHECK(!lc_preset_read(pack, &s, NULL, 1, err));
    strcpy(s.name, "bad\nname");
    CHECK(!lc_preset_write(&s, &raw));
    lc_free_bytes(&raw);
    lc_free_bytes(&b);
    lc_catalog_free(pack);
}
int main(int argc, char **argv) {
    CHECK(argc == 3);
    settings();
    ink_memory();
    LcSheet synthetic = {0};
    CHECK(!lc_bench_seed(&synthetic, 3, false));
    for (int i = 0; i < 2; i++) {
        CHECK(lc_bench_seed(&synthetic, 90, i != 0));
        lc_bench_stroke(&synthetic, 3);
        lc_step(&synthetic);
        CHECK(close_to(lc_balance(&synthetic).water, synthetic.ledger.introduced, 1e-5));
    }
    lc_destroy(&synthetic);
    geometry();
    transport();
    docs(argv[2]);
    catalogs(argv[1]);
    puts("Physical state, document, catalog and preset unit checks passed.");
    return 0;
}
