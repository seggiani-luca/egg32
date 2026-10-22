#include "include/menu.h"
#include "include/display.h"
#include "include/animation.h"
#include "include/gui.h"
#include "include/pet.h"
#include "include/state.h"
#include "include/serial.h"
#include "esp_system.h"
#include <inttypes.h>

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
	if(a) exit_game_func();
	
	return 0;
}

// shower game function
int shower_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(a) exit_game_func();
	
	return 0;
}

// kiss game function
int kiss_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(a) exit_game_func();
	
	return 0;
}

// minigame game function
int play_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(a) exit_game_func();
	
	return 0;
}

// sleep game function
int sleep_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(a) exit_game_func();
	
	return 0;
}

// bluetooth game function
int bluetooth_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	if(a) exit_game_func();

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
	if(a) exit_game_func();
	
	// move to page
	if(c) current_page = (current_page + 1) % NUM_STAT_PAGES;

	// display page
	switch(current_page) {
		case 0:
			display_text(0, 0, "%s", main_pet.name);
			display_text(0, 16, "Fame: %d%%", main_pet.hunger / PET_STAT_MULTI);
			display_text(0, 32, "Sporco: %d%%", main_pet.dirtiness / PET_STAT_MULTI);
			display_text(0, 48, "Sonno: %d%%", main_pet.sleepiness / PET_STAT_MULTI);
			break;
		case 1:
			const char* mood = get_pet_mood(&main_pet);
			const char* pers = get_pet_personality(main_pet.pers);
			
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

// lambda for factory reset
void set_factory_reset() {
	serial_reset_pet();
	esp_restart();
}

// lambda for credits 
void set_credits() {
	enter_game_func(credits_func);
}

setting_option setting_options[NUM_SET_OPTIONS] = {
	{
		.name = "Reset fabbrica",
		.setup = set_factory_reset 
	},
	{
		.name = "Crediti",
		.setup = set_credits
	}
};

// options game function
int options_game_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	static int current_option = 0;
	setting_option* option = &setting_options[current_option];

	// enter option if needed 
	if(b) if(option->setup) option->setup();
	
	// exit if needed
	if(a) exit_game_func();
	
	// move to option
	if(c) current_option = (current_option + 1) % NUM_SET_OPTIONS;

	// display options
	int r = 0;
	for(int i = current_option; i < NUM_SET_OPTIONS; i++) {
		option = &setting_options[i];
		display_text(0, r, option->name);
		r += 16;
	}

	return 0;
}

// first setup steps
typedef enum {
	SETUP_HELLO           = 0,
	SETUP_ASK_NAME        = 1,
	SETUP_ASK_PERSONALITY = 2,
	SETUP_CONFIRM         = 3
} first_setup_step;

int first_setup_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	#define NAME_ALPHABET "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 "
	#define NAME_ALPHABET_LEN (sizeof(NAME_ALPHABET) - 1)

	static int name_pos = 0;
	static int name_char = 0;
	static char name[PET_NAME_SIZE] = {0};

	static first_setup_step step = SETUP_HELLO;
	static pet_personality pers;

	switch(step) {
		case SETUP_HELLO: {
			if(b) step++;
			
			display_text(0, 0, "Benvenuti!");
			display_text(0, 16, "Pronti a creare");
			display_text(0, 32, "il vostro pet?");
			display_text(0, 48, "(premere B)");

			break;
		}
		case SETUP_ASK_NAME: {
			// initialize first character
			if(name[0] == '\0') {
				name[0] = NAME_ALPHABET[0];
				name[1] = '\0';
			}

			// confirm character
			if(a) {
				if(name_pos < PET_NAME_SIZE - 2) {
					name_pos++;
					name[name_pos] = NAME_ALPHABET[0];
					name_char = 0;
				}
			}

			// cycle character
			if(c) {
				name_char = (name_char + 1) % NAME_ALPHABET_LEN;
				name[name_pos] = NAME_ALPHABET[name_char];
			}

			// advance when name is not empty
			if(b && name_pos >= 0) {
				// trim trailing spaces
				while(name_pos >= 0 && name[name_pos] == ' ')
					name[name_pos--] = '\0';

				if(name_pos >= 0) step++;
			}

			display_text(0, 0, "Come si chiama?");
			display_text(0, 16, "%s", name);
			display_text(name_pos * 8, 32, "^");
			display_text(0, 48, "(A ok, C cambia)");

			break;
		}
		case SETUP_ASK_PERSONALITY: {
			if(b) step++;
			
			display_text(0, 0, "Di carattere?");
			display_text(0, 16, "E' %s", get_pet_personality(pers));

			if(a) pers = (pers - 1 + NUM_PERSONALITIES) % NUM_PERSONALITIES;
			if(c) pers = (pers + 1) % NUM_PERSONALITIES;
			
			display_text(0, 48, "(C cambia)");

			break;
		}
		case SETUP_CONFIRM: {
			display_text(0, 0, "Sicuri?");
			display_text(0, 16, "%s", name);
			display_text(0, 32, "%s", get_pet_personality(pers));
			display_text(0, 48, "(A no, B ok)");
			if(a) {
				step = SETUP_ASK_NAME;
				name_pos = 0;
			}
			
			if(b) {
				// save pet
				snprintf(main_pet.name, sizeof(main_pet.name), name);
				main_pet.pers = pers;
				const pet_personality_traits* traits = get_pet_traits(pers);
				main_pet.hunger     = traits->hungry_hi * PET_STAT_MULTI;
				main_pet.dirtiness  = traits->dirty_hi * PET_STAT_MULTI;
				main_pet.sleepiness = PET_STAT_MAX * PET_STAT_MULTI;

				serial_write_pet(&main_pet);

				exit_game_func();
			}

			break;
		}
		default: break;
	}

	return 1;
}

int credits_func(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
) {
	// exit if needed
	if(b) exit_game_func();

	display_text(0, 0,  "L. Seggiani 2026");
	display_text(0, 16, "Sviluppato con");
	display_text(0, 32, "amore su ESP32C3");
	display_text(0, 48, "(C) no diritti");
	return 0;
}
