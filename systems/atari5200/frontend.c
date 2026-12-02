/* The Atari 5200 behind core/frontend/system.h: a cartridge, the BIOS (found
 * by its contents beside the game or the program), and two controllers: the
 * stick on the D-pad, the upper fire button on A, the lower one on B, Start,
 * Pause on Select, * and # on L and R, the digits on the keyboard's. */
#include <SDL3/SDL.h>

#include "a52_palette.h"
#include "machine.h"
#include "system.h"
#include "zip.h"

#ifndef APP_NAME
#define APP_NAME "atari5200"
#endif

static const SettingOption SETTINGS[] = {
    {"stick_response", "Stick response", "1=Linear|2=Squared|3=Cubed", "2",
     "How a gamepad's left stick moves the 5200's: linear, as far as it is pushed;\n"
     "squared or cubed, finer near the centre (a pad's stick is short, the\n"
     "5200's long), all the way at the end either way.", 1},
    {NULL, NULL, NULL, NULL, NULL, 0},
};
static int stick_response = 2;

/* KBCODEs of the keypad */
enum { KEY_STAR = 0x27, KEY_HASH = 0x23, KEY_START = 0x39, KEY_PAUSE = 0x31, KEY_RESET = 0x29 };
enum { DIGIT_FRAMES = 6, LINES = 224, TOP = 8, FIRST_COL = 24, COLS = 336 };

static A52Machine m;
static char misses_path[1024];
static Cpu6502Trace *misses;  /* a recompiled game: the code interpreted, for the next build */

#ifdef ATARI_RECOMPILED
/* The recompiled program, if the file loaded is the one it was made from. */
static const Cpu6502Program *program_of(const uint8_t *image, size_t size) {
    return size == cpu6502_program.size && cpu6502_rom_hash(image, size) == cpu6502_program.hash ? &cpu6502_program : NULL;
}
#endif

/* Links the recompiled code, after every init: that clears the machine. */
static void link_program(const uint8_t *image, size_t size) {
#ifdef ATARI_RECOMPILED
    m.recomp.program = program_of(image, size);
#else
    (void)image, (void)size;
#endif
    m.recomp.trace = misses;
}

static uint8_t *rom, bios[2048];
static size_t rom_size;
/* shortcut: a digit is not in recordings, until one needs it (InputFrame has bits 12-15 free) */
static SDL_AtomicInt digit;
static int digit_left;
static uint8_t digit_key;

static int sys_setting(const char *key, const char *value) {
    if (SDL_strcmp(key, "stick_response")) return 0;
    const int v = SDL_atoi(value);
    if (v < 1 || v > 3) return 0;
    stick_response = v;
    return 1;
}

static int bios_crc(const uint8_t *d) {
    uint32_t crc = zip_crc32(d, sizeof bios);
    return crc == 0x4248d3e3 || crc == 0xc2ba2613;  /* the four- and the two-port console's */
}

/* any file in folder with the BIOS's contents, also inside a zip: 1 if found */
static int find_bios(const char *folder) {
    int n = 0, found = 0;
    char **names = SDL_GlobDirectory(*folder ? folder : ".", "*", 0, &n);
    for (int i = 0; i < n && !found; i++) {
        char path[2048];
        SDL_PathInfo pi;
        SDL_snprintf(path, sizeof path, "%s%s", folder, names[i]);
        if (!SDL_GetPathInfo(path, &pi) || pi.type != SDL_PATHTYPE_FILE) continue;
        int zipped = SDL_strlen(names[i]) > 4 && !SDL_strcasecmp(names[i] + SDL_strlen(names[i]) - 4, ".zip");
        if (pi.size != sizeof bios && !(zipped && pi.size <= 65536)) continue;
        size_t size;
        uint8_t *d = SDL_LoadFile(path, &size);
        if (!d) continue;
        Zip z;
        if (size == sizeof bios && bios_crc(d)) SDL_memcpy(bios, d, sizeof bios), found = 1;
        else if (zipped && !zip_open(&z, d, size)) {
            const ZipEntry *e = zip_find_crc(&z, 0x4248d3e3, sizeof bios);
            if (!e) e = zip_find_crc(&z, 0xc2ba2613, sizeof bios);
            found = e && !zip_read(&z, e, bios);
            zip_close(&z);
        }
        SDL_free(d);
    }
    SDL_free(names);
    return found;
}

/* The file at *path, or the game built in when there is none (then *path is
 * its name and beside where its saves go). NULL if it cannot be read. */
static uint8_t *load_rom(const char **path, size_t *size, char *beside, size_t length, const Settings *settings) {
    *beside = 0;
#ifdef ATARI_RECOMPILED
    if (settings->record_misses) misses = SDL_calloc(1, sizeof *misses);
    SDL_snprintf(misses_path, sizeof misses_path, "%s%s.misses", SDL_GetBasePath(), APP_NAME);
    if (!*path && cpu6502_program.image) {
        *path = cpu6502_program.name;
        SDL_snprintf(beside, length, "%s%s", SDL_GetBasePath(), *path);
        *size = cpu6502_program.size;
        uint8_t *copy = SDL_malloc(*size);
        return copy ? SDL_memcpy(copy, cpu6502_program.image, *size) : NULL;
    }
#else
    (void)length, (void)settings;
#endif
    return *path ? SDL_LoadFile(*path, size) : NULL;
}

static int sys_open(const char *path, const Settings *settings, SysInfo *info, char *err, size_t errlen) {
    char beside[1024];
    rom = load_rom(&path, &rom_size, beside, sizeof beside, settings);
    const char *base = *beside ? beside : path;
    if (!path) return SDL_snprintf(err, errlen, "usage: %s game.a52 [--frames N] [--record FILE] [--replay FILE]", APP_NAME), 2;
    const char *name = path;
    for (const char *p = path; *p; p++)
        if (*p == '/' || *p == '\\') name = p + 1;
    char folder[1024];
    SDL_strlcpy(folder, path, SDL_min(sizeof folder, (size_t)(name - path) + 1));
    if (!find_bios(folder) && !find_bios(SDL_GetBasePath()))
        return SDL_snprintf(err, errlen, "The Atari 5200 needs its BIOS (2 KB, CRC 4248d3e3) in the game's folder\n"
                                         "or beside the program, under any name."), 1;
    if (!rom) return SDL_snprintf(err, errlen, "%s: %s", path, SDL_GetError()), 1;
    if (a52_init(&m, rom, rom_size, bios, sizeof bios)) {
        SDL_free(rom), rom = NULL;
        return SDL_snprintf(err, errlen, "%s: not an Atari 5200 cartridge this version plays", path), 1;
    }
    link_program(rom, rom_size);
    digit_left = 0;
    SDL_SetAtomicInt(&digit, 0);
    SDL_strlcpy(info->name, name, sizeof info->name);
    SDL_strlcpy(info->tag, "Atari 5200", sizeof info->tag);
    SDL_snprintf(info->state_path, sizeof info->state_path, "%s.state", base);
    info->width = info->cols = COLS;
    info->height = info->lines = LINES;
    info->fps = (double)A52_CLOCK / (A52_CYCLES * A52_LINES);
    info->aspect = 6.0 / 7;
    info->sample_rate = A52_RATE;
    info->channels = 1;
    info->analog = 1;  /* its stick: the pads' sticks, in proportion */
    return 0;
}

static void sys_reset(void) {
    (void)a52_init(&m, rom, rom_size, bios, sizeof bios);
    link_program(rom, rom_size);
}

/* A stick's -127..127 as a pot, after the response curve (stick_response:
 * v, v^2 or v^3 scaled back to 127): the centre and the ends as the D-pad gives them. */
static uint8_t pot_of(int v) {
    for (int i = 1, s = v; i < stick_response; i++) v = v * SDL_abs(s) / 127;
    return (uint8_t)(v < 0 ? A52_POT_CENTER + v * (A52_POT_CENTER - A52_POT_MIN) / 127
                           : A52_POT_CENTER + v * (A52_POT_MAX - A52_POT_CENTER) / 127);
}

/* The 5200's stick is analog: a pad's stick moves it in proportion; the
 * D-pad (or keys) pushes it to the ends, as when no stick is off centre. */
static A52Pad pad_of(uint16_t in, const int8_t stick[2]) {
    A52Pad p = {A52_POT_CENTER, A52_POT_CENTER, (in & PAD_A) != 0, (in & PAD_B) != 0, 0};
    if (in & PAD_LEFT) p.x = A52_POT_MIN;
    if (in & PAD_RIGHT) p.x = A52_POT_MAX;
    if (in & PAD_UP) p.y = A52_POT_MIN;
    if (in & PAD_DOWN) p.y = A52_POT_MAX;
    if (stick[0]) p.x = pot_of(stick[0]);  /* the stick also sets the D-pad bits past halfway: its value wins */
    if (stick[1]) p.y = pot_of(stick[1]);
    p.key = in & PAD_START ? KEY_START : in & PAD_SELECT ? KEY_PAUSE : in & PAD_L ? KEY_STAR : in & PAD_R ? KEY_HASH
          : in & (PAD_X | PAD_Y) ? KEY_RESET : 0;
    return p;
}

static int sys_frame(const InputFrame *in, uint32_t *rgb, float *samples, int max) {
    A52Pad pads[4];
    static const int8_t centred[2] = {0, 0};
    for (int i = 0; i < 4; i++) pads[i] = pad_of(i < 2 ? in->pad[i] : 0, i < 2 ? in->stick[i] : centred);
    int pressed = SDL_SetAtomicInt(&digit, 0);
    if (pressed) digit_key = (uint8_t)pressed, digit_left = DIGIT_FRAMES;
    if (digit_left) digit_left--, pads[0].key = digit_key;
    a52_input(&m, pads);
    a52_frame(&m);
    for (int y = 0; y < LINES; y++)
        for (int x = 0; x < COLS; x++) *rgb++ = a52_palette_color(m.video.frame[TOP + y][FIRST_COL + x]);
    int n = (int)m.sample_count < max ? (int)m.sample_count : max;
    SDL_memcpy(samples, m.samples, (size_t)n * sizeof *samples);
    return n;
}

static const char *sys_halted(char *buf, size_t len) {
    if (!m.cpu.jammed) return NULL;
    SDL_snprintf(buf, len, "CPU halted at $%04X", m.cpu.pc);
    return buf;
}

static int sys_state_save(const char *path) { return a52_state_save(&m, path); }
static int sys_state_load(const char *path, char *err, size_t len) { return a52_state_load(&m, path, err, len); }

static const char *sys_key(int key, char *buf, size_t len) {
    (void)buf, (void)len;
    static const uint8_t codes[10] = {0x25, 0x3f, 0x3d, 0x3b, 0x37, 0x35, 0x33, 0x2f, 0x2d, 0x2b};
    if (key >= (int)SDLK_0 && key <= (int)SDLK_9) SDL_SetAtomicInt(&digit, codes[key - (int)SDLK_0]);
    return NULL;
}
static void sys_close(void) {
    if (misses && m.recomp.program && cpu6502_trace_merge(misses_path, misses, m.recomp.program->hash))
        SDL_Log("%s: cannot write", misses_path);
    SDL_free(misses), misses = NULL;
    SDL_free(rom), rom = NULL;
}

extern const SystemDetector a52_detector;
static const PadButton BUTTONS[] = {PAD_DIRECTIONS, {PAD_A, "Fire 1"}, {PAD_B, "Fire 2"}, {PAD_START, "Start"}, {PAD_SELECT, "Pause"}, {PAD_X, "Reset"},
    {PAD_L, "*"}, {PAD_R, "#"}, {0, NULL}};
static const PadShape PAD[] = {{0, 0, 0, 100, 64, 6}, PAD_STICK(24, 24, 32, 13), PAD_ROUND(PAD_A, 14, 52, 11), PAD_ROUND(PAD_B, 32, 52, 11),
    PAD_PILL(PAD_START, 58, 8, 9, 4), PAD_PILL(PAD_SELECT, 73, 8, 9, 4), PAD_PILL(PAD_X, 88, 8, 9, 4),
    {0, 57.5, 20.5, 9, 7, 1.5f}, {0, 70.5, 20.5, 9, 7, 1.5f}, {0, 83.5, 20.5, 9, 7, 1.5f}, {0, 57.5, 30.5, 9, 7, 1.5f}, {0, 70.5, 30.5, 9, 7, 1.5f}, {0, 83.5, 30.5, 9, 7, 1.5f}, {0, 57.5, 40.5, 9, 7, 1.5f}, {0, 70.5, 40.5, 9, 7, 1.5f}, {0, 83.5, 40.5, 9, 7, 1.5f}, {PAD_L, 57.5, 50.5, 9, 7, 1.5f}, {0, 70.5, 50.5, 9, 7, 1.5f}, {PAD_R, 83.5, 50.5, 9, 7, 1.5f}, {0}};
const System atari5200_system = {&a52_detector, APP_NAME, SETTINGS, sys_setting, sys_open, sys_reset, sys_frame,
                                 sys_halted, sys_state_save, sys_state_load, sys_key, sys_close, NULL, BUTTONS, PAD};
