#ifndef MENU_H
#define MENU_H

#include "include/state.h"
#include <stddef.h>

// visual menu item description with atlas icon coordinates
typedef struct {
	const char *name;
	int u, v; // cell coordinates in sprite atlas
} menu_option;

// game option linking a visual menu item to its state callback
typedef struct {
	menu_option menu;
	game_func func;
} game_option;

// number of primary menu options (multiple 4 is cleaner)
#define NUM_GAME_OPTIONS 8

// primary game options table
extern game_option game_options[NUM_GAME_OPTIONS];

// currently selected option in primary menu
extern int current_option;

// settings menu entry with action callback
typedef struct {
	const char *name;
	void (*setup)(void);
} setting_option;

// number of settings menu options
#define NUM_SET_OPTIONS 2

// settings options table
extern setting_option setting_options[NUM_SET_OPTIONS];

// minigame menu entry with target state
typedef struct {
	const char *name;
	game_func target;
} minigame_option;

// number of minigames
#define NUM_MINIGAMES 4

// minigame table
extern minigame_option minigame_options[NUM_MINIGAMES];

// main base gameplay loop state function
int base_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);

// sub-state game functions
int eat_game_func(uint64_t, uint64_t, int, int, int);
int shower_game_func(uint64_t, uint64_t, int, int, int);
int kiss_game_func(uint64_t, uint64_t, int, int, int);
int play_game_func(uint64_t, uint64_t, int, int, int);
int sleep_game_func(uint64_t, uint64_t, int, int, int);
int bluetooth_game_func(uint64_t, uint64_t, int, int, int);
int stats_game_func(uint64_t, uint64_t, int, int, int);
int options_game_func(uint64_t, uint64_t, int, int, int);
int furniture_game_func(uint64_t, uint64_t, int, int, int);

// special initialization and info states
int sure_first_setup_func(uint64_t, uint64_t, int, int, int);
int first_setup_func(uint64_t, uint64_t, int, int, int);
int credits_func(uint64_t, uint64_t, int, int, int);

#endif // MENU_H
