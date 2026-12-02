#ifndef LC_CATALOG_H
#define LC_CATALOG_H
#include "liquid.h"
struct lua_State;
enum { LC_PRESETS = 16 };
typedef struct {
    char id[LC_NAME], label[LC_NAME];
    double v[LC_PARAMS];
    bool has[LC_PARAMS];
    uint32_t ink;
    LcMedium medium;
    bool extra, has_tile;
    unsigned char tile[64];
} LcPreset;
typedef struct {
    struct lua_State *lua;
    size_t allocated;
    int response;
    char id[LC_NAME];
    LcPreset presets[3][LC_PRESETS];
    int count[3];
} LcCatalog;
bool lc_catalog_load(LcCatalog **slot, const char *script, size_t size, char error[160]);
void lc_catalog_free(LcCatalog *pack);
bool lc_bench_oil(LcSheet *s, const LcCatalog *pack);
bool lc_bench_acrylic(LcSheet *s, const LcCatalog *pack);
bool lc_bench_watercolor(LcSheet *s, const LcCatalog *pack);
int lc_first_preset(const LcCatalog *pack, int group, LcMedium medium);
int lc_find_preset(const LcCatalog *pack, int group, const char *id);
bool lc_choose(const LcCatalog *pack, LcSettings *s, int group, int index);
double lc_response(LcCatalog *pack, double pressure, double tilt);
bool lc_preset_write(const LcSettings *s, LcBytes *out);
bool lc_preset_read(const LcCatalog *pack, LcSettings *dst, const void *data, size_t size,
                    char error[160]);
#endif
