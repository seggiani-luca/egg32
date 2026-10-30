#include "include/minigame.h"
#include "esp_random.h"
#include "esp_system.h"
#include "include/display.h"
#include "include/animation.h"
#include "include/item.h"
#include "include/serial.h"
#include "include/state.h"
#include "include/minigame.h"
#include <stdio.h>

// timeout for game splash screen
#define SPLASH_TIME 40
static int splash_frame = SPLASH_TIME;

/* left right minigame */

#define LEFT_RIGHT_TAG "left_right"

int left_right_minigame(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	if(splash_frame-- > 0) {
		display_text(0, 0, "Dove guardero'?");
		display_text(0, 16, "A destra?");
		display_text(0, 32, "O a sinistra?");
		display_text(0, 48, "(A dx., C sx.)");
		return 1;
	}

	// timeout for guess
	#define LR_GUESS_TICK_TIME 20
	#define LR_GUESS_TICKS 5

	// guess parameters
	static int guess_frame = LR_GUESS_TICK_TIME * LR_GUESS_TICKS;
	static int tick = LR_GUESS_TICKS;
	static int guess = 0;
	static int actual = 0;

	// timeout for result screen
	#define WON_TIME 40
	static int won_frame = 0;
	
	// score parameters
	static int score = 0;
	static int hiscore = -1;

	// get hiscore if needed
	if(hiscore == -1) hiscore = serial_read_hiscore(LEFT_RIGHT_TAG);

	if(won_frame-- > 0) {
		if(won_frame > WON_TIME / 2) 
			display_text(0, 0, (guess == actual) ? "Indovinato!" : "Sbagliato...");
		else if (guess == actual)
			display_text(0, 0, "Punti: %d", score);
		else
			display_text(0, 0, "Record: %d", hiscore);

		animate_pet(frame);

		// reset
		if(won_frame == 0) {
			anim target = get_variation_anim(get_base_anim(), 1);
			if (target != get_current_anim()) {
				set_pet_anim(target);
			}

			// new guess
			guess_frame = LR_GUESS_TICK_TIME * LR_GUESS_TICKS;
			tick = LR_GUESS_TICKS;
			actual = esp_random() % 2;
		}

		return 1;
	}

	if(guess_frame-- == 0) {
		won_frame = 0;

		// check guess
		anim_stop_walk();
		set_pet_anim(actual ? watch_right : watch_left);

		if(guess == actual) {
			score++;

			// update hiscore
			if(score > hiscore) {
				hiscore = score;
				serial_write_hiscore(LEFT_RIGHT_TAG, hiscore);
			}
		} else {
			score = 0;
		}
			
		won_frame = WON_TIME;
	} else {
		// get guess
		if (a) guess = 0;
		if (c) guess = 1;

		// interface
		display_text(0, 0, "%d, %s Punti: %d",
			tick,
			guess ? "Dx." : "Sx.",
			score
		);
		anim_try_walk();
		animate_pet(frame);

		// tick down
		if(guess_frame % LR_GUESS_TICK_TIME == 0) {
			tick--;

			if(tick == 1) 
				anim_particles(0, 0);
			else if(esp_random() % 10 < 3)
				anim_particles(30, 8);
		} 
	}

	if (b) {
		splash_frame = SPLASH_TIME;
		guess_frame = LR_GUESS_TICK_TIME * LR_GUESS_TICKS;
		tick = LR_GUESS_TICKS;
		actual = esp_random() % 2;
		score = 0;
		won_frame = 0;

		exit_game_func();
		return 0;
	}

	return 0;
}

/* catch fruit minigame */

int catch_fruit_minigame(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	if (a) {
		exit_game_func();
		return 0;
	}

	display_text(0, 0, "Gioco 2");
	
	return 0;
}
