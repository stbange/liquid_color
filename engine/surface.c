#include "liquid.h"
#include <math.h>
#include <stdlib.h>

static const double pi = 3.14159265358979323846;
double lc_cap_height(double a, double v) {
    return a > 0 && v > 0 ? 2 * a * sinh(asinh(3 * v / (pi * a * a * a)) / 3) : 0;
}
static double cap_radius(double volume, double angle) {
    double t = tan(angle * pi / 360);
    return cbrt(6 * volume / (pi * t * (3 + t * t)));
}
void lc_bead_shape(LcBead *b) {
    b->radius =
        fmax(cap_radius(b->water, b->advance), fmin(b->radius, cap_radius(b->water, b->recede)));
    b->height = lc_cap_height(b->radius, b->water);
}
double lc_bead_height(const LcBead *b, double x, double y) {
    double dx = x - b->x, dy = y - b->y, rr = dx * dx + dy * dy;
    if (rr >= b->radius * b->radius || b->height <= 0)
        return 0;
    double sphere = (b->radius * b->radius + b->height * b->height) / (2 * b->height);
    return fmax(0., b->height - rr / (sphere + sqrt(fmax(0., sphere * sphere - rr))));
}
static void changed(LcSheet *s, const LcBead *b) {
    double dx = s->width_mm / s->w;
    int x0 = (int)fmax(0., floor((b->x - b->radius) / dx) - 1),
        x1 = (int)fmin(s->w - 1, ceil((b->x + b->radius) / dx) + 1);
    int y0 = (int)fmax(0., floor((b->y - b->radius) / dx) - 1),
        y1 = (int)fmin(s->h - 1, ceil((b->y + b->radius) / dx) + 1);
    lc_include(&s->dirty, x0, y0);
    lc_include(&s->dirty, x1, y1);
}
bool lc_bead_append(LcSheet *s, const LcBead *b) {
    LcBeads *list = &s->beads;
    if (list->count >= 1024)
        return false;
    if (list->count == list->capacity) {
        unsigned cap = list->capacity ? 2 * list->capacity : 8;
        LcBead *items = realloc(list->items, cap * sizeof *items);
        if (!items)
            return false;
        list->items = items;
        list->capacity = cap;
    }
    list->items[list->count++] = *b;
    return true;
}
static void join(LcBead *a, const LcBead *b) {
    double f = b->water / (a->water + b->water);
    a->x += (b->x - a->x) * f;
    a->y += (b->y - a->y) * f;
    a->activity += (b->activity - a->activity) * f;
    a->fluidity += (b->fluidity - a->fluidity) * f;
    a->tension += (b->tension - a->tension) * f;
    a->advance += (b->advance - a->advance) * f;
    a->recede += (b->recede - a->recede) * f;
    a->water += b->water;
    for (int k = 0; k < 3; k++) {
        a->color[k] += b->color[k];
        a->binding[k] += b->binding[k];
    }
}
static void merge_neighbors(LcSheet *s, unsigned index) {
    LcBeads *l = &s->beads;
    for (unsigned n = 0; n < l->count;) {
        LcBead *a = &l->items[index], *b = &l->items[n];
        if (n == index || hypot(a->x - b->x, a->y - b->y) >= a->radius + b->radius) {
            n++;
            continue;
        }
        changed(s, a);
        changed(s, b);
        a->radius = hypot(a->radius, b->radius);
        join(a, b);
        lc_bead_shape(a);
        changed(s, a);
        unsigned last = --l->count;
        if (n != last)
            l->items[n] = l->items[last];
        if (index == last)
            index = n;
        n = 0;
    }
}
bool lc_bead_grow(LcSheet *s, double x, double y, double volume) {
    const double *v = s->settings.v;
    if (!(volume > 0) || !isfinite(volume) || v[LC_ADVANCING] <= v[LC_RECEDING])
        return false;
    LcBead fresh = {.x = x,
                    .y = y,
                    .water = volume,
                    .radius = v[LC_TIP] * .5,
                    .activity = v[LC_ACTIVITY],
                    .fluidity = 3.8 / v[LC_VISCOSITY],
                    .tension = v[LC_TENSION],
                    .advance = v[LC_ADVANCING],
                    .recede = v[LC_RECEDING]};
    unsigned k = s->ledger.pen_ink;
    fresh.color[k] = volume * s->ledger.pen_concentration;
    fresh.binding[k] = fresh.color[k] * v[LC_STAIN];
    lc_bead_shape(&fresh);
    if (!isfinite(x) || !isfinite(y) || x < fresh.radius || y < fresh.radius ||
        x + fresh.radius > s->width_mm || y + fresh.radius > s->width_mm * s->h / s->w)
        return false;
    LcBeads *l = &s->beads;
    unsigned n = 0;
    while (n < l->count && hypot(x - l->items[n].x, y - l->items[n].y) > l->items[n].radius)
        n++;
    if (n == l->count) {
        if (!lc_bead_append(s, &fresh))
            return false;
    } else {
        changed(s, &l->items[n]);
        join(&l->items[n], &fresh);
        lc_bead_shape(&l->items[n]);
    }
    s->max_fluidity = fmax(s->max_fluidity, fresh.fluidity);
    changed(s, &l->items[n]);
    merge_neighbors(s, n);
    return true;
}
static void drain(LcSheet *s, LcBead *b, double dt) {
    double dx = s->width_mm / s->w, area = dx * dx;
    double radius = fmax(.76 * dx, b->radius);
    int x0 = (int)fmax(0, floor((b->x - radius) / dx)),
        x1 = (int)fmin(s->w, ceil((b->x + radius) / dx));
    int y0 = (int)fmax(0, floor((b->y - radius) / dx)),
        y1 = (int)fmin(s->h, ceil((b->y + radius) / dx));
    double sum = 0;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            double u = ((x + .5) * dx - b->x) / radius, v = ((y + .5) * dx - b->y) / radius;
            sum += fmax(0., 1 - u * u - v * v);
        }
    double v0 = b->water, incoming = v0 * (-expm1(-dt * s->settings.v[LC_UPTAKE]));
    double accepted = 0;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            double u = ((x + .5) * dx - b->x) / radius, v = ((y + .5) * dx - b->y) / radius;
            double weight = fmax(0., 1 - u * u - v * v) / fmax(1e-30, sum);
            LcCell *c = &s->cells[y * s->w + x];
            double take =
                fmin(incoming * weight, fmax(0., area * s->settings.v[LC_CAPACITY] - c->pore));
            if (take <= 0)
                continue;
            double old = c->surface + c->pore;
            c->activity = (float)((old * c->activity + take * b->activity) / (old + take));
            c->fluidity = (float)((old * c->fluidity + take * b->fluidity) / (old + take));
            c->pore += (float)take;
            for (int k = 0; k < 3; k++) {
                double dye = b->color[k] * take / v0;
                if (dye > 0) {
                    c->binding[k] = (float)((c->mobile[k] * c->binding[k] + b->binding[k] * take / v0) /
                                            (c->mobile[k] + dye));
                    c->mobile[k] += (float)dye;
                }
            }
            accepted += take;
            lc_include(&s->active, x, y);
        }
    for (int k = 0; k < 3; k++) {
        b->color[k] *= 1 - accepted / v0;
        b->binding[k] *= 1 - accepted / v0;
    }
    b->water -= accepted;
    double air = lc_air_flux(&s->settings) * fmax(0., b->activity - s->settings.v[LC_HUMIDITY] / 100);
    double lost = fmin(b->water, dt * air * pi * (b->radius * b->radius + b->height * b->height));
    b->water -= lost;
    s->ledger.evaporated += lost;
}
void lc_bead_step(LcSheet *s, double dt) {
    LcBeads *l = &s->beads;
    double slope = s->settings.v[LC_SLOPE] * pi / 180;
    bool slid = false;
    for (unsigned n = 0; n < l->count;) {
        LcBead *b = &l->items[n];
        changed(s, b);
        drain(s, b, dt);
        if (b->water < 1e-8) {
            int x = (int)fmin(s->w - 1, b->x * s->w / s->width_mm),
                y = (int)fmin(s->h - 1, b->y * s->w / s->width_mm);
            LcCell *c = &s->cells[y * s->w + x];
            s->ledger.evaporated += b->water;
            for (int k = 0; k < 3; k++)
                c->bound[k] += (float)b->color[k];
            l->items[n] = l->items[--l->count];
            continue;
        }
        lc_bead_shape(b);
        double resistance =
            2 * b->radius * b->tension * (cos(b->recede * pi / 180) - cos(b->advance * pi / 180));
        double excess = 9.81 * b->water * fabs(sin(slope)) - resistance;
        if (excess > 0) {
            double step = fmin(.2 * b->radius, dt * .025 * b->fluidity * excess);
            b->x = fmin(s->width_mm - b->radius, fmax(b->radius, b->x + copysign(step, slope)));
            slid = true;
        }
        changed(s, b);
        n++;
    }
    if (slid)
        for (unsigned n = 0; n < l->count; n++)
            merge_neighbors(s, n);
}
/* Sample physical millimetres. Pore water and dry dye lie within the sheet. */
static double solid_height(const LcSheet *s, int i, double area) {
    double h = s->cells[i].surface / area;
    for (uint32_t n = s->oil.index ? s->oil.index[i] : 0; n; n = s->oil.cells[n - 1].older)
        h += lc_oil_volume(&s->oil.cells[n - 1].mix) / area;
    for (uint32_t n = s->film.top ? s->film.top[i] : 0; n; n = s->film.layers[n - 1].older)
        h += lc_acrylic_volume(&s->film.layers[n - 1].mix) / area;
    if (s->settings.v[LC_WEAVE_MM])
        h += s->settings.v[LC_WEAVE_MM] * lc_relief(s, i % s->w, i / s->w);
    return h;
}
double lc_surface_height(const LcSheet *s, double x, double y) {
    double dx = s->width_mm / s->w;
    if (!isfinite(x) || !isfinite(y) || x < 0 || y < 0 || x >= s->width_mm || y >= s->h * dx)
        return 0;
    double gx = fmax(0., x / dx - .5), gy = fmax(0., y / dx - .5);
    int ix = (int)gx, iy = (int)gy;
    double h = 0, fx = gx - ix, fy = gy - iy;
    for (int j = 0; j < 2; j++)
        for (int k = 0; k < 2; k++) {
            int i = (int)fmin(s->h - 1, iy + j) * s->w + (int)fmin(s->w - 1, ix + k);
            h += solid_height(s, i, dx * dx) * (k ? fx : 1 - fx) * (j ? fy : 1 - fy);
        }
    for (unsigned n = 0; n < s->beads.count; n++)
        h += lc_bead_height(&s->beads.items[n], x, y);
    return h;
}
void lc_surface_pixel(const LcSheet *s, int i, unsigned char out[4]) {
    lc_acrylic_pixel(s, i, out);
    uint32_t oil = s->oil.index ? s->oil.index[i] : 0;
    double weave = s->settings.v[LC_WEAVE_MM];
    if (!oil && !s->beads.count && !weave)
        return;
    double dx = s->width_mm / s->w, x = (i % s->w + .5) * dx, y = (i / s->w + .5) * dx, bead = 0;
    for (unsigned n = 0; n < s->beads.count; n++)
        bead += lc_bead_height(&s->beads.items[n], x, y);
    if (!oil && bead <= 0 && !weave)
        return;
    double h = solid_height(s, i, dx * dx) + bead;
    out[0] = (unsigned char)lrint(255 * fmin(1., log1p(h * 1000) / log(2001.)));
    out[2] = (unsigned char)lrint(255 * fmin(1., log1p(fmax(0., h - 2) * 1000) / log(64001.)));
    if (bead > 0)
        out[1] = 246;
    else if (oil)
        out[1] = (unsigned char)lrint(255 * (.72 - .30 * lc_oil_cure(&s->oil.cells[oil - 1].mix)));
    out[3] = (unsigned char)lrint(255 * fmin(1., h / .008));
}
