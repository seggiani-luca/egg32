#ifndef STATE_H
#define STATE_H

#include <stdint.h>

// game function lambda
typedef int (*game_func)(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
);

// current game function
extern game_func cur_game_func;

// enter game function 
void enter_game_func(game_func func);

// exit game function
void exit_game_func(void);

#endif
