/* Frontend settings: an INI-style file next to the program
 * (<program>.ini; in retrocast <system>.ini), created with defaults and
 * comments when missing. Keys the frontend does not know go to the system
 * (system.h: System.setting). */
#ifndef CORE_SETTINGS_H
#define CORE_SETTINGS_H

#include <stddef.h>

enum { SCALE_FIT, SCALE_INTEGER, SCALE_STRETCH };

typedef struct {
    int fullscreen;    /* 0/1 */
    int scale;         /* SCALE_* */
    int tv_frame;      /* 0/1 */
    int window_scale;  /* starting window size, multiples of the content size */
    int record_misses; /* recompiled games: keep interpreted ROM code in <program>.misses */
    int aspect_tv;     /* 1: pixels as on a TV (the system's aspect); 0: square */
} Settings;

/* Fills s with defaults, then the values found in path. Writes a commented
 * default file if path does not exist, with the system's own settings
 * (sys_text) in it. Bad lines are reported on stderr. Every other key is
 * passed to sys_setting (1 = taken). */
void settings_load(Settings *s, const char *path, const char *sys_text,
                   int (*sys_setting)(const char *key, const char *value));

/* "1"/"on"/"yes"/"true" or "0"/"off"/"no"/"false" into *out; 0 if neither. */
int settings_bool(const char *value, int *out);

/* A setting the window's menu offers (menu.h): its key, its name in the menu,
 * and its values as the file spells them, '|' between, each with an optional
 * "=Name" to show ("0=Off|1=On"). live: it takes effect at once; else when
 * the game is opened again. A list ends with a NULL key. */
typedef struct {
    const char *key, *label, *choices;
    int live;
} SettingOption;

/* The 68000 systems' cpu_speed (cpu/m68k/m68k_cpu.h: m68k_speed). */
#define SETTING_CPU_SPEED {"cpu_speed", "CPU speed", "100=100%|150=150%|200=200%|300=300%|400=400%", 1}

/* The frontend's own, for the menu's Video tab. */
extern const SettingOption settings_options[];

/* A key's value: from the file, else from the defaults it would be written
 * with (sys_text: the system's). 1 if found. */
int settings_value(const char *path, const char *sys_text, const char *key, char *out, size_t size);

/* Set a key in the file, keeping every other line and comment (a key not in
 * it is added at the end; no file: written with the defaults first). 0 on success. */
int settings_set(const char *path, const char *sys_text, const char *key, const char *value);

#endif
