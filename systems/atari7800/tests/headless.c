#include "image.h"
#include "a78_palette.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int a78_run_2600(const uint8_t *rom, size_t size, unsigned long frames, const char *ppm);

static size_t load(const char *path, uint8_t *bytes, size_t capacity) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(bytes, 1, capacity, f);
    if (ferror(f) || fgetc(f) != EOF || ferror(f)) n = 0;
    fclose(f);
    return n;
}

#ifdef ATARI_RECOMPILED
#define EMBEDDED_NAME cpu6502_program.name
#else
#define EMBEDDED_NAME ""
#endif

static int playing;

/* Scripted play: Reset now and then, the joystick around, both buttons. */
static void play(A78Machine *m, unsigned long frame) {
    if (!playing) return;
    static const uint8_t way[] = {A78_RIGHT, A78_DOWN, A78_LEFT, A78_UP, 0};
    unsigned long at = frame % 600;
    uint8_t pad = way[frame / 40 % 5];
    if (frame % 16 < 6) pad |= A78_BUTTON1;
    if (frame % 48 > 38) pad |= A78_BUTTON2;
    a78_input(m, pad, pad, (uint8_t)(at >= 200 && at < 206 ? A78_RESET : at >= 100 && at < 106 ? A78_SELECT : 0));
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

static void run_on(A78Machine *m, unsigned long at) {
    for (unsigned long i = 0; i < RUN_ON; ++i) {
        play(m, at + i);
        a78_frame(m);
    }
}

/* Saves, runs on, and loads into a machine just made (the interpreter) and
 * into the one that saved: each must run on to the same machine. */
static int state_check(A78Machine *m, A78Machine *fresh, const char *path, unsigned long at) {
    static char after[4096], other[4096], err[128];
    snprintf(after, sizeof after, "%s.after", path);
    snprintf(other, sizeof other, "%s.other", path);
    int bad = a78_state_save(m, path);
    run_on(m, at);
    bad |= a78_state_save(m, after);
    memset(fresh->ram, 0xa5, sizeof fresh->ram);
    if (a78_state_load(fresh, path, err, sizeof err)) bad = 1, printf("state: %s\n", err);
    run_on(fresh, at);
    bad |= a78_state_save(fresh, other) || !same_files(after, other);
    bad |= a78_state_load(m, path, err, sizeof err);
    run_on(m, at);
    bad |= a78_state_save(m, other) || !same_files(after, other);
    /* a damaged file, or another game's, must be refused and change nothing */
    FILE *f = fopen(path, "r+b");
    if (f) {
        fseek(f, 200, SEEK_SET);
        int c = fgetc(f);
        fseek(f, 200, SEEK_SET);
        fputc(c ^ 1, f);
        fclose(f);
    }
    bad |= !a78_state_load(m, path, err, sizeof err);
    bad |= a78_state_save(m, other) || !same_files(after, other);
    remove(after);
    remove(other);
    remove(path);
    printf("state: %s\n", bad ? "DIFFERENT" : "the same after 120 frames, 2 loads, damage refused");
    return bad;
}

int main(int argc, char **argv) {
    static uint8_t buffer[A78_IMAGE_CAPACITY], bios[16384];
    static A78Machine machine, reference;
    const char *trace = NULL;
    const char *state = NULL;
    int diff = 0;
    const char *ppm = NULL, *bios_path = NULL, *indices = NULL, *audio = NULL;
    unsigned long frames = 60;
    int compatibility = 0;
    if (argc < 2) goto usage;
    for (int i = 2; i < argc; ++i) {
        const char *option = argv[i];
        if (!strcmp(option, "--2600")) {
            compatibility = 1;
            continue;
        }
        if (!strcmp(option, "--diff")) {
            diff = 1;
            continue;
        }
        if (!strcmp(option, "--play")) {
            playing = 1;
            continue;
        }
        if (i + 1 == argc) goto usage;
        const char *arg = argv[++i];
        if (!strcmp(option, "--trace")) trace = arg;
        else if (!strcmp(option, "--state")) state = arg;
        else if (!strcmp(option, "--ppm")) ppm = arg;
        else if (!strcmp(option, "--indices")) indices = arg;
        else if (!strcmp(option, "--audio")) audio = arg;
        else if (!strcmp(option, "--bios")) bios_path = arg;
        else if (!strcmp(option, "--frames")) {
            char *end;
            frames = strtoul(arg, &end, 10);
            if (*end || !frames || frames > 1000000) goto usage;
        } else goto usage;
    }
    const uint8_t *image = buffer;
    size_t size;
    int embedded = !strcmp(argv[1], "--embedded");
    if (embedded) {
#ifdef ATARI_RECOMPILED
        image = cpu6502_program.image;
        size = image ? cpu6502_program.size : 0;
#else
        size = 0;
#endif
        if (!size) {
            fprintf(stderr, "no embedded Atari 7800 cartridge\n");
            return 1;
        }
    } else size = load(argv[1], buffer, sizeof buffer);
    uint32_t hash = cpu6502_rom_hash(image, size);
    if (compatibility) {
        if (embedded || bios_path || indices || audio || trace || diff) goto usage;
        return a78_run_2600(image, size, frames, ppm);
    }
    A78Image game;
    if (a78_image_parse(&game, image, size)) {
        fprintf(stderr, "unsupported A78 cartridge image\n");
        return 1;
    }
    /* as the window: a dump without a header has only its name to say */
    if (strstr(embedded ? EMBEDDED_NAME : argv[1], "(Europe)")) game.pal = 1;
    size_t bios_size = bios_path ? load(bios_path, bios, sizeof bios) : 0;
    if ((bios_path && !bios_size) || a78_init_with_pokey(&machine, game.rom, game.size, game.type, bios, bios_size, game.pal, game.pokey, game.ram_mask)) {
        fprintf(stderr, "cannot load cartridge or BIOS\n");
        return 1;
    }
    if (indices && ppm && !strcmp(indices, ppm)) goto usage;
    if (audio && ((indices && !strcmp(audio, indices)) || (ppm && !strcmp(audio, ppm))))
        goto usage;
    if (trace && (!strcmp(trace, argv[1]) || (bios_path && !strcmp(trace, bios_path)) ||
                  (indices && !strcmp(trace, indices)) ||
                  (ppm && !strcmp(trace, ppm)) || (audio && !strcmp(trace, audio)))) goto usage;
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
        a78_resume(&reference);
        reference.recomp = (Cpu6502RecompRun){0};
    }
    static Cpu6502Trace traced;
    if (trace) machine.recomp.trace = &traced;
    FILE *capture = indices ? fopen(indices, "wb") : NULL;
    if (indices && !capture) {
        perror(indices);
        return 1;
    }
    FILE *pcm = audio ? fopen(audio, "wb") : NULL;
    if (audio && !pcm) {
        perror(audio);
        if (capture) fclose(capture);
        return 1;
    }
    FILE *ram_log = getenv("A78_RAM") ? fopen(getenv("A78_RAM"), "wb") : NULL;  /* the RAM after every frame */
    int failed = 0;
    for (unsigned long i = 0; i < frames; ++i) {
        play(&machine, i);
        if (diff) play(&reference, i);
        if (ram_log) fwrite(machine.ram, 1, sizeof machine.ram, ram_log);
        if (a78_diff_frame(&machine, diff ? &reference : NULL)) {
            failed = 1;
            break;
        }
        if (capture && fwrite(machine.maria.pixels, 1, sizeof machine.maria.pixels, capture)
                       != sizeof machine.maria.pixels) {
            perror(indices);
            failed = 1;
            break;
        }
        if (pcm) {
            uint8_t bytes[2 * (sizeof machine.tia.samples / sizeof machine.tia.samples[0])];
            for (unsigned sample = 0; sample < machine.tia.sample_count; ++sample) {
                float level = machine.tia.samples[sample];
                unsigned value = (unsigned)((level > 1.0f ? 1.0f : level) * 32767.0f);
                bytes[2 * sample] = (uint8_t)value;
                bytes[2 * sample + 1] = (uint8_t)(value >> 8);
            }
            if (fwrite(bytes, 2, machine.tia.sample_count, pcm) != machine.tia.sample_count) {
                perror(audio);
                failed = 1;
                break;
            }
        }
    }
    if (ram_log) fclose(ram_log);
    if (capture && fclose(capture)) {
        perror(indices);
        failed = 1;
    }
    if (pcm && fclose(pcm)) {
        perror(audio);
        failed = 1;
    }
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
    if (state && !failed) {
        failed = a78_init_with_pokey(&reference, game.rom, game.size, game.type, bios, bios_size, game.pal,
                                     game.pokey, game.ram_mask) ||
                 state_check(&machine, &reference, state, frames);
    }
    if (failed) return 1;
    if (ppm) {
        FILE *f = fopen(ppm, "wb");
        if (!f) return 1;
        fprintf(f, "P6\n%d %d\n255\n", A78_WIDTH, game.pal ? A78_HEIGHT : A78_NTSC_LINES);
        for (size_t i = 0; i < (size_t)A78_WIDTH * (unsigned)(game.pal ? A78_HEIGHT : A78_NTSC_LINES); ++i) {
            uint32_t rgb = a78_palette_color(machine.maria.pixels[i], game.pal);
            uint8_t pixel[] = {(uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb};
            fwrite(pixel, 1, sizeof pixel, f);
        }
        int error = ferror(f);
        if (fclose(f) || error) return 1;
    }
    printf("%u frames, PC=%04x%s\n", machine.frames, (unsigned)machine.cpu.pc,
           machine.cpu.jammed ? " (CPU jammed)" : "");
    return machine.cpu.jammed ? 1 : 0;

usage:
    fprintf(stderr, "usage: atari7800_headless ROM|--embedded [--2600 | --bios FILE] [--frames N] [--ppm FILE] [--indices FILE] [--audio FILE] [--trace FILE] [--diff] [--play] [--state FILE]\n"
                    "  --audio writes 44100 Hz mono signed 16-bit little-endian PCM.\n"
                    "  --indices writes one byte per pixel for each 320x292 Atari 7800 frame (NTSC uses the first 242 lines).\n");
    return 2;
}
