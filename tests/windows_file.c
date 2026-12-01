/* Check atomic replacement against Windows' real file-share rules. */
#include "liquid.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    const char *path = argv[1];
    if (!lc_save_file(path, "first", 5) || !lc_save_file(path, "second", 6))
        return 1;
    HANDLE lock = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (lock == INVALID_HANDLE_VALUE)
        return 1;
    bool replaced = lc_save_file(path, "third", 5);
    CloseHandle(lock);
    LcBytes content = {0};
    if (replaced || !lc_read_file(path, 6, &content) || content.size != 6 ||
        memcmp(content.data, "second", 6))
        return 1;
    lc_free_bytes(&content);
    if (!lc_save_file(path, "third", 5) || !lc_read_file(path, 5, &content))
        return 1;
    bool matches = content.size == 5 && !memcmp(content.data, "third", 5);
    lc_free_bytes(&content);
    remove(path);
    puts("Windows kept the old sheet while replacement was locked and saved after release.");
    return matches ? 0 : 1;
}
