#include "image.h"
#include "cpu6502_recomp.h"

#include <stdio.h>
#include <string.h>

static int code(void *context, unsigned bank, uint16_t pc) {
    return a78_code_byte(context, bank, pc);
}

static void stop(void *context, unsigned bank, uint16_t pc, char *out, size_t size) {
    const A78Cart *cart = context;
    if (a78_code_banked(cart, pc))
        snprintf(out, size, "m->frames != frame || !a78_cart_visible(m, c->pc) || m->cart.bank != %u", bank);
    else snprintf(out, size, "m->frames != frame || !a78_cart_visible(m, c->pc)");
}

int main(int argc, char **argv) {
    int traces = 0;
    int embed = 1;
    if (argc < 3) goto usage;
    for (int i = 3; i < argc; ++i) {
        if (!strcmp(argv[i], "--no-rom")) embed = 0;
        else if (!strcmp(argv[i], "--trace") && i + 1 < argc) argv[3 + traces++] = argv[i + 1], ++i; /* kept at the front: never past i */
        else goto usage;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 1; }
    static uint8_t image[A78_IMAGE_CAPACITY + 1];
    size_t size = fread(image, 1, sizeof image, f);
    int failed = ferror(f) || size == sizeof image;
    fclose(f);
    if (failed) goto invalid;
    static A78Cart cart;
    A78Image game;
    if (a78_image_parse(&game, image, size) ||
        a78_cart_init(&cart, game.rom, game.size, game.type, game.ram_mask)) goto invalid;
    uint16_t entries[3];
    for (unsigned i = 0; i < 3; ++i) {
        uint16_t vector = (uint16_t)(0xfffa + 2 * i);
        entries[i] = (uint16_t)(a78_cart_read(&cart, vector) |
                               a78_cart_read(&cart, (uint16_t)(vector + 1)) << 8);
    }
    static Cpu6502Trace trace;
    for (int i = 0; i < traces; ++i)
        if (cpu6502_trace_read(argv[3 + i], &trace, cpu6502_rom_hash(image, size))) {
            fprintf(stderr, "invalid or mismatched 6502 trace: %s\n", argv[3 + i]);
            return 1;
        }
    const Cpu6502Recomp recomp = {
        &cart, code, a78_code_banks(&cart), 12, entries, sizeof entries / sizeof *entries,
        traces ? &trace : NULL,
        "machine.h", "A78Machine *const m = c->bus; const unsigned frame = m->frames;", argv[1], stop
    };
    cpu6502_recomp_emit(&recomp, argv[2], image, size, embed);
    return 0;

invalid:
    fprintf(stderr, "invalid atari7800 cartridge: %s\n", argv[1]);
    return 1;
usage:
    fprintf(stderr, "usage: atari7800recomp ROM OUTPUT.c [--trace FILE]... [--no-rom]\n");
    return 2;
}
