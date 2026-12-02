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
static void select_preset(LcSheet *s, int g, const char *id) {
    CHECK(lc_choose(pack, &s->settings, g, lc_find_preset(pack, g, id)));
}
static void sheet(LcSheet *s, const char *brush, const char *ink, const char *paper) {
    CHECK(lc_init(s, 160, 100, 40));
    select_preset(s, LC_NIB, brush);
    select_preset(s, LC_INK, ink);
    select_preset(s, LC_PAPER, paper);
}
static void advance(LcSheet *s, int n) {
    for (int j = 0; j < n; j++)
        lc_step(s);
}
static void conserved(const LcSheet *s) {
    LcBalance b = lc_balance(s);
    CHECK(fabs(b.water - s->ledger.introduced) < .00015 * fmax(1, s->ledger.introduced));
    for (int k = 0; k < 3; k++) {
        CHECK(fabs(b.color[k] - s->ledger.supplied[k]) < .00015 * fmax(1, s->ledger.supplied[k]));
        CHECK(fabs(b.pigment[k] - s->tools.supplied[k]) < .00015 * fmax(1, s->tools.supplied[k]));
    }
    CHECK(fabs(b.flakes - s->tools.flake_supplied) < .00015 * fmax(1, s->tools.flake_supplied));
}
static void tool_tests(void) {
    const char *names[] = {"round-brush", "flat-brush", "mop", "rigger"};
    const double width[] = {4, 6, 5.4, 2.1}, length[] = {18, 9.5, 19, 17};
    double widths[4], depletion[4];
    for (int i = 0; i < 4; i++) {
        LcSheet s = {0};
        sheet(&s, names[i], "ultramarine", "cold-cotton");
        CHECK(s.settings.v[LC_BRUSH_WIDTH] == width[i] && s.settings.v[LC_BRUSH_LENGTH] == length[i]);
        double a, b, ap, bp;
        lc_brush_axes(&s.settings, .1, &a, &b);
        lc_brush_axes(&s.settings, .65, &ap, &bp);
        CHECK(ap > a && bp > b);
        widths[i] = 2 * bp;
        CHECK(lc_mark(&s, 9, 9, .5, 20, .05, 30) == 0);
        lc_load_brush(&s, LC_LOAD_PAINT);
        double initial = s.tools.water;
        lc_line(&s, 5, 12, 30, 12, .65, 0, 1.25);
        depletion[i] = 1 - s.tools.water / initial;
        CHECK(depletion[i] > .1 && depletion[i] < 1);
        printf("brush,%s,%.6f,%.6f,%.6f\n", names[i], 2 * ap, 2 * bp, depletion[i]);
        conserved(&s);
        lc_load_brush(&s, LC_RINSE);
        conserved(&s);
        CHECK(s.tools.water == 0);
        lc_destroy(&s);
    }
    CHECK(widths[2] > 3 * widths[3] && depletion[2] < depletion[3]);
    LcSheet pen = {0};
    sheet(&pen, "extra-fine", "midnight", "vellum");
    lc_refill(&pen);
    double fine = lc_mark(&pen, 4, 4, .5, 0, .03, 15);
    select_preset(&pen, 0, "broad");
    double broad = lc_mark(&pen, 8, 4, .5, 0, .03, 15);
    CHECK(broad > fine * 2);
    lc_destroy(&pen);
}
static double pigment_at(const LcSheet *s, int i, int k) {
    const LcWashCell *c = &s->wash[i];
    double m = c->mobile[k].mass;
    for (uint32_t n = c->top; n; n = s->layers[n - 1].older)
        m += s->layers[n - 1].pigment[k].mass;
    return m;
}
static uint32_t little_u32(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static void corrupt_record(LcSheet *target, LcBytes encoded, size_t offset) {
    unsigned char *p = malloc(encoded.size);
    CHECK(p);
    memcpy(p, encoded.data, encoded.size);
    memset(p + offset, 255, 4);
    uint32_t checksum = 2166136261u;
    for (size_t i = 0; i < encoded.size - 4; i++)
        checksum = (checksum ^ p[i]) * 16777619u;
    for (int i = 0; i < 4; i++)
        p[encoded.size - 4 + i] = (unsigned char)(checksum >> (8 * i));
    uint64_t tick = target->tick;
    LcWashCell *cells = target->wash;
    CHECK(!lc_decode(target, p, encoded.size) && target->tick == tick && target->wash == cells);
    free(p);
}
static void roundtrip(LcSheet *s) {
    LcBytes a = {0}, b = {0};
    LcSheet t = {0};
    CHECK(lc_encode(s, &a) && !memcmp(a.data, "LCW3", 4) && lc_decode(&t, a.data, a.size));
    CHECK(lc_encode(&t, &b) && a.size == b.size && !memcmp(a.data, b.data, a.size));
    conserved(&t);
    /* LCW3 measures each section on disk; the tool record has three 36-byte pigment moments. */
    size_t settings = 8 + little_u32(a.data + 4), flags = settings + 8 * (LC_PARAMS - LC_BRUSH_WIDTH);
    size_t tools = flags + 8 + (s->settings.has_relief ? 64 : 0), layers = tools + 248;
    size_t cells = layers + 112 * s->layer_count;
    corrupt_record(&t, a, 4);
    corrupt_record(&t, a, settings + 4);
    corrupt_record(&t, a, flags);
    corrupt_record(&t, a, tools + 8);
    corrupt_record(&t, a, tools + 244);
    if (s->layer_count)
        corrupt_record(&t, a, layers);
    if (cells + 12 < a.size) {
        corrupt_record(&t, a, cells);
        corrupt_record(&t, a, cells + 4);
        corrupt_record(&t, a, cells + 8);
    }
    advance(s, 2);
    advance(&t, 2);
    lc_free_bytes(&a);
    lc_free_bytes(&b);
    CHECK(lc_encode(s, &a) && lc_encode(&t, &b) && a.size == b.size && !memcmp(a.data, b.data, a.size));
    for (size_t n = 1; n < 80; n += 9)
        CHECK(!lc_decode(&t, a.data, n));
    lc_free_bytes(&a);
    lc_free_bytes(&b);
    lc_destroy(&t);
}
static double gravity_moment(const LcSheet *s, int k, double x0, double x1) {
    double total = 0, r2 = 0, cell = s->width_mm / s->w;
    for (int j = 0; j < s->h; j++)
        for (int i = (int)(x0 / cell); i < (int)(x1 / cell); i++) {
            double m = pigment_at(s, j * s->w + i, k), dy = (j + .5) * cell - 12.5;
            total += m;
            r2 += m * dy * dy;
        }
    return sqrt(r2 / fmax(1e-10, total));
}
static double ring(const LcSheet *s, double x, double y, double inner, double outer) {
    double total = 0, cell = s->width_mm / s->w;
    for (int j = 0; j < s->h; j++)
        for (int i = 0; i < s->w; i++) {
            double r = hypot((i + .5) * cell - x, (j + .5) * cell - y);
            if (r >= inner && r < outer)
                total += pigment_at(s, j * s->w + i, 1);
        }
    return total;
}
static void wet_scene(void) {
    LcSheet s = {0};
    sheet(&s, "mop", "ultramarine", "cold-cotton");
    lc_load_brush(&s, LC_LOAD_WATER);
    for (int n = -2; n <= 2; n++)
        lc_line(&s, 4, 12.5 + n * 1.6, 19, 12.5 + n * 1.6, .65, 0, .65);
    advance(&s, 24);
    select_preset(&s, 0, "round-brush");
    lc_load_brush(&s, LC_LOAD_PAINT);
    lc_line(&s, 5, 12.5, 36, 12.5, .55, 0, 1.1);
    advance(&s, 75);
    double wet = gravity_moment(&s, 1, 7, 16), dry = gravity_moment(&s, 1, 24, 34);
    printf("wash,wet-dry-rms-mm,%.7f,%.7f\n", wet, dry);
    CHECK(wet > dry);
    LcBytes before = {0};
    CHECK(lc_encode(&s, &before));
    LcSheet control = {0};
    CHECK(lc_decode(&control, before.data, before.size));
    lc_free_bytes(&before);
    CHECK(!lc_water_drop(&s, -1, 4, 8) && !lc_water_drop(&s, 2, 2, NAN));
    CHECK(lc_water_drop(&s, 12, 12.5, 8));
    advance(&s, 75);
    advance(&control, 75);
    double near = ring(&s, 12, 12.5, 0, 1), original = ring(&control, 12, 12.5, 0, 1);
    double outside = ring(&s, 12, 12.5, 3, 10), other = ring(&control, 12, 12.5, 3, 10);
    printf("wash,drop-minus-control-ug,%.7f,%.7f\n", near - original, outside - other);
    CHECK(near < original && outside > other);
    lc_destroy(&control);
    lc_load_brush(&s, LC_LOAD_LIFT);
    LcBalance start = lc_balance(&s);
    lc_line(&s, 7, 12.5, 20, 12.5, .8, 0, 1.4);
    double lifted = s.tools.color[1].mass;
    CHECK(lifted > 0 && fabs(start.pigment[1] - lc_balance(&s).pigment[1]) < .001);
    double waste = s.tools.waste[1];
    lc_load_brush(&s, LC_RINSE);
    CHECK(fabs(s.tools.waste[1] - waste - lifted) < 1e-5);
    printf("wash,lift-to-brush-ug,%.7f\n", lifted);
    conserved(&s);
    select_preset(&s, 1, "rose");
    lc_load_brush(&s, LC_LOAD_PAINT);
    lc_line(&s, 5, 11, 30, 13, .4, 0, 1);
    advance(&s, 10);
    roundtrip(&s);
    lc_destroy(&s);
}
static void physical_glaze(void) {
    LcSheet dry = {0}, wet = {0};
    CHECK(lc_init(&dry, 48, 32, 24));
    select_preset(&dry, LC_NIB, "round-brush");
    select_preset(&dry, LC_INK, "ultramarine");
    select_preset(&dry, LC_PAPER, "hot-cotton");
    CHECK(lc_set(&dry.settings, LC_BRUSH_CAP, 4));
    lc_load_brush(&dry, LC_LOAD_PAINT);
    lc_line(&dry, 5, 8, 17, 8, .55, 0, .6);
    lc_step(&dry);
    int centre = 16 * dry.w + 24;
    uint32_t first = dry.wash[centre].top;
    CHECK(first && dry.wash[centre].open && dry.layers[first - 1].pigment[1].mass > 0);
    LcBytes base = {0};
    CHECK(lc_encode(&dry, &base) && lc_decode(&wet, base.data, base.size));
    lc_free_bytes(&base);
    for (int tick = 0; !lc_rect_empty(dry.active) && tick < 12000; tick++)
        lc_step(&dry);
    CHECK(lc_rect_empty(dry.active) && !dry.wash[centre].open && dry.wash[centre].top == first);
    CHECK(dry.layer_count <= (uint32_t)(dry.w * dry.h));

    double seconds = dry.tick / (double)LC_HZ;
    roundtrip(&dry);
    LcSheet *sheets[] = {&wet, &dry};
    for (int i = 0; i < 2; i++) {
        LcSheet *s = sheets[i];
        select_preset(s, LC_INK, "hansa");
        lc_load_brush(s, LC_LOAD_PAINT);
        lc_line(s, 5, 8, 17, 8, .55, 0, .6);
        lc_step(s);
        LcGlaze *top = &s->layers[s->wash[centre].top - 1];
        CHECK(top->pigment[2].mass > 0);
        if (i == 0) {
            CHECK(s->wash[centre].top == first && top->pigment[1].mass > 0);
        } else {
            CHECK(top->older == first && s->layers[first - 1].pigment[1].mass > 0);
        }
        conserved(s);
    }
    printf("glaze,first-sheet-dry-s,%.5f\n", seconds);
    lc_destroy(&wet);
    lc_destroy(&dry);
}
static LcPigment sample_pigment(LcSheet *s, const char *id) {
    select_preset(s, LC_INK, id);
    lc_load_brush(s, LC_LOAD_PAINT);
    LcPigment p = s->tools.color[s->settings.ink];
    for (int j = 0; j < 3; j++) {
        p.absorption[j] *= 2 / p.mass;
        p.scattering[j] *= 2 / p.mass;
    }
    p.mass = 2;
    p.grain = p.loose = 0;
    return p;
}
static void optical_cases(void) {
    LcSheet s = {0};
    sheet(&s, "round-brush", "rose", "hot-cotton");
    CHECK(lc_enable_wash(&s));
    LcPigment colors[] = {sample_pigment(&s, "rose"), sample_pigment(&s, "ultramarine"),
                          sample_pigment(&s, "hansa")};
    const char *names[] = {"rose",
                           "blue",
                           "yellow",
                           "wet-mix",
                           "blue-over-yellow",
                           "yellow-over-blue",
                           "blue-yellow-blue"};
    double previous = 0;
    for (int n = 0; n < 7; n++) {
        LcWashCell *c = &s.wash[n];
        if (n < 3)
            c->mobile[n] = colors[n];
        else if (n == 3) {
            c->mobile[1] = colors[1];
            c->mobile[2] = colors[2];
        } else {
            int k = n == 4 ? 2 : 1;
            CHECK(lc_push_glaze(&s, &c->top));
            s.layers[c->top - 1].pigment[k] = colors[k];
            k = 3 - k;
            CHECK(lc_push_glaze(&s, &c->top));
            s.layers[c->top - 1].pigment[k] = colors[k];
            if (n == 6) {
                CHECK(lc_push_glaze(&s, &c->top));
                s.layers[c->top - 1].pigment[1] = colors[1];
            }
        }
        for (int backing = 0; backing < 2; backing++) {
            double rgb[3] = {backing, backing, backing};
            lc_wash_color(&s, n, 1, rgb);
            for (int j = 0; j < 3; j++)
                CHECK(rgb[j] > 0 && rgb[j] < 1);
            printf("optics,%s,%d,%.9f,%.9f,%.9f\n", names[n], backing, rgb[0], rgb[1], rgb[2]);
            if (backing && n == 4)
                previous = rgb[0];
            if (backing && n == 5)
                CHECK(fabs(previous - rgb[0]) > .05);
        }
    }
    LcWashCell *c = &s.wash[10];
    c->mobile[0].mass = 2;
    c->mobile[0].absorption[0] = 2;
    c->mobile[0].scattering[1] = 2;
    double rgb[3] = {1, 0, .5};
    lc_wash_color(&s, 10, 1, rgb);
    CHECK(fabs(rgb[0] - exp(-2)) < 1e-8 && fabs(rgb[1] - .5) < 1e-8 && rgb[2] == .5);
    lc_destroy(&s);
}
static void granulation(void) {
    const char *papers[] = {"cold-cotton", "hot-cotton"};
    double corr[2];
    for (int j = 0; j < 2; j++) {
        LcSheet s = {0};
        sheet(&s, "flat-brush", "ultramarine", papers[j]);
        lc_load_brush(&s, LC_LOAD_PAINT);
        CHECK(lc_enable_wash(&s));
        double area = pow(s.width_mm / s.w, 2);
        double valley = 0, ridge = 0;
        int nv = 0, nr = 0;
        for (int i = 0; i < s.w * s.h; i++) {
            s.cells[i].surface = .02f;
            s.wash[i].mobile[1] = (LcPigment){.mass = 1, .loose = .75, .grain = .91};
            lc_wash_step(&s, i, 0, area, .5);
            double retained = s.layers[s.wash[i].top - 1].pigment[1].mass;
            if (lc_relief(&s, i % s.w, i / s.w) < .5) {
                valley += retained;
                nv++;
            } else {
                ridge += retained;
                nr++;
            }
        }
        corr[j] = valley / nv - ridge / nr;
        printf("paper,%s,valley-minus-ridge,%.7f\n", papers[j], corr[j]);
        CHECK(corr[j] > 0);
        lc_destroy(&s);
    }
    CHECK(corr[0] > 2 * corr[1]);
}
static void shimmer(void) {
    LcSheet s = {0};
    sheet(&s, "stub", "gold-flake", "vellum");
    lc_refill(&s);
    CHECK(s.tools.flake_supplied > 0);
    lc_line(&s, 3, 7, 30, 8, .7, 0, 1);
    advance(&s, 120);
    double deposited = 0, moving = 0;
    int bright = -1;
    unsigned char best = 0;
    for (int i = 0; i < s.w * s.h; i++) {
        deposited += s.wash[i].flakes.mass;
        moving += s.wash[i].moving.mass;
        unsigned char p[4];
        lc_flake_pixel(&s, i, p);
        if (p[3] > best) {
            best = p[3];
            bright = i;
        }
    }
    CHECK(bright >= 0 && deposited > 0 && moving >= 0 && s.tools.flake_retained > 0);
    conserved(&s);
    printf("shimmer,settled-ug,mobile-ug,%.7f,%.7f\n", deposited, moving);
    LcBytes snap = {0};
    CHECK(lc_encode(&s, &snap));
    LcSheet copy = {0};
    CHECK(lc_decode(&copy, snap.data, snap.size));
    unsigned char a[4], b[4];
    lc_flake_pixel(&s, bright, a);
    select_preset(&copy, 1, "amber");
    lc_refill(&copy);
    copy.settings.v[LC_LAMP] += 50;
    lc_flake_pixel(&copy, bright, b);
    CHECK(!memcmp(a, b, 4) && copy.tools.flake_waste > 0);
    conserved(&copy);
    lc_destroy(&copy);
    lc_free_bytes(&snap);
    roundtrip(&s);
    lc_destroy(&s);
}
int main(int argc, char **argv) {
    CHECK(argc == 2);
    LcBytes raw = {0};
    char error[160];
    CHECK(lc_read_file(argv[1], 256 * 1024, &raw));
    CHECK(lc_catalog_load(&pack, (const char *)raw.data, raw.size, error));
    lc_free_bytes(&raw);
    LcSheet perf = {0};
    CHECK(lc_bench_seed(&perf, 60, false) && lc_bench_watercolor(&perf, pack));
    lc_bench_stroke(&perf, 1);
    lc_step(&perf);
    conserved(&perf);
    lc_destroy(&perf);
    tool_tests();
    wet_scene();
    physical_glaze();
    optical_cases();
    granulation();
    shimmer();
    lc_catalog_free(pack);
    return 0;
}
