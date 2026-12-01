#ifndef ATARI7800_CART_H
#define ATARI7800_CART_H

#include <stddef.h>
#include <stdint.h>

/* SUPERGAME9: 144 KB, its first bank at $4000. ACTIVISION's 8 KB halves are
 * swapped in some dumps; ABSOLUTE has two banks at $4000. */
typedef enum { A78_LINEAR, A78_SUPERGAME, A78_SUPERGAME9, A78_ABSOLUTE, A78_ACTIVISION } A78CartType;

typedef struct {
    const uint8_t *rom;
    size_t size;
    A78CartType type;
    unsigned bank;
    uint16_t ram_mask; /* RAM at $4000-$7FFF: the address lines it has, 0 for no RAM */
    uint16_t swap;     /* ACTIVISION: 0x2000 when the halves are in address order */
    uint8_t ram[0x4000];
} A78Cart;

enum { A78_RAM_16K = 0x3fff, A78_RAM_MIRRORED = 0x3eff /* A8 unconnected */ };

/* ram_mask: one of those, or 0. */
int a78_cart_init(A78Cart *cart, const uint8_t *rom, size_t size, A78CartType type, unsigned ram_mask);
/* The 2 KB page at address as it is now, or NULL if it is not all plain ROM or RAM. */
const uint8_t *a78_cart_page(const A78Cart *cart, uint16_t address);
uint8_t a78_cart_read(const A78Cart *cart, uint16_t address);
void a78_cart_write(A78Cart *cart, uint16_t address, uint8_t value);

/* Whether address is in the window whose bank changes. */
int a78_code_banked(const A78Cart *cart, uint16_t address);
unsigned a78_code_bank(const A78Cart *cart, uint16_t address);
int a78_code_byte(const A78Cart *cart, unsigned bank, uint16_t address);
unsigned a78_code_banks(const A78Cart *cart);
#endif
