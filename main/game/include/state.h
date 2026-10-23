#ifndef STATE_H
#define STATE_H

#include <stdint.h>

// game function signature for state handlers
typedef int (*game_func)(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
);

// current active game state function
extern game_func cur_game_func;

// enters a new game state function
void enter_game_func(game_func func);

// exits current state function and returns to base gameplay
void exit_game_func(void);

#endif // STATE_H
