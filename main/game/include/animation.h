#ifndef ANIMATION_H
#define ANIMATION_H

// single animation step 
typedef struct {
	int u, v;
	int frames; // frames to hold step for
} anim_step;

// animations are frame pointers (contiguos)
typedef const anim_step* anim;

// animation definitions
extern const anim_step idle_sad[];
extern const anim_step idle_happy[];
extern const anim_step joyjump[];

// gets base animation based on stats (sad, happy, ...)
anim get_base_anim();

// gets moodier/happier animation from base
anim get_variation_anim(anim base, int delta);

// gets current looping animation
anim get_current_anim();

// set pet animation
void set_pet_anim(anim a);

// pet walk parameters
#define WALK_CHANCE 5  // chance /100 to start walk each frame
#define WALK_FRAMES 40 // frames to walk for

// start pet walk if needed
void anim_try_walk();

// stop pet walk
void anim_stop_walk();

// animate character
void animate_pet();

#endif
