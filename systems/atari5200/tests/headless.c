#include "machine.h"
#include "a52_palette.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static A52Machine machine, reference;
static uint8_t buffer[A52_MAX_ROM + 17], bios[2049];

static size_t read_file(const char *path, uint8_t *buffer, size_t capacity) {
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    size_t size = fread(buffer, 1, capacity, file);
    int failed = ferror(file);
    fclose(file);
    return failed || size == capacity ? 0 : size;
}

static int playing;

/* Scripted play: Start now and then, a digit, the stick around, both fire buttons. */
static int scripted;  /* --script: its input, not --play's */
static void script_play(A52Machine *m, unsigned long frame);
static void play(A52Machine *m, unsigned long frame) {
    if (scripted) {
        script_play(m, frame);
        return;
    }
    if (!playing) return;
    static const uint8_t way[][2] = {{A52_POT_MAX, A52_POT_CENTER}, {A52_POT_CENTER, A52_POT_MAX},
                                     {A52_POT_MIN, A52_POT_CENTER}, {A52_POT_CENTER, A52_POT_MIN},
                                     {A52_POT_CENTER, A52_POT_CENTER}};
    unsigned long at = frame % 600;
    const uint8_t *to = way[frame / 40 % 5];
    A52Pad pad = {to[0], to[1], frame % 16 < 6, frame % 48 > 38, 0};
    if (at >= 200 && at < 206) pad.key = 0x39; /* Start */
    else if (at >= 100 && at < 106) pad.key = 0x3f; /* 1 */
    const A52Pad pads[4] = {pad, pad, pad, pad};
    a52_input(m, pads);
}

/* --script FILE: player 1's input as tools/reference/a5200_mame.py gives MAME the same.
 * A line: FRAME LENGTH INPUT [VALUE], from frame FRAME (0 is the first) for
 * LENGTH frames; INPUT is start, pause, reset, star, hash, 0-9, fire1, fire2,
 * or x / y with the stick's VALUE (0-228, 114 the centre). "snap F ...": the
 * frames whose picture --snaps writes (after F frames have run). "unplugged":
 * players 2-4 have no controller, their sticks read 228 (Altirra's default).
 * '#' starts a comment. */
enum { SCRIPT_MAX = 512, SNAP_MAX = 64 };
static struct { unsigned long at, length; int input, value; } script[SCRIPT_MAX];
static int script_count, scripted;
static unsigned long snaps[SNAP_MAX];
static int snap_count;
static int unplugged; /* "unplugged": every stick reads 228, as with no controller (Altirra's harness) */
enum { IN_KEY, IN_FIRE1, IN_FIRE2, IN_X, IN_Y };

static int script_load(const char *path) {
    static const struct { const char *name; int code; } KEYS[] = {
        {"start", 0x39}, {"pause", 0x31}, {"reset", 0x29}, {"star", 0x27}, {"hash", 0x23}, {"0", 0x25}, {"1", 0x3f},
        {"2", 0x3d}, {"3", 0x3b}, {"4", 0x37}, {"5", 0x35}, {"6", 0x33}, {"7", 0x2f}, {"8", 0x2d}, {"9", 0x2b}};
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[256];
    int bad = 0, n = 0;
    while (!bad && fgets(line, sizeof line, f)) {
        n++;
        char *hash = strchr(line, '#');
        if (hash) *hash = 0;
        char word[16];
        unsigned long at, length;
        int value = 0, used = 0;
        if (sscanf(line, " %15s", word) != 1) continue;
        if (!strcmp(word, "unplugged")) {
            unplugged = 1;
            continue;
        }
        if (!strcmp(word, "snap")) {
            char *p = line + strspn(line, " \t") + 4;
            while (sscanf(p, " %lu%n", &at, &used) == 1 && snap_count < SNAP_MAX) snaps[snap_count++] = at, p += used;
            continue;
        }
        int got = sscanf(line, " %lu %lu %15s %d", &at, &length, word, &value);
        if (got < 3 || script_count == SCRIPT_MAX) { bad = 1; break; }
        int input = -1;
        for (size_t k = 0; k < sizeof KEYS / sizeof *KEYS; k++)
            if (!strcmp(word, KEYS[k].name)) input = IN_KEY, value = KEYS[k].code;
        if (!strcmp(word, "fire1")) input = IN_FIRE1;
        if (!strcmp(word, "fire2")) input = IN_FIRE2;
        if (!strcmp(word, "x") || !strcmp(word, "y")) {
            input = word[0] == 'x' ? IN_X : IN_Y;
            if (got < 4 || value < 0 || value > 228) input = -1;
        }
        if (input < 0) { bad = 1; break; }
        script[script_count].at = at, script[script_count].length = length;
        script[script_count].input = input, script[script_count].value = value;
        script_count++;
    }
    fclose(f);
    if (bad) fprintf(stderr, "%s:%d: not a script line\n", path, n);
    return bad ? -1 : 0;
}

/* Player 1 at frame, from the script; the others idle. */
static void script_play(A52Machine *m, unsigned long frame) {
    const uint8_t rest = unplugged ? A52_POT_MAX : A52_POT_CENTER;
    A52Pad pad = {A52_POT_CENTER, A52_POT_CENTER, 0, 0, 0}, idle = {rest, rest, 0, 0, 0};
    for (int i = 0; i < script_count; i++) {
        if (frame < script[i].at || frame >= script[i].at + script[i].length) continue;
        switch (script[i].input) {
        case IN_KEY: pad.key = (uint8_t)script[i].value; break;
        case IN_FIRE1: pad.fire = 1; break;
        case IN_FIRE2: pad.fire2 = 1; break;
        case IN_X: pad.x = (uint8_t)script[i].value; break;
        default: pad.y = (uint8_t)script[i].value; break;
        }
    }
    const A52Pad pads[4] = {pad, idle, idle, idle};
    a52_input(m, pads);
}

/* The part a TV shows, as the window: 336 x 224. */
static int write_ppm(const A52Machine *m, const char *path) {
    FILE *f = fopen(path, "wb");
    if (f) {
        fprintf(f, "P6\n336 224\n255\n");
        for (int y = 8; y < 232; ++y)
            for (int x = 24; x < 360; ++x) {
                uint32_t rgb = a52_palette_color(m->video.frame[y][x]);
                putc((int)(rgb >> 16 & 255), f), putc((int)(rgb >> 8 & 255), f), putc((int)(rgb & 255), f);
            }
    }
    if (!f || ferror(f) | fclose(f)) {
        perror(path);
        return 1;
    }
    return 0;
}

enum { RUN_ON = 120 };

/* Whether two files hold the same bytes. */
static int same_files(const char *a, const char *b) {
    FILE *f = fopen(a, "rb"), *g = fopen(b, "rb");
    int same = f && g, c = 0;
    while (same && c != EOF) {
        c = fgetc(f);
        same = c == fgetc(g);
    }
    if (f) fclose(f);
    if (g) fclose(g);
    return same;
}

static void run_on(A52Machine *m, unsigned long at) {
    for (unsigned long i = 0; i < RUN_ON; ++i) {
        play(m, at + i);
        a52_frame(m);
    }
}

/* Saves, runs on, and loads into a machine just made (the interpreter) and
 * into the one that saved: each must run on to the same machine. */
static int state_check(A52Machine *m, A52Machine *fresh, const char *path, unsigned long at) {
    static char after[4096], other[4096], err[128];
    snprintf(after, sizeof after, "%s.after", path);
    snprintf(other, sizeof other, "%s.other", path);
    int bad = a52_state_save(m, path);
    run_on(m, at);
    bad |= a52_state_save(m, after);
    memset(fresh->ram, 0xa5, sizeof fresh->ram);
    if (a52_state_load(fresh, path, err, sizeof err)) bad = 1, printf("state: %s\n", err);
    run_on(fresh, at);
    bad |= a52_state_save(fresh, other) || !same_files(after, other);
    bad |= a52_state_load(m, path, err, sizeof err);
    run_on(m, at);
    bad |= a52_state_save(m, other) || !same_files(after, other);
    /* a damaged file, or another game's, must be refused and change nothing */
    FILE *f = fopen(path, "r+b");
    if (f) {
        fseek(f, 200, SEEK_SET);
        int c = fgetc(f);
        fseek(f, 200, SEEK_SET);
        fputc(c ^ 1, f);
        fclose(f);
    }
    bad |= !a52_state_load(m, path, err, sizeof err);
    bad |= a52_state_save(m, other) || !same_files(after, other);
    remove(after);
    remove(other);
    remove(path);
    printf("state: %s\n", bad ? "DIFFERENT" : "the same after 120 frames, 2 loads, damage refused");
    return bad;
}

int main(int argc, char **argv) {
    char *end = NULL;
    errno = 0;
    unsigned long frames = argc >= 4 ? strtoul(argv[3], &end, 10) : 0;
    const char *capture = NULL, *trace = NULL, *state = NULL, *ppm = NULL, *snap_dir = NULL;
    int diff = 0;
    if (argc < 4 || errno || !end || *end || !frames || frames > 1000000) goto usage;
    for (int i = 4; i < argc; ++i) {
        if (!strcmp(argv[i], "--diff")) diff = 1;
        else if (!strcmp(argv[i], "--play")) playing = 1;
        else if (!strcmp(argv[i], "--ppm") && i + 1 < argc) ppm = argv[++i];
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) {
            if (script_load(argv[++i])) return 2;
            scripted = 1;
        } else if (!strcmp(argv[i], "--snaps") && i + 1 < argc) snap_dir = argv[++i];
        else if (!strcmp(argv[i], "--state") && i + 1 < argc) state = argv[++i];
        else if (!strcmp(argv[i], "--trace") && i + 1 < argc) trace = argv[++i];
        else if (argv[i][0] != '-' && !capture) capture = argv[i];
        else goto usage;
    }
    if (trace && (!strcmp(trace, argv[1]) || !strcmp(trace, argv[2]) ||
                  (capture && !strcmp(trace, capture)))) goto usage;

    const uint8_t *rom = buffer;
    size_t size;
    int bootstrap = !strcmp(argv[1], "--cart-boot");
    int embedded = !strcmp(argv[1], "--embedded");
    if (embedded) {
#ifdef ATARI_RECOMPILED
        rom = cpu6502_program.image;
        size = rom ? cpu6502_program.size : 0;
#else
        size = 0;
#endif
        if (!size) {
            fprintf(stderr, "no embedded Atari 5200 cartridge\n");
            return 1;
        }
    } else size = read_file(argv[2], buffer, sizeof buffer);
    uint32_t hash = cpu6502_rom_hash(rom, size);
    size_t bios_size;
    if (bootstrap) {
        if (!trace || diff || capture) goto usage;
        /* Trace cartridge code without redistributing the real BIOS. A real
         * BIOS run may find additional entries and can supply its own trace. */
        const uint8_t entry[] = {0x6c, 0xfe, 0xbf}; /* JMP ($BFFE) */
        memcpy(bios, entry, sizeof entry);
        bios[0x7fb] = bios[0x7fd] = bios[0x7ff] = 0xf8;
        bios_size = 2048;
    } else bios_size = read_file(argv[embedded ? 2 : 1], bios, sizeof bios);
    if (a52_init(&machine, rom, size, bios, bios_size)) {
        fprintf(stderr, "expected a 2048-byte Atari 5200 BIOS and a supported cartridge image\n");
        return 1;
    }
#ifdef ATARI_RECOMPILED
    if (size != cpu6502_program.size || hash != cpu6502_program.hash) {
        fprintf(stderr, "cartridge does not match the recompiled program\n");
        return 1;
    }
    machine.recomp.program = &cpu6502_program;
#endif
    if (diff && !machine.recomp.program) {
        fprintf(stderr, "--diff requires a recompiled build\n");
        return 2;
    }
    if (diff) {
        memcpy(&reference, &machine, sizeof reference);
        a52_resume(&reference);
        reference.recomp = (Cpu6502RecompRun){0};
    }
    static Cpu6502Trace traced;
    if (trace) machine.recomp.trace = &traced;
    FILE *out = capture ? fopen(capture, "wb") : NULL;
    if (capture && !out) {
        perror(capture);
        return 1;
    }
    int failed = 0;
    for (unsigned long i = 0; i < frames; ++i) {
        play(&machine, i);
        if (diff) play(&reference, i);
        if (a52_diff_frame(&machine, diff ? &reference : NULL)) {
            failed = 1;
            break;
        }
        if (bootstrap && machine.cpu.jammed) break;
        for (int s = 0; snap_dir && s < snap_count; s++)
            if (snaps[s] == i + 1) {
                char path[1024];
                snprintf(path, sizeof path, "%s/%05lu.ppm", snap_dir, i + 1);
                failed |= write_ppm(&machine, path);
                snprintf(path, sizeof path, "%s/%05lu.ram", snap_dir, i + 1);  /* the 16 KB of RAM, to find where MAME and ours part */
                FILE *ram = fopen(path, "wb");
                failed |= !ram || fwrite(machine.ram, sizeof machine.ram, 1, ram) != 1 || fclose(ram);
            }
        if (out && fwrite(machine.video.frame, sizeof machine.video.frame, 1, out) != 1) {
            perror(capture);
            failed = 1;
            break;
        }
    }
    if (ppm && !failed) failed = write_ppm(&machine, ppm);
    if (out && fclose(out)) {
        perror(capture);
        failed = 1;
    }
    printf("frames=%u pc=%04x jammed=%u\n", machine.frames,
           (unsigned)machine.cpu.pc, (unsigned)machine.cpu.jammed);
    if (trace && !failed && cpu6502_trace_write(trace, &traced, hash)) {
        fprintf(stderr, "could not write trace %s\n", trace);
        failed = 1;
    }
    if (machine.recomp.program) {
        printf("compiled instructions=%llu blocks=%llu\n",
               (unsigned long long)machine.recomp.instructions,
               (unsigned long long)machine.recomp.blocks);
        printf("compiled cycles=%llu total cycles=%llu\n",
               (unsigned long long)machine.recomp.cycles,
               (unsigned long long)machine.cpu.cycles);
        if (diff && !machine.recomp.instructions) {
            fprintf(stderr, "--diff executed no recompiled instructions\n");
            failed = 1;
        }
    }
    if (state && !failed)
        failed = a52_init(&reference, rom, size, bios, bios_size) || state_check(&machine, &reference, state, frames);
    return failed || (!bootstrap && machine.cpu.jammed);

usage:
    fprintf(stderr, "usage: atari5200_headless {BIOS ROM|--embedded BIOS|--cart-boot ROM} FRAMES [raw-frames] [--trace FILE] [--diff] [--play] [--script FILE] [--snaps DIR] [--state FILE] [--ppm FILE]\n");
    return 2;
}
