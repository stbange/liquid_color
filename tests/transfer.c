#include "liquid.h"
#include <stdio.h>
#include <string.h>
int main(int argc, char **argv) {
    if (argc != 3)
        return 1;
    LcSheet s = {0};
    LcBytes b = {0};
    bool ok = false;
    if (!strcmp(argv[1], "write") && lc_init(&s, 384, 256, 148)) {
        s.seed = 9182;
        s.settings.v[LC_TIP] = .72;
        lc_line(&s, 30, 30, 45, 33, .6, 0, .4);
        for (int i = 0; i < 73; i++)
            lc_step(&s);
        s.paused = true;
        ok = lc_encode(&s, &b) && lc_save_file(argv[2], b.data, b.size);
    } else if (!strcmp(argv[1], "verify") && lc_read_file(argv[2], 192u * 1024 * 1024, &b) &&
               lc_decode(&s, b.data, b.size)) {
        /* The native fixture occupies x=30..45; the browser adds a separate stroke to its right. */
        double right = 0;
        for (int y = 0; y < s.h; y++)
            for (int x = s.w / 2; x < s.w; x++)
                right += s.cells[y * s.w + x].mobile[0];
        ok = s.seed == 9182 && s.tick == 73 && s.paused && s.settings.v[LC_TIP] == .72 && right > .001;
    }
    lc_free_bytes(&b);
    lc_destroy(&s);
    if (!ok)
        fprintf(stderr, "Cross-target wet project check failed.\n");
    return ok ? 0 : 1;
}
