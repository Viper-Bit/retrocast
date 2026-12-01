#include "cpu6502_recomp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32_t cpu6502_rom_hash(const uint8_t *image, size_t size) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ image[i]) * 16777619u;
    return hash;
}

static void trace_header(uint8_t header[8], uint32_t hash) {
    memcpy(header, "65T1", 4);
    for (unsigned i = 0; i < 4; ++i) header[4 + i] = (uint8_t)(hash >> (8 * i));
}

int cpu6502_trace_write(const char *path, const Cpu6502Trace *trace, uint32_t hash) {
    FILE *file = fopen(path, "wb");
    if (!file) return -1;
    uint8_t header[8];
    trace_header(header, hash);
    int failed = fwrite(header, sizeof header, 1, file) != 1 ||
                 fwrite(trace, sizeof *trace, 1, file) != 1;
    if (fclose(file)) failed = 1;
    return failed ? -1 : 0;
}

int cpu6502_trace_read(const char *path, Cpu6502Trace *trace, uint32_t hash) {
    FILE *file = fopen(path, "rb");
    if (!file) return -1;
    uint8_t header[8], expected[8];
    trace_header(expected, hash);
    size_t got = fread(header, 1, sizeof header, file);
    if (!got && !ferror(file)) {
        fclose(file);
        return 0;
    }
    int failed = got != sizeof header || memcmp(header, expected, sizeof header);
    for (unsigned bank = 0; !failed && bank < CPU6502_TRACE_BANKS; ++bank) {
        uint8_t bits[CPU6502_TRACE_BANK_BYTES];
        failed = fread(bits, sizeof bits, 1, file) != 1;
        for (unsigned i = 0; !failed && i < sizeof bits; ++i) trace->bits[bank][i] |= bits[i];
    }
    failed = failed || fgetc(file) != EOF || ferror(file);
    fclose(file);
    return failed ? -1 : 0;
}

int cpu6502_trace_merge(const char *path, const Cpu6502Trace *trace, uint32_t hash) {
    Cpu6502Trace *all = calloc(1, sizeof *all);
    if (!all) return -1;
    int missing = cpu6502_trace_read(path, all, hash) != 0, more = 0;
    if (missing) memset(all, 0, sizeof *all); /* no file, or another ROM's */
    for (unsigned bank = 0; bank < CPU6502_TRACE_BANKS; ++bank)
        for (unsigned i = 0; i < CPU6502_TRACE_BANK_BYTES; ++i) {
            more |= trace->bits[bank][i] & ~all->bits[bank][i];
            all->bits[bank][i] |= trace->bits[bank][i];
        }
    int failed = more && cpu6502_trace_write(path, all, hash);
    free(all);
    return failed ? -1 : 0;
}
