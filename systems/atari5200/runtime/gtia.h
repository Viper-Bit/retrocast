#ifndef ATARI5200_GTIA_H
#define ATARI5200_GTIA_H
#include <stdint.h>

enum { A52_UNLIT_PF2 = 5 };

typedef struct {
    uint8_t reg[32];
    uint8_t collision[16];
    uint8_t graphics[5];
    uint8_t trigger_latch;
} A52Gtia;

uint8_t a52_gtia_read(const A52Gtia *gtia, unsigned reg, uint8_t triggers);
void a52_gtia_write(A52Gtia *gtia, unsigned reg, uint8_t value);
void a52_gtia_latch(A52Gtia *gtia, const uint8_t *dma, unsigned mask, int even, uint8_t triggers);
/* The players (bits 0-3) and missiles (4-7) at each color clock of a line from
 * $20 on; their registers do not change within it. */
void a52_gtia_objects(const A52Gtia *gtia, uint8_t objects[192]);
uint8_t a52_gtia_pixel(A52Gtia *gtia, unsigned objects, unsigned field, uint8_t color, int hires_on);
#endif
