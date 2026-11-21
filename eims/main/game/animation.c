#include "animation.h"
#include "include/display.h"
#include "pet.h"

#include "esp_random.h"

#include <math.h>
#include <stddef.h>

// pet screen position (in pixels)
static struct {
	int x, y;
} pet_pos = {.x = 5 * ATLAS_CELL_SIZE, .y = 2 * ATLAS_CELL_SIZE};

const anim_step idle_sad[] = {
	{.u = 18, .v = 8, .frames = 10},
	{.u = 24, .v = 8, .frames = 10},
	{0}
};

const anim_step idle_happy[] = {
	{.u = 0, .v = 8, .frames = 12},
	{.u = 6, .v = 8, .frames = 8},
	{0}
};

const anim_step joyjump[] = {
	{.u = 12, .v = 8, .frames = 6},
	{.u = 6,  .v = 8, .frames = 4},
	{.u = 0,  .v = 8, .frames = 8},
	{0}
};

const anim_step walk[] = {
	{.u = 0, .v = 14, .frames = 4},
	{.u = 6, .v = 14, .frames = 4},
	{0}
};

const anim_step asleep[] = {
	{.u = 6, .v = 8, .frames = 8},
	{0}
};

const anim_step watch_left[] = {
	{.u = 12, .v = 14, .frames = 8},
	{0}
};

const anim_step watch_right[] = {
	{.u = 18, .v = 14, .frames = 8},
	{0}
};

// current looping animation sequence
static anim current_anim = idle_happy;

// animation frame playback state
static int cur_frame = 0;
static const anim_step *cur_step = NULL;

// walking state
static int pet_walk_frames = 0;
static int pet_walk_dir = 0;

anim get_base_anim(void) {
	if (pet_is_sad(&main_pet)) {
		return idle_sad;
	}
	return idle_happy;
}

anim get_variation_anim(anim base, int delta) {
	if (delta == 0) return base;

	if (base == idle_sad) {
		if (delta < 0) return idle_sad;
		if (delta > 0) return idle_happy;
	}

	if (base == idle_happy) {
		if (delta < 0) return idle_sad;
		if (delta > 0) return joyjump;
	}

	if (base == joyjump) {
		if (delta < 0) return idle_happy;
		if (delta > 0) return joyjump;
	}

	return base;
}

anim get_current_anim(void) {
	return current_anim;
}

void set_pet_anim(anim a) {
	current_anim = a;
	cur_step = current_anim;
	cur_frame = 0;
}

void anim_try_walk(void) {
	if (pet_walk_frames > 0) return;

	int r = (int)(esp_random() % 100);
	if (r >= WALK_CHANCE) return;

	// set walk animation
	set_pet_anim(walk);

	// start walk
	pet_walk_frames = WALK_FRAMES;

	// always towards center, if in center random
	if (pet_pos.x < 40) {
		pet_walk_dir = 1;
	} else if (pet_pos.x > 40) {
		pet_walk_dir = -1;
	} else {
		pet_walk_dir = (int)(esp_random() & 1) * 2 - 1;
	}
}

int anim_walk_home(void) {
	if (pet_pos.x != 5 * ATLAS_CELL_SIZE) {
		if (current_anim != walk) {
			set_pet_anim(walk);
		}

		pet_walk_frames = 200;
		if (pet_pos.x < 5 * ATLAS_CELL_SIZE) {
			pet_walk_dir = 1;
		} else if (pet_pos.x > 5 * ATLAS_CELL_SIZE) {
			pet_walk_dir = -1;
		}

		return 0;
	} else {
		pet_walk_frames = 0;
		return 1;
	}
}

void anim_stop_walk(void) {
	pet_walk_frames = 0;
}

int anim_is_walking(void) {
	return pet_walk_frames;
}

// particle frame time
static int particle_time = 0;
static int particle_u, particle_v;

// particle positions
static int particle_xs[PARTICLE_NUMBER];
static int particle_ys[PARTICLE_NUMBER];

void anim_particles(int u, int v) {
	particle_u = u;
	particle_v = v;
	particle_time = PARTICLE_FRAMES;

	for (int i = 0; i < PARTICLE_NUMBER; i++) {
		int offset = (esp_random() % 3) + 2;
		int dir = (esp_random() & 1) ? 1 : -1;

		particle_xs[i] = pet_pos.x + dir * offset * ATLAS_CELL_SIZE + 2 * ATLAS_CELL_SIZE;
		particle_ys[i] = pet_pos.y + (esp_random() % 4) * ATLAS_CELL_SIZE;
	}
}

void animate_chibi_pet(uint64_t frame) {
	if (pet_walk_frames > 0) {
		if (frame % 2 == 0) {
			pet_pos.x += pet_walk_dir;
		}
		pet_walk_frames--;

		int step = ((pet_pos.x / 2) % 2) * 2;
		display_cell(
			pet_pos.x, 6 * ATLAS_CELL_SIZE,
			(24 + step) * ATLAS_CELL_SIZE, 16 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
		);
	} else {
		display_cell(
			pet_pos.x, 6 * ATLAS_CELL_SIZE,
			24 * ATLAS_CELL_SIZE, 14 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
		);
	}
}

void animate_pet(uint64_t frame) {
	if (!current_anim) return;
	if (!cur_step) cur_step = current_anim;

	// process walking movement
	if (pet_walk_frames > 0) {
		if (cur_frame % 2 == 0) {
			pet_pos.x += pet_walk_dir;
		}
		pet_walk_frames--;

		if (pet_walk_frames == 0) {
			set_pet_anim(get_base_anim());
		}
	}

	// advance animation step when duration reached
	if (cur_frame >= cur_step->frames) {
		cur_step++;
		if (cur_step->frames == 0) {
			cur_step = &current_anim[0]; // loop back to first frame
		}
		cur_frame = 0;
	}

	cur_frame++;

	// draw 6x6 atlas cell sprite (48x48 pixels)
	display_cell(
		pet_pos.x, pet_pos.y,
		cur_step->u * ATLAS_CELL_SIZE, cur_step->v * ATLAS_CELL_SIZE,
		6 * ATLAS_CELL_SIZE, 6 * ATLAS_CELL_SIZE
	);

	// process particles
	if (particle_time > 0) {
		particle_time--;

		for (int i = 0; i < PARTICLE_NUMBER; i++) {
			int dx = (int)(PARTICLE_WIGGLE_AMPLITUDE *
						   sinf(2.0f * M_PI * frame / PARTICLE_WIGGLE_PERIOD + i));

			display_cell(
				particle_xs[i] + dx, particle_ys[i],
				particle_u * ATLAS_CELL_SIZE, particle_v * ATLAS_CELL_SIZE,
				2 * ATLAS_CELL_SIZE, 2 * ATLAS_CELL_SIZE
			);
		}
	}
}
