#include "include/core.h"
#include "include/animation.h"
#include "include/input.h"
#include "include/menu.h"
#include "include/pet.h"
#include "include/serial.h"
#include "include/state.h"

int game_awake(void) {
	serial_init();
	int defined = serial_pet_defined();

	if (!defined) {
		enter_game_func(first_setup_func);
	} else {
		serial_read_pet(&main_pet);
		serial_read_furniture();
	}

	set_pet_anim(get_base_anim());
	return 0;
}

int game_update(uint64_t frame, uint64_t rtc_delta, uint64_t igc_delta) {
	game_input input;
	input_poll(&input);

	// signal user activity
	int ret = input.active;

	// advance pet needs
	pet_update(&main_pet, rtc_delta, igc_delta);

	// execute current game state handler
	int subret = cur_game_func(frame, rtc_delta, input.a, input.b, input.c);

	if (subret < 0)
		return subret;
	else
		return ret || subret;
}

int game_sleep(void) {
	serial_write_pet(&main_pet);
	serial_write_furniture();
	return 0;
}
