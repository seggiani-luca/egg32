#ifndef MENU_H
#define MENU_H

#include "include/state.h"
#include <stddef.h>

// menu element
typedef struct {
	const char* name;
	int u, v;
} menu_option;

// game option
typedef struct {
	menu_option menu;
	game_func func;
} game_option;

// table of game options
#define NUM_GAME_OPTIONS 8
extern game_option game_options[NUM_GAME_OPTIONS];

// current game option
extern int current_option;

// settings menu element
typedef struct {
	const char* name;
	void (*setup)();
} setting_option;

// table of settings options
#define NUM_SET_OPTIONS 2
extern setting_option setting_options[NUM_SET_OPTIONS];

// base game function
int base_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
);

// other game functions
int eat_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int shower_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int kiss_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int play_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int sleep_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int bluetooth_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int stats_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int options_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);

// special game functions
int first_setup_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);
int credits_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c);

#endif
