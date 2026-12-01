#include "state_file.h"

#include "zip.h"  /* zip_crc32 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef struct {
    char magic[8];
    uint32_t size, game, crc;
} Header;

int state_file_save(const char *path, const char *magic, uint32_t game, const void *data, size_t size) {
    size_t length = strlen(path) + 32;
    char *temp = malloc(length);
    if (!temp) return -1;
    Header h = {{0}, (uint32_t)size, game, zip_crc32(data, size)};
    memcpy(h.magic, magic, sizeof h.magic);
#ifdef _WIN32
    unsigned long pid = GetCurrentProcessId();
#else
    unsigned long pid = (unsigned long)getpid();
#endif
    snprintf(temp, length, "%s.%lu.tmp", path, pid);
    FILE *f = fopen(temp, "wb");
    int bad = !f;
    if (f) {
        bad = fwrite(&h, sizeof h, 1, f) != 1 || fwrite(data, size, 1, f) != 1;
        bad |= fclose(f) != 0;
#ifdef _WIN32
        if (!bad) bad = !MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING);
#else
        if (!bad) bad = rename(temp, path) != 0;
#endif
        if (bad) remove(temp);
    }
    free(temp);
    return bad ? -1 : 0;
}

int state_file_load(const char *path, const char *magic, uint32_t game, void *data, size_t size,
                    char *err, size_t errlen) {
    FILE *f = fopen(path, "rb");
    Header h;
    const char *why = NULL;
    if (!f) why = "no state file";
    else if (fread(&h, sizeof h, 1, f) != 1 || memcmp(h.magic, magic, sizeof h.magic)) why = "not a state of this system";
    else if (h.game != game) why = "a state of another game";
    else if (h.size != size) why = "a state of another version";
    else if (fread(data, size, 1, f) != 1 || fgetc(f) != EOF || h.crc != zip_crc32(data, size)) why = "damaged";
    if (f) fclose(f);
    if (why) snprintf(err, errlen, "%s", why);
    return why ? -1 : 0;
}
