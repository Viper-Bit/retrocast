/* input_log_test [DIR]: recordings written and read back (core/input_log.h),
 * versions 2, 3 and 4 (the sticks), in DIR (default: the current one).
 * Exit 1 on a failure. */
#include "input_log.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static void round_trip(const char *path, int pads, int analog) {
    const InputFrame frames[2] = {{{PAD_A | PAD_LEFT, 0x0802, 0x0010, 0x0f00}, 0, {{-127, 127}, {5, -1}, {0, 0}, {-60, 99}}},
                                  {{0, PAD_START, 0, 0}, INPUT_RESET, {{0, 0}, {127, -127}, {1, 2}, {3, 4}}}};
    FILE *f = input_log_create(path, "a52", pads, analog);
    CHECK(f != NULL);
    if (!f) return;
    for (int i = 0; i < 2; i++) input_log_write(f, frames[i], pads, analog);
    fclose(f);
    InputLog log;
    CHECK(input_log_load(path, &log) == 0 && log.count == 2 && !strcmp(log.system, "a52"));
    for (int i = 0; i < 2 && log.frames; i++) {
        const int n = analog || pads > 2 ? 4 : 2;
        CHECK(log.frames[i].flags == frames[i].flags);
        for (int p = 0; p < 4; p++) {
            CHECK(log.frames[i].pad[p] == (p < n ? frames[i].pad[p] : 0));
            for (int a = 0; a < 2; a++) CHECK(log.frames[i].stick[p][a] == (analog ? frames[i].stick[p][a] : 0));
        }
    }
    input_log_free(&log);
    remove(path);
}

int main(int argc, char **argv) {
    char path[1024];
    snprintf(path, sizeof path, "%s/input_log_test.rcin", argc > 1 ? argv[1] : ".");
    round_trip(path, 2, 0);  /* version 2 */
    round_trip(path, 4, 0);  /* version 3 */
    round_trip(path, 2, 1);  /* version 4: four pads and their sticks */
    if (failures) return 1;
    puts("input_log: all checks passed");
    return 0;
}
