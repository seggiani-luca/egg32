#include "menu.h"
#include "animation.h"
#include "event.h"
#include "include/display.h"
#include "item.h"
#include "minigame.h"
#include "pet.h"
#include "serial.h"
#include "state.h"

#include "esp_random.h"
#include "esp_system.h"

#include <stdio.h>

// timeout before selection transition
#define SELECTION_WAIT 10

game_option game_options[NUM_GAME_OPTIONS] = {
	{.menu = {.name = "Cibo",        .u = 0,  .v = 6},  .func = eat_game_func},
	{.menu = {.name = "Doccia",      .u = 2,  .v = 6},  .func = shower_game_func},
	{.menu = {.name = "Letto",       .u = 8,  .v = 6},  .func = sleep_game_func},
	{.menu = {.name = "Arredo",      .u = 24, .v = 28}, .func = furniture_game_func},
	{.menu = {.name = "Bacini",      .u = 4,  .v = 6},  .func = kiss_game_func},
	{.menu = {.name = "Giochi",      .u = 6,  .v = 6},  .func = play_game_func},
	{.menu = {.name = "Statistiche", .u = 12, .v = 6},  .func = stats_game_func},
	{.menu = {.name = "Opzioni",     .u = 14, .v = 6},  .func = options_game_func},
};

int current_option = 0;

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

		if (idx == cur) {
			display_text(hpos, 0, "[  ]");
		}

		display_cell(
			hpos + ATLAS_CELL_SIZE, 0,
			opt->u * ATLAS_CELL_SIZE, opt->v * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
		);
	}
}

// renders 3-item paginated vertical menu list with selection cursor
static void draw_paginated_list(const char *title, int selected, int total,
								size_t stride, const void *list_base) {
	display_text(0, 0, "%s", title);

	int page_start = (selected / 3) * 3;
	for (int i = 0; i < 3; i++) {
		int idx = page_start + i;
		if (idx >= total) {
			break;
		}

		const char *name =
			*(const char **)((const char *)list_base + idx * stride);
		display_text(0, 16 + i * 16, "%s %s", idx == selected ? "-" : " ",
					 name);
	}
}

// draws furniture set for current room with optional blinking for selected slot
void draw_furniture_set(furniture_set *set, int blink, uint64_t frame) {
	// bottom left
	if (set->left && !(blink == 0 && (frame / 5) % 2)) {
		display_cell(
			0,
			LCD_V_RES - set->left->h * ATLAS_CELL_SIZE,
			set->left->u * ATLAS_CELL_SIZE,
			set->left->v * ATLAS_CELL_SIZE,
			set->left->w * ATLAS_CELL_SIZE,
			set->left->h * ATLAS_CELL_SIZE
		);
	}
	if (!set->left && blink == 0 && ((frame / 5) % 2)) {
		display_cell(
			0,
			LCD_V_RES - 2 * ATLAS_CELL_SIZE,
			0 * ATLAS_CELL_SIZE,
			0 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE
		);
	}

	// bottom center
	if (set->bottom && !(blink == 2 && (frame / 5) % 2)) {
		display_cell(
			LCD_H_RES / 2 - (set->bottom->w * ATLAS_CELL_SIZE) / 2,
			LCD_V_RES - set->bottom->h * ATLAS_CELL_SIZE,
			set->bottom->u * ATLAS_CELL_SIZE,
			set->bottom->v * ATLAS_CELL_SIZE,
			set->bottom->w * ATLAS_CELL_SIZE,
			set->bottom->h * ATLAS_CELL_SIZE
		);
	}
	if (!set->bottom && blink == 2 && ((frame / 5) % 2)) {
		display_cell(
			LCD_H_RES / 2 - (2 * ATLAS_CELL_SIZE) / 2,
			LCD_V_RES - 2 * ATLAS_CELL_SIZE,
			0 * ATLAS_CELL_SIZE,
			0 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE
		);
	}

	// bottom right
	if (set->right && !(blink == 1 && (frame / 5) % 2)) {
		display_cell(
			LCD_H_RES - set->right->w * ATLAS_CELL_SIZE,
			LCD_V_RES - set->right->h * ATLAS_CELL_SIZE,
			set->right->u * ATLAS_CELL_SIZE,
			set->right->v * ATLAS_CELL_SIZE,
			set->right->w * ATLAS_CELL_SIZE,
			set->right->h * ATLAS_CELL_SIZE
		);
	}
	if (!set->right && blink == 1 && ((frame / 5) % 2)) {
		display_cell(
			LCD_H_RES - 2 * ATLAS_CELL_SIZE,
			LCD_V_RES - 2 * ATLAS_CELL_SIZE,
			0 * ATLAS_CELL_SIZE,
			0 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE
		);
	}
}

int base_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static game_option *chosen_func = NULL;
	static uint64_t selection_frame = 0;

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
	if (in->a) {
		current_option =
			(current_option - 1 + NUM_GAME_OPTIONS) % NUM_GAME_OPTIONS;
	}
	if (in->c) {
		current_option = (current_option + 1) % NUM_GAME_OPTIONS;
	}
	if (in->a || in->c) {
		anim_stop_walk();

		int pref = pet_game_option_preference(&main_pet,
											  &game_options[current_option]);
		anim target = get_variation_anim(get_base_anim(), pref);
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	draw_option_menu(game_options, sizeof(game_option), current_option,
					 NUM_GAME_OPTIONS);

	// confirm selection
	if (in->b) {
		anim_stop_walk();
		set_pet_anim(joyjump);
		chosen_func = &game_options[current_option];
		selection_frame = frame;
	}

	return 0;
}

// draws single item name and atlas icon in header bar
static void draw_item_menu(const void *cur_item) {
	if (!cur_item) {
		display_text(0, 0, "Missing no.");
		return;
	}

	const item *itm = (const item *)cur_item;

	display_text(0, 0, "[  ] %s", itm->name);
	display_cell(
		ATLAS_CELL_SIZE, 0,
		itm->u * ATLAS_CELL_SIZE, itm->v * ATLAS_CELL_SIZE,
		2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
	);
}

// updates pet walking to center, mood animations, and rendering during item
// actions
static void update_item_activity_pet(uint64_t frame, int mood) {
	if (anim_walk_home()) {
		anim target = get_variation_anim(get_base_anim(), mood);
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}
	animate_pet(frame);
}

// eat menu

#define MOOD_TIMEOUT 20

int eat_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int selected_food = 0;
	static int mood = 0;
	static int mood_ticker = 0;

	// get edible items
	static int num_edible_items;
	static edible_item *edible_items;
	edible_items = serial_read_edible_items(&num_edible_items);

	draw_furniture_set(&furniture_kitchen, -1, frame);

	// feed selected item to pet
	if (in->b) {
		mood = pet_eat(&main_pet, &edible_items[selected_food]);
		mood_ticker = MOOD_TIMEOUT;

		if (mood > 0)
			anim_particles(4, 6);
		if (mood < 0)
			anim_particles(0, 0);
		if (mood == 0)
			anim_particles(30, 8);
	}

	if (mood_ticker > 0) {
		mood_ticker--;
	} else {
		mood = 0;
	}

	if (in->a) {
		exit_game_func();
		return 0;
	}
	if (in->c) {
		selected_food = (selected_food + 1) % num_edible_items;
	}

	draw_item_menu(&edible_items[selected_food]);

	// overlay chair behind pet
	display_cell(
		5 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE,
		0 * ATLAS_CELL_SIZE, 26 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
	);

	update_item_activity_pet(frame, mood);

	// overlay table in front of pet
	display_cell(
		5 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
		0 * ATLAS_CELL_SIZE, 20 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE
	);

	return 0;
}

// shower menu

int shower_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int selected_shower = 0;
	static int mood = 0;
	static int mood_ticker = 0;

	// get shower items
	static int num_shower_items;
	static shower_item *shower_items;
	shower_items = serial_read_shower_items(&num_shower_items);

	draw_furniture_set(&furniture_bathroom, -1, frame);

	// use selected shower item on pet
	if (in->b) {
		mood = pet_shower(&main_pet, &shower_items[selected_shower]);
		mood_ticker = MOOD_TIMEOUT;

		if (esp_random() % 10 > 5) {
			if (mood > 0)
				anim_particles(4, 6);
			if (mood < 0)
				anim_particles(0, 0);
			if (mood == 0)
				anim_particles(30, 8);
		} else {
			anim_particles(30, 10);
		}
	}

	if (mood_ticker > 0) {
		mood_ticker--;
	} else {
		mood = 0;
	}

	if (in->a) {
		exit_game_func();
		return 0;
	}
	if (in->c) {
		selected_shower = (selected_shower + 1) % num_shower_items;
	}

	draw_item_menu(&shower_items[selected_shower]);
	update_item_activity_pet(frame, mood);

	// overlay shower stall and animated water droplets
	display_cell(
		5 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
		12 * ATLAS_CELL_SIZE, 20 * ATLAS_CELL_SIZE,
		4 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE
	);
	int droplet = 20 + (frame % 3) * 2;
	display_cell(
		5 * ATLAS_CELL_SIZE + 2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
		16 * ATLAS_CELL_SIZE, droplet * ATLAS_CELL_SIZE,
		2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
	);

	return 0;
}

// kiss menu

#define KISS_TIMEOUT 20

int kiss_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int kiss_ticker = 0;
	static uint32_t kiss_counter = 0;
	static const char *reaction = "";

	draw_furniture_set(&furniture_living, -1, frame);

	if (kiss_counter == 0 && reaction[0] == '\0') {
		reaction = get_kiss_reaction(&main_pet, kiss_counter);
	}

	if (in->a) {
		kiss_counter = 0;
		kiss_ticker = 0;
		reaction = "";
		exit_game_func();
		return 0;
	}

	// kiss on B or C
	if (in->b || in->c) {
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

	display_text(0, 0, "%s", reaction);
	animate_pet(frame);
	anim_try_walk();

	return 0;
}

// minigame menu

minigame_option minigame_options[NUM_MINIGAMES] = {
	{.name = "Dest./sinistra", .target = left_right_minigame,  .tag = LEFT_RIGHT_TAG,  .unlocked = 0},
	{.name = "Fruttivendolo",  .target = catch_fruit_minigame, .tag = CATCH_FRUIT_TAG, .unlocked = 0}
};

int play_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int selected_minigame = 0;

	// sync unlocked flags from storage
	for (int i = 0; i < NUM_MINIGAMES; i++) {
		if (minigame_options[i].tag) {
			minigame_options[i].unlocked =
				serial_read_minigame_unlocked(minigame_options[i].tag);
		}
	}

	// enter chosen minigame if unlocked
	if (in->b && minigame_options[selected_minigame].target &&
		minigame_options[selected_minigame].unlocked) {
		enter_game_func(minigame_options[selected_minigame].target);
		return 1;
	}

	if (in->a) {
		exit_game_func();
		return 0;
	}
	if (in->c) {
		selected_minigame = (selected_minigame + 1) % NUM_MINIGAMES;
	}

	display_text(0, 0, "Giochi");

	int page_start = (selected_minigame / 3) * 3;
	for (int i = 0; i < 3; i++) {
		int idx = page_start + i;
		if (idx >= NUM_MINIGAMES) {
			break;
		}

		const char *name = minigame_options[idx].unlocked
							   ? minigame_options[idx].name
							   : "?";
		display_text(0, 16 + i * 16, "%s %s",
					 idx == selected_minigame ? "-" : " ", name);
	}

	return 0;
}

// sleep menu

#define SLEEP_TIMEOUT 20

int sleep_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int sleep_ticker = 0;
	static int should_sleep = 0;

	draw_furniture_set(&furniture_bedroom, -1, frame);

	if (in->a) {
		sleep_ticker = 0;
		should_sleep = 0;
		exit_game_func();
		return 0;
	}

	// initiate sleep on B or C
	if (in->b || in->c) {
		sleep_ticker = SLEEP_TIMEOUT;
		should_sleep = 1;
		set_pet_anim(asleep);
		anim_particles(4, 6);
	}

	if (sleep_ticker > 0) {
		sleep_ticker--;
	} else if (should_sleep) {
		return -1; // signals sleep to main loop
	}

	display_text(0, 0, should_sleep ? "A dormire!" : "Si dorme?");

	// overlay bed frame (behind)
	display_cell(
		5 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 26 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 4 * ATLAS_CELL_SIZE
	);

	if (anim_walk_home() && !should_sleep) {
		anim target = get_base_anim();
		if (target != get_current_anim()) {
			set_pet_anim(target);
		}
	}

	animate_pet(frame);

	// overlay bed duvet (in front)
	display_cell(
		5 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 20 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE
	);

	return 0;
}

// bluetooth menu

int bluetooth_game_func(uint64_t frame, uint64_t rtc_delta,
						const game_input *in) {
	if (in->a) {
		exit_game_func();
		return 0;
	}

	display_text(0, 16, "Non ancora :(");
	return 0;
}

// statistics menu

#define NUM_STAT_PAGES 3

int stats_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int current_page = 0;

	if (in->a) {
		exit_game_func();
		return 0;
	}
	if (in->c) {
		current_page = (current_page + 1) % NUM_STAT_PAGES;
	}

	switch (current_page) {
	case 0:
		// note: stats in struct represent saturation/fullness; we invert to
		// display need percentage (0% = satisfied, 100% = max deficit)
		display_text(0, 0, "%s", main_pet.name);
		display_text(0, 16, "Fame:   %d%%",
					 PET_STAT_MAX - main_pet.hunger / PET_STAT_MULTI);
		display_text(0, 32, "Sporco: %d%%",
					 PET_STAT_MAX - main_pet.dirtiness / PET_STAT_MULTI);
		display_text(0, 48, "Sonno:  %d%%",
					 PET_STAT_MAX - main_pet.sleepiness / PET_STAT_MULTI);
		break;

	case 1:
		display_text(0, 0, "%s", main_pet.name);
		display_text(0, 16, "E' %s", get_pet_personality(main_pet.pers));
		display_text(0, 32, "Oggi e' %s", get_pet_mood(&main_pet));
		display_text(0, 48, "%s", get_pet_status_line(&main_pet));
		break;

	case 2:
		display_text(0, 0, "Record");
		if (serial_read_minigame_unlocked(LEFT_RIGHT_TAG)) {
			display_text(0, 16, "Dx./sx.: %d", serial_read_hiscore(LEFT_RIGHT_TAG));
		} else {
			display_text(0, 16, "?: ?");
		}
		if (serial_read_minigame_unlocked(CATCH_FRUIT_TAG)) {
			display_text(0, 32, "Frutt.:  %d", serial_read_hiscore(CATCH_FRUIT_TAG));
		} else {
			display_text(0, 32, "?:       ?");
		}
		break;

	default:
		break;
	}

	return 0;
}

// options / settings menu

static void set_factory_reset(void) { enter_game_func(sure_first_setup_func); }

static void set_credits(void) { enter_game_func(credits_func); }

setting_option setting_options[NUM_SET_OPTIONS] = {
	{.name = "Reset fabbrica", .setup = set_factory_reset},
	{.name = "Crediti", .setup = set_credits}};

int options_game_func(uint64_t frame, uint64_t rtc_delta,
					  const game_input *in) {
	static int selected_setting = 0;

	if (in->b && setting_options[selected_setting].setup) {
		setting_options[selected_setting].setup();
		return 1;
	}

	if (in->a) {
		exit_game_func();
		return 0;
	}
	if (in->c) {
		selected_setting = (selected_setting + 1) % NUM_SET_OPTIONS;
	}

	draw_paginated_list(
		"Opzioni",
		selected_setting, NUM_SET_OPTIONS,
		sizeof(setting_option), setting_options
	);
	return 0;
}

// furniture menu

typedef enum {
	SELECT_ROOM, // select room (living, kitchen, bathroom, bedroom)
	SELECT_SET,	 // select slot in room (left, right, bottom)
	SELECT_ITEM	 // select furniture item for slot
} furniture_selection_mode;

int furniture_game_func(uint64_t frame, uint64_t rtc_delta,
						const game_input *in) {
	static furniture_selection_mode mode = SELECT_ROOM;
	static int current_room_idx = 0;
	static furniture_set *current_room = &furniture_living;
	static int current_set_idx = 0;
	static const char *set_names[] = {"Sx.", "Dx.", "Pav."};
	static int current_item_idx = 0;

	// get furniture items
	static int num_furniture_items;
	static furniture_item *furniture_items;
	furniture_items = serial_read_furniture_items(&num_furniture_items);

	if (in->a) {
		switch (mode) {
		case SELECT_ROOM:
			exit_game_func();
			return 0;
		case SELECT_SET:
			mode = SELECT_ROOM;
			break;
		case SELECT_ITEM:
			mode = SELECT_SET;
			break;
		}
	}

	switch (mode) {
	case SELECT_ROOM:
		if (in->c) {
			current_room_idx = (current_room_idx + 1) % NUM_FURNITURE_SETS;
		}
		current_room = furniture_sets[current_room_idx];

		display_text(0, 0, "%s", current_room->name);
		draw_furniture_set(current_room, -1, frame);

		if (in->b) {
			mode = SELECT_SET;
		}
		break;

	case SELECT_SET:
		if (in->c) {
			current_set_idx = (current_set_idx + 1) % 3;
		}

		display_text(0, 0, "%s -> %s", current_room->name,
					 set_names[current_set_idx]);
		draw_furniture_set(current_room, current_set_idx, frame);

		if (in->b) {
			mode = SELECT_ITEM;
		}
		break;

	case SELECT_ITEM:
		if (in->c) {
			current_item_idx++;

			// -1 means remove
			if (current_item_idx == num_furniture_items) {
				current_item_idx = -1;
			}
		}

		if (current_item_idx == -1) {
			display_text(0, 0, "Rimuovi?");
		} else {
			draw_item_menu(&furniture_items[current_item_idx]);
		}

		draw_furniture_set(current_room, current_set_idx, frame);

		if (in->b) {
			furniture_item *selected = NULL;
			if (current_item_idx != -1) {
				selected = &furniture_items[current_item_idx];
			}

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
			mode = SELECT_SET;
		}
		break;
	}

	return 0;
}

// pet creation wizard

int sure_first_setup_func(uint64_t frame, uint64_t rtc_delta,
						  const game_input *in) {
	display_text(0, 0, "Siamo sicuri?");
	display_text(0, 16, "Premere (B, C)");
	display_text(0, 32, "insieme per ");
	display_text(0, 48, "proseguire");

	// requires holding/pressing B and C simultaneously to prevent accidental
	// factory reset
	if ((in->curB && in->curC) || (in->b && in->c)) {
		serial_wipe_state();
		esp_restart();
	}

	if (in->a) {
		exit_game_func();
		return 0;
	}

	return 0;
}

typedef enum {
	SETUP_HELLO = 0,
	SETUP_ASK_NAME = 1,
	SETUP_ASK_PERSONALITY = 2,
	SETUP_CONFIRM = 3
} first_setup_step;

#define NAME_ALPHABET                                                          \
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 "
#define NAME_ALPHABET_LEN (sizeof(NAME_ALPHABET) - 1)

int first_setup_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int name_pos = 0;
	static int name_char = 0;
	static char name[PET_NAME_SIZE] = {0};

	static first_setup_step step = SETUP_HELLO;
	static pet_personality pers;

	switch (step) {
	case SETUP_HELLO:
		if (in->b)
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
		if (in->a && name_pos < PET_NAME_SIZE - 2) {
			name_pos++;
			name[name_pos] = NAME_ALPHABET[0];
			name_char = 0;
		}

		// cycle character under cursor
		if (in->c) {
			name_char = (name_char + 1) % NAME_ALPHABET_LEN;
			name[name_pos] = NAME_ALPHABET[name_char];
		}

		// advance when name has content
		if (in->b && name_pos >= 0) {
			while (name_pos >= 0 && name[name_pos] == ' ') {
				name[name_pos--] = '\0';
			}

			if (name_pos >= 0) {
				step++;
			}
		}

		display_text(0, 0, "Come si chiama?");
		display_text(0, 16, "%s", name);
		display_text(name_pos * 8, 32, "^");
		display_text(0, 48, "(A ok, C cambia)");
		break;

	case SETUP_ASK_PERSONALITY:
		if (in->b)
			step++;

		if (in->a) {
			pers = (pers - 1 + NUM_PERSONALITIES) % NUM_PERSONALITIES;
		}
		if (in->c) {
			pers = (pers + 1) % NUM_PERSONALITIES;
		}

		display_text(0, 0, "Di carattere?");
		display_text(0, 16, "E' %s", get_pet_personality(pers));
		display_text(0, 48, "(C cambia)");
		break;

	case SETUP_CONFIRM:
		display_text(0, 0, "Siamo sicuri?");
		display_text(0, 16, "%s", name);
		display_text(0, 32, "%s", get_pet_personality(pers));
		display_text(0, 48, "(A no, B ok)");

		if (in->a) {
			step = SETUP_ASK_NAME;
			name_pos = 0;
		}

		if (in->b) {
			snprintf(main_pet.name, sizeof(main_pet.name), "%s", name);
			main_pet.pers = pers;

			// defaults
			const pet_personality_traits *traits = get_pet_traits(pers);
			main_pet.hunger = traits->hungry_hi * PET_STAT_MULTI;
			main_pet.dirtiness = traits->dirty_hi * PET_STAT_MULTI;
			main_pet.sleepiness = PET_STAT_MAX * PET_STAT_MULTI;

			serial_write_pet(&main_pet);

			serial_write_edible_item(def_edible_items[0]);
			serial_write_edible_item(def_edible_items[1]);
			serial_write_edible_item(def_edible_items[2]);
			serial_write_shower_item(def_shower_items[0]);
			serial_write_shower_item(def_shower_items[1]);
			serial_write_shower_item(def_shower_items[2]);
			serial_write_furniture_item(def_furniture_items[0]);
			serial_write_furniture_item(def_furniture_items[1]);
			serial_write_furniture_item(def_furniture_items[3]);

			furniture_sets[0]->left = &def_furniture_items[0];
			furniture_sets[1]->right = &def_furniture_items[3];
			furniture_sets[3]->left = &def_furniture_items[1];

			serial_write_furniture();	

			// unlock initial minigame
			serial_unlock_minigame(LEFT_RIGHT_TAG);

			// greet the player
			get_first_event();
		}
		break;

	default:
		break;
	}

	return 1;
}

// credits screen

int credits_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	if (in->b) {
		exit_game_func();
		return 0;
	}

	display_text(0, 0, "L. Seggiani 2026");
	display_text(0, 16, "Sviluppato con");
	display_text(0, 32, "amore su ESP32C3");
	display_text(0, 48, "(C) no diritti");

	return 0;
}
