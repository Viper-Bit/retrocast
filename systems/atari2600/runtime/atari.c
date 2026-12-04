#include "atari.h"
#include "zip.h"

#include <stdio.h>
#include <string.h>

static void connect_tia(Atari2600 *a) {
    a->bus.cpu.bus = &a->bus;
    a->bus.tia = &a->tia;
    a->bus.tia_read = a26_tia_read;
    a->bus.tia_write = a26_tia_write;
    a->bus.tia_tick = a26_tia_tick;
    a->bus.tia_ready = a26_tia_ready;
}

/* shortcut: look for common paddle polling instructions, extend the signatures
   for cartridges that use a different input loop. */
static unsigned paddle_ports(const uint8_t *rom, size_t size) {
    /* Cartridges the signatures get wrong, by CRC-32: their controllers as
       Stella 7.0's DefProps.hxx gives them (Warplock: paddles, left blank there). */
    static const struct { uint32_t crc; uint8_t ports; } known[] = {
        {0xa1df435e, 1}, {0x1de25331, 1}, {0xd214f241, 1}, /* Astroblast */
        {0xd9cd6c95, 1}, {0xe8189eeb, 1},                   /* Bachelor Party, Bachelorette Party */
        {0x7125a8b9, 1}, {0x4b0ee010, 1},                   /* Black Jack */
        {0x863248fc, 1}, {0xb1a6a23e, 1},                   /* Bumper Bash */
        {0xe914b8ca, 1}, {0x5f6c32c3, 1},                   /* Canyon Bomber, Steeplechase: both on the left */
        {0x675c7f84, 1}, {0x420b8248, 1},                   /* Casino */
        {0x6531d4e1, 1},                                    /* Warplock */
        {0x896446cf, 0},                                    /* Action Man: joysticks */
        {0x9de03520, 0}, {0x34721d7b, 0},                   /* Big Bird's Egg Catch, Oscar's Trash Race: keypads */
        {0x928e4b47, 0},                                    /* Bionic Breakthrough: MindLink */
        {0x6c6c3249, 0},                                    /* See Saw: joysticks */
    };
    uint32_t crc = zip_crc32(rom, size);
    for (size_t i = 0; i < sizeof known / sizeof known[0]; i++)
        if (known[i].crc == crc) return known[i].ports;
    unsigned paddles = 0, joysticks = 0;
    for (size_t i = 0; i + 2 < size; i++) {
        unsigned op = rom[i], address = rom[i + 1], branch = rom[i + 2];
        unsigned channel = address & 15, page = address & 0xF0;
        if ((page != 0 && page != 0x30) || (branch != 0x10 && branch != 0x30)) continue;
        if (channel >= 12 && channel <= 13 && (op == 0xA5 || op == 0xB5 || op == 0x24))
            joysticks |= 1u << (channel - 12);
        if (channel < 8 || channel > 11) continue;
        if (op == 0xA5 || (op == 0x24 && (page == 0x30 || channel >= 10)))
            paddles |= 1u << ((channel - 8) / 2);
        if (op == 0xB5 && (page == 0x30 || branch == 0x30))
            paddles |= channel == 8 ? 3 : 1u << ((channel - 8) / 2);
    }
    for (size_t i = 0; i + 3 < size; i++) {
        const uint8_t *op = rom + i;
        /* LDA INPT0,Y or BIT INPT0 followed by BMI +2. */
        if (op[0] == 0xB9 && op[2] == 0 && (op[3] == 0x10 || op[3] == 0x30)) {
            if (op[1] == 0x08) paddles |= 1;
            if (op[1] == 0x38) paddles |= 3;
        }
        if (op[0] == 0x24 && op[1] == 0x08 && op[2] == 0x30 && op[3] == 2) paddles |= 1;
    }
    return paddles & ~joysticks;
}

/* The games whose difficulty switches Stella 7.0's DefProps.hxx starts in A,
   by CRC-32 (every other game starts with both in B). */
static uint8_t difficulty(const uint8_t *rom, size_t size) {
    enum { LEFT = 0x40, RIGHT = 0x80 };
    static const struct { uint32_t crc; uint8_t switches; } known[] = {
        {0xe9b05565, LEFT | RIGHT}, {0x8eb5bd72, LEFT | RIGHT}, /* Amidar */
        {0x29d28baf, LEFT},                                     /* Berenstain Bears */
        {0x0603e177, RIGHT},                                    /* Masters of the Universe */
        {0xb70f52dc, RIGHT},                                    /* Mission Survive */
        {0xe9876116, RIGHT},                                    /* Omega Race */
        {0x6aad3f22, RIGHT},                                    /* Steeplechase (Europe) */
        {0x8bcdb222, LEFT | RIGHT},                             /* Stone Age */
        {0xd2cea797, RIGHT},                                    /* Treasure Below */
    };
    uint32_t crc = zip_crc32(rom, size);
    for (size_t i = 0; i < sizeof known / sizeof known[0]; i++)
        if (known[i].crc == crc) return known[i].switches;
    return 0;
}

int a26_controller_mode(const char *value) {
    static const char *const modes[] = {"auto", "joysticks", "left-paddles", "right-paddles", "paddles"};
    for (unsigned i = 0; i < sizeof modes / sizeof modes[0]; i++)
        if (!strcmp(value, modes[i])) return (int)i - 1;
    return -2;
}

static int detect_pal(Atari2600 *a) {
    int score = 0;
    InputFrame input = {0};
    for (unsigned frame = 0; frame < 61 && !a->bus.cpu.jammed; frame++) {
        unsigned before = a->tia.frames;
        for (unsigned player = 0; player < 4; player++) input.pad[player] = frame == 20 ? PAD_A : 0;
        a26_frame(a, &input);
        if (before == a->tia.frames || frame < 10) continue;
        unsigned lines = a->tia.last_scanlines;
        if (lines < 200 || lines > 412) continue;
        /* Score distance from 262/312, including Stella's odd-line penalty. */
        int excess = lines < 262 ? 0 : (int)lines - 262;
        int pal_weight = (lines & 1) ? excess : 2 * excess;
        if (pal_weight > 100) pal_weight = 100;
        score += pal_weight - 50;
    }
    return score > 0;
}

int a26_init(Atari2600 *a, const uint8_t *rom, size_t size, A26CartType type, int pal) {
    memset(a, 0, sizeof *a);
    a26_bus_init(&a->bus);
    a26_tia_init(&a->tia);
    if (pal > 0) a->tia.color_rate = 3546895;
    if (a26_cart_init(&a->bus.cart, rom, size, type)) return -1;
    connect_tia(a);
    a->bus.cart.color_rate = a->tia.color_rate;
    a->pal = pal;
    a->paddle_ports = paddle_ports(rom, size);
    a->difficulty = difficulty(rom, size);
    a->rom_hash = 2166136261u;
    for (size_t i = 0; i < size; i++) a->rom_hash = (a->rom_hash ^ rom[i]) * 16777619u;
    const Cpu6502Program *code = a26_recomp_program.code;
    if (code && code->hash == a->rom_hash && code->size == size &&
        a26_recomp_program.mapper == (int)a->bus.cart.type && a26_recomp_program.pal == pal)
        a->program = code;
    a->audio_lfsr[0] = a->audio_lfsr[1] = 1;
    cpu_reset(&a->bus.cpu);
    if (pal < 0) {
        pal = detect_pal(a);
        return a26_init(a, rom, size, type, pal);
    }
    return 0;
}

static uint8_t direction(uint16_t pad) {
    uint8_t pins = 15;
    if (pad & PAD_UP) pins &= (uint8_t)~1;
    if (pad & PAD_DOWN) pins &= (uint8_t)~2;
    if (pad & PAD_LEFT) pins &= (uint8_t)~4;
    if (pad & PAD_RIGHT) pins &= (uint8_t)~8;
    return pins;
}

static void set_input(Atari2600 *a, const InputFrame *input) {
    a->bus.riot.input_a = 0xFF;
    unsigned player = 0;
    for (unsigned port = 0; port < 2; port++) {
        unsigned pins = 15;
        if ((a->paddle_ports >> port) & 1) {
            for (unsigned j = 0; j < 2; j++, player++) {
                uint8_t *position = &a->tia.paddle[port * 2 + j];
                int x = *position == 255 ? 0 : 127 - *position;
                if (input->stick[player][0]) x = input->stick[player][0];
                else if (input->pad[player] & PAD_LEFT) x -= 4;
                else if (input->pad[player] & PAD_RIGHT) x += 4;
                if (x < -127) x = -127;
                if (x > 127) x = 127;
                *position = (uint8_t)(127 - x);
                if (input->pad[player] & PAD_A) pins &= ~(8u >> j);
            }
            a->tia.fire[port] = 0x80;
        } else {
            pins = direction(input->pad[player]);
            a->tia.fire[port] = (input->pad[player++] & PAD_A) ? 0 : 0x80;
            a->tia.paddle[port * 2] = a->tia.paddle[port * 2 + 1] = 255;
        }
        a->bus.riot.input_a &= (uint8_t)(port == 0 ? (pins << 4) | 15 : 0xF0 | pins);
    }
    a->bus.riot.input_b = (uint8_t)(0x3F | a->difficulty); /* B, or A where the game wants it */
    if (input->pad[0] & PAD_START) a->bus.riot.input_b &= (uint8_t)~1;
    if (input->pad[0] & PAD_SELECT) a->bus.riot.input_b &= (uint8_t)~2;
    for (unsigned i = 0; i < 2; i++) {
        if (!(a->tia.reg[1] & 0x40)) a->tia.input[4 + i] = a->tia.fire[i];
        else if (!a->tia.fire[i]) a->tia.input[4 + i] = 0;
    }
}

static const char *compare_state(const Atari2600 *a, const Atari2600 *b, int frame_complete) {
    Cpu ca = a->bus.cpu, cb = b->bus.cpu;
    ca.bus = cb.bus = NULL;
    if (memcmp(&ca, &cb, sizeof ca)) return "CPU";
    if (a->bus.cart.bank != b->bus.cart.bank || memcmp(a->bus.cart.slice, b->bus.cart.slice, sizeof a->bus.cart.slice))
        return "cartridge bank";
    if (memcmp(a->bus.cart.ram, b->bus.cart.ram, sizeof a->bus.cart.ram)) return "cartridge RAM";
    if (memcmp(&a->bus.riot, &b->bus.riot, sizeof a->bus.riot)) return "RIOT";
    size_t start = offsetof(A26Tia, frame), after = start + sizeof a->tia.frame;
    size_t samples = offsetof(A26Tia, samples), end_samples = samples + sizeof a->tia.samples;
    if (memcmp(&a->tia, &b->tia, start) ||
        memcmp((const uint8_t *)&a->tia + after, (const uint8_t *)&b->tia + after, samples - after) ||
        memcmp((const uint8_t *)&a->tia + end_samples, (const uint8_t *)&b->tia + end_samples,
               sizeof a->tia - end_samples)) return "TIA";
    if (frame_complete && (memcmp(a->tia.frame, b->tia.frame, sizeof a->tia.frame) ||
        memcmp(a->tia.samples, b->tia.samples, a->tia.sample_count * sizeof a->tia.samples[0])))
        return "frame or audio";
    return NULL;
}

static void step(Atari2600 *a) {
    Cpu *cpu = &a->bus.cpu;
    unsigned address = cpu->pc & 0x1FFF;
    unsigned bank = a->bus.cart.bank;
    Cpu6502Block fn = NULL;
    if ((address & 0x1000) && !cpu->poll_prev) {
        if (a->trace) cpu6502_trace_mark(a->trace, bank, cpu->pc);
        if (a->program) fn = a->program->lookup(bank, cpu->pc);
    }
    uint64_t before = cpu->cycles;
    uint16_t pc = cpu->pc;
    unsigned previous_frame = a->tia.frames, count = 1;
    if (fn) count = fn(cpu); else cpu_step(cpu);
    a->total_cycles += cpu->cycles - before;
    if (fn) a->compiled_cycles += cpu->cycles - before;
    if (a->reference) {
        while (count--) cpu_step(&a->reference->bus.cpu);
        const char *difference = compare_state(a, a->reference, a->tia.frames != previous_frame);
        if (difference) {
            fprintf(stderr, "Atari diff: %s diverged at PC $%04X bank %u cycle %llu\n",
                    difference, pc, bank, (unsigned long long)before);
            fprintf(stderr, "compiled: PC=%04X A=%02X X=%02X Y=%02X S=%02X P=%02X bank=%u TIA=%u,%u RIOT=%02X\n",
                    cpu->pc, cpu->a, cpu->x, cpu->y, cpu->s, cpu->p, a->bus.cart.bank,
                    a->tia.x, a->tia.y, a->bus.riot.timer);
            Cpu *ref = &a->reference->bus.cpu;
            fprintf(stderr, "reference: PC=%04X A=%02X X=%02X Y=%02X S=%02X P=%02X bank=%u TIA=%u,%u RIOT=%02X\n",
                    ref->pc, ref->a, ref->x, ref->y, ref->s, ref->p, a->reference->bus.cart.bank,
                    a->reference->tia.x, a->reference->tia.y, a->reference->bus.riot.timer);
            a->diff_failed = 1;
        }
    }
}

void a26_frame(Atari2600 *a, const InputFrame *input) {
    set_input(a, input);
    if (a->reference) set_input(a->reference, input);
    unsigned frame = a->tia.frames;
    a->frame_end = a->bus.cpu.cycles + 76 * 400;
    while (a->tia.frames == frame && a->bus.cpu.cycles < a->frame_end && !a->bus.cpu.jammed && !a->diff_failed)
        step(a);
    if (a->reference && !a->diff_failed) {
        const char *difference = compare_state(a, a->reference, 1);
        if (difference) {
            fprintf(stderr, "Atari diff: %s diverged at frame boundary\n", difference);
            a->diff_failed = 1;
        }
    }
}

/* A26STAT2's layout; A26STAT3 adds the cartridge's slices and RAM after it. */
typedef struct {
    char magic[8];
    uint32_t hash;
    int pal;
    Cpu cpu;
    A26Riot riot;
    A26Tia tia;
    unsigned bank;
    uint32_t audio_phase[2];
    uint16_t audio_lfsr[2];
    unsigned sample_phase;
} A26StateV2;

typedef struct {
    A26StateV2 v2;
    uint8_t slice[4];
    uint8_t ram[2048];
} A26State;

int a26_save(Atari2600 *a, const char *path) {
    A26State state = {0};
    memcpy(state.v2.magic, "A26STAT5", 8);
    state.v2.hash = a->rom_hash;
    state.v2.pal = a->pal;
    state.v2.cpu = a->bus.cpu;
    state.v2.cpu.bus = NULL;
    for (unsigned i = 0; i < 32; i++) {
        state.v2.cpu.read_map[i] = NULL;
        state.v2.cpu.write_map[i] = NULL;
    }
    state.v2.riot = a->bus.riot;
    state.v2.tia = a->tia;
    state.v2.bank = a->bus.cart.bank;
    memcpy(state.v2.audio_phase, a->audio_phase, sizeof state.v2.audio_phase);
    memcpy(state.v2.audio_lfsr, a->audio_lfsr, sizeof state.v2.audio_lfsr);
    state.v2.sample_phase = a->sample_phase;
    memcpy(state.slice, a->bus.cart.slice, sizeof state.slice);
    memcpy(state.ram, a->bus.cart.ram, sizeof state.ram);
    FILE *file = fopen(path, "wb");
    if (!file) return -1;
    int failed = fwrite(&state, sizeof state, 1, file) != 1;
    if (!failed && fwrite(&a->bus.cart.dpc, sizeof a->bus.cart.dpc, 1, file) != 1) failed = 1;
    if (!failed && a->bus.cart.type == A26_CART_3E &&
        fwrite(a->bus.cart.ram3e, sizeof a->bus.cart.ram3e, 1, file) != 1) failed = 1;
    if (!failed && a->bus.cart.type == A26_CART_SC &&
        fwrite(&a->bus.cart.sc, sizeof a->bus.cart.sc, 1, file) != 1) failed = 1;
    if (fclose(file)) failed = 1;
    return failed ? -1 : 0;
}

int a26_load(Atari2600 *a, const char *path) {
    A26State state;
    FILE *file = fopen(path, "rb");
    if (!file) return -1;
    size_t got = fread(&state, 1, sizeof state, file);
    A26Dpc dpc;
    a26_dpc_reset(&dpc);
    int v5 = got >= sizeof state.v2.magic && !memcmp(state.v2.magic, "A26STAT5", 8);
    int bad = v5 && fread(&dpc, sizeof dpc, 1, file) != 1;
    uint8_t ram3e[sizeof a->bus.cart.ram3e];
    if (v5 && a->bus.cart.type == A26_CART_3E && fread(ram3e, sizeof ram3e, 1, file) != 1) bad = 1;
    A26Supercharger sc;
    if (v5 && a->bus.cart.type == A26_CART_SC &&
        (fread(&sc, sizeof sc, 1, file) != 1 || !a26_sc_sane(&sc))) bad = 1;
    if (v5 && fgetc(file) != EOF) bad = 1;
    fclose(file);
    if (bad || got < sizeof state.v2.magic || !a26_dpc_sane(&dpc, a->tia.color_rate)) return -1;
    int legacy = !memcmp(state.v2.magic, "A26STATE", 8);
    int v4 = v5 || !memcmp(state.v2.magic, "A26STAT4", 8);
    int v3 = v4 || !memcmp(state.v2.magic, "A26STAT3", 8);
    if (got != (v3 ? sizeof state : sizeof state.v2)) return -1;
    if (!v3) {  /* older states: no slices, no cartridge RAM */
        memset(state.slice, 0, sizeof state.slice);
        memset(state.ram, 0, sizeof state.ram);
    }
    A26CartType type = a->bus.cart.type;
    unsigned limit = type == A26_CART_E0 ? 8 : type == A26_CART_E7 ? (unsigned)(a->bus.cart.size / 2048) : 256;
    if (type == A26_CART_3E && (state.slice[1] > 1 || (state.slice[1] && state.slice[0] >= 32))) return -1;
    if (state.slice[0] >= limit || state.slice[1] >= (type == A26_CART_E7 ? 4u : limit) ||
        state.slice[2] >= limit || state.slice[3]) return -1;
    if ((!legacy && !v3 && memcmp(state.v2.magic, "A26STAT2", 8)) || state.v2.hash != a->rom_hash ||
        state.v2.pal != a->pal || state.v2.bank >= a->bus.cart.banks || state.v2.tia.x >= 228 ||
        state.v2.tia.y >= A26_HEIGHT || state.v2.tia.sample_count > 2048 ||
        state.v2.tia.color_rate != (unsigned)(a->pal ? 3546895 : 3579545) ||
        (state.v2.riot.divider != 1 && state.v2.riot.divider != 8 &&
         state.v2.riot.divider != 64 && state.v2.riot.divider != 1024)) return -1;
    if (legacy) {
        state.v2.tia.pf_pixel = state.v2.tia.pf_reflect = state.v2.tia.rsync_skip = state.v2.tia.next_hmove = 0;
        state.v2.tia.motion_counter = state.v2.tia.moving = 0;
        state.v2.tia.audio_clock = (uint8_t)state.v2.tia.x;
    }
    if (!v4) {
        state.v2.tia.paddle_clocks = 0;
        state.v2.tia.scanlines = (uint16_t)state.v2.tia.y;
        state.v2.tia.last_scanlines = 0;
        memset(state.v2.tia.paddle, 255, sizeof state.v2.tia.paddle);
    }
    if (state.v2.tia.paddle_clocks > A26_PADDLE_MAX_CLOCKS + 1) return -1;
    if (state.v2.tia.pf_pixel > 1 || state.v2.tia.pf_reflect > 1 ||
        state.v2.tia.rsync_skip > state.v2.tia.x || state.v2.tia.next_hmove > 6 ||
        state.v2.tia.motion_counter > 16 || state.v2.tia.moving > 0x1F || state.v2.tia.audio_clock >= 228 ||
        (state.v2.tia.next_hmove && state.v2.tia.next_hmove <= state.v2.tia.pending_delay[0x2A])) return -1;
    for (unsigned i = 0; i < 5; i++)
        if ((unsigned)state.v2.tia.position[i] >= A26_WIDTH) return -1;
    unsigned pending = 0;
    for (unsigned i = 0; i < 64; i++) {
        if (state.v2.tia.pending_delay[i] > (i >= sizeof state.v2.tia.reg ? 0 : i == 0x2A ? 6 : 2)) return -1;
        if (state.v2.tia.pending_delay[i]) pending++;
    }
    if (pending != state.v2.tia.pending_count) return -1;
    a->bus.cpu = state.v2.cpu;
    for (unsigned i = 0; i < 32; i++) {
        a->bus.cpu.read_map[i] = NULL;
        a->bus.cpu.write_map[i] = NULL;
    }
    a->bus.riot = state.v2.riot;
    a->tia = state.v2.tia;
    a->bus.cart.bank = state.v2.bank;
    a->bus.cart.dpc = dpc;
    if (v5 && type == A26_CART_SC) a->bus.cart.sc = sc;
    if (v5 && type == A26_CART_3E) memcpy(a->bus.cart.ram3e, ram3e, sizeof ram3e);
    if (v3) {
        memcpy(a->bus.cart.slice, state.slice, sizeof state.slice);
        memcpy(a->bus.cart.ram, state.ram, sizeof state.ram);
    }
    memcpy(a->audio_phase, state.v2.audio_phase, sizeof a->audio_phase);
    memcpy(a->audio_lfsr, state.v2.audio_lfsr, sizeof a->audio_lfsr);
    a->sample_phase = state.v2.sample_phase;
    connect_tia(a);
    return 0;
}
