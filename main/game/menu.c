#include "include/menu.h"
#include "include/display.h"
#include "include/animation.h"
#include "include/gui.h"
#include "include/pet.h"
#include "include/state.h"
#include <inttypes.h>

// table of game options
game_option game_options[NUM_GAME_OPTIONS] = {
	{
		// feed the pet; lowers hunger
		.menu = {
			.name = "Cibo",
			.u = 0,
			.v = 6
		},
		.func = eat_game_func
	},
	{
		// wash the pet; lowers dirtyness
		.menu = {
			.name = "Doccia",
			.u = 2,
			.v = 6
		},
		.func = shower_game_func
	},
	{
		// give the pet kisses; increases happiness
		.menu = {
			.name = "Bacini",
			.u = 4,
			.v = 6
		},
		.func = kiss_game_func
	},
	{
		// play a minigame with the pet
		.menu = {
			.name = "Giochi",
			.u = 6,
			.v = 6
		},
		.func = play_game_func
	},
	{
		// turn the device off
		.menu = {
			.name = "Buonanotte",
			.u = 8,
			.v = 6
		},
		.func = sleep_game_func
	},
	{
		// start bluetooth connection for items / customization
		.menu = {
			.name = "Bluetooth",
			.u = 10,
			.v = 6
		},
		.func = bluetooth_game_func
	},
	{
		// show device statistics
		.menu = {
			.name = "Statistiche",
			.u = 12,
			.v = 6
		},
		.func = stats_game_func
	},
	{
		// change options; reset pet
		.menu = {
			.name = "Opzioni/altro",
			.u = 14,
			.v = 6
		},
		.func = options_game_func
	},
};

int current_option = 0;

int base_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	#define SELECTION_WAIT 10

	static game_option* chosen_func = NULL;
	static uint64_t selection_frame = 0;

	// animate pet
	animate_pet();

	// delayed entry
	if(chosen_func) {
		if(frame - selection_frame < SELECTION_WAIT) {
			display_text(0, 0, chosen_func->menu.name);
			return 1;
		} else {
			enter_game_func(chosen_func->func);
			chosen_func = NULL;
			return 1;
		}
	}

	// try walk
	anim_try_walk();

	// update current game option 
	if(a) current_option = (current_option - 1 + NUM_GAME_OPTIONS) 
		% NUM_GAME_OPTIONS;
	if(c) current_option = (current_option + 1) % NUM_GAME_OPTIONS;
	if(a || c) {
		anim_stop_walk();
		
		// update animation on preference
		int pref = pet_game_option_preference(
			&main_pet, &game_options[current_option]
		);
		anim target = get_variation_anim(get_base_anim(), pref);
		if(target != get_current_anim()) set_pet_anim(target);
	}

	// draw upper game option menu
	draw_option_menu(
		game_options,
		sizeof(game_option),
		current_option,
		NUM_GAME_OPTIONS
	);

	// enter option if needed
	if(b) {
		anim_stop_walk();
		set_pet_anim(joyjump);
		chosen_func = &game_options[current_option];
		selection_frame = frame;
	}

	return 0;
}

// eat game function
int eat_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();
	
	return 0;
}

// shower game function
int shower_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();
	
	return 0;
}

// kiss game function
int kiss_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();
	
	return 0;
}

// minigame game function
int play_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();
	
	return 0;
}

// sleep game function
int sleep_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();
	
	return 0;
}

// bluetooth game function
int bluetooth_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();

	return 0;
}

// statistics game function
int stats_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	#define NUM_STAT_PAGES 2

	static int current_page = 0;

	// exit if needed
	if(b) exit_game_func();
	
	// move to page
	if(a) current_page = (current_page - 1 + NUM_STAT_PAGES) % NUM_STAT_PAGES;
	if(c) current_page = (current_page + 1) % NUM_STAT_PAGES;

	switch(current_page) {
		case 0:
			display_text(0, 0, "%s", main_pet.name);
			display_text(0, 16, "Fame: %d%%", main_pet.hunger / PET_STAT_MULTI);
			display_text(0, 32, "Sporco: %d%%", main_pet.dirtiness / PET_STAT_MULTI);
			display_text(0, 48, "Sonno: %d%%", main_pet.sleepiness / PET_STAT_MULTI);
			break;
		case 1:
			const char* mood = get_pet_mood(&main_pet);
			const char* pers = get_pet_personality(&main_pet);
			
			display_text(0, 0,  "%s", main_pet.name);
			display_text(0, 16, "E' %s", pers);
			display_text(0, 32, "Oggi e' %s", mood);
			display_text(0, 48, "%s", pet_is_sleepy(&main_pet)
				? "Vuole dormire..."
				: pet_is_hungry(&main_pet)
					? "Ha fame!"
					: pet_is_dirty(&main_pet)
						? "Che puzza!"
						: "Tutto bene :)");
	}

	return 0;
}

// options game function
int options_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(b) exit_game_func();
	
	return 0;
}
