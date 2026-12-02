/* menu_test [DIR]: the menu's Controls tab as the window drives it
 * (menu_key): a button's setting name, setting a key, the swap, Esc keeping
 * the old key, the window's own keys refused, and the settings file it
 * writes, in DIR (default: the current one). Exit 1 on a failure. */
#include "menu.h"

#include <stdio.h>
#include <string.h>

static const SettingOption NONE[] = {{NULL, NULL, NULL, NULL, NULL, 0}};
static const PadButton BUTTONS[] = {{PAD_A, "A"}, {PAD_B, "B"}, {PAD_X, "Button 1"}, {PAD_L, "*"}, {PAD_R, "#"}, {0, NULL}};

int main(int argc, char **argv) {
    char path[1024], name[32], value[64];
    snprintf(path, sizeof path, "%s/menu_test.ini", argc > 1 ? argv[1] : ".");
    remove(path);
    int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

    /* setting names: lower case, a space as _, * and # spelled out (# starts a comment) */
    menu_key_setting(&BUTTONS[0], name, sizeof name);
    CHECK(!strcmp(name, "key_a"));
    menu_key_setting(&BUTTONS[2], name, sizeof name);
    CHECK(!strcmp(name, "key_button_1"));
    menu_key_setting(&BUTTONS[3], name, sizeof name);
    CHECK(!strcmp(name, "key_star"));
    menu_key_setting(&BUTTONS[4], name, sizeof name);
    CHECK(!strcmp(name, "key_hash"));

    SDL_Scancode keys[12] = {0};
    keys[0] = SDL_SCANCODE_X, keys[1] = SDL_SCANCODE_Z;  /* PAD_A, PAD_B */
    keys[SDL_MostSignificantBitIndex32(PAD_X)] = SDL_SCANCODE_S;
    Menu m = {.heading = "test", .system_name = "Test", .system = NONE, .ini = path, .buttons = BUTTONS, .keys = keys};
    menu_show(&m);
    menu_key(&m, SDLK_E);  /* Game, then Controls (no system tab: it has no settings) */
    CHECK(m.tab == 1);

    menu_key(&m, SDLK_RETURN);  /* row 0 (A) waits for a key */
    CHECK(m.listen == 1);
    menu_key(&m, SDLK_C);
    CHECK(keys[0] == SDL_SCANCODE_C && !m.listen);
    CHECK(settings_value(path, NONE, "key_a", value, sizeof value) && !strcmp(value, "C"));

    menu_key(&m, SDLK_RETURN), menu_key(&m, SDLK_Z);  /* A takes B's key: B gets A's old one */
    CHECK(keys[0] == SDL_SCANCODE_Z && keys[1] == SDL_SCANCODE_C);
    CHECK(settings_value(path, NONE, "key_b", value, sizeof value) && !strcmp(value, "C"));

    menu_key(&m, SDLK_RETURN), menu_key(&m, SDLK_ESCAPE);  /* Esc: the old key stays, still open */
    CHECK(keys[0] == SDL_SCANCODE_Z && !m.listen && m.open);

    const SDL_Keycode window[] = {SDLK_F2, SDLK_F4, SDLK_F5, SDLK_F10, SDLK_F11};
    for (size_t i = 0; i < sizeof window / sizeof *window; i++) {
        menu_key(&m, SDLK_RETURN), menu_key(&m, window[i]);
        CHECK(keys[0] == SDL_SCANCODE_Z && strstr(m.status, "window's own"));
    }
    menu_key(&m, SDLK_DOWN), menu_key(&m, SDLK_DOWN);  /* Button 1 */
    menu_key(&m, SDLK_RETURN), menu_key(&m, SDLK_Q);  /* Q switches tabs, but here it is a key to give */
    CHECK(keys[SDL_MostSignificantBitIndex32(PAD_X)] == SDL_SCANCODE_Q && m.tab == 1);
    CHECK(settings_value(path, NONE, "key_button_1", value, sizeof value) && !strcmp(value, "Q"));

    remove(path);
    if (failures) return 1;
    puts("menu: all checks passed");
    return 0;
}
