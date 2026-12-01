#include "image.h"
#include "zip.h"
#include <string.h>

/* The v4 audio field encodes one of five supported chip placements. */
static int configure_pokey(A78PokeyConfig *config, unsigned audio, unsigned interrupts) {
    static const uint16_t primary[] = {0, 0, 0x450, 0x450, 0x800, 0x4000};
    if (audio >= sizeof primary / sizeof primary[0]) return -1;
    config->base[0] = primary[audio];
    config->base[1] = audio == 1 || audio == 3 ? 0x440 : 0;
    unsigned wired = (config->base[0] ? 1u : 0u) | (config->base[1] ? 2u : 0u);
    if (interrupts & ~wired) return -1;
    config->irq_mask = (uint8_t)interrupts;
    return 0;
}

static int legacy_pokey(A78PokeyConfig *config, unsigned flags) {
    switch (flags) {
    case 0: return configure_pokey(config, 0, 0);
    case 0x400: return configure_pokey(config, 1, 0);
    case 0x040: return configure_pokey(config, 2, 0);
    case 0x440: return configure_pokey(config, 3, 0);
    case 0x8000: return configure_pokey(config, 4, 0);
    case 1: return configure_pokey(config, 5, 0);
    default: return -1;
    }
}

/* A dump without a header: the boards of MAME 0.289's a7800 software list
 * that the size does not tell, by CRC (its CRCs, and No-Intro's dumps of the
 * Activision games). */
static void known_board(A78Image *out, const uint8_t *rom, size_t size) {
    enum { RAM = 1, MIRRORED, POKEY, ABSOLUTE, ACTIVISION };
    static const struct { uint32_t crc; uint8_t board; } boards[] = {
        {0x994af6e0, RAM}, {0x3b1f2f47, RAM},               /* Impossible Mission */
        {0x9207ed3b, RAM}, {0x0818d8cd, RAM},               /* Jinks */
        {0x2f211f7f, RAM}, {0x65ae616e, RAM},               /* Plutos, Sirius */
        {0x65c6df3f, RAM}, {0x8981b531, RAM},               /* Summer Games, Winter Games */
        {0x0f87fd7b, RAM}, {0x4407ba04, RAM},               /* Tower Toppler */
        {0x9a74fbf2, MIRRORED},                             /* Rescue on Fractalus */
        {0xaff85565, POKEY}, {0xa4c4808b, POKEY},           /* Ballblazer */
        {0x7c211612, POKEY}, {0xcd1a98c5, POKEY},           /* Commando */
        {0x3fbe74ce, POKEY},                                /* the development card */
        {0xe5d714b0, ABSOLUTE}, {0x63d1c7c1, ABSOLUTE},     /* F-18 Hornet */
        {0xf29abdb2, ACTIVISION}, {0xaa265865, ACTIVISION}, /* Double Dragon */
        {0x39a316aa, ACTIVISION},                           /* Rampage */
    };
    out->type = size == 9 * 0x4000 ? A78_SUPERGAME9 : size > 0xc000 ? A78_SUPERGAME : A78_LINEAR;
    uint32_t crc = zip_crc32(rom, size);
    for (size_t i = 0; i < sizeof boards / sizeof *boards; ++i) {
        if (boards[i].crc != crc) continue;
        switch (boards[i].board) {
        case RAM: out->ram_mask = A78_RAM_16K; break;
        case MIRRORED: out->ram_mask = A78_RAM_MIRRORED; break;
        case POKEY: out->pokey.base[0] = 0x4000; break;
        case ABSOLUTE: out->type = A78_ABSOLUTE; break;
        default: out->type = A78_ACTIVISION; break;
        }
    }
}

/* Whether the board is one a78_cart_init takes. */
static int board(A78Image *out) {
    static A78Cart cart;
    return a78_cart_init(&cart, out->rom, out->size, out->type, out->ram_mask);
}

int a78_image_parse(A78Image *out, const uint8_t *image, size_t size) {
    A78Image game = {.rom = image, .size = size};
    if (size < 128 || memcmp(image + 1, "ATARI7800", 9)) {
        known_board(&game, image, size);
    } else {
        uint32_t declared = ((uint32_t)image[49] << 24) | ((uint32_t)image[50] << 16) |
                            ((uint32_t)image[51] << 8) | image[52];
        unsigned flags = ((unsigned)image[53] << 8) | image[54];
        if (declared != size - 128) return -1;
        game.rom += 128;
        game.size -= 128;
        game.pal = image[57] & 1;
        if (image[0] >= 4) {
            /* V4 mapper and expansion fields take precedence over the legacy field. */
            static const A78CartType types[] = {A78_LINEAR, A78_SUPERGAME, A78_ACTIVISION, A78_ABSOLUTE};
            unsigned option = image[65];
            if (image[64] > 3 || image[66] || image[68] ||
                configure_pokey(&game.pokey, image[67], image[69])) return -1;
            game.type = types[image[64]];
            if (option == 1 && image[64] < 2) game.ram_mask = A78_RAM_16K;
            else if (option == 2 && image[64] < 2) game.ram_mask = A78_RAM_MIRRORED;
            else if (option == 4 && game.type == A78_SUPERGAME && game.size == 9 * 0x4000)
                game.type = A78_SUPERGAME9;
            else if (option && !(option == 5 && game.type == A78_SUPERGAME)) return -1;
        } else {
            enum { SUPER = 2, RAM = 4, ROM = 8, BANK6 = 0x10, MIRRORED = 0x80, ACT = 0x100, ABS = 0x200 };
            unsigned layout = flags & (SUPER | RAM | ROM | BANK6 | MIRRORED | ACT | ABS);
            if (legacy_pokey(&game.pokey, flags & ~layout)) return -1;
            if (layout & RAM) game.ram_mask = A78_RAM_16K;
            if (layout & MIRRORED) game.ram_mask = A78_RAM_MIRRORED;
            layout &= ~(unsigned)(RAM | MIRRORED | BANK6);
            if (layout == (SUPER | ROM) && game.size == 9 * 0x4000) game.type = A78_SUPERGAME9;
            else if (layout == SUPER) game.type = A78_SUPERGAME;
            else if (layout == ACT) game.type = A78_ACTIVISION;
            else if (layout == ABS) game.type = A78_ABSOLUTE;
            else if (layout) return -1;
        }
    }
    if (board(&game)) return -1;
    *out = game;
    return 0;
}
