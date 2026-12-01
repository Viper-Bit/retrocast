#include "image.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "failed: %s\n", #x); return 1; } } while (0)

int main(void) {
    static unsigned char rom[8 * 16384];
    static A78Cart cart;
    for (unsigned i = 0; i < 8; ++i) memset(rom + i * 16384, (int)i, 16384);
    CHECK(a78_cart_init(&cart, rom, sizeof rom, A78_SUPERGAME, 0) == 0);
    CHECK(a78_cart_read(&cart, 0x8000) == 0);
    CHECK(a78_cart_read(&cart, 0xc000) == 7);
    a78_cart_write(&cart, 0x8000, 3);
    CHECK(a78_cart_read(&cart, 0x8000) == 3);
    CHECK(a78_cart_read(&cart, 0xc000) == 7);
    CHECK(a78_cart_init(&cart, rom, 32768, A78_LINEAR, 0) == 0);
    CHECK(a78_cart_read(&cart, 0x4000) == 0xff);
    CHECK(a78_cart_read(&cart, 0x8000) == 0);
    CHECK(a78_cart_read(&cart, 0xc000) == 1);
    CHECK(a78_cart_init(&cart, rom, 0, A78_LINEAR, 0) != 0);
    CHECK(a78_cart_init(&cart, rom, sizeof rom, A78_SUPERGAME, A78_RAM_MIRRORED) == 0);
    a78_cart_write(&cart, 0x4012, 0x77);
    CHECK(a78_cart_read(&cart, 0x4112) == 0x77 && a78_cart_read(&cart, 0x4212) == 0);
    CHECK(a78_code_byte(&cart, 0, 0x4000) == -1 && a78_code_byte(&cart, 3, 0x8000) == 3);
    /* 8 KB halves, each holding its number */
    static unsigned char big[144 * 1024 + 128];
    for (unsigned i = 0; i < 18; ++i) memset(big + 128 + i * 8192, (int)i, 8192);
    unsigned char *const half = big + 128;
    CHECK(a78_cart_init(&cart, half, 144 * 1024, A78_SUPERGAME9, 0) == 0);
    a78_cart_write(&cart, 0xbfff, 5);
    CHECK(a78_cart_read(&cart, 0x4000) == 0 && a78_cart_read(&cart, 0x8000) == 12 &&
          a78_cart_read(&cart, 0xffff) == 17);
    CHECK(a78_code_bank(&cart, 0x8000) == 5 && a78_code_byte(&cart, 2, 0x8000) == 6);
    CHECK(a78_cart_init(&cart, half, 65536, A78_ABSOLUTE, 0) == 0);
    CHECK(a78_cart_read(&cart, 0x4000) == 0 && a78_cart_read(&cart, 0x8000) == 4 && a78_cart_read(&cart, 0xc000) == 6);
    a78_cart_write(&cart, 0x8000, 2);
    CHECK(a78_cart_read(&cart, 0x4000) == 2 && a78_code_bank(&cart, 0x4000) == 1);
    a78_cart_write(&cart, 0x8000, 7);
    CHECK(a78_cart_read(&cart, 0x4000) == 2);
    for (int swapped = 0; swapped < 2; ++swapped) { /* both orders of the halves, from the same board */
        half[0x1dffd] = swapped ? 0x0e : 0xe0;
        CHECK(a78_cart_init(&cart, half, 131072, A78_ACTIVISION, 0) == 0);
        a78_cart_write(&cart, 0xff83, 0);
        static const uint8_t want[6] = {13, 12, 15, 6, 7, 14};
        for (unsigned i = 0; i < 6; ++i)
            CHECK(a78_cart_read(&cart, (uint16_t)(0x4000 + i * 0x2000)) == (swapped ? want[i] ^ 1 : want[i]));
        CHECK(a78_code_bank(&cart, 0xc000) == 3 && a78_code_bank(&cart, 0xe000) == 0);
    }
    half[0x1dffd] = 14;
    A78Image game;
    CHECK(a78_image_parse(&game, half, 144 * 1024) == 0 && game.type == A78_SUPERGAME9);
    CHECK(a78_image_parse(&game, half, 131072) == 0 && game.type == A78_SUPERGAME);
    CHECK(a78_image_parse(&game, half, 32768) == 0 && game.type == A78_LINEAR);
    memcpy(big + 1, "ATARI7800", 9);
    big[50] = 2, big[53] = 1; /* 128 KB, Activision */
    CHECK(a78_image_parse(&game, big, 131072 + 128) == 0 && game.type == A78_ACTIVISION);
    big[53] = 0, big[54] = 2 | 4;
    CHECK(a78_image_parse(&game, big, 131072 + 128) == 0 && game.type == A78_SUPERGAME && game.ram_mask == A78_RAM_16K);
    big[54] = 2 | 8; /* a ROM at $4000 in 128 KB */
    CHECK(a78_image_parse(&game, big, 131072 + 128) != 0);
    puts("atari7800 cartridge tests passed");
    return 0;
}
