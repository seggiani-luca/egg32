#include "include/menu.h"
#include "esp_random.h"
#include "esp_system.h"
#include "include/animation.h"
#include "include/display.h"
#include "include/item.h"
#include "include/pet.h"
#include "include/serial.h"
#include "include/state.h"
#include <stdio.h>

#define SELECTION_WAIT 10

game_option game_options[NUM_GAME_OPTIONS] = {
	{.menu = {.name = "Cibo", .u = 0, .v = 6}, .func = eat_game_func},
	{.menu = {.name = "Doccia", .u = 2, .v = 6}, .func = shower_game_func},
	{.menu = {.name = "Letto", .u = 8, .v = 6}, .func = sleep_game_func},
	{.menu = {.name = "Arredo", .u = 24, .v = 28}, .func = furniture_game_func},
	{.menu = {.name = "Bacini", .u = 4, .v = 6}, .func = kiss_game_func},
	{.menu = {.name = "Giochi", .u = 6, .v = 6}, .func = play_game_func},
	// {
	// 	.menu = { .name = "Bluetooth", .u = 10, .v = 6 },
	// 	.func = bluetooth_game_func
	// },
	{.menu = {.name = "Statistiche", .u = 12, .v = 6}, .func = stats_game_func},
	{.menu = {.name = "Opzioni", .u = 14, .v = 6}, .func = options_game_func},
};

int current_option = 0;

// draws upper option menu bar with icons and selection indicator
void draw_option_menu(const void *menu, size_t stride, int cur, int max) {
	if (!menu || stride < sizeof(menu_option) || cur < 0 || cur >= max) {
		return;
	}

	// 4 options per row page
	int page_start = (cur / 4) * 4;

	for (int i = 0; i < 4; i++) {
		int idx = page_start + i;
		if (idx >= max) {
			break;
		}

		const menu_option *opt =
			(const menu_option *)((const char *)menu + idx * stride);
		int hpos = (idx % 4) * 4 * ATLAS_CELL_SIZE;

		// draw bracket if currently selected
		if (idx == cur) {
			display_text(hpos, 0, "[  ]");
		}

		// render 2x2 option icon
		display_cell(hpos + ATLAS_CELL_SIZE, 0, opt->u * ATLAS_CELL_SIZE,
					 opt->v * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
					 2 * ATLAS_CELL_SIZE);
	}
}

// draw furniture set
// draw furniture set
void draw_furniture_set(furniture_set *set, int blink, uint64_t frame) {
	if (set->left && !(blink == 0 && (frame / 5) % 2)) {
		display_cell(
			0, LCD_V_RES - set->left->h * ATLAS_CELL_SIZE,
			set->left->u * ATLAS_CELL_SIZE, set->left->v * ATLAS_CELL_SIZE,
			set->left->w * ATLAS_CELL_SIZE, set->left->h * ATLAS_CELL_SIZE);
	}

	if (set->right && !(blink == 1 && (frame / 5) % 2)) {
		display_cell(
			LCD_H_RES - set->right->w * ATLAS_CELL_SIZE,
			LCD_V_RES - set->right->h * ATLAS_CELL_SIZE,
			set->right->u * ATLAS_CELL_SIZE, set->right->v * ATLAS_CELL_SIZE,
			set->right->w * ATLAS_CELL_SIZE, set->right->h * ATLAS_CELL_SIZE);
	}

	if (set->bottom && !(blink == 2 && (frame / 5) % 2)) {
		display_cell(40, 48, set->bottom->u * ATLAS_CELL_SIZE,
					 set->bottom->v * ATLAS_CELL_SIZE,
					 set->bottom->w * ATLAS_CELL_SIZE,
					 set->bottom->h * ATLAS_CELL_SIZE);
	}
}

int base_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static game_option *chosen_func = NULL;
	static uint64_t selection_frame = 0;

	// draw furniture
	draw_furniture_set(&furniture_living, -1, frame);

	animate_pet(frame);

	// delayed entry: display option name for a brief pause before entering
	if (chosen_func) {
		if (frame - selection_frame < SELECTION_WAIT) {
			display_text(0, 0, chosen_func->menu.name);
			return 1;
		}

		enter_game_func(chosen_func->func);
		chosen_func = NULL;
		return 1;
	}

	anim_try_walk();

	// update selected game option
	if (a)
		current_option =
			(current_option - 1 + NUM_GAME_OPTIONS) % NUM_GAME_OPTIONS;
	if (c)
		current_option = (current_option + 1) % NUM_GAME_OPTIONS;
	if (a || c) {
		anim_stop_walk();

		// adjust pet mood animation based on option preference
		int pref = pet_game_option_preference(&main_pet,
											  &game_options[current_option]);
		anim target = get_variation_anim(get_base_anim(), pref);
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	// draw menu icon bar
	draw_option_menu(game_options, sizeof(game_option), current_option,
					 NUM_GAME_OPTIONS);

	// confirm selection
	if (b) {
		anim_stop_walk();
		set_pet_anim(joyjump);
		chosen_func = &game_options[current_option];
		selection_frame = frame;
	}

	return 0;
}

// draws upper item menu bar with icons and selection indicator
void draw_item_menu(const void *cur_item) {
	const item *itm = (const item *)cur_item;

	display_text(0, 0, "[  ] %s", itm->name);

	// render 2x2 item icon
	display_cell(ATLAS_CELL_SIZE, 0, itm->u * ATLAS_CELL_SIZE,
				 itm->v * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
				 2 * ATLAS_CELL_SIZE);
}

/* eat menu */

// time to old mood when eating
#define MOOD_TIMEOUT 20

int eat_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int selected_food = 0;
	static int mood = 0;
	static int mood_ticker = 0;

	// draw furniture
	draw_furniture_set(&furniture_kitchen, -1, frame);

	// select food
	if (b) {
		mood = pet_eat(&main_pet, &edible_items[selected_food]);
		mood_ticker = MOOD_TIMEOUT;

		// particles
		if (mood > 0)
			anim_particles(4, 6);
		if (mood < 0)
			anim_particles(0, 0);
		if (mood == 0)
			anim_particles(30, 8);
	}
	if (mood_ticker > 0) {
		mood_ticker--;
	} else
		mood = 0;

	if (a) {
		exit_game_func();
		return 0;
	}
	if (c)
		selected_food = (selected_food + 1) % NUM_EDIBLE_ITEMS;

	// draw screen
	draw_item_menu(&edible_items[selected_food]);

	// overlay chair
	display_cell(40, 48, 0 * ATLAS_CELL_SIZE, 26 * ATLAS_CELL_SIZE,
				 6 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE);

	// walk to center
	if (anim_walk_home()) {
		// if done adjust pet mood animation
		anim target = get_variation_anim(get_base_anim(), mood);
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	animate_pet(frame);

	// overlay table
	display_cell(40, 16, 0 * ATLAS_CELL_SIZE, 20 * ATLAS_CELL_SIZE,
				 6 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE);

	return 0;
}

/* shower menu */

int shower_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int selected_shower = 0;
	static int mood = 0;
	static int mood_ticker = 0;

	// draw furniture
	draw_furniture_set(&furniture_bathroom, -1, frame);

	// select food
	if (b) {
		mood = pet_shower(&main_pet, &shower_items[selected_shower]);
		mood_ticker = MOOD_TIMEOUT;

		// particles
		if (esp_random() % 10 > 5) {
			if (mood > 0)
				anim_particles(4, 6);
			if (mood < 0)
				anim_particles(0, 0);
			if (mood == 0)
				anim_particles(30, 8);
		} else
			anim_particles(30, 10);
	}
	if (mood_ticker > 0) {
		mood_ticker--;
	} else
		mood = 0;

	if (a) {
		exit_game_func();
		return 0;
	}
	if (c)
		selected_shower = (selected_shower + 1) % NUM_SHOWER_ITEMS;

	// draw screen
	draw_item_menu(&shower_items[selected_shower]);

	// walk to center
	if (anim_walk_home()) {
		// if done adjust pet mood animation
		anim target = get_variation_anim(get_base_anim(), mood);
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	animate_pet(frame);

	// overlays hower
	display_cell(40, 16, 12 * ATLAS_CELL_SIZE, 20 * ATLAS_CELL_SIZE,
				 4 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE);
	int droplet = 20 + (frame % 3) * 2;
	display_cell(40 + 2 * ATLAS_CELL_SIZE, 16, 16 * ATLAS_CELL_SIZE,
				 droplet * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
				 2 * ATLAS_CELL_SIZE);

	return 0;
}

/* kiss menu */

// time to stay happy after kiss
#define KISS_TIMEOUT 20

int kiss_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int kiss_ticker = 0;
	static uint32_t kiss_counter = 0;
	static const char *reaction = "";

	// draw furniture
	draw_furniture_set(&furniture_living, -1, frame);

	// greet
	if (kiss_counter == 0 && reaction[0] == '\0') {
		reaction = get_kiss_reaction(&main_pet, kiss_counter);
	}

	if (a) {
		exit_game_func();
		kiss_counter = 0;
		kiss_ticker = 0;
		reaction = "";
		return 0;
	}

	// kiss !
	if (b || c) {
		kiss_counter++;
		reaction = get_kiss_reaction(&main_pet, kiss_counter);

		kiss_ticker = KISS_TIMEOUT;
		set_pet_anim(get_variation_anim(get_base_anim(), 1));

		anim_stop_walk();

		int rand = esp_random() % 3;
		if (rand == 0)
			anim_particles(4, 6);
		if (rand == 1)
			anim_particles(30, 8);
		if (rand == 2)
			anim_particles(30, 6);
	}

	if (kiss_ticker > 0) {
		kiss_ticker--;
	} else if (!anim_is_walking()) {
		anim target = get_base_anim();
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	display_text(0, 0, reaction);
	animate_pet(frame);
	anim_try_walk();

	return 0;
}

/* minigame menu */

minigame_option minigame_options[NUM_MINIGAMES] = {
	{.name = "Dest./sinistra", .target = NULL},
	{.name = "Fruttivendolo", .target = NULL},
	{.name = "Simon dice", .target = NULL},
	{.name = "Vagabondo", .target = NULL}};

int play_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int selected_minigame = 0;

	// trigger minigame target
	if (b && minigame_options[selected_minigame].target) {
		enter_game_func(minigame_options[selected_minigame].target);
	}

	if (a) {
		exit_game_func();
		return 0;
	}
	if (c)
		selected_minigame = (selected_minigame + 1) % NUM_MINIGAMES;

	// render remaining games starting from selected
	display_text(0, 0, "Giochi");

	// 3 games per row page
	int minigame_start = (selected_minigame / 3) * 3;
	for (int i = 0; i < 3; i++) {
		int idx = minigame_start + i;
		if (idx >= NUM_MINIGAMES) {
			break;
		}

		display_text(0, 16 + i * 16, "%s %s",
					 idx == selected_minigame ? "-" : " ",
					 minigame_options[idx].name);
	}

	return 0;
}

/* sleep menu */

// time to stay before sleep
#define SLEEP_TIMEOUT 20

int sleep_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int sleep_ticker = 0;
	static int should_sleep = 0;

	// draw furniture
	draw_furniture_set(&furniture_bedroom, -1, frame);

	if (a) {
		sleep_ticker = 0;
		should_sleep = 0;
		exit_game_func();
		return 0;
	}

	// sleep
	if (b || c) {
		sleep_ticker = SLEEP_TIMEOUT;
		should_sleep = 1;
		set_pet_anim(asleep);

		anim_particles(4, 6);
	}

	if (sleep_ticker > 0) {
		sleep_ticker--;
	} else if (should_sleep)
		return -1;

	// draw screen
	display_text(0, 0, should_sleep ? "A dormire!" : "Si dorme?");

	// overlay bed frame
	display_cell(40, 16, 6 * ATLAS_CELL_SIZE, 26 * ATLAS_CELL_SIZE,
				 6 * ATLAS_CELL_SIZE, 4 * ATLAS_CELL_SIZE);

	if (anim_walk_home() && !should_sleep) {
		anim target = get_base_anim();
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	animate_pet(frame);

	// overlay bed
	display_cell(40, 16, 6 * ATLAS_CELL_SIZE, 20 * ATLAS_CELL_SIZE,
				 6 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE);

	return 0;
}

/* bluetooth menu */

int bluetooth_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b,
						int c) {
	if (a) {
		exit_game_func();
		return 0;
	}

	display_text(0, 16, "Non ancora :(");

	return 0;
}

/* statistics menu */

#define NUM_STAT_PAGES 2

// returns text summary of pet state based on most urgent need
static const char *get_pet_status_line(pet *p) {
	if (pet_is_sleepy(p))
		return "Vuole dormire...";
	if (pet_is_hungry(p))
		return "Ha fame!";
	if (pet_is_dirty(p))
		return "Che puzza!";
	return "Tutto bene :)";
}

int stats_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int current_page = 0;

	if (a) {
		exit_game_func();
		return 0;
	}
	if (c)
		current_page = (current_page + 1) % NUM_STAT_PAGES;

	switch (current_page) {
	case 0:
		display_text(0, 0, "%s", main_pet.name);
		display_text(0, 16, "Fame: %d%%",
					 PET_STAT_MAX - main_pet.hunger / PET_STAT_MULTI);
		display_text(0, 32, "Sporco: %d%%",
					 PET_STAT_MAX - main_pet.dirtiness / PET_STAT_MULTI);
		display_text(0, 48, "Sonno: %d%%",
					 PET_STAT_MAX - main_pet.sleepiness / PET_STAT_MULTI);
		break;

	case 1:
		display_text(0, 0, "%s", main_pet.name);
		display_text(0, 16, "E' %s", get_pet_personality(main_pet.pers));
		display_text(0, 32, "Oggi e' %s", get_pet_mood(&main_pet));
		display_text(0, 48, "%s", get_pet_status_line(&main_pet));
		break;

	default:
		break;
	}

	return 0;
}

/* options / settings menu */

// resets pet data in storage and reboots
static void set_factory_reset(void) { enter_game_func(sure_first_setup_func); }

// enters credits scree n
static void set_credits(void) { enter_game_func(credits_func); }

setting_option setting_options[NUM_SET_OPTIONS] = {
	{.name = "Reset fabbrica", .setup = set_factory_reset},
	{.name = "Crediti", .setup = set_credits}};

int options_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int selected_setting = 0;

	// trigger option callback
	if (b && setting_options[selected_setting].setup) {
		setting_options[selected_setting].setup();
	}

	if (a) {
		exit_game_func();
		return 0;
	}
	if (c)
		selected_setting = (selected_setting + 1) % NUM_SET_OPTIONS;

	// render remaining options starting from selected
	display_text(0, 0, "Opzioni");

	// 3 options per row page
	int setting_start = (selected_setting / 3) * 3;
	for (int i = 0; i < 3; i++) {
		int idx = setting_start + i;
		if (idx >= NUM_SET_OPTIONS) {
			break;
		}

		display_text(0, 16 + i * 16, "%s %s",
					 idx == selected_setting ? "-" : " ",
					 setting_options[idx].name);
	}

	return 0;
}

/* furniture menu */

// furniture mode
enum {
	SELECT_ROOM, // select rooms between available ones
				 // (living, kitchen, bathroom, bedroom)
	SELECT_SET, // select position (left, right, bottom)
	SELECT_ITEM // select furniture item
} furniture_mode = SELECT_ROOM;

int furniture_game_func(uint64_t frame, uint64_t rtc_delta, int a, int b,
						int c) {
	static int current_room_idx = 0;
	static furniture_set *current_room = NULL;
	if (current_room == NULL)
		current_room = furniture_sets[0];
	static int current_set_idx = 0;
	static const char *set_names[] = {"Sx.", "Dx.", "Pav."};
	static int current_item_idx = 0;

	if (a) {
		switch (furniture_mode) {
		case SELECT_ROOM:
			exit_game_func();
			return 0;
			break;
		case SELECT_SET:
			furniture_mode = SELECT_ROOM;
			break;
		case SELECT_ITEM:
			furniture_mode = SELECT_SET;
			break;
		}
	}

	switch (furniture_mode) {
	case SELECT_ROOM: {
		// cycle room
		if (c)
			current_room_idx = (current_room_idx + 1) % NUM_FURNITURE_SETS;
		current_room = furniture_sets[current_room_idx];

		// draw room
		display_text(0, 0, current_room->name);
		draw_furniture_set(current_room, -1, frame);

		// select this room
		if (b)
			furniture_mode = SELECT_SET;
		break;
	}
	case SELECT_SET: {
		// cycle set
		if (c)
			current_set_idx = (current_set_idx + 1) % 3;

		// draw room
		display_text(0, 0, "%s -> %s", current_room->name,
					 set_names[current_set_idx]);
		draw_furniture_set(current_room, current_set_idx, frame);

		// select this element
		if (b)
			furniture_mode = SELECT_ITEM;

		break;
	}
	case SELECT_ITEM: {
		// cycle items
		if (c)
			current_item_idx = (current_item_idx + 1) % NUM_FURNITURE_ITEMS;

		// draw menu
		draw_item_menu(&furniture_items[current_item_idx]);

		// draw room
		draw_furniture_set(current_room, current_set_idx, frame);

		// select this item
		if (b) {
			furniture_item *selected = &furniture_items[current_item_idx];

			switch (current_set_idx) {
			case 0:
				current_room->left = selected;
				break;
			case 1:
				current_room->right = selected;
				break;
			case 2:
				current_room->bottom = selected;
				break;
			}

			furniture_mode = SELECT_SET;
		}

		break;
	}
	default:
		break;
	}

	return 0;
}

/* pet creation wizard */

int sure_first_setup_func(uint64_t frame, uint64_t rtc_delta, int a, int b,
						  int c) {
	display_text(0, 0, "Siamo sicuri?");
	display_text(0, 16, "Premere (B, C)");
	display_text(0, 32, "insieme per ");
	display_text(0, 48, "proseguire");

	if (b && c) {
		serial_reset_pet();
		esp_restart();
	}

	if (a) {
		exit_game_func();
		return 0;
	}

	return 0;
}

// steps in the first-time pet creation wizard
typedef enum {
	SETUP_HELLO = 0,
	SETUP_ASK_NAME = 1,
	SETUP_ASK_PERSONALITY = 2,
	SETUP_CONFIRM = 3
} first_setup_step;

#define NAME_ALPHABET                                                          \
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 "
#define NAME_ALPHABET_LEN (sizeof(NAME_ALPHABET) - 1)

int first_setup_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	static int name_pos = 0;
	static int name_char = 0;
	static char name[PET_NAME_SIZE] = {0};

	static first_setup_step step = SETUP_HELLO;
	static pet_personality pers;

	switch (step) {
	case SETUP_HELLO:
		if (b)
			step++;

		display_text(0, 0, "Benvenuti!");
		display_text(0, 16, "Pronti a creare");
		display_text(0, 32, "il vostro pet?");
		display_text(0, 48, "(premere B)");
		break;

	case SETUP_ASK_NAME:
		if (name[0] == '\0') {
			name[0] = NAME_ALPHABET[0];
			name[1] = '\0';
		}

		// confirm character and move cursor
		if (a && name_pos < PET_NAME_SIZE - 2) {
			name_pos++;
			name[name_pos] = NAME_ALPHABET[0];
			name_char = 0;
		}

		// cycle character under cursor
		if (c) {
			name_char = (name_char + 1) % NAME_ALPHABET_LEN;
			name[name_pos] = NAME_ALPHABET[name_char];
		}

		// advance when name has content
		if (b && name_pos >= 0) {
			while (name_pos >= 0 && name[name_pos] == ' ') {
				name[name_pos--] = '\0';
			}

			if (name_pos >= 0)
				step++;
		}

		display_text(0, 0, "Come si chiama?");
		display_text(0, 16, "%s", name);
		display_text(name_pos * 8, 32, "^");
		display_text(0, 48, "(A ok, C cambia)");
		break;

	case SETUP_ASK_PERSONALITY:
		if (b)
			step++;

		if (a)
			pers = (pers - 1 + NUM_PERSONALITIES) % NUM_PERSONALITIES;
		if (c)
			pers = (pers + 1) % NUM_PERSONALITIES;

		display_text(0, 0, "Di carattere?");
		display_text(0, 16, "E' %s", get_pet_personality(pers));
		display_text(0, 48, "(C cambia)");
		break;

	case SETUP_CONFIRM:
		display_text(0, 0, "Siamo sicuri?");
		display_text(0, 16, "%s", name);
		display_text(0, 32, "%s", get_pet_personality(pers));
		display_text(0, 48, "(A no, B ok)");

		if (a) {
			step = SETUP_ASK_NAME;
			name_pos = 0;
		}

		if (b) {
			snprintf(main_pet.name, sizeof(main_pet.name), "%s", name);
			main_pet.pers = pers;

			// init pet
			const pet_personality_traits *traits = get_pet_traits(pers);
			main_pet.hunger = traits->hungry_hi * PET_STAT_MULTI;
			main_pet.dirtiness = traits->dirty_hi * PET_STAT_MULTI;
			main_pet.sleepiness = PET_STAT_MAX * PET_STAT_MULTI;

			// init furniture
			furniture_living.left = &furniture_items[0];
			furniture_living.bottom = &furniture_items[8];
			furniture_kitchen.left = &furniture_items[3];
			furniture_bathroom.left = &furniture_items[5];

			serial_write_pet(&main_pet);
			exit_game_func();
		}
		break;

	default:
		break;
	}

	return 1;
}

/* credits screen */

int credits_func(uint64_t frame, uint64_t rtc_delta, int a, int b, int c) {
	if (b) {
		exit_game_func();
		return 0;
	}

	display_text(0, 0, "L. Seggiani 2026");
	display_text(0, 16, "Sviluppato con");
	display_text(0, 32, "amore su ESP32C3");
	display_text(0, 48, "(C) no diritti");

	return 0;
}
