#include "liquid.h"
#include <math.h>
#include <stdlib.h>

/* Effective dry pigment density in ug/uL. Binder quantities are dry volume in uL. */
static const double pigment_density = 3000.;
static double solids(const LcAcrylicMix *m) {
    return m->polymer + (m->pigment[0] + m->pigment[1] + m->pigment[2]) / pigment_density;
}
double lc_acrylic_volume(const LcAcrylicMix *m) {
    return m->water + solids(m);
}
static void add_mix(LcAcrylicMix *dst, const LcAcrylicMix *m, double f) {
    dst->water += f * m->water;
    dst->polymer += f * m->polymer;
    dst->viscosity += f * m->viscosity;
    dst->drying += f * m->drying;
    dst->mfft += f * m->mfft;
    dst->formation += f * m->formation;
    dst->gloss += f * m->gloss;
    for (int k = 0; k < 3; k++) {
        dst->pigment[k] += f * m->pigment[k];
        dst->absorption[k] += f * m->absorption[k];
        dst->scattering[k] += f * m->scattering[k];
    }
}
void lc_acrylic_load(LcSheet *s, LcBrushLoad mode) {
    LcFilm *f = &s->film;
    LcAcrylicMix *m = &f->brush;
    f->polymer_waste += m->polymer;
    s->ledger.waste += m->water;
    for (int k = 0; k < 3; k++)
        f->pigment_waste[k] += m->pigment[k];
    *m = (LcAcrylicMix){0};
    if (s->settings.medium != LC_ACRYLIC || mode == LC_RINSE)
        return;
    const double *v = s->settings.v;
    double volume = v[LC_BRUSH_CAP] * (mode == LC_LOAD_LIFT ? .20 : 1.);
    m->water = volume;
    if (mode == LC_LOAD_PAINT) {
        double solid = volume * v[LC_SOLIDS];
        unsigned channel = s->settings.ink;
        m->polymer = solid * v[LC_BINDER];
        m->water -= solid;
        double pigment = (solid - m->polymer) * pigment_density;
        m->pigment[channel] = pigment;
        for (int k = 0; k < 3; k++) {
            m->absorption[k] = pigment * v[LC_KR + k];
            m->scattering[k] = pigment * v[LC_SR + k];
        }
        m->viscosity = m->polymer * v[LC_PAINT_VISC];
        m->drying = m->polymer * v[LC_DRY_SCALE];
        m->mfft = m->polymer * v[LC_MFFT];
        m->formation = m->polymer * v[LC_FORM_MIN];
        m->gloss = m->polymer * v[LC_FINISH];
        f->polymer_in += m->polymer;
        f->pigment_in[channel] += pigment;
    }
    s->ledger.introduced += m->water;
}
bool lc_acrylic_layer(LcSheet *s, uint32_t cell) {
    LcFilm *f = &s->film;
    if (cell >= (uint32_t)(s->w * s->h) || f->count >= 2000000)
        return false;
    if (!f->top) {
        f->top = calloc((size_t)s->w * s->h, sizeof *f->top);
        if (!f->top)
            return false;
    }
    if (f->count == f->capacity) {
        uint32_t cap = f->capacity ? 2 * f->capacity : 128;
        LcAcrylicLayer *layers = realloc(f->layers, (size_t)cap * sizeof *layers);
        if (!layers)
            return false;
        f->layers = layers;
        f->capacity = cap;
    }
    f->layers[f->count] = (LcAcrylicLayer){.cell = cell, .older = f->top[cell]};
    f->top[cell] = ++f->count;
    return true;
}
static double surface_fraction(double dry_height) {
    return fmax(.05, fmin(.55, .060 / (.12 + dry_height)));
}
double lc_acrylic_mobility(const LcAcrylicLayer *l) {
    double solid = solids(&l->mix);
    if (!solid)
        return l->mix.water > 0 ? 1 : 0;
    double wet = fmin(1., l->mix.water / (.65 * solid));
    double viscosity = l->mix.polymer ? l->mix.viscosity / l->mix.polymer : 20.;
    return fmin(1., sqrt(20. / fmax(1., viscosity)) * wet) * (1 - l->skin) * (1 - l->skin) *
           (1 - l->core);
}
bool lc_acrylic_add(LcSheet *s, int i, const LcAcrylicMix *m, double fraction) {
    if (i < 0 || i >= s->w * s->h || !(fraction > 0) || !isfinite(fraction))
        return false;
    LcFilm *f = &s->film;
    uint32_t n = f->top ? f->top[i] : 0;
    if (!n || (m->polymer > 0 && f->layers[n - 1].skin >= .55)) {
        if (!lc_acrylic_layer(s, (uint32_t)i))
            return false;
        n = f->top[i];
    }
    LcAcrylicLayer *l = &f->layers[n - 1];
    double old = l->mix.polymer;
    add_mix(&l->mix, m, fraction);
    if (m->polymer > 0) {
        double retained = old / l->mix.polymer;
        l->skin *= retained;
        l->core *= retained;
        l->age *= retained;
    }
    double dx = s->width_mm / s->w;
    double share = m->polymer > 0 ? surface_fraction(solids(&l->mix) / (dx * dx)) : 1.;
    l->surface_water += fraction * m->water * share;
    lc_include(&s->dirty, i % s->w, i / s->w);
    return true;
}
bool lc_acrylic_water(LcSheet *s, int i, double volume) {
    if (i < 0 || i >= s->w * s->h || !isfinite(volume) || volume <= 0 || !s->film.top ||
        !s->film.top[i])
        return false;
    LcAcrylicLayer *l = &s->film.layers[s->film.top[i] - 1];
    l->mix.water += volume;
    l->surface_water += volume;
    lc_include(&s->dirty, i % s->w, i / s->w);
    return true;
}
void lc_acrylic_contact(LcSheet *s, int i, const LcAcrylicMix *load, double fraction, double space,
                        double uptake) {
    LcFilm *f = &s->film;
    uint32_t n = f->top ? f->top[i] : 0;
    if (n && space > 0 && uptake > 0) {
        LcAcrylicLayer *l = &f->layers[n - 1];
        double volume = lc_acrylic_volume(&l->mix);
        if (volume > 0) {
            double mobile = lc_acrylic_mobility(l);
            double take = fmin(space / volume, uptake * mobile);
            take = fmin(take, 1 - fmax(l->skin, l->core));
            LcAcrylicMix before = l->mix;
            add_mix(&f->brush, &before, take);
            add_mix(&l->mix, &before, -take);
            l->surface_water *= 1 - take;
            if (take < 1) {
                l->skin = fmin(1., l->skin / (1 - take));
                l->core = fmin(1., l->core / (1 - take));
            }
            double rinse =
                fmin(fmax(0., space - take * volume), l->surface_water * uptake * (1 - mobile));
            f->brush.water += rinse;
            l->mix.water -= rinse;
            l->surface_water -= rinse;
            if (take > 0 || rinse > 0)
                lc_include(&s->dirty, i % s->w, i / s->w);
        }
    }
    if (fraction > 0 && lc_acrylic_add(s, i, load, fraction))
        add_mix(&f->brush, load, -fraction);
}
static double packed(double solid, double water) {
    double phi = solid / fmax(solid + water, 1e-20);
    return fmax(0, fmin(1, (phi - .58) / .24));
}
static double form(double degree, double packing, double rate_dt) {
    return 1 - (1 - degree) * exp(-packing * rate_dt);
}
void lc_acrylic_step(LcSheet *s, double dt) {
    LcFilm *f = &s->film;
    double cell = s->width_mm / s->w, area = cell * cell;
    const double *v = s->settings.v;
    double demand = lc_air_flux(&s->settings) * (1 - v[LC_HUMIDITY] / 100.) * area * dt;
    for (uint32_t j = 0; j < f->count; j++) {
        uint32_t i = f->layers[j].cell;
        if (f->top[i] != j + 1)
            continue;
        double budget = demand, transmission = 1;
        for (uint32_t n = j + 1; n; n = f->layers[n - 1].older) {
            LcAcrylicLayer *l = &f->layers[n - 1];
            LcAcrylicMix *m = &l->mix;
            l->age += dt;
            double solid = solids(m), depth = solid / area;
            double share = surface_fraction(depth);
            double slow = 18 + 70 * pow((solid + m->water) / (area * .1524), 2);
            double exchange = -expm1(-dt / (slow * (1 + 12 * l->skin)));
            l->surface_water += (m->water * share - l->surface_water) * exchange;
            double permeability = m->polymer > 0 ? m->drying / m->polymer : 1.;
            double lost = fmin(l->surface_water,
                               budget * fmin(1., permeability * transmission) * (1 - .72 * l->skin));
            l->surface_water -= lost;
            m->water -= lost;
            s->ledger.evaporated += lost;
            budget -= lost;
            double inner = fmax(0, m->water - l->surface_water);
            if (!l->older) {
                double space = fmax(0, area * v[LC_CAPACITY] - s->cells[i].pore - l->ground_water);
                double absorbed =
                    fmin(space, inner * (-expm1(-dt * v[LC_UPTAKE] * (1 - l->core) * .025)));
                inner -= absorbed;
                m->water -= absorbed;
                l->ground_water += absorbed;
            }
            double old_skin = l->skin, old_core = l->core;
            if (m->polymer > 0 && v[LC_TEMP] >= m->mfft / m->polymer) {
                double rate =
                    dt * exp(.045 * (v[LC_TEMP] - 21)) / (60 * fmax(.2, m->formation / m->polymer));
                l->skin = form(l->skin, packed(solid * share, l->surface_water), rate);
                l->core = form(l->core, packed(solid * (1 - share), inner), rate);
            }
            transmission /= 1 + depth * (.1 + .9 * l->skin) / .022;
            if (!l->older && l->ground_water > 0) {
                double drain = l->ground_water * (-expm1(-dt * v[LC_BACKING]));
                double evap = fmin(l->ground_water - drain, .28 * transmission * budget);
                l->ground_water -= drain + evap;
                s->ledger.backing += drain;
                s->ledger.evaporated += evap;
            }
            if (lost || l->skin != old_skin || l->core != old_core)
                lc_include(&s->dirty, i % s->w, i / s->w);
        }
    }
}
void lc_acrylic_totals(const LcSheet *s, LcBalance *b) {
    const LcFilm *f = &s->film;
    b->polymer = f->polymer_waste + f->brush.polymer;
    b->water += f->brush.water;
    for (int k = 0; k < 3; k++)
        b->acrylic_pigment[k] = f->pigment_waste[k] + f->brush.pigment[k];
    for (uint32_t j = 0; j < f->count; j++) {
        const LcAcrylicLayer *l = &f->layers[j];
        b->water += l->mix.water + l->ground_water;
        b->polymer += l->mix.polymer;
        for (int k = 0; k < 3; k++)
            b->acrylic_pigment[k] += l->mix.pigment[k];
    }
}
void lc_acrylic_color(const LcSheet *s, int i, double area, double rgb[3]) {
    const LcFilm *f = &s->film;
    double front[3] = {0}, back[3] = {0}, through[3] = {1, 1, 1};
    for (uint32_t n = f->top[i]; n; n = f->layers[n - 1].older) {
        const LcAcrylicLayer *l = &f->layers[n - 1];
        const LcAcrylicMix *m = &l->mix;
        LcPigment p = {.mass = (float)m->polymer};
        double white = .3 * fmin(m->water, m->polymer) * (1 - l->skin);
        for (int k = 0; k < 3; k++) {
            p.absorption[k] = (float)(.25 * m->absorption[k]);
            p.scattering[k] = (float)(.25 * m->scattering[k] + white);
        }
        lc_optical_layer(&p, area, front, back, through);
    }
    for (int k = 0; k < 3; k++)
        rgb[k] = front[k] + through[k] * through[k] * rgb[k] / fmax(1e-15, 1 - back[k] * rgb[k]);
}
void lc_acrylic_pixel(const LcSheet *s, int i, unsigned char out[4]) {
    out[0] = out[1] = out[2] = out[3] = 0;
    if (!s->film.top || !s->film.top[i])
        return;
    double cell = s->width_mm / s->w, h = 0;
    const LcAcrylicLayer *top = &s->film.layers[s->film.top[i] - 1];
    for (uint32_t n = s->film.top[i]; n; n = s->film.layers[n - 1].older)
        h += lc_acrylic_volume(&s->film.layers[n - 1].mix) / (cell * cell);
    double wet = fmin(1., top->surface_water / (.008 * cell * cell));
    double dry = top->mix.polymer ? top->mix.gloss / top->mix.polymer : 0;
    out[0] = (unsigned char)lrint(255 * fmin(1., log1p(h * 1000) / log(2001.)));
    out[1] = (unsigned char)lrint(255 * fmin(1., dry + (.95 - dry) * wet));
    out[3] = (unsigned char)lrint(255 * fmin(1., h / .008));
}
