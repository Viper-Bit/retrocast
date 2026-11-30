/* settings_test [DIR]: settings_value and settings_set (settings.c), as the
 * window's menu uses them, on a file in DIR (default: the current one).
 * Exit 1 on a failure. */
#include "settings.h"

#include <stdio.h>
#include <string.h>

static const char SYS[] = "# region: auto, ntsc or pal\nregion = auto\nmode = mvs   # mvs or aes\n";

static int taken(const char *key, const char *value) { (void)key, (void)value; return 1; }

static int read_all(const char *path, char *text, size_t size) {
    FILE *f = fopen(path, "r");  /* text: CRLF on Windows */
    if (!f) return -1;
    size_t n = fread(text, 1, size - 1, f);
    text[n] = 0;
    return fclose(f);
}

int main(int argc, char **argv) {
    char path[1024], value[64], text[8192];
    snprintf(path, sizeof path, "%s/settings_test.ini", argc > 1 ? argv[1] : ".");
    remove(path);
    int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

    /* no file: the defaults, the frontend's and the system's */
    CHECK(settings_value(path, SYS, "scale", value, sizeof value) && !strcmp(value, "fit"));
    CHECK(settings_value(path, SYS, "region", value, sizeof value) && !strcmp(value, "auto"));
    CHECK(settings_value(path, SYS, "mode", value, sizeof value) && !strcmp(value, "mvs"));
    CHECK(!settings_value(path, SYS, "nothing", value, sizeof value));

    /* set without a file: written with the defaults, then the value */
    CHECK(settings_set(path, SYS, "region", "pal") == 0);
    CHECK(settings_value(path, SYS, "region", value, sizeof value) && !strcmp(value, "pal"));
    CHECK(read_all(path, text, sizeof text) == 0 && strstr(text, "# region: auto, ntsc or pal\nregion = pal\n"));
    CHECK(strstr(text, "scale = fit\n") != NULL);

    /* a comment after the value stays, with its spacing */
    CHECK(settings_set(path, SYS, "mode", "aes") == 0);
    CHECK(read_all(path, text, sizeof text) == 0 && strstr(text, "\nmode = aes   # mvs or aes\n"));

    /* a key the file lacks (an older file): added at the end */
    FILE *f = fopen(path, "w");
    if (f) fputs("# old\nscale = integer\n", f), fclose(f);
    CHECK(settings_set(path, SYS, "cpu_speed", "150") == 0);
    CHECK(read_all(path, text, sizeof text) == 0 && !strcmp(text, "# old\nscale = integer\ncpu_speed = 150\n"));
    CHECK(settings_value(path, SYS, "cpu_speed", value, sizeof value) && !strcmp(value, "150"));

    /* and settings_load still reads what was written */
    Settings s;
    settings_load(&s, path, SYS, taken);
    CHECK(s.scale == SCALE_INTEGER);

    remove(path);
    if (!failures) puts("settings: all checks passed");
    return failures != 0;
}
