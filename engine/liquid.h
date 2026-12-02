#ifndef LIQUID_H
#define LIQUID_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { LC_COLORS = 3, LC_HZ = 30, LC_NAME = 48, LC_MAX_DIM = 2048 };
typedef enum { LC_PEN, LC_WATERCOLOR, LC_ACRYLIC, LC_OIL, LC_MEDIA } LcMedium;
typedef enum { LC_NIB, LC_INK, LC_PAPER, LC_ROOM, LC_GROUPS } LcGroup;
typedef enum {
    LC_TIP,
    LC_ASPECT,
    LC_FLEX,
    LC_ANGLE,
    LC_FORCE,
    LC_FEED,
    LC_CARTRIDGE,
    LC_VISCOSITY,
    LC_TENSION,
    LC_CONCENTRATION,
    LC_STAIN,
    LC_UPTAKE,
    LC_WICK,
    LC_FIBRE,
    LC_CAPACITY,
    LC_TOOTH,
    LC_BACKING,
    LC_TEMP,
    LC_HUMIDITY,
    LC_PRESSURE,
    LC_SLOPE,
    LC_LAMP,
    LC_ELEVATION,
    LC_INTENSITY,
    LC_CAP_X,
    LC_CAP_Y,
    LC_CAP_HEIGHT,
    LC_DWELL,
    LC_LINE_LOAD,
    LC_BRIDGE_SPEED,
    LC_ACTIVITY,
    LC_BRUSH_WIDTH,
    LC_BRUSH_LENGTH,
    LC_STIFFNESS,
    LC_SPLAY,
    LC_BRUSH_CAP,
    LC_RELEASE,
    LC_LIFTABLE,
    LC_GRANULATION,
    LC_FLAKE_LOAD,
    LC_FLAKE_SIZE,
    LC_FLAKE_RATE,
    LC_FLAKE_TILT,
    LC_FLAKE_SPREAD,
    LC_KR,
    LC_KG,
    LC_KB,
    LC_SR,
    LC_SG,
    LC_SB,
    LC_DROP_VOLUME,
    LC_SOLIDS,
    LC_BINDER,
    LC_PAINT_VISC,
    LC_DRY_SCALE,
    LC_MFFT,
    LC_FORM_MIN,
    LC_FINISH,
    LC_GROUND_R,
    LC_GROUND_G,
    LC_GROUND_B,
    LC_OIL_BINDER,
    LC_OIL_SOLVENT,
    LC_OIL_YIELD,
    LC_OIL_CONSISTENCY,
    LC_OIL_POWER,
    LC_OIL_DAYS,
    LC_OXYGEN_GAIN,
    LC_SOLVENT_MIN,
    LC_BRISTLE_DRAG,
    LC_BRISTLE_PITCH,
    LC_WEAVE_MM,
    LC_ADVANCING,
    LC_RECEDING,
    LC_PARAMS
} LcParam;
typedef struct {
    const char *key, *label, *unit, *source;
    LcGroup group;
    double low, high, initial;
} LcParameter;
extern const LcParameter lc_parameters[LC_PARAMS];
typedef struct {
    double v[LC_PARAMS];
    uint32_t ink;
    LcMedium medium;
    bool has_relief;
    unsigned char relief[64];
    char ids[3][LC_NAME], pack[LC_NAME], name[LC_NAME];
} LcSettings;
typedef struct {
    int x0, y0, x1, y1;
} LcRect;
typedef struct {
    float surface, pore, mobile[LC_COLORS], bound[LC_COLORS];
    float fluidity, activity, binding[LC_COLORS];
    uint32_t order;
} LcCell;
typedef struct {
    float water, pore, color[LC_COLORS];
    float fluidity, activity, binding[LC_COLORS];
} LcFlux;
typedef struct {
    double cartridge, feed, pen_concentration;
    uint32_t pen_ink;
    double introduced, evaporated, backing, waste;
    double supplied[LC_COLORS], discarded[LC_COLORS];
} LcLedger;
/* Mass and the mass-weighted liftable and granulating fractions travel together. */
typedef struct {
    float mass, loose, grain, absorption[3], scattering[3];
} LcPigment;
typedef struct {
    float mass, size, rate, tilt, spread;
} LcFlakes;
typedef struct {
    LcPigment pigment[3];
    uint32_t older;
} LcGlaze;
typedef struct {
    LcPigment mobile[3];
    LcFlakes moving, flakes;
    uint32_t top;
    bool open;
    float relief;
    uint64_t paper_revision;
} LcWashCell;
typedef struct {
    LcPigment color[3];
    LcFlakes flakes;
} LcWashFlux;
typedef enum { LC_LOAD_PAINT, LC_LOAD_WATER, LC_LOAD_LIFT, LC_RINSE } LcBrushLoad;
typedef struct {
    LcPigment color[3];
    double water, supplied[3], waste[3];
    double flake_cartridge, flake_feed, flake_retained, flake_supplied, flake_waste;
    double pen_flake_size, pen_flake_rate, pen_flake_tilt, pen_flake_spread;
    LcBrushLoad mode;
} LcPaintTools;
/* Volumes in microlitres, pigment and optical moments in micrograms.
   Formulation moments travel with their dry polymer volume. */
typedef struct {
    double water, polymer, pigment[3], absorption[3], scattering[3];
    double viscosity, drying, mfft, formation, gloss;
} LcAcrylicMix;
typedef struct {
    LcAcrylicMix mix;
    double surface_water, ground_water, skin, core, age;
    uint32_t cell, older;
} LcAcrylicLayer;
typedef struct {
    uint32_t *top, count, capacity;
    LcAcrylicLayer *layers;
    LcAcrylicMix brush;
    double polymer_in, polymer_waste, pigment_in[3], pigment_waste[3];
} LcFilm;
/* Oil binder, solvent and pigment are volumes in uL. Oxygen is added mass in ug.
   Rheology and cure properties travel as binder-weighted moments. */
typedef struct {
    double binder, solvent, oxygen, pigment[3], absorption[3], scattering[3];
    double yield, consistency, power, days, oxygen_limit, solvent_rate;
} LcOilMix;
typedef struct {
    uint32_t cell, older;
    LcOilMix mix;
} LcOilCell;
typedef struct {
    uint32_t *index, count, capacity;
    LcOilCell *cells;
    LcOilMix brush, supply, waste;
    double evaporated, absorbed_oxygen, last_slope, last_weave;
    bool mobile;
} LcOils;
typedef struct {
    double x, y, radius, height, water, color[3], binding[3], activity, fluidity, tension, advance,
        recede;
} LcBead;
typedef struct {
    LcBead *items;
    unsigned count, capacity;
} LcBeads;
typedef struct {
    int w, h;
    double width_mm, max_fluidity;
    uint32_t seed;
    uint64_t tick;
    LcSettings settings;
    LcLedger ledger;
    LcCell *cells;
    LcFlux *flux;
    LcPaintTools tools;
    LcFilm film;
    LcOils oil;
    LcBeads beads;
    uint64_t paper_revision;
    uint32_t paper_seed;
    bool paper_has_tile;
    unsigned char paper_tile[64];
    LcWashCell *wash;
    LcWashFlux *wash_flux;
    LcGlaze *layers;
    uint32_t layer_count, layer_capacity;
    LcRect active, dirty;
    bool paused;
} LcSheet;
typedef struct {
    double water, color[LC_COLORS], surface, pore, pigment[3], flakes, polymer, acrylic_pigment[3];
    LcOilMix oil;
} LcBalance;
typedef struct {
    unsigned char *data;
    size_t size;
} LcBytes;
typedef struct {
    LcBytes undo[16], redo[16];
    int nu, nr;
} LcHistory;

void lc_defaults(LcSettings *s);
bool lc_set(LcSettings *s, int param, double value);
bool lc_valid_settings(const LcSettings *s);
int lc_param(const char *key);
bool lc_init(LcSheet *s, int w, int h, double width_mm);
void lc_destroy(LcSheet *s);
bool lc_bench_seed(LcSheet *sheet, int grid, bool full);
void lc_bench_stroke(LcSheet *sheet, int frame);
void lc_refill(LcSheet *s);
void lc_restore_bounds(LcSheet *s);
void lc_include(LcRect *r, int x, int y);
void lc_full_dirty(LcSheet *s);
bool lc_rect_empty(LcRect r);
double lc_evaporation(const LcSettings *s);
double lc_mark(LcSheet *s, double x_mm, double y_mm, double force, double tilt_deg, double seconds,
               double speed_mm_s);
void lc_line(LcSheet *s, double x0, double y0, double x1, double y1, double force, double tilt_deg,
             double seconds);
void lc_step(LcSheet *s);
void lc_advance_seconds(LcSheet *s, unsigned seconds);
double lc_air_flux(const LcSettings *s);
void lc_acrylic_step(LcSheet *s, double dt);
void lc_acrylic_load(LcSheet *s, LcBrushLoad mode);
double lc_acrylic_volume(const LcAcrylicMix *mix);
double lc_acrylic_mobility(const LcAcrylicLayer *l);
bool lc_acrylic_layer(LcSheet *s, uint32_t cell);
bool lc_acrylic_add(LcSheet *s, int cell, const LcAcrylicMix *mix, double fraction);
bool lc_acrylic_water(LcSheet *s, int cell, double volume);
void lc_acrylic_contact(LcSheet *s, int cell, const LcAcrylicMix *load, double give_fraction,
                        double space, double pickup);
void lc_acrylic_totals(const LcSheet *s, LcBalance *b);
void lc_acrylic_color(const LcSheet *s, int cell, double area, double rgb[3]);
void lc_acrylic_pixel(const LcSheet *s, int cell, unsigned char rgba[4]);
double lc_oil_volume(const LcOilMix *m);
double lc_oil_cure(const LcOilMix *m);
void lc_oil_mix(LcOilMix *dst, const LcOilMix *source, double fraction);
bool lc_oil_layer(LcSheet *s, int cell);
bool lc_oil_add(LcSheet *s, int cell, const LcOilMix *mix, double fraction);
void lc_oil_load(LcSheet *s, LcBrushLoad mode);
void lc_oil_contact(LcSheet *s, int cell, int neighbor, const LcOilMix *load, double give, double space,
                    double pickup, double drag);
void lc_oil_step(LcSheet *s, double dt);
void lc_oil_totals(const LcSheet *s, LcBalance *b);
void lc_oil_color(const LcSheet *s, int cell, double area, double rgb[3]);
double lc_sweep(LcSheet *s, double x, double y, double force, double tilt, double dt, double speed,
                double dx, double dy);
double lc_cap_height(double radius, double volume);
void lc_bead_shape(LcBead *b);
bool lc_bead_grow(LcSheet *s, double x, double y, double volume);
bool lc_bead_append(LcSheet *s, const LcBead *b);
void lc_bead_step(LcSheet *s, double dt);
double lc_bead_height(const LcBead *b, double x, double y);
double lc_surface_height(const LcSheet *s, double x, double y);
void lc_surface_pixel(const LcSheet *s, int cell, unsigned char rgba[4]);
void lc_optical_layer(const LcPigment *p, double area, double front[3], double back[3],
                      double through[3]);
bool lc_enable_wash(LcSheet *s);
void lc_load_brush(LcSheet *s, LcBrushLoad load);
bool lc_water_drop(LcSheet *s, double x, double y, double volume);
void lc_brush_axes(const LcSettings *p, double pressure, double *major, double *minor);
double lc_brush_mark(LcSheet *s, double x, double y, double force, double tilt, double dt,
                     double speed);
void lc_wash_disperse(LcSheet *s, LcRect bounds, double fx, double fy, double area);
void lc_wash_flow(LcSheet *s, int at, int to, int source, double fraction);
void lc_wash_step(LcSheet *s, int i, double fresh, double area, double dt);
void lc_wash_color(const LcSheet *s, int i, double area, double rgb[3]);
void lc_flake_pixel(const LcSheet *s, int i, unsigned char rgba[4]);
void lc_deposit_flakes(LcSheet *s, int i, double mass);
bool lc_push_glaze(LcSheet *s, uint32_t *head);
void lc_refresh_paper(LcSheet *s);
double lc_relief(const LcSheet *s, int x, int y);
void lc_wash_totals(const LcSheet *s, LcBalance *b);
LcBalance lc_balance(const LcSheet *s);
void lc_ink_sample(const LcSheet *s, int x, int y, double sample_x, double sample_y,
                   unsigned char rgba[4]);
void lc_ink_pixel(const LcSheet *s, int x, int y, unsigned char rgba[4]);
double lc_smudge_mass(const LcSheet *s);

bool lc_encode(const LcSheet *s, LcBytes *out);
bool lc_decode(LcSheet *s, const void *data, size_t size);
void lc_free_bytes(LcBytes *bytes);
void lc_commit_snapshot(LcHistory *h, LcBytes snapshot);
bool lc_checkpoint(LcHistory *h, const LcSheet *s);
bool lc_history_move(LcHistory *h, LcSheet *s, bool redo);
void lc_history_clear(LcHistory *h);
bool lc_save_file(const char *path, const void *data, size_t size);
bool lc_read_file(const char *path, size_t limit, LcBytes *out);
#endif
