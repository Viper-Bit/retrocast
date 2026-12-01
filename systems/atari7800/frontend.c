/* The Atari 7800 behind core/frontend/system.h: an A78 cartridge (or one
 * without a header), started without the BIOS, and two Proline joysticks. */
#include <SDL3/SDL.h>

#include "a78_palette.h"
#include "image.h"
#include "system.h"

#ifndef APP_NAME
#define APP_NAME "atari7800"
#endif

static const SettingOption SETTINGS[] = {
    {"region", "Region", "auto=From the ROM|ntsc=NTSC|pal=PAL", "auto",
     "The TV standard the game runs on: auto = from the game itself (its header,\n"
     "else \"(Europe)\" in the file name); ntsc or pal.", 0},
    {"left_difficulty", "Left difficulty", "a=A|b=B", "b", "The console's left difficulty switch.", 1},
    {"right_difficulty", "Right difficulty", "a=A|b=B", "b", "The console's right difficulty switch.", 1},
    {NULL, NULL, NULL, NULL, NULL, 0},
};

static A78Machine m;
static A78Image game;
static uint8_t *rom;
static int region = -1, pal;
static uint8_t difficulty;

static int sys_setting(const char *key, const char *value) {
    if (!SDL_strcmp(key, "region")) {
        if (!SDL_strcmp(value, "auto")) region = -1;
        else if (!SDL_strcmp(value, "ntsc")) region = 0;
        else if (!SDL_strcmp(value, "pal")) region = 1;
        else return 0;
        return 1;
    }
    uint8_t bit = !SDL_strcmp(key, "left_difficulty") ? A78_LEFT_A : !SDL_strcmp(key, "right_difficulty") ? A78_RIGHT_A : 0;
    if (!bit || (SDL_strcmp(value, "a") && SDL_strcmp(value, "b"))) return 0;
    difficulty = (uint8_t)((difficulty & ~bit) | (value[0] == 'a' ? bit : 0));
    return 1;
}

static int start(void) {
    return a78_init_with_pokey(&m, game.rom, game.size, game.type, NULL, 0, pal, game.pokey, game.ram_mask);
}

static int sys_open(const char *path, const Settings *settings, SysInfo *info, char *err, size_t errlen) {
    (void)settings;
    if (!path) return SDL_snprintf(err, errlen, "usage: %s game.a78 [--frames N] [--record FILE] [--replay FILE]", APP_NAME), 2;
    size_t size;
    rom = SDL_LoadFile(path, &size);
    if (!rom) return SDL_snprintf(err, errlen, "%s: %s", path, SDL_GetError()), 1;
    int bad = a78_image_parse(&game, rom, size);
    pal = region < 0 ? game.pal || SDL_strstr(path, "(Europe)") != NULL : region;
    if (bad || start()) {
        SDL_free(rom), rom = NULL;
        return SDL_snprintf(err, errlen, "%s: not an Atari 7800 cartridge this version plays", path), 1;
    }
    const char *name = path;
    for (const char *p = path; *p; p++)
        if (*p == '/' || *p == '\\') name = p + 1;
    SDL_strlcpy(info->name, name, sizeof info->name);
    SDL_strlcpy(info->tag, pal ? "PAL" : "NTSC", sizeof info->tag);
    SDL_snprintf(info->state_path, sizeof info->state_path, "%s.state", path);
    info->width = info->cols = A78_WIDTH;
    /* the lines MAME shows, centred in a few more */
    info->height = pal ? 276 : 240;
    info->lines = pal ? 260 : 224;
    info->fps = pal ? 7093788.0 / (454 * 313) : 7159090.0 / (454 * 263);
    info->aspect = pal ? 26.0 / 25 : 6.0 / 7;
    info->sample_rate = 44100;
    info->channels = 1;
    return 0;
}

static void sys_reset(void) { (void)start(); }

static uint8_t pad_bits(uint16_t in) {
    return (uint8_t)((in & PAD_RIGHT ? A78_RIGHT : 0) | (in & PAD_LEFT ? A78_LEFT : 0) |
                     (in & PAD_DOWN ? A78_DOWN : 0) | (in & PAD_UP ? A78_UP : 0) |
                     (in & PAD_B ? A78_BUTTON1 : 0) | (in & PAD_A ? A78_BUTTON2 : 0));
}

static int sys_frame(const InputFrame *in, uint32_t *rgb, float *samples, int max) {
    unsigned pads = in->pad[0] | in->pad[1];
    a78_input(&m, pad_bits(in->pad[0]), pad_bits(in->pad[1]),
              (uint8_t)(difficulty | (pads & PAD_START ? A78_RESET : 0) | (pads & PAD_SELECT ? A78_SELECT : 0) |
                        (pads & (PAD_X | PAD_Y) ? A78_PAUSE : 0)));
    a78_frame(&m);
    const uint8_t *src = m.maria.pixels + (pal ? 11 : 3) * A78_WIDTH;
    for (int i = 0; i < A78_WIDTH * (pal ? 276 : 240); i++) {
        /* the last of NTSC's 240 lines is past its 242 */
        rgb[i] = !pal && i >= (A78_NTSC_LINES - 3) * A78_WIDTH ? 0 : a78_palette_color(src[i], pal);
    }
    return a26_tia_samples(&m.tia, samples, max);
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
static const char *sys_key(int key, char *buf, size_t len) { (void)key, (void)buf, (void)len; return NULL; }
static void sys_close(void) { SDL_free(rom), rom = NULL; }

extern const SystemDetector a78_detector;
const System atari7800_system = {&a78_detector, APP_NAME, SETTINGS, sys_setting, sys_open, sys_reset, sys_frame,
                                 sys_halted, sys_state_save, sys_state_load, sys_key, sys_close, NULL};
