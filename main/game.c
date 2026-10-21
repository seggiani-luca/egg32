#include "include/display.h"
#include "include/gpio.h"
#include "include/time.h"
#include <inttypes.h>

/* animations */

// pet position
static struct {
    int x, y;
} pet_pos = {
    .x = 40,
    .y = 16
};

// struct for animation step 
typedef struct {
	int u, v;
	int frames;
} anim_step;

// animations are frame pointers (contiguos)
typedef const anim_step* anim;

static const anim_step idle_sad[] = {
	{
		.u = 18,
		.v = 8,
		.frames = 10
	},
	{
		.u = 24,
		.v = 8,
		.frames = 10
	},	
    {0}
};

static const anim_step idle_happy[] = {
	{
		.u = 0,
		.v = 8,
		.frames = 12
	},
	{
		.u = 6,
		.v = 8,
		.frames = 8
	},	
    {0}
};

static const anim_step joyjump[] = {
	{
		.u = 12,
		.v = 8,
		.frames = 6
	},	
	{
		.u = 6,
		.v = 8,
		.frames = 4
	},	
	{
		.u = 0,
		.v = 8,
		.frames = 8
	},
    {0}
};

// gets base animation based on stats (sad, happy, ...)
anim get_base_anim() {
	// TODO
	return idle_happy;
}

// gets moodier/happier animation from base
anim get_variation_anim(anim base, int delta) {
	if(delta == 0) return base;

	if(base == idle_sad) {
		if(delta < 0) return idle_sad;
		if(delta > 0) return idle_happy;
	}

	if(base == idle_happy) {
		if(delta < 0) return idle_sad;
		if(delta > 0) return joyjump;
	}
	
	if(base == joyjump) {
		if(delta < 0) return idle_happy;
		if(delta > 0) return joyjump;
	}

    return base;
}

// current looping animation (base)
static anim current_anim = idle_happy;

// current animation state
static int cur_frame = 0;
static const anim_step* cur_step = NULL;

// animate character
void animate_pet() {
	if(!current_anim) return;
	if(!cur_step) cur_step = current_anim;

	// end of frame?
	if(cur_frame == cur_step->frames) {
		cur_step++;
		if(cur_step->frames == 0) cur_step = &current_anim[0]; // loop
		cur_frame = 0;
	}

	// count frame
	cur_frame++;

	display_cell(
		pet_pos.x, pet_pos.y,
		cur_step->u * ATLAS_CELL_SIZE,
		cur_step->v * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE
	);
}

// set pet animation
void set_pet_anim(anim a) {
	current_anim = a;
	cur_step = current_anim;
	cur_frame = 0;
}

/* input */

// previous button values
static int lastA = 0;
static int lastB = 0;
static int lastC = 0;

/* options */

// game function forward declarations
int base_game_func(uint64_t, uint64_t, int, int, int);
int eat_game_func(uint64_t, uint64_t, int, int, int);
int shower_game_func(uint64_t, uint64_t, int, int, int);
int kiss_game_func(uint64_t, uint64_t, int, int, int);
int play_game_func(uint64_t, uint64_t, int, int, int);
int sleep_game_func(uint64_t, uint64_t, int, int, int);
int bluetooth_game_func(uint64_t, uint64_t, int, int, int);
int stats_game_func(uint64_t, uint64_t, int, int, int);
int options_game_func(uint64_t, uint64_t, int, int, int);

// game function lambda
typedef int (*game_func)(
	uint64_t frame,
	uint64_t rtc_delta,
	int a, int b, int c
);

// menu element
typedef struct {
	const char* name;
	int u, v;
} menu_option;

// struct for game option
typedef struct {
	menu_option menu;
	game_func func;
} game_option;

// table of game options
static game_option game_options[] = {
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
#define NUM_OPTIONS (sizeof(game_options) / sizeof(game_option))

// current game option
static int current_option = 0;

// gets preference on game option
int game_option_preference(game_option* option) {
	// TODO

	if(option->func == kiss_game_func) return 1;
	if(option->func == shower_game_func) return -1;

	return 0;
}

/* gui */

// draw upper option menu
void draw_option_menu(void* menu, size_t stride, int cur, int max) {
	if (!menu || stride < sizeof(menu_option)
	|| cur < 0 || cur >= max)
		return;

	// 4 per row
	int s = (cur / 4) * 4;

	// render options
	for(int i = 0; i < 4; i++) {
		int idx = i + s;
		if(idx > max) break;

        const menu_option *opt =
            (const menu_option *)((const char *)menu + idx * stride);
		int hpos = (idx % 4) * 4 * ATLAS_CELL_SIZE;

		// bracket if selected
		if(idx == cur) {
			display_text(hpos, 0, "[  ]");
		}

		// render icon
		display_cell(
			hpos + ATLAS_CELL_SIZE,
			0, 
			opt->u * ATLAS_CELL_SIZE,
			opt->v * ATLAS_CELL_SIZE, 
			2 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE
		);
	}
}

/* game state */

// current game function
game_func cur_game_func = base_game_func;

// enter game function 
void enter_game_func(game_func func) {
	cur_game_func = func;
}


void exit_game_func(void) {
	cur_game_func = base_game_func;
	
	// reset animation
	set_pet_anim(get_base_anim());
}

// base game function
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

	// update current game option 
	if(a) current_option = (current_option - 1 + NUM_OPTIONS) % NUM_OPTIONS;
	if(c) current_option = (current_option + 1) % NUM_OPTIONS;

	// draw upper game option menu
	draw_option_menu(
		game_options,
		sizeof(game_option),
		current_option,
		NUM_OPTIONS
	);

	// update animation on preference
	int pref = game_option_preference(&game_options[current_option]);
	anim target = get_variation_anim(get_base_anim(), pref);
	if(target != current_anim) set_pet_anim(target);

	// enter option if needed
	if(b) {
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
	if(b) exit_game_func();
	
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

/* game hooks */

// game initialization hook
int game_awake() {
	// reset animation
	set_pet_anim(get_base_anim());
	
	return 0;
}

// game update hook
// frame:     current frame (from wakeup)
// rtc_delta: real time delta in ms 
int game_update(uint64_t frame, uint64_t rtc_delta) {
	// get buttons
	int curA = gpio_get_pin(BUTTON_A_PIN);
	int curB = gpio_get_pin(BUTTON_B_PIN);
	int curC = gpio_get_pin(BUTTON_C_PIN);

	// get button rising edges
	int a = curA && !lastA;
	int b = curB && !lastB;
	int c = curC && !lastC;

	// update last button values
	lastA = curA;
	lastB = curB;
	lastC = curC;

	// see updates now
	int ret = curA || curB || curC;

	// call current function
	ret |= cur_game_func(
		frame, rtc_delta,
		a, b, c
	);

	return ret;
}

// game quit hook
int game_sleep() {
	return 0;
}
