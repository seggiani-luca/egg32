#ifndef PET_H
#define PET_H

#include "menu.h"

// vertical resolution with 128 px
#define PET_NAME_SIZE (16 + 1)

// maximum statistic range, defaults to 100
#define PET_STAT_MAX 100

// maximum statistic multiplier. the idea is:
// rtc_delta is in real ms, to allow for slower stat decay,
// make the actual stat values bigger
#define PET_STAT_MULTI 100

// personality types (the define things such as hunger threshold, ...)
typedef enum {
	SCRUFFY, // low hygene, moderately sleepy, hungry 
	FUSSY,   // high hygene, low hunger
	TIMID,   // sleepy, higher thresholds
	POLITE,  // high thresholds overall
	ROWDY, // low thresholds overall
} pet_personality;

// actual personality traits
typedef struct {
	uint64_t hunger_div;     // frame divider for hunger
	uint64_t dirtiness_div;  // dirtiness divider for hunger
	uint64_t sleepiness_div; // sleepiness divider for hunger

	int hungry_lo; // > out of PET_STAT_MAX, is hungry?
	int hungry_hi; // < out of PET_STAT_MAX, will eat?
	int dirty_lo;  // > out of PET_STAT_MAX, is dirty?
	int dirty_hi;  // < out of PET_STAT_MAX, will shower?
	int sleepy_lo; // > out of PET_STAT_MAX, is sleepy?
} pet_personality_traits;

// get personality traits from personality
const pet_personality_traits* get_pet_traits(pet_personality per);

// pet statistics
typedef struct {
	char name[PET_NAME_SIZE];
	pet_personality pers;

	int hunger;     // out of PET_STAT_MAX
	int dirtiness;  // out of PET_STAT_MAX
	int sleepiness; // out of PET_STAT_MAX
} pet;

// main pet instance
extern pet main_pet;

// initialize pet statistics 
void pet_init(pet* p);

// update pet statistics
void pet_update(pet* p, uint64_t rtc_delta);

// pet accessors
int pet_is_hungry(pet* p);
int pet_will_eat(pet* p);
int pet_is_dirty(pet* p);
int pet_will_shower(pet* p);
int pet_is_sleepy(pet* p);

// is pet sad?
int pet_is_sad(pet* p);

// is pet sad?
int pet_game_option_preference(pet* p, game_option* opt);

// get pet mood string
const char* get_pet_mood(pet* p);

// get pet personality string
const char* get_pet_personality(pet* p);

#endif
