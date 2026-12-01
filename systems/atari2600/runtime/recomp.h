#ifndef ATARI2600_RECOMP_H
#define ATARI2600_RECOMP_H

#include "cpu6502_recomp.h"

typedef struct {
    const Cpu6502Program *code; /* NULL: none */
    int mapper, pal;
} A26RecompProgram;

extern const A26RecompProgram a26_recomp_program;

#endif
