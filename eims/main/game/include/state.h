#ifndef STATE_H
#define STATE_H

#include "input.h"

#include <stdint.h>

// transition time between scenes
#define TRANS_TIME 200

// game function signature for state handlers
typedef int (*game_func)(
	uint64_t frame,
	uint64_t rtc_delta,
	const game_input *in
);

// current active game state function
extern game_func cur_game_func;

// enters a new game state function
void enter_game_func(game_func func);

// exits current state function and returns to base gameplay
void exit_game_func(void);

#endif // STATE_H
