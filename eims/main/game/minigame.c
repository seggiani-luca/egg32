#include "minigame.h"
#include "animation.h"
#include "include/display.h"
#include "input.h"
#include "item.h"
#include "serial.h"
#include "state.h"

#include "esp_random.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>

// timeout for minigame introductory splash screen (frames)
#define SPLASH_TIME 40

// timeout for death pause (ms)
#define DIE_TIME 300

// timeout for game-over / victory results display (frames)
#define WON_TIME 40

// displays a 4-line centered introductory splash screen until timer expires
static int minigame_splash(int *splash_timer, const char *l1, const char *l2,
						   const char *l3, const char *l4) {
	if ((*splash_timer)-- > 0) {
		display_text(0, 0, "%s", l1);
		display_text(0, 16, "%s", l2);
		display_text(0, 32, "%s", l3);
		display_text(0, 48, "%s", l4);
		return 1;
	}
	return 0;
}

/* left right minigame */

#define LR_GUESS_TICK_TIME 20
#define LR_GUESS_TICKS 5

int left_right_minigame(uint64_t frame, uint64_t rtc_delta,
						const game_input *in) {
	static int splash_frame = SPLASH_TIME;

	if (minigame_splash(
			&splash_frame,
			"Dove guardero'?",
			"A destra?",
			"O a sinistra?",
			"(A sx., C dx.)"
		)) {
		return 1;
	}

	// guess parameters
	static int guess_frame = LR_GUESS_TICK_TIME * LR_GUESS_TICKS;
	static int tick = LR_GUESS_TICKS;
	static int guess = 0;  // 0 = left (Sx), 1 = right (Dx)
	static int actual = 0; // 0 = left, 1 = right

	// result screen timer and score
	static int won_frame = 0;
	static int score = 0;
	static int hiscore = -1;

	if (hiscore == -1) {
		hiscore = serial_read_hiscore(LEFT_RIGHT_TAG);
	}

	// results display
	if (won_frame-- > 0) {
		if (won_frame > WON_TIME / 2) {
			display_text(0, 0,
						 (guess == actual) ? "Indovinato!" : "Sbagliato...");
		} else if (guess == actual) {
			display_text(0, 0, "Punti: %d", score);
		} else {
			display_text(0, 0, "Record: %d", hiscore);
		}

		animate_pet(frame);

		// reset state after result screen
		if (won_frame == 0) {
			anim target = get_variation_anim(get_base_anim(), 1);
			if (target != get_current_anim()) {
				set_pet_anim(target);
			}

			guess_frame = LR_GUESS_TICK_TIME * LR_GUESS_TICKS;
			tick = LR_GUESS_TICKS;
			actual = esp_random() % 2;
		}

		return 1;
	}

	// time expired: evaluate guess
	if (guess_frame-- == 0) {
		won_frame = 0;

		anim_stop_walk();
		set_pet_anim(actual ? watch_right : watch_left);

		if (guess == actual) {
			score++;
			if (score > hiscore) {
				hiscore = score;
				serial_write_hiscore(LEFT_RIGHT_TAG, hiscore);
			}
		} else {
			score = 0;
		}

		won_frame = WON_TIME;
	} else {
		// handle player direction guess
		if (in->a)
			guess = 0;
		if (in->c)
			guess = 1;

		display_text(0, 0, "%d, %s Punti: %d", tick, guess ? "Dx." : "Sx.",
					 score);
		anim_try_walk();
		animate_pet(frame);

		// countdown timer and particle effects
		if (guess_frame % LR_GUESS_TICK_TIME == 0) {
			tick--;
			if (tick == 1) {
				anim_particles(0, 0);
			} else if (esp_random() % 10 < 3) {
				anim_particles(30, 8);
			}
		}
	}

	// exit minigame on B
	if (in->b) {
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

// left/right speed of the tray
#define TRAY_SPEED 2

// size of fruit buffer (fruits that can be onscreen at the same time)
#define NUM_FRUIT 8

// types 1 (cherry) & 5 (apple) are edible fruit (+1 score); others are hazards (-1 life)
#define FRUIT_TYPES 8

// range for fruit spawn period
#define FRUIT_PERIOD_MIN 35
#define FRUIT_PERIOD_MAX 50

int catch_fruit_minigame(uint64_t frame, uint64_t rtc_delta,
						 const game_input *in) {
	static int splash_frame = SPLASH_TIME;

	if (minigame_splash(
			&splash_frame,
			"Fruttivendolo!",
			"Raccogli la",
			"frutta!",
			"(A sx., C dx.)"
		)) {
		return 1;
	}

	// player basket/tray position
	static int x = 56;

	// falling fruit arrays
	static int fruit_xs[NUM_FRUIT];
	static int fruit_ys[NUM_FRUIT];
	static int fruit_act[NUM_FRUIT] = {0};
	static int cur_fruit = 0;
	static int fruit_period = FRUIT_PERIOD_MAX;

	static int lives = 3;
	static int won_frame = 0;
	static int score = 0;
	static int hiscore = -1;

	if (hiscore == -1) {
		hiscore = serial_read_hiscore(CATCH_FRUIT_TAG);
	}

	// game-over summary display
	if (won_frame-- > 0) {
		if (won_frame > WON_TIME / 2) {
			display_text(0, 0, "Punti: %d", score);
		} else {
			display_text(0, 0, "Record: %d", hiscore);
		}

		animate_pet(frame);

		// reset game state
		if (won_frame == 0) {
			score = 0;
			x = 56;
			for (int i = 0; i < NUM_FRUIT; i++) {
				fruit_act[i] = 0;
			}
			cur_fruit = 0;
			fruit_period = FRUIT_PERIOD_MAX;
			lives = 3;
		}

		return 1;
	}

	display_text(0, 0, "V.: %d, Punti: %d", lives, score);

	// player horizontal movement with continuous hold
	if (in->curA || in->curC) {
		if (in->curA) {
			x -= TRAY_SPEED;
			if (x < 0)
				x = 0;
		}
		if (in->curC) {
			x += TRAY_SPEED;
			if (x > 112)
				x = 112;
		}

		int step = ((x / 4) % 2) * 2;
		display_cell(
			x, 6 * ATLAS_CELL_SIZE,
			(24 + step) * ATLAS_CELL_SIZE, 16 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
		);
	} else {
		display_cell(
			x, 6 * ATLAS_CELL_SIZE,
			24 * ATLAS_CELL_SIZE, 14 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
		);
	}

	// tray graphic
	display_cell(
		x, 4 * ATLAS_CELL_SIZE,
		30 * ATLAS_CELL_SIZE, 14 * ATLAS_CELL_SIZE,
		2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
	);

	// spawn new falling fruit at dynamic intervals
	if ((frame % fruit_period) == 0) {
		// 50% chance of random item type, 50% guaranteed good fruit (type 1)
		if (esp_random() % 2) {
			fruit_act[cur_fruit] = esp_random() % FRUIT_TYPES;
		} else {
			fruit_act[cur_fruit] = 1;
		}

		fruit_xs[cur_fruit] = esp_random() % 112;
		fruit_ys[cur_fruit] = 0;

		if (++cur_fruit == NUM_FRUIT)
			cur_fruit = 0;

		fruit_period = esp_random() % (FRUIT_PERIOD_MAX - FRUIT_PERIOD_MIN) +
					   FRUIT_PERIOD_MIN;
	}

	// update and render falling fruits
	for (int i = 0; i < NUM_FRUIT; i++) {
		if (!fruit_act[i])
			continue;

		display_cell(
			fruit_xs[i], fruit_ys[i],
			(30 - (fruit_act[i] - 1) * 2) * ATLAS_CELL_SIZE,
			6 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
		);

		// splat: missing edible fruit costs a life
		if (fruit_ys[i] == 6 * ATLAS_CELL_SIZE) {
			if (fruit_act[i] == 1 || fruit_act[i] == 5) {
				lives--;
			}
			fruit_act[i] = 0;
		}

		// tray collision: catching good fruit scores, catching hazard costs life
		if (fruit_ys[i] == 4 * ATLAS_CELL_SIZE) {
			int delta = fruit_xs[i] - x;
			if (delta > -2 * ATLAS_CELL_SIZE && delta < 2 * ATLAS_CELL_SIZE) {
				if (fruit_act[i] == 1 || fruit_act[i] == 5) {
					score++;
				} else {
					lives--;
				}
				fruit_act[i] = 0;
			}
		}

		fruit_ys[i]++;
	}

	// game over condition
	if (lives <= 0) {
		won_frame = WON_TIME;

		if (score > hiscore) {
			hiscore = score;
			serial_write_hiscore(CATCH_FRUIT_TAG, hiscore);
		}

		anim_stop_walk();
		if (score < 3) {
			set_pet_anim(asleep);
		} else if (score < 5) {
			set_pet_anim(idle_sad);
		} else if (score < 10) {
			set_pet_anim(idle_happy);
		} else {
			set_pet_anim(joyjump);
		}

		vTaskDelay(pdMS_TO_TICKS(DIE_TIME));
	}

	// exit minigame on B
	if (in->b) {
		splash_frame = SPLASH_TIME;
		won_frame = 0;
		exit_game_func();
		return 0;
	}

	return 0;
}
