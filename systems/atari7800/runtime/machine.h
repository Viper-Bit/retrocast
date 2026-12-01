#ifndef ATARI7800_MACHINE_H
#define ATARI7800_MACHINE_H
#include "cart.h"
#include "cpu6502_recomp.h"
#include "riot.h"
#include "tia.h"
#include "maria.h"
#include "pokey.h"

typedef struct {
    uint16_t base[2]; /* Primary chip, then the optional $0440 chip. */
    uint8_t irq_mask;
} A78PokeyConfig;

enum { A78_RIGHT = 1, A78_LEFT = 2, A78_DOWN = 4, A78_UP = 8, A78_BUTTON1 = 16, A78_BUTTON2 = 32 };
enum { A78_RESET = 1, A78_SELECT = 2, A78_PAUSE = 8, A78_LEFT_A = 64, A78_RIGHT_A = 128 };

typedef struct {
    Cpu cpu;
    A78Cart cart;
    A26Riot riot;
    A26Tia tia;
    A78Maria maria;
    A78PokeyConfig pokey_config;
    Pokey pokey[2];
    unsigned pokey_phase;
    const uint8_t *bios;
    size_t bios_size;
    uint8_t ram[4096];
    unsigned clock, line, frames, ri_phase;
    int pal;
    uint8_t control, locked, wsync;
    uint8_t pads[2];
    Cpu6502RecompRun recomp;
} A78Machine;

int a78_init(A78Machine *m, const uint8_t *rom, size_t size, A78CartType type,
             const uint8_t *bios, size_t bios_size, int pal);
int a78_init_with_pokey(A78Machine *m, const uint8_t *rom, size_t size, A78CartType type,
                        const uint8_t *bios, size_t bios_size, int pal, A78PokeyConfig pokey, unsigned ram_mask);
static inline int a78_cart_visible(const A78Machine *m, uint16_t pc) {
    return !m->bios_size || (m->control & 4) ||
           (unsigned)pc + 3 < 0x10000 - m->bios_size;
}

int a78_block_ready(A78Machine *m, uint16_t pc);
/* The joysticks (A78_RIGHT...) and the console's switches (A78_RESET...), from the next cycle on. */
void a78_input(A78Machine *m, uint8_t pad0, uint8_t pad1, uint8_t switches);
void a78_frame(A78Machine *m);
/* After the struct was copied: its pointers into itself and the clock. */
void a78_resume(A78Machine *m);
/* Between frames: 0, or -1 (load: with why in err, the machine as it was). */
int a78_state_save(const A78Machine *m, const char *path);
int a78_state_load(A78Machine *m, const char *path, char *err, size_t errlen);
int a78_diff_frame(A78Machine *m, A78Machine *reference);
#endif
