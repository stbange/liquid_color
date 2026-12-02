#include "liquid.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define FIT "Fitted to studio reference cases"
#define EST "Estimated, uncertainty unknown"
#define MEAS "Published proxy, see bench"
const LcParameter lc_parameters[LC_PARAMS] = {
    {"tip", "Tip width", "mm", MEAS, LC_NIB, .08, 3, .48},
    {"aspect", "Tip aspect", "ratio", EST, LC_NIB, .10, 1, 1},
    {"flex", "Tine spread", "mm", EST, LC_NIB, 0, 2, 0},
    {"angle", "Nib rotation", "deg", EST, LC_NIB, -180, 180, 30},
    {"force", "Virtual pressure", "ratio", EST, LC_NIB, .02, 1, .5},
    {"feed", "Feed conductance", "uL/s", FIT, LC_NIB, .005, 3, .55},
    {"cartridge", "Cartridge volume", "uL", EST, LC_NIB, 1, 1500, 300},
    {"viscosity", "Viscosity", "mPa.s", MEAS, LC_INK, .5, 20, 3.8},
    {"tension", "Surface tension", "mN/m", MEAS, LC_INK, 20, 80, 63},
    {"concentration", "Colorant load", "g/L", EST, LC_INK, 1, 160, 40},
    {"stain", "Binding rate", "1/s", FIT, LC_INK, .02, 3, .23},
    {"uptake", "Paper uptake", "1/s", FIT, LC_PAPER, .005, .6, .027},
    {"wick", "Wicking", "mm2/s", FIT, LC_PAPER, .002, .25, .035},
    {"fibre", "Fibre anisotropy", "ratio", EST, LC_PAPER, .3, 2, 1.15},
    {"capacity", "Pore capacity", "uL/mm2", EST, LC_PAPER, .005, .25, .065},
    {"tooth", "Paper tooth", "ratio", EST, LC_PAPER, 0, 1, .35},
    {"backing", "Backing uptake", "1/s", EST, LC_PAPER, 0, 1, 0},
    {"temperature", "Air temperature", "C", EST, LC_ROOM, 5, 40, 20},
    {"humidity", "Relative humidity", "%", EST, LC_ROOM, 10, 95, 50},
    {"pressure", "Air pressure", "kPa", EST, LC_ROOM, 70, 110, 101.325},
    {"slope", "Board tilt", "deg", EST, LC_ROOM, -35, 35, 0},
    {"lamp", "Lamp azimuth", "deg", EST, LC_ROOM, -180, 180, -48},
    {"elevation", "Lamp elevation", "deg", EST, LC_ROOM, 12, 86, 48},
    {"intensity", "Lamp intensity", "ratio", EST, LC_ROOM, .2, 1.5, 1},
    {"capX", "Object position X", "% sheet", EST, LC_ROOM, -12, 112, 96},
    {"capY", "Object position Y", "% sheet", EST, LC_ROOM, -12, 112, 8},
    {"capHeight", "Object height", "mm", EST, LC_ROOM, 0, 24, 7},
    {"dwell", "Stationary flow", "uL/s", FIT, LC_NIB, .005, .5, .060},
    {"lineLoad", "Moving film load", "uL/mm", FIT, LC_NIB, .001, .1, .0117},
    {"bridgeSpeed", "Bridge speed scale", "mm/s", EST, LC_NIB, .1, 15, .8},
    {"activity", "Water activity", "ratio", FIT, LC_INK, .55, 1, 1},
    {"brushWidth", "Bundle diameter", "mm", MEAS, LC_NIB, .3, 18, 3},
    {"length", "Exposed bristles", "mm", MEAS, LC_NIB, 3, 50, 16},
    {"stiffness", "Bundle stiffness", "N/mm", EST, LC_NIB, .05, 2, .4},
    {"splay", "Maximum splay", "ratio", EST, LC_NIB, 0, 2, .65},
    {"brushCapacity", "Brush capacity", "uL", EST, LC_NIB, 1, 300, 35},
    {"release", "Brush transfer", "1/s", EST, LC_NIB, .05, 5, .8},
    {"liftable", "Liftable fraction", "ratio", EST, LC_INK, 0, 1, .65},
    {"granulation", "Granulating fraction", "ratio", EST, LC_INK, 0, 1, .35},
    {"flakes", "Flake concentration", "g/L", EST, LC_INK, 0, 15, 0},
    {"flakeSize", "Flake diameter", "um", EST, LC_INK, 3, 80, 20},
    {"settling", "Flake settling at 20 um", "1/s", EST, LC_INK, .001, 2, .12},
    {"flakeTilt", "Mean flake tilt", "deg", EST, LC_INK, 0, 60, 22},
    {"flakeSpread", "Orientation spread", "deg", EST, LC_INK, 2, 45, 12},
    {"absorbR", "Red absorption K", "1/coat", MEAS, LC_INK, 0, 20, 0},
    {"absorbG", "Green absorption K", "1/coat", MEAS, LC_INK, 0, 20, 0},
    {"absorbB", "Blue absorption K", "1/coat", MEAS, LC_INK, 0, 20, 0},
    {"scatterR", "Red scattering S", "1/coat", MEAS, LC_INK, 0, 20, 0},
    {"scatterG", "Green scattering S", "1/coat", MEAS, LC_INK, 0, 20, 0},
    {"scatterB", "Blue scattering S", "1/coat", MEAS, LC_INK, 0, 20, 0},
    {"dropVolume", "Water drop", "uL", EST, LC_NIB, .25, 60, 8},
    {"solids", "Wet paint solids", "vol/vol", EST, LC_INK, .25, .80, .50},
    {"binder", "Binder in dry solids", "vol/vol", EST, LC_INK, .35, .95, .76},
    {"paintViscosity", "Apparent viscosity", "Pa.s", MEAS, LC_INK, 1, 150, 20},
    {"dryScale", "Vapour transfer factor", "ratio", FIT, LC_INK, .015, 1, .32},
    {"filmTemperature", "Film formation threshold", "C", EST, LC_INK, 0, 25, 10},
    {"formationTime", "Coalescence time", "min", FIT, LC_INK, .2, 60, 11},
    {"finish", "Dry surface gloss", "ratio", EST, LC_INK, 0, 1, .34},
    {"groundR", "Ground red", "sRGB", EST, LC_PAPER, .8, 1, .977},
    {"groundG", "Ground green", "sRGB", EST, LC_PAPER, .8, 1, .963},
    {"groundB", "Ground blue", "sRGB", EST, LC_PAPER, .8, 1, .920},
    {"oilBinder", "Oil in solvent-free paint", "vol/vol", MEAS, LC_INK, .25, .95, .68},
    {"oilSolvent", "Added solvent", "vol/vol", EST, LC_INK, 0, .7, 0},
    {"oilYield", "Fresh yield stress", "Pa", MEAS, LC_INK, 0, 500, 10},
    {"oilConsistency", "Flow consistency", "Pa.s^n", EST, LC_INK, .5, 500, 12},
    {"oilPower", "Shear-thinning exponent", "ratio", EST, LC_INK, .25, 1, .6},
    {"oilDays", "Half uptake at 0.4 mm", "days", FIT, LC_INK, .25, 100, 22},
    {"oxygenGain", "Oxygen capacity / oil mass", "g/g", EST, LC_INK, .02, .4, .108},
    {"solventMinutes", "Solvent half-life at 0.4 mm", "min", EST, LC_INK, 1, 480, 45},
    {"bristleDrag", "Bristle drag", "ratio", EST, LC_NIB, 0, 1, .55},
    {"bristlePitch", "Bristle bundle spacing", "mm", EST, LC_NIB, .15, 3, .75},
    {"weaveHeight", "Weave relief", "mm", EST, LC_PAPER, 0, .35, 0},
    {"advancingAngle", "Advancing contact angle", "deg", EST, LC_PAPER, 0, 89, 0},
    {"recedingAngle", "Receding contact angle", "deg", EST, LC_PAPER, 1, 85, 25}};
static const double pi = 3.14159265358979323846;
static double clamp(double x, double lo, double hi) {
    return fmax(lo, fmin(hi, x));
}
static LcRect empty_rect(void) {
    return (LcRect){LC_MAX_DIM, LC_MAX_DIM, 0, 0};
}
bool lc_rect_empty(LcRect r) {
    return r.x1 <= r.x0 || r.y1 <= r.y0;
}
void lc_include(LcRect *r, int x, int y) {
    if (x < r->x0)
        r->x0 = x;
    if (x >= r->x1)
        r->x1 = x + 1;
    if (y < r->y0)
        r->y0 = y;
    if (y >= r->y1)
        r->y1 = y + 1;
}
void lc_full_dirty(LcSheet *s) {
    s->dirty = (LcRect){0, 0, s->w, s->h};
}
void lc_defaults(LcSettings *s) {
    memset(s, 0, sizeof *s);
    for (int i = 0; i < LC_PARAMS; i++)
        s->v[i] = lc_parameters[i].initial;
    strcpy(s->ids[0], "medium");
    strcpy(s->ids[1], "midnight");
    strcpy(s->ids[2], "vellum");
    strcpy(s->pack, "studio");
    strcpy(s->name, "My pen");
}
int lc_param(const char *key) {
    for (int i = 0; i < LC_PARAMS; i++)
        if (!strcmp(key, lc_parameters[i].key))
            return i;
    return -1;
}
bool lc_set(LcSettings *s, int i, double value) {
    if (i < 0 || i >= LC_PARAMS || !isfinite(value) || value < lc_parameters[i].low ||
        value > lc_parameters[i].high)
        return false;
    s->v[i] = value;
    return true;
}
bool lc_valid_settings(const LcSettings *s) {
    LcSettings copy = *s;
    for (int i = 0; i < LC_PARAMS; i++)
        if (!lc_set(&copy, i, s->v[i]))
            return false;
    return s->ink < LC_COLORS && s->medium >= LC_PEN && s->medium < LC_MEDIA;
}
bool lc_init(LcSheet *s, int w, int h, double width_mm) {
    if (w < 4 || h < 4 || w > LC_MAX_DIM || h > LC_MAX_DIM || !isfinite(width_mm) || width_mm < 10 ||
        width_mm > 1000)
        return false;
    *s = (LcSheet){0};
    s->w = w;
    s->h = h;
    s->width_mm = width_mm;
    s->max_fluidity = 1;
    s->seed = 731;
    s->cells = calloc((size_t)w * h, sizeof *s->cells);
    s->flux = calloc((size_t)w * h, sizeof *s->flux);
    if (!s->cells || !s->flux) {
        lc_destroy(s);
        return false;
    }
    lc_defaults(&s->settings);
    lc_refill(s);
    s->active = empty_rect();
    lc_full_dirty(s);
    return true;
}
void lc_destroy(LcSheet *s) {
    free(s->cells);
    free(s->flux);
    free(s->wash);
    free(s->wash_flux);
    free(s->layers);
    free(s->oil.index);
    free(s->oil.cells);
    free(s->beads.items);
    free(s->film.top);
    free(s->film.layers);
    *s = (LcSheet){0};
}
void lc_refill(LcSheet *s) {
    LcLedger *l = &s->ledger;
    double old = l->cartridge + l->feed;
    l->waste += old;
    l->discarded[l->pen_ink] += old * l->pen_concentration;
    double volume = s->settings.v[LC_CARTRIDGE];
    l->feed = fmin(.12, volume);
    l->cartridge = volume - l->feed;
    l->pen_concentration = s->settings.v[LC_CONCENTRATION];
    l->pen_ink = s->settings.ink;
    LcPaintTools *t = &s->tools;
    t->flake_waste += t->flake_cartridge + t->flake_feed + t->flake_retained;
    t->flake_retained = 0;
    t->flake_cartridge = l->cartridge * s->settings.v[LC_FLAKE_LOAD];
    t->flake_feed = l->feed * s->settings.v[LC_FLAKE_LOAD];
    t->flake_supplied += t->flake_cartridge + t->flake_feed;
    t->pen_flake_size = s->settings.v[LC_FLAKE_SIZE];
    t->pen_flake_rate = s->settings.v[LC_FLAKE_RATE] * pow(t->pen_flake_size / 20., 2);
    t->pen_flake_tilt = s->settings.v[LC_FLAKE_TILT];
    t->pen_flake_spread = s->settings.v[LC_FLAKE_SPREAD];
    l->introduced += volume;
    l->supplied[l->pen_ink] += volume * l->pen_concentration;
}
static void replenish(LcSheet *s, double dt) {
    LcLedger *l = &s->ledger;
    double rate = s->settings.v[LC_FEED] * 3.8 / s->settings.v[LC_VISCOSITY];
    double amount = fmin(l->cartridge, fmin(fmax(0, .12 - l->feed), dt * rate));
    LcPaintTools *t = &s->tools;
    if (t->flake_cartridge || t->flake_feed) {
        double transferred = l->cartridge > 0 ? t->flake_cartridge * amount / l->cartridge : 0;
        t->flake_cartridge -= transferred;
        t->flake_feed += transferred;
        double settle = -expm1(-dt * t->pen_flake_rate);
        t->flake_retained += (t->flake_cartridge + t->flake_feed) * settle;
        t->flake_cartridge *= 1 - settle;
        t->flake_feed *= 1 - settle;
    }
    l->cartridge -= amount;
    l->feed += amount;
}
double lc_air_flux(const LcSettings *s) {
    double t = s->v[LC_TEMP], kelvin = t + 273.15;
    double vapor_pa = 610.94 * exp(17.625 * t / (t + 243.04));
    double density = vapor_pa / (461.5 * kelvin);
    double diffusion = 2.5e-5 * pow(kelvin / 293.15, 1.81) * 101.325 / s->v[LC_PRESSURE];
    /* kg/(m2 s) and uL/(mm2 s) have the same numerical value for water. */
    return diffusion / .0012 * density;
}
double lc_evaporation(const LcSettings *s) {
    return lc_air_flux(s) * fmax(0, s->v[LC_ACTIVITY] - s->v[LC_HUMIDITY] / 100.);
}
static double weight(double dx, double dy, double cs, double sn, double a, double b) {
    double along = (cs * dx + sn * dy) / a, across = (-sn * dx + cs * dy) / b;
    return fmax(0., 1. - along * along - across * across);
}
double lc_mark(LcSheet *s, double x, double y, double force, double tilt, double dt, double speed) {
    if (!isfinite(x) || !isfinite(y) || !isfinite(force) || !isfinite(tilt) || !isfinite(dt) ||
        !isfinite(speed) || dt <= 0 || x < 0 || y < 0 || x >= s->width_mm ||
        y >= s->width_mm * s->h / s->w)
        return 0;
    if (s->settings.medium)
        return lc_brush_mark(s, x, y, force, tilt, dt, speed);
    const double *v = s->settings.v;
    double cell = s->width_mm / s->w;
    double radius = .5 * (v[LC_TIP] + v[LC_FLEX] * clamp(force, 0, 1));
    double spread =
        .055 * sqrt(v[LC_TENSION] / 63. * 3.8 / v[LC_VISCOSITY]) / sqrt(1. + fmax(0, speed) * .08);
    double a = radius + spread, b = radius * v[LC_ASPECT] + spread;
    double angle = (v[LC_ANGLE] + tilt) * pi / 180., cs = cos(angle), sn = sin(angle);
    /* Integrate a sub-cell contact with a compact reconstruction footprint. */
    a = fmax(a, cell * .76);
    b = fmax(b, cell * .76);
    int x0 = (int)fmax(0, floor((x - a) / cell) - 1), x1 = (int)fmin(s->w - 1, ceil((x + a) / cell));
    int y0 = (int)fmax(0, floor((y - a) / cell) - 1), y1 = (int)fmin(s->h - 1, ceil((y + a) / cell));
    double sum = 0;
    for (int j = y0; j <= y1; j++)
        for (int i = x0; i <= x1; i++)
            sum += weight((i + .5) * cell - x, (j + .5) * cell - y, cs, sn, a, b);
    /* Ink can enter along the wetted contact perimeter. Ramanujan's ellipse
       approximation reduces to the circular tip diameter at aspect one. */
    double aspect = v[LC_ASPECT];
    double perimeter = .5 * (3 * (1 + aspect) - sqrt((3 + aspect) * (1 + 3 * aspect)));
    double demand =
        (v[LC_DWELL] / (1 + fmax(0, speed) / v[LC_BRIDGE_SPEED]) + v[LC_LINE_LOAD] * fmax(0, speed)) *
        perimeter * v[LC_TIP] / .48 * (.6 + clamp(force, 0, 1)) *
        sqrt(v[LC_TENSION] / 63. * 3.8 / v[LC_VISCOSITY]);
    double amount = fmin(s->ledger.feed, demand * dt);
    if (sum <= 0 || amount <= 0)
        return 0;
    double flakes = s->tools.flake_feed * amount / s->ledger.feed;
    if (flakes > 0 && !lc_enable_wash(s))
        return 0;
    if (!flakes && v[LC_ADVANCING] > v[LC_RECEDING] && speed < .4 && lc_bead_grow(s, x, y, amount)) {
        s->ledger.feed -= amount;
        return amount;
    }
    s->tools.flake_feed -= flakes;
    s->ledger.feed -= amount;
    double fluidity = 3.8 / v[LC_VISCOSITY];
    s->max_fluidity = fmax(s->max_fluidity, fluidity);
    for (int j = y0; j <= y1; j++)
        for (int i = x0; i <= x1; i++) {
            double dw = amount * weight((i + .5) * cell - x, (j + .5) * cell - y, cs, sn, a, b) / sum;
            if (dw <= 0)
                continue;
            LcCell *c = &s->cells[j * s->w + i];
            unsigned k = s->ledger.pen_ink;
            double water = c->surface + c->pore, color = dw * s->ledger.pen_concentration;
            c->fluidity = (float)((water * c->fluidity + dw * fluidity) / (water + dw));
            c->activity = (float)((water * c->activity + dw * v[LC_ACTIVITY]) / (water + dw));
            c->binding[k] =
                (float)((c->mobile[k] * c->binding[k] + color * v[LC_STAIN]) / (c->mobile[k] + color));
            c->surface += (float)dw;
            c->mobile[k] += (float)color;
            if (flakes > 0)
                lc_deposit_flakes(s, j * s->w + i, flakes * dw / amount);
            unsigned old = c->order;
            unsigned other[2], n = 0;
            for (unsigned m = 0; m < 3; m++) {
                unsigned q = (old >> (2 * m)) & 3u;
                if (q != k && q < 3 && (!n || q != other[0]) && n < 2)
                    other[n++] = q;
            }
            for (unsigned q = 0; n < 2 && q < 3; q++)
                if (q != k && (!n || q != other[0]))
                    other[n++] = q;
            c->order = k | (other[0] << 2) | (other[1] << 4);
            lc_include(&s->active, i, j);
            lc_include(&s->dirty, i, j);
        }
    return amount;
}
void lc_line(LcSheet *s, double x0, double y0, double x1, double y1, double force, double tilt,
             double dt) {
    double distance = hypot(x1 - x0, y1 - y0);
    if (!isfinite(distance) || !isfinite(dt) || dt <= 0)
        return;
    double tip = s->settings.v[s->settings.medium ? LC_BRUSH_WIDTH : LC_TIP];
    double spacing = s->settings.medium
                         ? fmax(s->width_mm / s->w * .55, tip * .16)
                         : fmax(.025, fmin(s->width_mm / s->w * .55, s->settings.v[LC_TIP] * .35));
    int n = (int)clamp(ceil(distance / spacing), 1, 16384);
    for (int i = 1; i <= n; i++) {
        double t = (double)i / n;
        double x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t;
        if (s->settings.medium == LC_OIL && distance > 0 && x >= 0 && y >= 0 && x < s->width_mm &&
            y < s->width_mm * s->h / s->w && isfinite(force) && isfinite(tilt))
            lc_sweep(s, x, y, force, tilt, dt / n, distance / dt, (x1 - x0) / distance,
                     (y1 - y0) / distance);
        else
            lc_mark(s, x, y, force, tilt, dt / n, distance / dt);
    }
}
static void flow(LcSheet *s, int at, int to, double factor, double slope, double film) {
    LcCell *a = &s->cells[at], *b = &s->cells[to];
    if (a->surface == b->surface && a->pore == b->pore && (!slope || !a->surface))
        return;
    double coverage = fmin(1.0, fmax(a->surface, b->surface) / film);
    double mobility = fmin(.13, factor * (a->surface >= b->surface ? a->fluidity : b->fluidity));
    double q = (a->surface - b->surface) * mobility * coverage +
               slope * coverage * (slope > 0 ? a->surface : b->surface);
    double p = (a->pore - b->pore) *
               fmin(.13, factor * (a->pore >= b->pore ? a->fluidity : b->fluidity)) * .12;
    const LcCell *film_source = q >= 0 ? a : b, *pore_source = p >= 0 ? a : b;
    float fluidity = (float)(q * film_source->fluidity + p * pore_source->fluidity);
    float activity = (float)(q * film_source->activity + p * pore_source->activity);
    s->flux[at].fluidity -= fluidity;
    s->flux[to].fluidity += fluidity;
    s->flux[at].activity -= activity;
    s->flux[to].activity += activity;
    s->flux[at].pore -= (float)p;
    s->flux[to].pore += (float)p;
    if (q == 0)
        return;
    LcCell *src = q > 0 ? a : b;
    double fraction = q / fmax(1e-20, src->surface);
    if (s->wash)
        lc_wash_flow(s, at, to, q > 0 ? at : to, fraction);
    s->flux[at].water -= (float)q;
    s->flux[to].water += (float)q;
    for (int k = 0; k < LC_COLORS; k++) {
        float m = (float)(src->mobile[k] * fraction);
        float binding = m * src->binding[k];
        s->flux[at].binding[k] -= binding;
        s->flux[to].binding[k] += binding;
        s->flux[at].color[k] -= m;
        s->flux[to].color[k] += m;
    }
}
static void transport_step(LcSheet *s, double dt) {
    if (lc_rect_empty(s->active))
        return;
    const double *v = s->settings.v;
    double cell = s->width_mm / s->w, area = cell * cell;
    double wick = v[LC_WICK] * dt / area;
    double fx = wick * v[LC_FIBRE], fy = wick / v[LC_FIBRE];
    double gravity = .035 * dt * LC_HZ * sin(v[LC_SLOPE] * pi / 180.);
    /* An intermittent film has less connected free surface across a cell face. */
    double film = area * (.0005 + .0015 * v[LC_TOOTH]);
    double atmospheric = lc_air_flux(&s->settings) * area * dt, rh = v[LC_HUMIDITY] / 100.;
    LcRect r = s->active;
    if (r.x0 > 0)
        r.x0--;
    if (r.y0 > 0)
        r.y0--;
    if (r.x1 < s->w)
        r.x1++;
    if (r.y1 < s->h)
        r.y1++;
    if (s->wash && (s->tools.supplied[0] || s->tools.supplied[1] || s->tools.supplied[2]))
        lc_wash_disperse(s, r, fx, fy, area);
    for (int y = r.y0; y < r.y1; y++)
        for (int x = r.x0; x < r.x1; x++) {
            int i = y * s->w + x;
            if (x + 1 < r.x1)
                flow(s, i, i + 1, fx, gravity, film);
            if (y + 1 < r.y1)
                flow(s, i, i + s->w, fy, 0, film);
        }
    s->active = empty_rect();
    for (int y = r.y0; y < r.y1; y++)
        for (int x = r.x0; x < r.x1; x++) {
            int i = y * s->w + x;
            LcCell *c = &s->cells[i];
            LcFlux *f = &s->flux[i];
            if (c->surface == 0 && c->pore == 0 && f->water == 0 && f->pore == 0)
                continue;
            double surface = fmax(0, c->surface + f->water), pore = fmax(0, c->pore + f->pore);
            double oldwater = c->surface + c->pore, newwater = surface + pore;
            if (newwater > 0) {
                c->activity = (float)clamp((c->activity * oldwater + f->activity) / newwater, .55, 1);
                c->fluidity = (float)clamp((c->fluidity * oldwater + f->fluidity) / newwater, .19, 7.6);
            }
            double evap = atmospheric * fmax(0, c->activity - rh);
            double absorbed = fmin(fmax(0, v[LC_CAPACITY] * area - pore), surface * v[LC_UPTAKE] * dt);
            surface -= absorbed;
            pore += absorbed;
            double drain = pore * v[LC_BACKING] * dt;
            pore -= drain;
            s->ledger.backing += drain;
            double es = fmin(surface, evap), ep = fmin(pore, (evap - es) * .28);
            surface -= es;
            pore -= ep;
            s->ledger.evaporated += es + ep;
            c->surface = (float)surface;
            c->pore = (float)pore;
            for (int k = 0; k < LC_COLORS; k++) {
                if (!c->mobile[k] && !f->color[k])
                    continue;
                double m = fmax(0, c->mobile[k] + f->color[k]);
                if (m > 0)
                    c->binding[k] =
                        (float)clamp((c->mobile[k] * c->binding[k] + f->binding[k]) / m, .02, 3);
                double fraction = surface < 1e-9 ? 1.
                                                 : fmin(1., c->binding[k] * dt * (k == 1 ? 1.8 : 1) +
                                                                absorbed / (surface + absorbed));
                double bound = m * fraction;
                c->mobile[k] = (float)(m - bound);
                c->bound[k] += (float)bound;
            }
            if (s->wash)
                lc_wash_step(s, i, fmax(0, f->water), area, dt);
            *f = (LcFlux){0};
            if (c->surface > 0 || c->pore > 0)
                lc_include(&s->active, x, y);
            lc_include(&s->dirty, x, y);
        }
}
void lc_step(LcSheet *s) {
    double dt = 1. / LC_HZ;
    s->tick++;
    replenish(s, dt);
    if (s->beads.count)
        lc_bead_step(s, dt);
    if (s->oil.count && s->tick % LC_HZ == 0)
        lc_oil_step(s, 1);
    if (s->film.count)
        lc_acrylic_step(s, dt);
    if (s->wash)
        lc_refresh_paper(s);
    if (lc_rect_empty(s->active))
        return;
    const double *v = s->settings.v;
    double cell = s->width_mm / s->w;
    double diffusion = v[LC_WICK] * s->max_fluidity * fmax(v[LC_FIBRE], 1 / v[LC_FIBRE]);
    int substeps = (int)clamp(ceil(diffusion * dt / (.13 * cell * cell)), 1, 64);
    for (int i = 0; i < substeps; i++)
        transport_step(s, dt / substeps);
}
void lc_advance_seconds(LcSheet *s, unsigned seconds) {
    while (seconds && s->oil.count && !s->beads.count && !s->film.count && lc_rect_empty(s->active)) {
        unsigned n = s->oil.mobile || s->oil.last_slope != s->settings.v[LC_SLOPE] ||
                             s->oil.last_weave != s->settings.v[LC_WEAVE_MM]
                         ? 1
                         : (seconds < 300 ? seconds : 300);
        lc_oil_step(s, n);
        replenish(s, n);
        s->tick += (uint64_t)n * LC_HZ;
        seconds -= n;
    }
    for (unsigned i = 0; i < seconds; i++) {
        if (s->film.count && !s->beads.count && lc_rect_empty(s->active)) {
            if (s->oil.count)
                lc_oil_step(s, 1);
            lc_acrylic_step(s, 1.);
            replenish(s, 1.);
            s->tick += LC_HZ;
        } else {
            for (int tick = 0; tick < LC_HZ; tick++)
                lc_step(s);
        }
    }
}
void lc_restore_bounds(LcSheet *s) {
    s->active = empty_rect();
    lc_full_dirty(s);
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            LcCell *c = &s->cells[y * s->w + x];
            if (c->surface > 0 || c->pore > 0)
                lc_include(&s->active, x, y);
        }
}
LcBalance lc_balance(const LcSheet *s) {
    LcBalance b = {0};
    const LcLedger *l = &s->ledger;
    for (int i = 0; i < s->w * s->h; i++) {
        const LcCell *c = &s->cells[i];
        b.surface += c->surface;
        b.pore += c->pore;
        for (int k = 0; k < LC_COLORS; k++)
            b.color[k] += c->mobile[k] + c->bound[k];
    }
    b.water = b.surface + b.pore + l->cartridge + l->feed + l->evaporated + l->backing + l->waste;
    for (int k = 0; k < LC_COLORS; k++)
        b.color[k] += l->discarded[k];
    b.color[l->pen_ink] += (l->cartridge + l->feed) * l->pen_concentration;
    for (unsigned n = 0; n < s->beads.count; n++) {
        const LcBead *p = &s->beads.items[n];
        b.surface += p->water;
        b.water += p->water;
        for (int k = 0; k < 3; k++)
            b.color[k] += p->color[k];
    }
    lc_oil_totals(s, &b);
    lc_wash_totals(s, &b);
    lc_acrylic_totals(s, &b);
    return b;
}
double lc_smudge_mass(const LcSheet *s) {
    double total = 0;
    for (int i = 0; i < s->w * s->h; i++)
        for (int k = 0; k < LC_COLORS; k++)
            total += s->cells[i].mobile[k];
    return total;
}
void lc_ink_pixel(const LcSheet *s, int x, int y, unsigned char rgba[4]) {
    double cell = s->width_mm / s->w;
    lc_ink_sample(s, x, y, (x + .5) * cell, (y + .5) * cell, rgba);
}
void lc_ink_sample(const LcSheet *s, int x, int y, double sample_x, double sample_y,
                   unsigned char rgba[4]) {
    const LcCell *c = &s->cells[y * s->w + x];
    const LcWashCell *wash = s->wash ? &s->wash[y * s->w + x] : NULL;
    bool painted =
        wash && (wash->top || wash->mobile[0].mass || wash->mobile[1].mass || wash->mobile[2].mass);
    bool acrylic = s->film.top && s->film.top[y * s->w + x];
    uint32_t oil = s->oil.index ? s->oil.index[y * s->w + x] : 0;
    if (!painted && !acrylic && !oil && !s->beads.count && !c->surface && !c->pore && !c->bound[0] &&
        !c->bound[1] && !c->bound[2] && !c->mobile[0] && !c->mobile[1] && !c->mobile[2]) {
        rgba[0] = rgba[1] = rgba[2] = 255;
        rgba[3] = 0;
        return;
    }
    const double dye[3][3] = {{1.5, .83, .43}, {1.35, 1.38, 1.40}, {.13, .53, 1.90}};
    double density[3] = {0}, invarea = 1. / pow(s->width_mm / s->w, 2);
    for (int k = 0; k < 3; k++) {
        double m = (c->bound[k] + c->mobile[k]) * invarea;
        for (int j = 0; j < 3; j++)
            density[j] += m * dye[k][j];
    }
    double bead_height = 0;
    if (s->beads.count) {
        for (unsigned n = 0; n < s->beads.count; n++) {
            const LcBead *b = &s->beads.items[n];
            double h = lc_bead_height(b, sample_x, sample_y);
            bead_height += h;
            if (h > 0)
                for (int k = 0; k < 3; k++)
                    for (int j = 0; j < 3; j++)
                        density[j] += h * b->color[k] / b->water * dye[k][j];
        }
    }
    /* An opaque carbon deposit scatters weakly. A younger transparent glaze
       attenuates this returned light on its inward and outward paths. */
    double carbon = .037 * (1 - exp(-c->bound[1] * invarea));
    double above[3] = {0};
    for (int layer = 0; layer < 3 && carbon > 0; layer++) {
        unsigned k = (c->order >> (2 * layer)) & 3u;
        if (k == 1 || k >= 3)
            break;
        for (int j = 0; j < 3; j++)
            above[j] += c->bound[k] * invarea * dye[k][j];
    }
    double rgb[3];
    for (int j = 0; j < 3; j++)
        rgb[j] = fmin(1., exp(-density[j]) + carbon * exp(-2 * above[j]));
    if (painted || acrylic || oil) {
        const double *paper = &s->settings.v[LC_GROUND_R];
        for (int j = 0; j < 3; j++) {
            double signal = rgb[j] * paper[j];
            rgb[j] = signal <= .04045 ? signal / 12.92 : pow((signal + .055) / 1.055, 2.4);
        }
        if (painted)
            lc_wash_color(s, y * s->w + x, 1 / invarea, rgb);
        if (acrylic)
            lc_acrylic_color(s, y * s->w + x, 1 / invarea, rgb);
        if (oil)
            lc_oil_color(s, y * s->w + x, 1 / invarea, rgb);
        for (int j = 0; j < 3; j++)
            rgb[j] =
                (rgb[j] <= .0031308 ? 12.92 * rgb[j] : 1.055 * pow(rgb[j], 1. / 2.4) - .055) / paper[j];
    }
    for (int j = 0; j < 3; j++)
        rgba[j] = (unsigned char)lrint(255 * fmin(1., rgb[j]));
    rgba[3] = (unsigned char)lrint(
        255 * fmin(1., ((c->surface + .10 * c->pore) * invarea + bead_height) * 14));
}
