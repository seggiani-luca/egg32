#include "core.h"
#include "animation.h"
#include "event.h"
#include "input.h"
#include "menu.h"
#include "minigame.h"
#include "pet.h"
#include "serial.h"
#include "state.h"

int game_awake(void) {
	serial_init();
	int defined = serial_pet_defined();

	if (!defined) {
		enter_game_func(first_setup_func);
	} else {
		serial_read_pet(&main_pet);
		serial_read_furniture();

		// ensure starting minigame is unlocked
		if (!serial_read_minigame_unlocked(LEFT_RIGHT_TAG)) {
			serial_unlock_minigame(LEFT_RIGHT_TAG);
		}
	}

	set_pet_anim(get_base_anim());
	return 0;
}

static game_input input;
extern int event_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);

int game_update(uint64_t frame, uint64_t rtc_delta, uint64_t igc_delta) {
	input_poll(&input);

	// signal user activity
	int ret = input.active;

	// advance pet needs
	pet_update(&main_pet, rtc_delta, igc_delta);

	// do events
	if (cur_game_func != event_game_func) {
		if (rtc_delta > BIG_EVENT_THRESH) {
			get_big_event();
		} else if (rtc_delta > SMALL_EVENT_THRESH) {
			get_small_event();
		}
	}

	// execute current game state handler with direct input pointer
	int subret = cur_game_func(frame, rtc_delta, &input);
	if (subret < 0) {
		return subret;
	}

	return ret || subret;
}

int game_sleep(void) {
	serial_write_pet(&main_pet);
	serial_write_furniture();
	return 0;
}
