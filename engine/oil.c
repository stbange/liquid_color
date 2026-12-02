#include "liquid.h"
#include <math.h>
#include <stdlib.h>

/* Solid pigment volumes and binder volumes are additive. Effective oil density is 930 ug/uL. */
double lc_oil_volume(const LcOilMix *m) {
    return m->binder + m->solvent + m->pigment[0] + m->pigment[1] + m->pigment[2];
}
double lc_oil_cure(const LcOilMix *m) {
    return m->oxygen_limit > 0 ? fmin(1., m->oxygen / m->oxygen_limit) : 0.;
}
/* Roundoff on the final bristle transfer can overshoot an empty constituent by a few ulps. */
void lc_oil_mix(LcOilMix *d, const LcOilMix *m, double f) {
    d->binder = fmax(0., d->binder + m->binder * f);
    d->solvent = fmax(0., d->solvent + m->solvent * f);
    d->oxygen = fmax(0., d->oxygen + m->oxygen * f);
    d->yield = fmax(0., d->yield + m->yield * f);
    d->consistency = fmax(0., d->consistency + m->consistency * f);
    d->power = fmax(0., d->power + m->power * f);
    d->days = fmax(0., d->days + m->days * f);
    d->oxygen_limit = fmax(0., d->oxygen_limit + m->oxygen_limit * f);
    d->solvent_rate = fmax(0., d->solvent_rate + m->solvent_rate * f);
    for (int k = 0; k < 3; k++) {
        d->pigment[k] = fmax(0., d->pigment[k] + m->pigment[k] * f);
        d->absorption[k] = fmax(0., d->absorption[k] + m->absorption[k] * f);
        d->scattering[k] = fmax(0., d->scattering[k] + m->scattering[k] * f);
    }
}
void lc_oil_load(LcSheet *s, LcBrushLoad mode) {
    LcOils *o = &s->oil;
    lc_oil_mix(&o->waste, &o->brush, 1);
    o->brush = (LcOilMix){0};
    if (s->settings.medium != LC_OIL || mode == LC_RINSE || mode == LC_LOAD_LIFT)
        return;
    const double *v = s->settings.v;
    LcOilMix *m = &o->brush;
    double vol = v[LC_BRUSH_CAP];
    m->solvent = vol * (mode == LC_LOAD_WATER ? 1 : v[LC_OIL_SOLVENT]);
    m->solvent_rate = m->solvent * .6931471805599453 / (60 * v[LC_SOLVENT_MIN]);
    m->binder = (vol - m->solvent) * v[LC_OIL_BINDER];
    double pigment = (vol - m->solvent) - m->binder;
    m->pigment[s->settings.ink] = pigment;
    for (int k = 0; k < 3; k++) {
        m->absorption[k] = pigment * v[LC_KR + k];
        m->scattering[k] = pigment * v[LC_SR + k];
    }
    m->yield = m->binder * v[LC_OIL_YIELD];
    m->consistency = m->binder * v[LC_OIL_CONSISTENCY];
    m->power = m->binder * v[LC_OIL_POWER];
    m->days = m->binder * v[LC_OIL_DAYS];
    m->oxygen_limit = m->binder * 930 * v[LC_OXYGEN_GAIN];
    lc_oil_mix(&o->supply, m, 1);
}
bool lc_oil_layer(LcSheet *s, int i) {
    if (i < 0 || i >= s->w * s->h || s->oil.count >= 1500000)
        return false;
    LcOils *o = &s->oil;
    if (!o->index) {
        o->index = calloc((size_t)s->w * s->h, sizeof *o->index);
        if (!o->index)
            return false;
    }
    if (o->count == o->capacity) {
        uint32_t cap = o->capacity ? 2 * o->capacity : 128;
        LcOilCell *cells = realloc(o->cells, (size_t)cap * sizeof *cells);
        if (!cells)
            return false;
        o->cells = cells;
        o->capacity = cap;
    }
    o->cells[o->count] = (LcOilCell){.cell = (uint32_t)i, .older = o->index[i]};
    o->index[i] = ++o->count;
    return true;
}
bool lc_oil_add(LcSheet *s, int i, const LcOilMix *m, double f) {
    if (i < 0 || i >= s->w * s->h || !(f > 0) || !isfinite(f))
        return false;
    LcOils *o = &s->oil;
    uint32_t top = o->index ? o->index[i] : 0;
    if ((!top || (m->binder > 0 && lc_oil_cure(&o->cells[top - 1].mix) >= .95)) && !lc_oil_layer(s, i))
        return false;
    lc_oil_mix(&o->cells[o->index[i] - 1].mix, m, f);
    o->mobile = true;
    lc_include(&s->dirty, i % s->w, i / s->w);
    return true;
}
void lc_oil_contact(LcSheet *s, int i, int next, const LcOilMix *load, double give, double space,
                    double uptake, double drag) {
    LcOils *o = &s->oil;
    uint32_t id = o->index ? o->index[i] : 0;
    if (id) {
        LcOilMix before = o->cells[id - 1].mix;
        double vol = lc_oil_volume(&before);
        if (vol > 1e-14) {
            double mobile = pow(1 - lc_oil_cure(&before), 2);
            double pick = fmin(fmax(0., space) / vol, uptake * mobile);
            double pushed = next != i ? fmin(1 - pick, drag * mobile) : 0;
            if (pushed > 0 && !lc_oil_add(s, next, &before, pushed))
                pushed = 0;
            lc_oil_mix(&o->brush, &before, pick);
            lc_oil_mix(&o->cells[id - 1].mix, &before, -(pushed + pick));
            if (pick + pushed > 0) {
                o->mobile = true;
                lc_include(&s->dirty, i % s->w, i / s->w);
            }
        }
    }
    if (give > 0 && lc_oil_add(s, i, load, give))
        lc_oil_mix(&o->brush, load, -give);
}
static double height(const LcSheet *s, int i, double area) {
    double h = 0;
    for (uint32_t n = s->oil.index[i]; n; n = s->oil.cells[n - 1].older)
        h += lc_oil_volume(&s->oil.cells[n - 1].mix) / area;
    return h;
}
/* Finite-volume thin-film flow. The Herschel–Bulkley law operates on basal shear in Pa.
   Sequential conservative face transfers are bounded by the flat free-surface equilibrium. */
static bool level(LcSheet *s, double dt, double dx, double grade) {
    LcOils *o = &s->oil;
    double area = dx * dx, weave = s->settings.v[LC_WEAVE_MM];
    uint32_t count = o->count;
    bool changed = false;
    for (uint32_t n = 0; n < count; n++) {
        int i = (int)o->cells[n].cell, x = i % s->w, y = i / s->w;
        if (o->index[i] != n + 1)
            continue;
        int neighbors[] = {x + 1 < s->w ? i + 1 : i, x > 0 ? i - 1 : i, y + 1 < s->h ? i + s->w : i,
                           y > 0 ? i - s->w : i};
        double base = weave ? weave * lc_relief(s, x, y) : 0;
        for (int k = 0; k < 4; k++) {
            int to = neighbors[k];
            if (to == i)
                continue;
            const LcOilMix *m = &o->cells[n].mix;
            double vol = lc_oil_volume(m);
            if (vol < 1e-10)
                break;
            double h = vol / area, drop = height(s, i, area) - height(s, to, area) + base +
                                          (to % s->w - x) * dx * grade;
            if (weave)
                drop -= weave * lc_relief(s, to % s->w, to / s->w);
            if (drop <= 0)
                continue;
            double dilute = 1 - m->solvent / vol;
            double body = m->binder > 1e-14 ? dilute * dilute : 0;
            double cure = lc_oil_cure(m);
            double threshold = body > 0 ? body * m->yield / m->binder + 350 * cure : 0;
            double stress = 13.5 * h * drop / dx;
            if (stress <= threshold || cure > .995)
                continue;
            double consistency = body > 0 ? fmax(.01, body * m->consistency / m->binder) : .01;
            double exponent = body > 0 ? m->power / m->binder : 1;
            double shear = pow((stress - threshold) / consistency, 1. / fmax(.25, exponent));
            double f = fmin(.24, drop / (2 * h)) * (-expm1(-dt * shear * h / dx));
            if (f * vol < 1e-10)
                continue;
            LcOilMix parcel = *m;
            if (lc_oil_add(s, to, &parcel, f)) {
                lc_oil_mix(&o->cells[n].mix, &parcel, -f);
                lc_include(&s->dirty, x, y);
                changed = true;
            }
        }
    }
    return changed;
}
void lc_oil_step(LcSheet *s, double dt) {
    LcOils *o = &s->oil;
    const double *v = s->settings.v;
    double dx = s->width_mm / s->w;
    double thermal = exp(.045 * (v[LC_TEMP] - 20)), pressure = v[LC_PRESSURE] / 101.325;
    for (uint32_t top = 0; top < o->count; top++) {
        if (o->index[o->cells[top].cell] != top + 1)
            continue;
        double cover = 0;
        for (uint32_t id = top + 1; id; id = o->cells[id - 1].older) {
            uint32_t n = id - 1;
            LcOilMix *m = &o->cells[n].mix;
            double h = lc_oil_volume(m) / (dx * dx), exposure = .8 / (.4 + h + 2 * cover);
            cover += h;
            double loss = 0, gain = 0;
            if (m->solvent > 0) {
                double fraction =
                    -expm1(-dt * m->solvent_rate / m->solvent * exposure * thermal / pressure);
                loss = m->solvent * fraction;
                m->solvent -= loss;
                m->solvent_rate *= 1 - fraction;
                o->evaporated += loss;
            }
            if (m->binder > 0 && m->oxygen < m->oxygen_limit && m->days > 0) {
                /* The ultramarine gravimetric trace has an induction period. Integrate its
                   normalized sigmoid exactly at constant exposure, including the first time step. */
                const double seed = 2.7894680928689246e-10; /* exp(-22) */
                double alpha = lc_oil_cure(m);
                double growth = expm1(fmin(500., 22 * dt * pressure * thermal * exposure * m->binder /
                                                     (86400 * m->days)));
                double rise = (alpha + seed) * growth;
                gain = (m->oxygen_limit - m->oxygen) * rise / (1 + seed + rise);
                m->oxygen += gain;
                o->absorbed_oxygen += gain;
            }
            if (loss > 1e-10 || gain > 1e-8)
                lc_include(&s->dirty, o->cells[n].cell % s->w, o->cells[n].cell / s->w);
        }
    }
    if (o->mobile || o->last_slope != v[LC_SLOPE] || o->last_weave != v[LC_WEAVE_MM]) {
        o->mobile = level(s, dt, dx, tan(v[LC_SLOPE] * .017453292519943295));
        o->last_slope = v[LC_SLOPE];
        o->last_weave = v[LC_WEAVE_MM];
    }
}
void lc_oil_totals(const LcSheet *s, LcBalance *b) {
    b->oil = s->oil.brush;
    lc_oil_mix(&b->oil, &s->oil.waste, 1);
    for (uint32_t i = 0; i < s->oil.count; i++)
        lc_oil_mix(&b->oil, &s->oil.cells[i].mix, 1);
    b->oil.solvent += s->oil.evaporated;
}
void lc_oil_color(const LcSheet *s, int cell, double area, double rgb[3]) {
    double front[3] = {0}, back[3] = {0}, through[3] = {1, 1, 1};
    for (uint32_t id = s->oil.index[cell]; id; id = s->oil.cells[id - 1].older) {
        const LcOilMix *m = &s->oil.cells[id - 1].mix;
        LcPigment p = {.mass = (float)m->binder};
        for (int k = 0; k < 3; k++) {
            p.absorption[k] = (float)(180 * m->absorption[k]);
            p.scattering[k] = (float)(180 * m->scattering[k]);
        }
        lc_optical_layer(&p, area, front, back, through);
    }
    for (int k = 0; k < 3; k++)
        rgb[k] = front[k] + through[k] * through[k] * rgb[k] / fmax(1e-15, 1 - back[k] * rgb[k]);
}
