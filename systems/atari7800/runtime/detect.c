/* An Atari 7800 cartridge, from the file's bytes (core/detect.h): the A78
 * header, or whole 4 KB pages without one (weak: .a78 decides). */
#include "detect.h"
#include <string.h>

static int score(const uint8_t *d, size_t n) {
    if (n >= 128 && !memcmp(d + 1, "ATARI7800", 9)) return 100;
    return n && n % 4096 == 0 && n <= 4194304 ? 10 : 0;
}

const SystemDetector a78_detector = {"a78", "Atari 7800", ".a78", score};
