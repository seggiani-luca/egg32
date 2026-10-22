#include "include/core.h"
#include "include/pet.h"
#include "include/animation.h"
#include "include/state.h"
#include "include/input.h"

/* game hooks */

int game_awake(void) {
	// reset animation
	set_pet_anim(get_base_anim());
	
	return 0;
}

int game_update(uint64_t frame, uint64_t rtc_delta) {
	// get input
	game_input input;
	input_poll(&input);

	// signal if alive 
	int ret = input.active;

	// update pet
	pet_update(&main_pet, rtc_delta);

	// call current function
	ret |= cur_game_func(
		frame, rtc_delta,
		input.a, input.b, input.c
	);

	return ret;
}

int game_sleep(void) {
	return 0;
}
