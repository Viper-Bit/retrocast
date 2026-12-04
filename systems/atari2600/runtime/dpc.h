#ifndef ATARI2600_DPC_H
#define ATARI2600_DPC_H

#include <stdint.h>

typedef struct {
    uint32_t phase;
    uint16_t counter[8];
    uint8_t top[8], bottom[8], flag[8];
    uint8_t music, random;
} A26Dpc;

/* DPC fetchers and oscillator informed by Stella's CartDPC.cxx.
 * Copyright (c) 1995-2024 Bradford W. Mott, Stephen Anthony and the
 * Stella Team, GPL-2.0-or-later. See docs/sources.md. */
static inline void a26_dpc_reset(A26Dpc *dpc) {
    *dpc = (A26Dpc){.random = 1};
}

static inline int a26_dpc_sane(const A26Dpc *dpc, unsigned color_rate) {
    if (dpc->phase >= color_rate || (dpc->music & 0x1F)) return 0;
    for (unsigned i = 0; i < 8; i++) {
        if (dpc->counter[i] >= 2048 || (dpc->flag[i] != 0 && dpc->flag[i] != 0xFF)) return 0;
    }
    return 1;
}

static inline void a26_dpc_clock_random(A26Dpc *dpc) {
    unsigned taps = dpc->random;
    unsigned bit = 1 ^ ((taps >> 7 ^ taps >> 5 ^ taps >> 4 ^ taps >> 3) & 1);
    dpc->random = (uint8_t)((taps << 1) | bit);
}

static inline void a26_dpc_tick(A26Dpc *dpc, unsigned color_rate) {
    dpc->phase += 60000; /* 20 kHz against the CPU rate, one third of the colour clock. */
    if (dpc->phase < color_rate) return;
    dpc->phase -= color_rate;
    for (unsigned i = 5; i < 8; i++) {
        if (!(dpc->music & (1u << i))) continue;
        unsigned low = dpc->counter[i] & 0xFF;
        low = !dpc->top[i] ? 0 : low ? low - 1 : dpc->top[i];
        if (low <= dpc->bottom[i]) dpc->flag[i] = 0;
        else if (low <= dpc->top[i]) dpc->flag[i] = 0xFF;
        dpc->counter[i] = (uint16_t)((dpc->counter[i] & 0x700) | low);
    }
}

/* The caller clocks the RNG once for the accessed cartridge page. */
static inline uint8_t a26_dpc_read(A26Dpc *dpc, const uint8_t *display, unsigned address) {
    unsigned i = address & 7, low = dpc->counter[i] & 0xFF;
    if (low == dpc->top[i]) dpc->flag[i] = 0xFF;
    else if (low == dpc->bottom[i]) dpc->flag[i] = 0;

    uint8_t result = 0;
    switch ((address >> 3) & 7) {
    case 0:
        if (i < 4) result = dpc->random;
        else {
            static const uint8_t amplitude[] = {0, 4, 5, 9, 6, 10, 11, 15};
            unsigned voices = 0;
            for (unsigned channel = 5; channel < 8; channel++) {
                if (dpc->flag[channel]) voices |= dpc->music & (1u << channel);
            }
            result = amplitude[voices >> 5];
        }
        break;
    case 1: result = display[2047 - dpc->counter[i]]; break;
    case 2: result = display[2047 - dpc->counter[i]] & dpc->flag[i]; break;
    case 7: result = dpc->flag[i]; break;
    }

    if (!(dpc->music & (1u << i))) dpc->counter[i] = (uint16_t)((dpc->counter[i] - 1) & 0x7FF);
    return result;
}

static inline void a26_dpc_write(A26Dpc *dpc, unsigned address, uint8_t value) {
    unsigned i = address & 7;
    switch ((address >> 3) & 7) {
    case 0: dpc->top[i] = value; dpc->flag[i] = 0; break;
    case 1: dpc->bottom[i] = value; break;
    case 2:
        if (dpc->music & (1u << i)) value = dpc->top[i];
        dpc->counter[i] = (uint16_t)((dpc->counter[i] & 0x700) | value);
        break;
    case 3:
        dpc->counter[i] = (uint16_t)(((value & 7) << 8) | (dpc->counter[i] & 0xFF));
        if (i >= 5) {
            unsigned mask = 1u << i;
            dpc->music = (uint8_t)((dpc->music & ~mask) | ((value & 0x10) ? mask : 0));
        }
        break;
    case 6: dpc->random = 1; break;
    }
}

#endif
