/* The window's pause menu (sdl3_main.c): drawn over the paused game at the
 * window's own pixel size, in Roboto (font/, embedded) with stb_truetype.
 * Tabs: Game (resume, states, reset, quit), the system's settings
 * (System.options) and Video (the frontend's: settings_options). A change
 * is written to the settings file at once (settings_set); the file stays
 * what the settings are. The frontend opens it (Esc), feeds it keys and does
 * what it returns. */
#ifndef CORE_MENU_H
#define CORE_MENU_H

#include <SDL3/SDL.h>

#include "settings.h"

typedef enum { MENU_NONE, MENU_RESUME, MENU_SAVE, MENU_LOAD, MENU_RESET, MENU_QUIT,
               MENU_SET /* a live setting changed: changed, its value in the file */ } MenuAction;

enum { MENU_OPTIONS = 24, MENU_VALUE = 48 };

typedef struct {
    /* set once by the frontend */
    const char *heading;              /* the game, at the top */
    const char *system_name;          /* the system's tab */
    const SettingOption *system;      /* its settings, or NULL: no tab */
    const char *ini, *sys_text;       /* the settings file, and the system's defaults */
    /* the menu's own */
    int open, tab, line[3], top[3];
    char value[2][MENU_OPTIONS][MENU_VALUE];  /* the system's and the frontend's, as in the file */
    char status[160];                 /* what the last action did, at the bottom */
    const SettingOption *changed;     /* MENU_SET: this one, */
    char changed_value[MENU_VALUE];   /* set to this */
} Menu;

/* Open it: the Game tab, the values read from the file. */
void menu_show(Menu *m);
/* A key while open: Up/Down pick, Left/Right change a value, Q/E (or
 * Tab, Page Up/Down) the tab, Enter does. The action, for the frontend. */
MenuAction menu_key(Menu *m, SDL_Keycode key);
/* Over whatever the renderer holds, before SDL_RenderPresent. */
void menu_draw(Menu *m, SDL_Renderer *ren);
/* Quitting: the font's textures. */
void menu_free(void);

#endif
