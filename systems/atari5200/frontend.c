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
    {NULL, NULL, NULL, NULL, NULL, 0},
};

/* KBCODEs of the keypad */
enum { KEY_STAR = 0x27, KEY_HASH = 0x23, KEY_START = 0x39, KEY_PAUSE = 0x31, KEY_RESET = 0x29 };
enum { DIGIT_FRAMES = 6, LINES = 224, TOP = 8, FIRST_COL = 24, COLS = 336 };

static A52Machine m;
static uint8_t *rom, bios[2048];
static size_t rom_size;
/* shortcut: a digit is not in recordings, until one needs it (InputFrame has bits 12-15 free) */
static SDL_AtomicInt digit;
static int digit_left;
static uint8_t digit_key;

static int sys_setting(const char *key, const char *value) { (void)key, (void)value; return 0; }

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

static int sys_open(const char *path, const Settings *settings, SysInfo *info, char *err, size_t errlen) {
    (void)settings;
    if (!path) return SDL_snprintf(err, errlen, "usage: %s game.a52 [--frames N] [--record FILE] [--replay FILE]", APP_NAME), 2;
    const char *name = path;
    for (const char *p = path; *p; p++)
        if (*p == '/' || *p == '\\') name = p + 1;
    char folder[1024];
    SDL_strlcpy(folder, path, SDL_min(sizeof folder, (size_t)(name - path) + 1));
    if (!find_bios(folder) && !find_bios(SDL_GetBasePath()))
        return SDL_snprintf(err, errlen, "The Atari 5200 needs its BIOS (2 KB, CRC 4248d3e3) in the game's folder\n"
                                         "or beside the program, under any name."), 1;
    rom = SDL_LoadFile(path, &rom_size);
    if (!rom) return SDL_snprintf(err, errlen, "%s: %s", path, SDL_GetError()), 1;
    if (a52_init(&m, rom, rom_size, bios, sizeof bios)) {
        SDL_free(rom), rom = NULL;
        return SDL_snprintf(err, errlen, "%s: not an Atari 5200 cartridge this version plays", path), 1;
    }
    digit_left = 0;
    SDL_SetAtomicInt(&digit, 0);
    SDL_strlcpy(info->name, name, sizeof info->name);
    SDL_strlcpy(info->tag, "Atari 5200", sizeof info->tag);
    SDL_snprintf(info->state_path, sizeof info->state_path, "%s.state", path);
    info->width = info->cols = COLS;
    info->height = info->lines = LINES;
    info->fps = (double)A52_CLOCK / (A52_CYCLES * A52_LINES);
    info->aspect = 6.0 / 7;
    info->sample_rate = A52_RATE;
    info->channels = 1;
    return 0;
}

static void sys_reset(void) { (void)a52_init(&m, rom, rom_size, bios, sizeof bios); }

static A52Pad pad_of(uint16_t in) {
    A52Pad p = {A52_POT_CENTER, A52_POT_CENTER, (in & PAD_A) != 0, (in & PAD_B) != 0, 0};
    if (in & PAD_LEFT) p.x = A52_POT_MIN;
    if (in & PAD_RIGHT) p.x = A52_POT_MAX;
    if (in & PAD_UP) p.y = A52_POT_MIN;
    if (in & PAD_DOWN) p.y = A52_POT_MAX;
    p.key = in & PAD_START ? KEY_START : in & PAD_SELECT ? KEY_PAUSE : in & PAD_L ? KEY_STAR : in & PAD_R ? KEY_HASH
          : in & (PAD_X | PAD_Y) ? KEY_RESET : 0;
    return p;
}

static int sys_frame(const InputFrame *in, uint32_t *rgb, float *samples, int max) {
    A52Pad pads[4];
    for (int i = 0; i < 4; i++) pads[i] = pad_of(i < 2 ? in->pad[i] : 0);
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

static int sys_state_save(const char *path) { (void)path; return -1; }
static int sys_state_load(const char *path, char *err, size_t len) {
    (void)path;
    SDL_strlcpy(err, "save states are not supported yet", len);
    return -1;
}

static const char *sys_key(int key, char *buf, size_t len) {
    (void)buf, (void)len;
    static const uint8_t codes[10] = {0x25, 0x3f, 0x3d, 0x3b, 0x37, 0x35, 0x33, 0x2f, 0x2d, 0x2b};
    if (key >= (int)SDLK_0 && key <= (int)SDLK_9) SDL_SetAtomicInt(&digit, codes[key - (int)SDLK_0]);
    return NULL;
}
static void sys_close(void) { SDL_free(rom), rom = NULL; }

extern const SystemDetector a52_detector;
const System atari5200_system = {&a52_detector, APP_NAME, SETTINGS, sys_setting, sys_open, sys_reset, sys_frame,
                                 sys_halted, sys_state_save, sys_state_load, sys_key, sys_close, NULL};
