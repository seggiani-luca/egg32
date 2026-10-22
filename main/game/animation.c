#include "include/animation.h"
#include "include/pet.h"
#include "include/display.h"
#include "esp_random.h"
#include <stddef.h>

// pet position
static struct {
	int x, y;
} pet_pos = {
	.x = 40,
	.y = 16
};

const anim_step idle_sad[] = {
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

const anim_step idle_happy[] = {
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

const anim_step joyjump[] = {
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

anim get_base_anim(void) {
	if(pet_is_sad(&main_pet)) return idle_sad;
	return idle_happy;
}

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

anim get_current_anim(void) {
	return current_anim;
}

void set_pet_anim(anim a) {
	current_anim = a;
	cur_step = current_anim;
	cur_frame = 0;
}

// is pet walking?
static int pet_walk_frames = 0;

// which direction?
static int pet_walk_dir = 0;

void anim_try_walk(void) {
	if(pet_walk_frames > 0) return;

	int r = esp_random() % 100;
	if(r >= WALK_CHANCE) return;

	// set animation
	set_pet_anim(joyjump);

	// start walk
	pet_walk_frames = WALK_FRAMES;
	if (pet_pos.x < 40) pet_walk_dir = 1;
	else if (pet_pos.x > 40) pet_walk_dir = -1;
	else (pet_walk_dir) = esp_random() % 3 - 1;
}

void anim_stop_walk() {
	pet_walk_frames = 0;
}

void animate_pet(void) {
	if(!current_anim) return;
	if(!cur_step) cur_step = current_anim;

	// walking?
	if(pet_walk_frames > 0) {
		if(cur_frame % 2 == 0) pet_pos.x += pet_walk_dir;
		pet_walk_frames--;

		if(pet_walk_frames == 0) set_pet_anim(get_base_anim());
	}

	// end of frame?
	if(cur_frame == cur_step->frames) {
		cur_step++;
		if(cur_step->frames == 0) cur_step = &current_anim[0]; // loop
		cur_frame = 0;
	}

	// count frame
	cur_frame++;

	// display animation step 
	display_cell(
		pet_pos.x, pet_pos.y,
		cur_step->u * ATLAS_CELL_SIZE,
		cur_step->v * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE
	);
}
