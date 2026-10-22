#include "include/core.h"
#include "include/pet.h"
#include "include/animation.h"
#include "include/state.h"
#include "include/menu.h"
#include "include/serial.h"
#include "include/input.h"
#include "include/gpio.h"
#include "include/display.h"

/* game hooks */

int game_awake() {
	// check for pet
	serial_init();
	int def = serial_pet_defined();

	if(!def) {
		enter_game_func(first_setup_func);
	} else {
		serial_read_pet(&main_pet);
	}

	// reset animation
	set_pet_anim(get_base_anim());
	
	return 0;
}

int game_update(uint64_t frame, uint64_t rtc_delta, uint64_t igc_delta) {
	// get input
	game_input input;
	input_poll(&input);

	// signal if alive 
	int ret = input.active;

	// update pet
	pet_update(&main_pet, rtc_delta, igc_delta);

	// call current function
	ret |= cur_game_func(
		frame, rtc_delta,
		input.a, input.b, input.c
	);

	return ret;
}

int game_sleep() {
	serial_write_pet(&main_pet);
	return 0;
}
