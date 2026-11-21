#ifndef ANIMATION_H
#define ANIMATION_H

#include <stdint.h>

// single animation step
typedef struct {
	int u, v;   // cell coordinates in atlas
	int frames; // frames to hold step for (0 terminates sequence)
} anim_step;

// animation sequence pointer (terminated by step with frames == 0)
typedef const anim_step *anim;

// built-in animation sequences
extern const anim_step idle_sad[];
extern const anim_step idle_happy[];
extern const anim_step joyjump[];
extern const anim_step walk[];
extern const anim_step asleep[];
extern const anim_step watch_left[];
extern const anim_step watch_right[];

// gets base idle animation based on pet mood
anim get_base_anim(void);

// gets emotional variation animation from base
anim get_variation_anim(anim base, int delta);

// gets currently playing animation
anim get_current_anim(void);

// sets active pet animation
void set_pet_anim(anim a);

// walking parameters
#define WALK_CHANCE 5  // chance out of 100 to start walk each frame
#define WALK_FRAMES 40 // duration of walk in frames

// starts pet walk if random chance hits
void anim_try_walk(void);

// stops pet walk immediately
void anim_stop_walk(void);

// get pet to walk to center, returns when done
int anim_walk_home(void);

// is pet walking?
int anim_is_walking(void);

// particle parameters
#define PARTICLE_FRAMES           15   // duration of particles in frames
#define PARTICLE_NUMBER           3    // number of particles to spawn
#define PARTICLE_WIGGLE_AMPLITUDE 3.0f // amplitude of horizontal wiggle
#define PARTICLE_WIGGLE_PERIOD    12.0f// period of horizontal wiggle

// spawn particles
void anim_particles(int u, int v);

// renders chibi pet sprite
void animate_chibi_pet(uint64_t frame);

// updates animation timer and renders pet sprite
void animate_pet(uint64_t frame);

#endif // ANIMATION_H
