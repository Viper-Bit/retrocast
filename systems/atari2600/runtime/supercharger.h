/* Supercharger hardware and replacement BIOS adapted from Stella CartAR.cxx.
 * Copyright (c) 1995-2024 Bradford W. Mott, Stephen Anthony and the Stella Team.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef A26_SUPERCHARGER_H
#define A26_SUPERCHARGER_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { A26_SC_RAM = 6144, A26_SC_LOAD = 8448 };

typedef struct {
    uint8_t ram[A26_SC_RAM];
    uint16_t last_address;
    uint8_t config, hold, pending, age;
} A26Supercharger;

static inline int a26_sc_size(size_t size) {
    return size == A26_SC_RAM || (size >= A26_SC_LOAD && size % A26_SC_LOAD == 0);
}

static inline void a26_sc_reset(A26Supercharger *sc) {
    memset(sc, 0, sizeof *sc);
}

static inline int a26_sc_sane(const A26Supercharger *sc) {
    return sc->config < 32 && sc->pending <= 1 && sc->age <= 5;
}

static inline void a26_sc_bus_access(A26Supercharger *sc, uint16_t address) {
    if (address != sc->last_address && sc->pending && ++sc->age > 5) {
        sc->pending = 0;
        sc->age = 0;
    }
    sc->last_address = address;
}

static inline unsigned a26_sc_bank(const A26Supercharger *sc, uint16_t address) {
    static const uint8_t bank[2][8] = {{2, 0, 2, 0, 2, 1, 2, 1}, {3, 3, 0, 2, 3, 3, 1, 2}};
    return bank[(address >> 11) & 1][sc->config >> 2];
}

#include "scrom.h"

static inline int a26_sc_load(A26Supercharger *sc, const uint8_t *image, size_t size, uint8_t *riot_ram) {
    const uint8_t load = riot_ram[0];
    if (size == A26_SC_RAM) {
        if (load != 0) return 0;
        memcpy(sc->ram, image, A26_SC_RAM);
        /* Headerless dumps use the default start address and mapping. */
        riot_ram[0x7E] = 0xAC;
        riot_ram[0x7F] = 0xFA;
        riot_ram[0] = 0x0F;
        return 1;
    }
    for (size_t offset = 0; offset + A26_SC_LOAD <= size; offset += A26_SC_LOAD) {
        const uint8_t *header = image + offset + 8192;
        if (header[5] != load) continue;
        if (header[3] > 24) return 0;
        for (unsigned page = 0; page < header[3]; page++) {
            unsigned map = header[16 + page] & 31;
            unsigned bank = map & 3;
            if (bank != 3) memcpy(sc->ram + bank * 2048 + (map >> 2) * 256,
                                  image + offset + page * 256, 256);
        }
        riot_ram[0x7E] = header[0];
        riot_ram[0x7F] = header[1];
        riot_ram[0] = header[2];
        return 1;
    }
    return 0;
}

static inline void a26_sc_write(A26Supercharger *sc, uint16_t address) {
    if (!(address & 0xF00) && (!(sc->config & 2) || !sc->pending)) {
        sc->hold = (uint8_t)address;
        sc->pending = 1;
        sc->age = 0;
    } else if ((address & 0x1FFF) == 0x1FF8) {
        sc->config = sc->hold & 31;
        sc->pending = 0;
    } else if ((sc->config & 2) && sc->pending && sc->age == 5) {
        unsigned bank = a26_sc_bank(sc, address);
        if (bank < 3) sc->ram[bank * 2048 + (address & 0x7FF)] = sc->hold;
        sc->pending = 0;
    }
}

static inline uint8_t a26_sc_read(A26Supercharger *sc, const uint8_t *image, size_t size,
                                  uint16_t address, uint8_t *riot_ram) {
    unsigned bank = a26_sc_bank(sc, address);
    if ((address & 0x1FFF) == 0x1850 && bank == 3) {
        if (!a26_sc_load(sc, image, size, riot_ram)) return 0x02;
    } else {
        /* The address bus drives the same latch on cartridge reads and writes. */
        a26_sc_write(sc, address);
        bank = a26_sc_bank(sc, address);
    }
    return bank == 3 ? a26_sc_bios(address & 0x7FF) : sc->ram[bank * 2048 + (address & 0x7FF)];
}

#endif
