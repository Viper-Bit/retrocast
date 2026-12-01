#ifndef ATARI7800_MARIA_H
#define ATARI7800_MARIA_H
#include <stdint.h>
enum { A78_WIDTH = 320, A78_HEIGHT = 292 /* PAL; NTSC draws the first A78_NTSC_LINES */, A78_NTSC_LINES = 242 };
typedef struct {
    uint8_t regs[32];
    uint8_t pixels[A78_WIDTH * A78_HEIGHT];
    uint8_t buffer[160];
    uint16_t zone, list;
    int offset;
    uint8_t flags, write_mode;
} A78Maria;
typedef uint8_t (*A78DmaRead)(void *, uint16_t);
unsigned a78_maria_line(A78Maria *m, A78DmaRead read, void *ctx, unsigned y,
                        int *nmi);
#endif
