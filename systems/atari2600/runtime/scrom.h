/* Supercharger replacement firmware source adapted from Stella scrom.asm.
 * Copyright (c) 1995-2024 Bradford W. Mott, Stephen Anthony and the Stella Team.
 * Based on routines developed by Eckhard Stolberg.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef A26_SCROM_H
#define A26_SCROM_H

#include <stdint.h>

/* Encode instruction source with the C compiler. Absolute destinations retain
 * their original addresses because some tapes call the BIOS at fixed entry points. */
#define A26_ABS(op, addr) op, ((addr) & 255), ((addr) >> 8)
#define A26_LDA_ZP(addr) 0xA5, addr
#define A26_LDA_IMM(value) 0xA9, value
#define A26_LDA_ABS(addr) A26_ABS(0xAD, addr)
#define A26_LDA_ABSX(addr) A26_ABS(0xBD, addr)
#define A26_LDX_ZP(addr) 0xA6, addr
#define A26_LDX_IMM(value) 0xA2, value
#define A26_LDY_IMM(value) 0xA0, value
#define A26_LDY_ABSX(addr) A26_ABS(0xBC, addr)
#define A26_STA_ZP(addr) 0x85, addr
#define A26_STY_ZPX(addr) 0x94, addr
#define A26_CMP_IMM(value) 0xC9, value
#define A26_CMP_ABS(addr) A26_ABS(0xCD, addr)
#define A26_CMP_ABSX(addr) A26_ABS(0xDD, addr)
#define A26_JMP(addr) A26_ABS(0x4C, addr)
#define A26_BNE(delta) 0xD0, (uint8_t)(delta)
#define A26_BPL(delta) 0x10, (uint8_t)(delta)
#define A26_INX 0xE8
#define A26_DEX 0xCA
#define A26_TXS 0x9A
#define A26_SEI 0x78
#define A26_CLD 0xD8
#define A26_NOP 0xEA

static inline uint8_t a26_sc_bios(unsigned offset) {
    enum { CLEAR_BANK_PAGE = 0xF818, LOAD = 0xF850, RUN = 0xF913, TRAMPOLINE = 0xF922 };
    static const uint8_t reload[] = { /* F800: entry point to request another load */
        A26_LDA_ZP(0xFA), A26_STA_ZP(0x80), A26_JMP(CLEAR_BANK_PAGE)
    };
    static const uint8_t start[] = { /* F80A: reset, followed by F818 bank clearing routine */
        A26_SEI, A26_CLD, A26_LDY_IMM(0), A26_LDX_IMM(0),
        A26_STY_ZPX(0), A26_INX, A26_BNE(-5), A26_JMP(LOAD),
        A26_LDX_IMM(0), A26_LDA_ABSX(0xF006), A26_LDA_ABS(0xFFF8),
        A26_LDX_IMM(0), A26_LDA_ABS(0xF000), A26_NOP, A26_LDA_ABSX(0xF700),
        A26_DEX, A26_BNE(-10), A26_JMP(LOAD)
    };
    static const uint8_t load[] = { /* F850: actual tape fetch occurs on this address */
        A26_LDX_IMM(3), A26_LDY_ABSX(TRAMPOLINE), A26_STY_ZPX(0xFA), A26_DEX, A26_BPL(-8),
        A26_LDY_IMM(0), A26_LDX_IMM(0x28), A26_STY_ZPX(4), A26_DEX, A26_BPL(-5),
        A26_LDX_IMM(0x1C), A26_STY_ZPX(0x81), A26_DEX, A26_BPL(-5),
        A26_LDA_IMM(0xFF), A26_CMP_IMM(0xFF), A26_BNE(3), A26_JMP(RUN)
    };
    static const uint8_t run[] = { /* F913: skip tape progress animation and run the game */
        A26_LDX_ZP(0x80), A26_CMP_ABSX(0xF000),
        A26_LDA_IMM(0), A26_LDX_IMM(0xFF), A26_LDY_IMM(0), A26_TXS, A26_JMP(0xFA),
        A26_CMP_ABS(0xFFF8), 0x4C /* JMP opcode with the tape entry point already at FE/FF */
    };
    if (offset >= 0x7FC) return offset & 1 ? 0xF8 : 0x0A;
    if (offset < sizeof reload) return reload[offset];
    if (offset >= 0x0A && offset < 0x0A + sizeof start) return start[offset - 0x0A];
    if (offset >= 0x50 && offset < 0x50 + sizeof load) return load[offset - 0x50];
    if (offset >= 0x113 && offset < 0x113 + sizeof run) return run[offset - 0x113];
    return offset < 0x126 ? 0xFF : 0x02;
}

#undef A26_ABS
#undef A26_LDA_ZP
#undef A26_LDA_IMM
#undef A26_LDA_ABS
#undef A26_LDA_ABSX
#undef A26_LDX_ZP
#undef A26_LDX_IMM
#undef A26_LDY_IMM
#undef A26_LDY_ABSX
#undef A26_STA_ZP
#undef A26_STY_ZPX
#undef A26_CMP_IMM
#undef A26_CMP_ABS
#undef A26_CMP_ABSX
#undef A26_JMP
#undef A26_BNE
#undef A26_BPL
#undef A26_INX
#undef A26_DEX
#undef A26_TXS
#undef A26_SEI
#undef A26_CLD
#undef A26_NOP

#endif
