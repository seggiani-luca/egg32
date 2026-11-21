#ifndef MENU_H
#define MENU_H

#include "input.h"
#include "state.h"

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

// number of primary menu options (multiple of 4 is cleaner for pagination)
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
	const char *tag;
	int unlocked;
} minigame_option;

// number of minigames
#define NUM_MINIGAMES 2

// minigame table
extern minigame_option minigame_options[NUM_MINIGAMES];

// main base gameplay loop state function
int base_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);

// sub-state game functions
int eat_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int shower_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int kiss_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int play_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int sleep_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int bluetooth_game_func(uint64_t frame, uint64_t rtc_delta,
						const game_input *in);
int stats_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int options_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int furniture_game_func(uint64_t frame, uint64_t rtc_delta,
						const game_input *in);

// special initialization and info states
int sure_first_setup_func(uint64_t frame, uint64_t rtc_delta,
						  const game_input *in);
int first_setup_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);
int credits_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);

#endif // MENU_H
