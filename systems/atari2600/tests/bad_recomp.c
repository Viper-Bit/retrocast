/* Deliberately wrong compiled instruction to test lockstep diagnostics. */
#include "recomp.h"

static unsigned wrong_instruction(Cpu *cpu) {
    cpu_step(cpu);
    cpu->a ^= 1;
    return 1;
}

static Cpu6502Block lookup(unsigned bank, uint16_t pc) {
    return bank == 0 && pc == 0xF000 ? wrong_instruction : NULL;
}

/* FNV-1a of the fixed test cartridge produced by make_fixtures.c. */
static const Cpu6502Program code = {0x245772D8, 4096, NULL, lookup, "a26_fixed.a26"};
const A26RecompProgram a26_recomp_program = {&code, 2, 0};
