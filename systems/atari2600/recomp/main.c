#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu6502_recomp.h"
#include "cart.h"
#include "loader.h"

static int mapper_value(const char *value) {
    static const char *const names[] = {"auto", "2k", "4k", "f8", "f6", "f4"};
    for (int i = 0; i < 6; i++) if (!strcmp(value, names[i])) return i;
    return -1;
}

static int read_hints(const char *path, int *mapper, int *pal, int auto_pal) {
    FILE *file = fopen(path, "r");
    if (!file) { fprintf(stderr, "cannot open hints %s\n", path); return -1; }
    char line[512], key[32], value[32];
    int failed = 0;
    while (fgets(line, sizeof line, file)) {
        if (sscanf(line, " %31[a-zA-Z_]", key) != 1) continue;
        if (strcmp(key, "mapper") && strcmp(key, "region")) continue;
        if (sscanf(line, " %31[a-zA-Z_] = \"%31[^\"]\"", key, value) != 2) { failed = 1; break; }
        if (!strcmp(key, "mapper")) {
            *mapper = mapper_value(value);
            if (*mapper < 0) failed = 1;
        } else if (!strcmp(key, "region")) {
            if (!strcmp(value, "ntsc")) *pal = 0;
            else if (!strcmp(value, "pal")) *pal = 1;
            else if (!strcmp(value, "auto")) *pal = auto_pal;
            else failed = 1;
        }
        if (failed) break;
    }
    if (ferror(file)) failed = 1;
    fclose(file);
    if (failed) fprintf(stderr, "invalid Atari configuration in %s\n", path);
    return failed ? -1 : 0;
}

/* The byte at pc, in the cartridge's half of the 13-bit bus; not a hotspot. */
static int code(void *context, unsigned bank, uint16_t pc) {
    const A26Cart *cart = context;
    unsigned offset = pc & 0xFFF;
    if (!(pc & 0x1000)) return -1;
    if (cart->banks > 1) {
        unsigned first = cart->banks == 2 ? 0xFF8 : cart->banks == 4 ? 0xFF6 : 0xFF4;
        if (offset >= first && offset < first + cart->banks) return -1;
    }
    return cart->rom[bank * 4096 + (offset & (cart->type == A26_CART_2K ? 0x7FF : 0xFFF))];
}

static void stop(void *context, unsigned bank, uint16_t pc, char *out, size_t size) {
    const A26Cart *cart = context;
    (void)pc;
    int n = snprintf(out, size, "a->tia.frames != frame || c->cycles >= a->frame_end");
    if (cart->banks > 1) snprintf(out + n, size - (size_t)n, " || a->bus.cart.bank != %u", bank);
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: atari2600recomp ROM -o FILE [--trace FILE] [--hints FILE] [--no-rom] [--region ntsc|pal] [--mapper TYPE]\n");
        return 2;
    }
    const char *path = argv[1], *output = NULL, *trace_path = NULL;
    int embed = 1, mapper = A26_CART_AUTO;
    int pal = strstr(path, "(Europe)") != NULL || strstr(path, "(PAL)") != NULL;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "-o") && i + 1 < argc) output = argv[++i];
        else if (!strcmp(argv[i], "--trace") && i + 1 < argc) trace_path = argv[++i];
        else if (!strcmp(argv[i], "--hints") && i + 1 < argc) {
            int auto_pal = strstr(path, "(Europe)") != NULL || strstr(path, "(PAL)") != NULL;
            if (read_hints(argv[++i], &mapper, &pal, auto_pal)) return 2;
        }
        else if (!strcmp(argv[i], "--no-rom")) embed = 0;
        else if (!strcmp(argv[i], "--region") && i + 1 < argc) {
            const char *value = argv[++i];
            if (!strcmp(value, "ntsc")) pal = 0;
            else if (!strcmp(value, "pal")) pal = 1;
            else if (!strcmp(value, "auto")) pal = strstr(path, "(Europe)") != NULL || strstr(path, "(PAL)") != NULL;
            else { fprintf(stderr, "invalid region %s\n", value); return 2; }
        } else if (!strcmp(argv[i], "--mapper") && i + 1 < argc) {
            mapper = mapper_value(argv[++i]);
            if (mapper < 0) { fprintf(stderr, "invalid mapper\n"); return 2; }
        } else { fprintf(stderr, "unknown option %s\n", argv[i]); return 2; }
    }
    if (!output) { fprintf(stderr, "missing -o\n"); return 2; }
    static Cpu6502Trace trace;
    uint8_t *rom;
    size_t size;
    char err[256];
    if (a26_load_rom(path, &rom, &size, err, sizeof err)) { fprintf(stderr, "%s\n", err); return 1; }
    A26Cart cart;
    if (a26_cart_init(&cart, rom, size, (A26CartType)mapper)) {
        fprintf(stderr, "unsupported cartridge\n"); free(rom); return 1;
    }
    if (!a26_cart_recompilable(cart.type)) {  /* sliced banks and cartridge RAM: the emulator runs these */
        fprintf(stderr, "this cartridge's bankswitching is not recompiled yet: play it in the emulator\n");
        free(rom); return 1;
    }
    if (trace_path) {
        if (cpu6502_trace_read(trace_path, &trace, cpu6502_rom_hash(rom, size))) {
            fprintf(stderr, "invalid trace %s\n", trace_path);
            free(rom); return 1;
        }
    }
    unsigned mask = cart.type == A26_CART_2K ? 0x7FF : 0xFFF;
    size_t base = (cart.banks - 1) * 4096;
    unsigned reset = rom[base + (0xFFC & mask)] | (unsigned)rom[base + (0xFFD & mask)] << 8;
    if (reset & 0x1000) cpu6502_trace_mark(&trace, cart.banks - 1, (uint16_t)reset);
    const Cpu6502Recomp recomp = {
        &cart, code, cart.banks, 12, NULL, 0, &trace,
        "atari.h", "Atari2600 *const a = c->bus; const unsigned frame = a->tia.frames;", path, stop
    };
    cpu6502_recomp_emit(&recomp, output, rom, size, embed);
    FILE *f = fopen(output, "a");
    if (!f || fprintf(f, "const A26RecompProgram a26_recomp_program = {&cpu6502_program, %d, %d};\n", cart.type, pal) < 0) {
        fprintf(stderr, "cannot write %s\n", output);
        free(rom); return 1;
    }
    fclose(f);
    free(rom);
    return 0;
}
