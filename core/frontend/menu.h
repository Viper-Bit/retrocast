/* The window's pause menu (sdl3_main.c): drawn over the paused game at the
 * window's own pixel size, in Roboto (font/, embedded) with stb_truetype.
 * Tabs: Game (resume, states, reset, quit), the system's settings
 * (System.settings, with each one's help), Controls (a keyboard key for each
 * of the pad's buttons, the pad drawn: the picked one outlined, the held ones
 * lit) and Video (the
 * frontend's: settings_options). A change is written to the settings file at
 * once (settings_set; a key as key_<button> = <SDL scancode name>); the file
 * stays what the settings are. The frontend opens it (Esc), feeds it keys and does
 * what it returns. */
#ifndef CORE_MENU_H
#define CORE_MENU_H

#include <SDL3/SDL.h>

#include "settings.h"
#include "system.h"

typedef enum { MENU_NONE, MENU_RESUME, MENU_SAVE, MENU_LOAD, MENU_RESET, MENU_QUIT,
               MENU_SET /* a setting changed (in the file now): changed, changed_value */ } MenuAction;

enum { MENU_OPTIONS = 24, MENU_VALUE = 48, MENU_CHOICES = 512, MENU_WHY = 96 };

typedef struct {
    /* set once by the frontend */
    const char *heading;              /* the game, at the top */
    const char *system_name;          /* the system's tab */
    const SettingOption *system;      /* its settings (System.settings); the ones with a label and values get a tab */
    const char *ini;                  /* the settings file */
    /* System.choices_now: a setting's values for this game and its files, or NULL */
    const char *(*choices_now)(const char *key, char *buf, size_t size, char *why, size_t why_size);
    const PadButton *buttons;         /* the Controls tab's rows */
    const PadShape *pad;              /* and the pad drawn beside them, or NULL */
    SDL_Scancode *keys;               /* player 1's key for each PAD_* bit (by its index): the frontend's, changed here */
    /* the menu's own */
    int open, tab, line[4], top[4];
    int listen;                       /* Controls: the next key is for this row + 1 */
    int count[2], index[2][MENU_OPTIONS];     /* the system's and the frontend's settings shown: where in their table */
    char value[2][MENU_OPTIONS][MENU_VALUE];  /* and their values, as in the file, */
    char now[2][MENU_OPTIONS][MENU_CHOICES];  /* the values each can take now, */
    char why[2][MENU_OPTIONS][MENU_WHY];      /* and why not, when it can take only one */
    char status[160];                 /* what the last action did, at the bottom */
    const SettingOption *changed;     /* MENU_SET: this one, */
    char changed_value[MENU_VALUE];   /* set to this */
} Menu;

/* Open it: the Game tab, the values read from the file. */
void menu_show(Menu *m);
/* After a change the system took (MENU_SET): the values each setting can take now. */
void menu_refresh(Menu *m);
/* A key while open: Up/Down pick, Left/Right change a value, Q/E (or
 * Tab, Page Up/Down) the tab, Enter does (Controls: waits for the
 * button's new key; Esc stops waiting). The action, for the frontend. */
MenuAction menu_key(Menu *m, SDL_Keycode key);
/* A button's key in the settings file ("key_start"), into out. */
void menu_key_setting(const PadButton *b, char *out, size_t size);
/* Over whatever the renderer holds, before SDL_RenderPresent. */
void menu_draw(Menu *m, SDL_Renderer *ren);
/* Quitting: the font's textures. */
void menu_free(void);

#endif
