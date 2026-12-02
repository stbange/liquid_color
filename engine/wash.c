#include "liquid.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const double rad = .017453292519943295;
static double unit(double x) {
    return fmin(1., fmax(0., x));
}

bool lc_enable_wash(LcSheet *s) {
    if (s->wash)
        return true;
    size_t cells = (size_t)s->w * s->h;
    LcWashCell *wash = calloc(cells, sizeof *wash);
    LcWashFlux *flux = calloc(cells, sizeof *flux);
    if (!wash || !flux) {
        free(wash);
        free(flux);
        return false;
    }
    s->wash = wash;
    s->wash_flux = flux;
    lc_refresh_paper(s);
    return true;
}
bool lc_push_glaze(LcSheet *s, uint32_t *head) {
    if (s->layer_count == s->layer_capacity) {
        if (s->layer_capacity >= 8388608)
            return false;
        uint32_t cap = s->layer_capacity ? 2 * s->layer_capacity : 256;
        LcGlaze *layers = realloc(s->layers, (size_t)cap * sizeof *layers);
        if (!layers)
            return false;
        s->layers = layers;
        s->layer_capacity = cap;
    }
    s->layers[s->layer_count] = (LcGlaze){.older = *head};
    *head = ++s->layer_count;
    return true;
}
static void add_pigment(LcPigment *dst, LcPigment p, double scale) {
    dst->mass += (float)(p.mass * scale);
    dst->loose += (float)(p.loose * scale);
    dst->grain += (float)(p.grain * scale);
    for (int k = 0; k < 3; k++) {
        dst->absorption[k] += (float)(p.absorption[k] * scale);
        dst->scattering[k] += (float)(p.scattering[k] * scale);
    }
}
static void normalize(LcPigment *p) {
    p->mass = fmaxf(p->mass, 0);
    p->loose = fminf(p->mass, fmaxf(0, p->loose));
    p->grain = fminf(p->mass, fmaxf(0, p->grain));
    for (int k = 0; k < 3; k++) {
        p->absorption[k] = fminf(20 * p->mass, fmaxf(0, p->absorption[k]));
        p->scattering[k] = fminf(20 * p->mass, fmaxf(0, p->scattering[k]));
    }
}
static void move_pigment(LcPigment *from, LcPigment *to, double fraction) {
    LcPigment before = *from;
    add_pigment(to, before, fraction);
    add_pigment(from, before, -fraction);
    normalize(from);
}
static void add_flakes(LcFlakes *dst, LcFlakes p, double scale) {
    dst->mass += (float)(p.mass * scale);
    dst->size += (float)(p.size * scale);
    dst->tilt += (float)(p.tilt * scale);
    dst->spread += (float)(p.spread * scale);
    dst->rate += (float)(p.rate * scale);
}
void lc_deposit_flakes(LcSheet *s, int i, double mass) {
    LcPaintTools *t = &s->tools;
    LcFlakes unit_flake = {1, (float)t->pen_flake_size, (float)t->pen_flake_rate,
                           (float)t->pen_flake_tilt, (float)t->pen_flake_spread};
    add_flakes(&s->wash[i].moving, unit_flake, mass);
}
static uint32_t hash(uint32_t n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16);
}
void lc_refresh_paper(LcSheet *s) {
    if (s->paper_revision && s->paper_seed == s->seed && s->paper_has_tile == s->settings.has_relief &&
        (!s->paper_has_tile || !memcmp(s->paper_tile, s->settings.relief, 64)))
        return;
    s->paper_seed = s->seed;
    s->paper_has_tile = s->settings.has_relief;
    memcpy(s->paper_tile, s->settings.relief, 64);
    s->paper_revision++;
}
double lc_relief(const LcSheet *s, int x, int y) {
    double spacing = s->width_mm / s->w;
    if (s->settings.has_relief) {
        /* Repeat the same 9 mm tile and bilinear texel-centre convention as the shader. */
        double tx = (x + .5) * spacing * 8 / 9. - .5, ty = (y + .5) * spacing * 8 / 9. - .5;
        int ix = (int)floor(tx), iy = (int)floor(ty);
        double fx = tx - floor(tx), fy = ty - floor(ty), r = 0;
        for (int j = 0; j < 2; j++)
            for (int k = 0; k < 2; k++)
                r += s->settings.relief[((iy + j) & 7) * 8 + ((ix + k) & 7)] / 255. *
                     (j ? fy : 1 - fy) * (k ? fx : 1 - fx);
        return r;
    }
    return (hash((uint32_t)(y * s->w + x) ^ s->seed) & 65535u) / 65535.;
}
void lc_load_brush(LcSheet *s, LcBrushLoad load) {
    LcPaintTools *t = &s->tools;
    s->ledger.waste += t->water;
    for (int k = 0; k < 3; k++) {
        t->waste[k] += t->color[k].mass;
        t->color[k] = (LcPigment){0};
    }
    t->mode = load;
    t->water = 0;
    lc_acrylic_load(s, load);
    lc_oil_load(s, load);
    if (s->settings.medium >= LC_ACRYLIC)
        return;
    t->water = load == LC_RINSE ? 0 : s->settings.v[LC_BRUSH_CAP] * (load == LC_LOAD_LIFT ? .20 : 1.);
    s->ledger.introduced += t->water;
    if (load == LC_LOAD_PAINT) {
        unsigned k = s->settings.ink;
        float m = (float)(t->water * s->settings.v[LC_CONCENTRATION]);
        t->color[k] = (LcPigment){m, (float)(m * s->settings.v[LC_LIFTABLE]),
                                  (float)(m * s->settings.v[LC_GRANULATION])};
        for (int j = 0; j < 3; j++) {
            t->color[k].absorption[j] = (float)(m * s->settings.v[LC_KR + j]);
            t->color[k].scattering[j] = (float)(m * s->settings.v[LC_SR + j]);
        }
        t->supplied[k] += m;
    }
}
void lc_brush_axes(const LcSettings *p, double pressure, double *major, double *minor) {
    const double *v = p->v;
    double length = v[LC_BRUSH_LENGTH], force = unit(pressure);
    double deflection = fmin(.8 * length, force / v[LC_STIFFNESS] * pow(length / 16., 3));
    double splay = v[LC_SPLAY] * deflection / (.18 * length + deflection);
    *major = .5 * v[LC_BRUSH_WIDTH] * (.42 + .58 * sqrt(force)) * (1 + splay);
    *minor = .5 * v[LC_BRUSH_WIDTH] * (.42 + .58 * sqrt(force)) * (v[LC_ASPECT] + splay * .35);
}
static void rewet(LcSheet *s, LcWashCell *c, double fraction) {
    if (fraction <= 0)
        return;
    for (uint32_t n = c->top; n; n = s->layers[n - 1].older) {
        LcGlaze *layer = &s->layers[n - 1];
        double remaining = 0;
        for (int k = 0; k < 3; k++) {
            LcPigment *p = &layer->pigment[k];
            if (p->mass <= 0)
                continue;
            float m = (float)(fmin(p->loose, p->mass) * fraction);
            LcPigment lifted = {0};
            add_pigment(&lifted, *p, m / p->mass);
            lifted.mass = m;
            lifted.loose = m;
            add_pigment(&c->mobile[k], lifted, 1);
            add_pigment(p, lifted, -1);
            normalize(p);
            remaining += p->mass;
        }
        if (remaining > 1e-10)
            break;
    }
}
static double contact(double x, double y, double cs, double sn, double a, double b) {
    double u = (x * cs + y * sn) / a, v = (y * cs - x * sn) / b;
    return fmax(0., 1 - u * u - v * v);
}
bool lc_water_drop(LcSheet *s, double x, double y, double volume) {
    double cell = s->width_mm / s->w;
    if (!isfinite(x) || !isfinite(y) || !isfinite(volume) || volume <= 0 || volume > 60 || x < 0 ||
        y < 0 || x >= s->width_mm || y >= cell * s->h ||
        (s->settings.medium != LC_ACRYLIC && !lc_enable_wash(s)))
        return false;
    double radius = fmax(.76 * cell, cbrt(3 * volume / (2 * 3.141592653589793)));
    int x0 = (int)fmax(0, floor((x - radius) / cell)), x1 = (int)fmin(s->w, ceil((x + radius) / cell));
    int y0 = (int)fmax(0, floor((y - radius) / cell)), y1 = (int)fmin(s->h, ceil((y + radius) / cell));
    double sum = 0;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++)
            sum += contact((i + .5) * cell - x, (j + .5) * cell - y, 1, 0, radius, radius);
    if (sum <= 0)
        return false;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) {
            double dw =
                volume * contact((i + .5) * cell - x, (j + .5) * cell - y, 1, 0, radius, radius) / sum;
            if (dw <= 0)
                continue;
            int n = j * s->w + i;
            if (lc_acrylic_water(s, n, dw))
                continue;
            LcCell *c = &s->cells[n];
            double water = c->surface + c->pore;
            c->activity = (float)((water * c->activity + dw) / (water + dw));
            c->fluidity = (float)((water * c->fluidity + 3.8 * dw) / (water + dw));
            c->surface += (float)dw;
            if (s->wash)
                rewet(s, &s->wash[n], -expm1(-dw / (cell * cell * .035)));
            lc_include(&s->active, i, j);
            lc_include(&s->dirty, i, j);
        }
    s->max_fluidity = fmax(s->max_fluidity, 3.8);
    s->ledger.introduced += volume;
    return true;
}
double lc_brush_mark(LcSheet *s, double x, double y, double force, double tilt, double dt,
                     double speed) {
    return lc_sweep(s, x, y, force, tilt, dt, speed, 0, 0);
}
static double bundle_weight(double x, double y, double cs, double sn, double a, double b,
                            double pitch) {
    double w = contact(x, y, cs, sn, a, b);
    return pitch > 0 ? w * (.72 + .28 * cos(6.283185307179586 * (x * cs + y * sn) / pitch)) : w;
}
double lc_sweep(LcSheet *s, double x, double y, double force, double tilt, double dt, double speed,
                double dx, double dy) {
    bool acrylic = s->settings.medium == LC_ACRYLIC, oil = s->settings.medium == LC_OIL;
    if (!acrylic && !oil && !lc_enable_wash(s))
        return 0;
    LcPaintTools *t = &s->tools;
    const double *v = s->settings.v;
    double cell = s->width_mm / s->w, area = cell * cell, a, b;
    lc_brush_axes(&s->settings, force, &a, &b);
    a = fmax(a, cell * .76);
    b = fmax(b, cell * .76);
    double angle = (v[LC_ANGLE] + tilt) * rad, cs = cos(angle), sn = sin(angle), extent = fmax(a, b);
    int x0 = (int)fmax(0, floor((x - extent) / cell)), x1 = (int)fmin(s->w, ceil((x + extent) / cell));
    int y0 = (int)fmax(0, floor((y - extent) / cell)), y1 = (int)fmin(s->h, ceil((y + extent) / cell));
    double pitch = oil ? fmax(2 * cell, v[LC_BRISTLE_PITCH]) : 0;
    double total = 0;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++)
            total += bundle_weight((i + .5) * cell - x, (j + .5) * cell - y, cs, sn, a, b, pitch);
    if (total <= 0)
        return 0;
    const LcAcrylicMix acrylic_load = s->film.brush;
    const LcOilMix oil_load = s->oil.brush;
    double original = oil       ? lc_oil_volume(&oil_load)
                      : acrylic ? lc_acrylic_volume(&acrylic_load)
                                : t->water;
    LcPigment load[3];
    memcpy(load, t->color, sizeof load);
    double rate = v[LC_RELEASE] * (.25 + .75 * unit(force) + fmax(0, speed) / 55.);
    if (acrylic && acrylic_load.polymer > 0)
        rate *= sqrt(20 * acrylic_load.polymer / acrylic_load.viscosity);
    if (oil && oil_load.binder > 0) {
        double shear = fmax(.1, speed / fmax(.1, b));
        double eta = (oil_load.yield / shear +
                      oil_load.consistency * pow(shear, oil_load.power / oil_load.binder - 1)) /
                     oil_load.binder;
        rate *= fmin(4., sqrt(15 / fmax(.2, eta)));
    }
    double give = original * (-expm1(-rate * dt)) * (t->mode == LC_LOAD_LIFT ? .14 : 1.);
    double uptake = 1 - exp(-dt * (.6 + fmax(0, speed) / 15.) * (t->mode == LC_LOAD_LIFT ? 9 : 1));
    double space = fmax(0, v[LC_BRUSH_CAP] - original + give);
    double mobility = 3.8 / v[LC_VISCOSITY];
    s->max_fluidity = fmax(s->max_fluidity, mobility);
    /* Visit the downstream end first so one contact displaces a parcel only once. */
    for (int row = 0; row < y1 - y0; row++)
        for (int col = 0; col < x1 - x0; col++) {
            int j = oil && dy > 0 ? y1 - 1 - row : y0 + row;
            int i = oil && dx > 0 ? x1 - 1 - col : x0 + col;
            double weight =
                bundle_weight((i + .5) * cell - x, (j + .5) * cell - y, cs, sn, a, b, pitch);
            if (weight <= 0)
                continue;
            int idx = j * s->w + i;
            if (oil) {
                int nx = i, ny = j;
                if (fabs(dx) >= fabs(dy))
                    nx += (dx > 0) - (dx < 0);
                else
                    ny += (dy > 0) - (dy < 0);
                if (nx < 0 || ny < 0 || nx >= s->w || ny >= s->h) {
                    nx = i;
                    ny = j;
                }
                double share = weight / total;
                double travel = speed * dt / cell;
                double drag = fmin(.45, v[LC_BRISTLE_DRAG] * unit(force) * weight * (-expm1(-travel)));
                lc_oil_contact(s, idx, ny * s->w + nx, &oil_load,
                               original > 0 ? give * share / original : 0, space * share,
                               uptake * weight, drag);
                continue;
            }
            if (acrylic) {
                double share = weight / total;
                lc_acrylic_contact(s, idx, &acrylic_load, original > 0 ? give * share / original : 0,
                                   space * share, uptake * weight);
                continue;
            }
            LcCell *c = &s->cells[idx];
            LcWashCell *wc = &s->wash[idx];
            double share = weight / total, dw = give * share, water = c->pore + c->surface;
            double take = fmin(space * share, c->surface * uptake * weight);
            rewet(s, wc, -expm1(-dw / (area * .035)));
            if (take > 0) {
                double f = take / c->surface;
                for (int k = 0; k < 3; k++)
                    move_pigment(&wc->mobile[k], &t->color[k], f);
                c->surface -= (float)take;
                t->water += take;
                water -= take;
            }
            if (dw) {
                c->fluidity = (float)((water * c->fluidity + dw * mobility) / (water + dw));
                c->activity = (float)((water * c->activity + dw * v[LC_ACTIVITY]) / (water + dw));
                c->surface += (float)dw;
                for (int k = 0; k < 3; k++) {
                    double fraction = dw / original;
                    add_pigment(&wc->mobile[k], load[k], fraction);
                }
            }
            if (dw || take) {
                lc_include(&s->active, i, j);
                lc_include(&s->dirty, i, j);
            }
        }
    if (acrylic)
        return give;
    if (original > 0)
        for (int k = 0; k < 3; k++) {
            add_pigment(&t->color[k], load[k], -give / original);
            normalize(&t->color[k]);
        }
    t->water = fmax(0, t->water - give);
    return give;
}
static void disperse_face(LcSheet *s, int a, int b, double factor, double area) {
    double wa = s->cells[a].surface, wb = s->cells[b].surface;
    if (wa <= 0 || wb <= 0)
        return;
    const double wet = fmin(wa, wb), depth = wet / (area * .08);
    /* Backward Euler for this two-cell concentration exchange. It remains
       positive for a deep continuous film without substepping the whole sheet. */
    double v = factor * 4 * fmin(2., depth * depth) * wet;
    double vol = v / (1 + v * (1 / wa + 1 / wb)), fa = vol / wa, fb = vol / wb;
    for (int k = 0; k < 3; k++) {
        LcPigment *p = &s->wash[a].mobile[k], *q = &s->wash[b].mobile[k];
        if (!(p->mass || q->mass) || (wa == wb && !memcmp(p, q, sizeof *p)))
            continue;
        LcPigment delta = {0};
        add_pigment(&delta, *p, fa);
        add_pigment(&delta, *q, -fb);
        add_pigment(p, delta, -1);
        add_pigment(q, delta, 1);
    }
}
void lc_wash_disperse(LcSheet *s, LcRect r, double fx, double fy, double area) {
    int d = (s->tick & 1) ? 1 : -1;
    int ystart = d == 1 ? r.y0 : r.y1 - 1, xstart = d == 1 ? r.x0 : r.x1 - 1;
    for (int y = ystart; y >= r.y0 && y < r.y1; y += d)
        for (int x = xstart; x >= r.x0 && x < r.x1; x += d) {
            int i = y * s->w + x;
            if (!s->cells[i].surface)
                continue;
            if (x + d >= r.x0 && x + d < r.x1)
                disperse_face(s, i, i + d, fx, area);
            if (y + d >= r.y0 && y + d < r.y1)
                disperse_face(s, i, i + d * s->w, fy, area);
        }
}
void lc_wash_flow(LcSheet *s, int at, int to, int source, double fraction) {
    const LcWashCell *c = &s->wash[source];
    LcWashFlux *a = &s->wash_flux[at], *b = &s->wash_flux[to];
    for (int k = 0; k < 3; k++)
        if (c->mobile[k].mass > 0) {
            add_pigment(&a->color[k], c->mobile[k], -fraction);
            add_pigment(&b->color[k], c->mobile[k], fraction);
        }
    if (c->moving.mass > 0) {
        add_flakes(&a->flakes, c->moving, -fraction);
        add_flakes(&b->flakes, c->moving, fraction);
    }
}
void lc_wash_step(LcSheet *s, int i, double fresh, double area, double dt) {
    LcWashCell *c = &s->wash[i];
    LcWashFlux *f = &s->wash_flux[i];
    double water = s->cells[i].surface;
    /* A continuous film can start a new glaze. Residual flux at an evaporating
       edge finishes the existing coat, even if a few particles arrive later. */
    bool wet_film = water > area * .0001, dry_film = water <= area * .000001;
    rewet(s, c, -expm1(-fresh / (area * .08)));
    for (int k = 0; k < 3; k++) {
        LcPigment *p = &c->mobile[k];
        if (!p->mass && !f->color[k].mass)
            continue;
        add_pigment(p, f->color[k], 1);
        normalize(p);
        if (p->mass <= 0) {
            *p = (LcPigment){0};
            continue;
        }
        if (c->paper_revision != s->paper_revision) {
            c->relief = (float)lc_relief(s, i % s->w, i / s->w);
            c->paper_revision = s->paper_revision;
        }
        double valley = (1 - c->relief) * s->settings.v[LC_TOOTH];
        double rate = .09 + 1.6 * valley * unit(p->grain / p->mass);
        double settled = dry_film ? 1 : -expm1(-rate * dt);
        if (!c->top || (!c->open && wet_film)) {
            if (!lc_push_glaze(s, &c->top))
                continue;
            c->open = wet_film;
        }
        move_pigment(p, &s->layers[c->top - 1].pigment[k], settled);
    }
    if (dry_film)
        c->open = false;
    add_flakes(&c->moving, f->flakes, 1);
    if (c->moving.mass > 0) {
        double rate = c->moving.rate / c->moving.mass;
        double settled = water < 1e-9 ? 1 : -expm1(-rate * dt);
        LcFlakes before = c->moving;
        add_flakes(&c->flakes, before, settled);
        add_flakes(&c->moving, before, -settled);
    } else
        c->moving = (LcFlakes){0};
    *f = (LcWashFlux){0};
}
void lc_wash_totals(const LcSheet *s, LcBalance *b) {
    const LcPaintTools *t = &s->tools;
    b->water += t->water;
    b->flakes = t->flake_cartridge + t->flake_feed + t->flake_retained + t->flake_waste;
    for (int k = 0; k < 3; k++)
        b->pigment[k] = t->color[k].mass + t->waste[k];
    if (!s->wash)
        return;
    for (int i = 0; i < s->w * s->h; i++) {
        const LcWashCell *c = &s->wash[i];
        b->flakes += c->moving.mass + c->flakes.mass;
        for (int k = 0; k < 3; k++)
            b->pigment[k] += c->mobile[k].mass;
    }
    for (uint32_t i = 0; i < s->layer_count; i++)
        for (int k = 0; k < 3; k++)
            b->pigment[k] += s->layers[i].pigment[k].mass;
}
/* Finite Kubelka-Munk layers. One reference coat is an estimated 2 ug/mm2.
   Compose from the surface down, retaining reflectance from both sides of the stack. */
void lc_optical_layer(const LcPigment *p, double area, double front[3], double back[3],
                      double through[3]) {
    if (p->mass <= 0)
        return;
    for (int ch = 0; ch < 3; ch++) {
        double k = p->absorption[ch] / (2 * area), s = p->scattering[ch] / (2 * area);
        double r = 0, t;
        if (s <= 0)
            t = exp(-k);
        else if (k <= 0) {
            r = s / (1 + s);
            t = 1 / (1 + s);
        } else {
            double b = sqrt(k * (k + 2 * s)), decay = exp(-b);
            double rinf = s / (s + k + b), e2 = decay * decay, den = 1 - rinf * rinf * e2;
            r = rinf * (1 - e2) / den;
            t = decay * (1 - rinf * rinf) / den;
        }
        double join = fmax(1e-15, 1 - back[ch] * r);
        front[ch] += through[ch] * through[ch] * r / join;
        through[ch] *= t / join;
        back[ch] = r + t * t * back[ch] / join;
    }
}
void lc_wash_color(const LcSheet *s, int i, double area, double rgb[3]) {
    const LcWashCell *c = &s->wash[i];
    double front[3] = {0}, back[3] = {0}, through[3] = {1, 1, 1};
    uint32_t head = c->top;
    LcPigment mix = {0};
    for (int k = 0; k < 3; k++) {
        if (c->mobile[k].mass)
            add_pigment(&mix, c->mobile[k], 1);
        if (c->open && head && s->layers[head - 1].pigment[k].mass)
            add_pigment(&mix, s->layers[head - 1].pigment[k], 1);
    }
    lc_optical_layer(&mix, area, front, back, through);
    if (c->open && head)
        head = s->layers[head - 1].older;
    for (; head; head = s->layers[head - 1].older) {
        const LcGlaze *l = &s->layers[head - 1];
        mix = (LcPigment){0};
        for (int k = 0; k < 3; k++)
            if (l->pigment[k].mass)
                add_pigment(&mix, l->pigment[k], 1);
        lc_optical_layer(&mix, area, front, back, through);
    }
    for (int k = 0; k < 3; k++)
        rgb[k] = front[k] + through[k] * through[k] * rgb[k] / fmax(1e-15, 1 - back[k] * rgb[k]);
}
void lc_flake_pixel(const LcSheet *s, int i, unsigned char out[4]) {
    memset(out, 0, 4);
    if (!s->wash || s->wash[i].flakes.mass <= 0)
        return;
    const LcFlakes *f = &s->wash[i].flakes;
    double cell = s->width_mm / s->w;
    double mass = f->mass, width = f->size / mass, spread = f->spread / mass;
    uint32_t n = hash((uint32_t)i ^ s->seed);
    double jitter = ((n >> 16) / 65535. - .5) * spread;
    out[0] = (unsigned char)(n & 255);
    out[1] = (unsigned char)lrint(255 * unit((f->tilt / mass + jitter) / 90.));
    out[2] = (unsigned char)lrint(255 * unit(spread / 60.));
    double area_fraction = -expm1(-mass / (cell * cell * .85));
    double sparkle = .4 + .6 * unit((1 - (n & 65535u) / 65535.) * width / 15.);
    out[3] = (unsigned char)lrint(255 * unit(area_fraction * sparkle));
}
