/*
SDLPoP, a port/conversion of the DOS game Prince of Persia.
Copyright (C) 2013-2025  Dávid Nagy

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.

The authors of this program may be contacted at https://forum.princed.org
*/

#include "common.h"
#include "glue.h"

/* fudge: no SDLPoP.ini, mods or PRINCE.EXE modifications, the options come from data/config/pop.mqs */

#define KEYNAMES 56

struct keyname {
	const char *name;
	int scancode;
};

static const struct keyname keynames[KEYNAMES] = {
	{"a", SDL_SCANCODE_A}, {"b", SDL_SCANCODE_B}, {"c", SDL_SCANCODE_C}, {"d", SDL_SCANCODE_D},
	{"e", SDL_SCANCODE_E}, {"f", SDL_SCANCODE_F}, {"g", SDL_SCANCODE_G}, {"h", SDL_SCANCODE_H},
	{"i", SDL_SCANCODE_I}, {"j", SDL_SCANCODE_J}, {"k", SDL_SCANCODE_K}, {"l", SDL_SCANCODE_L},
	{"m", SDL_SCANCODE_M}, {"n", SDL_SCANCODE_N}, {"o", SDL_SCANCODE_O}, {"p", SDL_SCANCODE_P},
	{"q", SDL_SCANCODE_Q}, {"r", SDL_SCANCODE_R}, {"s", SDL_SCANCODE_S}, {"t", SDL_SCANCODE_T},
	{"u", SDL_SCANCODE_U}, {"v", SDL_SCANCODE_V}, {"w", SDL_SCANCODE_W}, {"x", SDL_SCANCODE_X},
	{"y", SDL_SCANCODE_Y}, {"z", SDL_SCANCODE_Z},
	{"1", SDL_SCANCODE_1}, {"2", SDL_SCANCODE_2}, {"3", SDL_SCANCODE_3}, {"4", SDL_SCANCODE_4},
	{"5", SDL_SCANCODE_5}, {"6", SDL_SCANCODE_6}, {"7", SDL_SCANCODE_7}, {"8", SDL_SCANCODE_8},
	{"9", SDL_SCANCODE_9}, {"0", SDL_SCANCODE_0},
	{"up", SDL_SCANCODE_UP}, {"down", SDL_SCANCODE_DOWN}, {"left", SDL_SCANCODE_LEFT}, {"right", SDL_SCANCODE_RIGHT},
	{"home", SDL_SCANCODE_HOME}, {"end", SDL_SCANCODE_END}, {"pageup", SDL_SCANCODE_PAGEUP}, {"pagedown", SDL_SCANCODE_PAGEDOWN},
	{"insert", SDL_SCANCODE_INSERT}, {"delete", SDL_SCANCODE_DELETE}, {"space", SDL_SCANCODE_SPACE}, {"return", SDL_SCANCODE_RETURN},
	{"tab", SDL_SCANCODE_TAB}, {"backspace", SDL_SCANCODE_BACKSPACE}, {"lshift", SDL_SCANCODE_LSHIFT}, {"rshift", SDL_SCANCODE_RSHIFT},
	{"lctrl", SDL_SCANCODE_LCTRL}, {"rctrl", SDL_SCANCODE_RCTRL}, {"lalt", SDL_SCANCODE_LALT}, {"ralt", SDL_SCANCODE_RALT}
};

static byte option_onoff(const char *option, byte fallback) {
	const char *value = glue_getoption(option);
	if (strcmp(value, "on") == 0) return 1;
	if (strcmp(value, "off") == 0) return 0;
	return fallback;
}

static word option_number(const char *option, word fallback, int min, int max) {
	int value = atoi(glue_getoption(option));
	return (value < min || value > max) ? fallback : value;
}

/* an unknown or empty name keeps the default; the arrows, numpad and Shift always work as well */
static int option_key(const char *option, int fallback) {
	const char *value = glue_getoption(option);
	int i;
	for (i = 0; i < KEYNAMES; i++) {
		if (strcasecmp(value, keynames[i].name) == 0) return keynames[i].scancode;
	}
	return fallback;
}

void turn_fixes_and_enhancements_on_off(byte new_state) {
	use_fixes_and_enhancements = new_state;
	fixes = (new_state) ? &fixes_saved : &fixes_disabled_state;
}

void turn_custom_options_on_off(byte new_state) {
	use_custom_options = new_state;
	custom = (new_state) ? &custom_saved : &custom_defaults;
}

void set_options_to_default() {
#ifdef USE_MENU
	enable_pause_menu = 1;
#endif
	enable_copyprot = 0;
	enable_music = 1;
	enable_flash = 1;
	enable_quicksave = 1;
	enable_quicksave_penalty = 1;
	enable_replay = 1;
#ifdef USE_LIGHTING
	enable_lighting = 0;
#endif
	/* All the fixes are used when fixes are turned on. */
	memset(&fixes_saved, 1, sizeof(fixes_saved));
	custom_saved = custom_defaults;
	turn_fixes_and_enhancements_on_off(0);
	turn_custom_options_on_off(0);
}

void load_global_options() {
	set_options_to_default();
	enable_music = option_onoff("music", enable_music);
	enable_flash = option_onoff("flash", enable_flash);
	use_fixes_and_enhancements = option_onoff("fixes", use_fixes_and_enhancements);
	custom_saved.start_minutes_left = option_number("minutes", custom_saved.start_minutes_left, 1, 999);
	custom_saved.start_hitp = option_number("hitpoints", custom_saved.start_hitp, 1, custom_saved.max_hitp_allowed);
	use_custom_options = 1;
	key_left = option_key("key-left", key_left);
	key_right = option_key("key-right", key_right);
	key_up = option_key("key-up", key_up);
	key_down = option_key("key-down", key_down);
	key_jump_left = option_key("key-jump-left", key_jump_left);
	key_jump_right = option_key("key-jump-right", key_jump_right);
	key_action = option_key("key-action", key_action);
}

void check_mod_param() {
}

void load_mod_options() {
	turn_fixes_and_enhancements_on_off(use_fixes_and_enhancements);
	turn_custom_options_on_off(use_custom_options);
}
