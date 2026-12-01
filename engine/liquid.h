#ifndef LIQUID_H
#define LIQUID_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { LC_COLORS = 3, LC_HZ = 30, LC_NAME = 48, LC_MAX_DIM = 2048 };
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
typedef struct {
    int w, h;
    double width_mm, max_fluidity;
    uint32_t seed;
    uint64_t tick;
    LcSettings settings;
    LcLedger ledger;
    LcCell *cells;
    LcFlux *flux;
    LcRect active, dirty;
    bool paused;
} LcSheet;
typedef struct {
    double water, color[LC_COLORS], surface, pore;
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
void lc_full_dirty(LcSheet *s);
bool lc_rect_empty(LcRect r);
double lc_evaporation(const LcSettings *s);
double lc_mark(LcSheet *s, double x_mm, double y_mm, double force, double tilt_deg, double seconds,
               double speed_mm_s);
void lc_line(LcSheet *s, double x0, double y0, double x1, double y1, double force, double tilt_deg,
             double seconds);
void lc_step(LcSheet *s);
LcBalance lc_balance(const LcSheet *s);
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
