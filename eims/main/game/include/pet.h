#ifndef PET_H
#define PET_H

#include "item.h"
#include "menu.h"

#include <stdint.h>

// furniture set for room
typedef struct {
	const char *name;
	furniture_item *left;
	furniture_item *right;
	furniture_item *bottom;
} furniture_set;

// furniture sets for all rooms
extern furniture_set furniture_living;
extern furniture_set furniture_kitchen;
extern furniture_set furniture_bathroom;
extern furniture_set furniture_bedroom;

// number of furniture sets
#define NUM_FURNITURE_SETS 4

// furniture set array
extern furniture_set *furniture_sets[NUM_FURNITURE_SETS];

// maximum length of pet name including null terminator
#define PET_NAME_SIZE (16 + 1)

// maximum statistic range (percentage basis 0-100)
#define PET_STAT_MAX 100

// statistic precision multiplier to allow slow decay from real-time delta (ms)
#define PET_STAT_MULTI 10000

// personality types defining stat decay rates and thresholds
typedef enum {
	SCRUFFY, // low hygiene, moderately sleepy, hungry
	FUSSY,	 // high hygiene, low hunger
	TIMID,	 // sleepy, higher thresholds
	POLITE,	 // high thresholds overall
	ROWDY,	 // low thresholds overall
	NUM_PERSONALITIES
} pet_personality;

// personality trait thresholds and dividers
typedef struct {
	uint64_t hunger_div;	 // frame divider for hunger decay
	uint64_t dirtiness_div;	 // frame divider for dirtiness decay
	uint64_t sleepiness_div; // frame divider for sleepiness decay

	int hungry_lo; // threshold below which pet is hungry
	int hungry_hi; // threshold below which pet will eat
	int dirty_lo;  // threshold below which pet is dirty
	int dirty_hi;  // threshold below which pet will shower
	int sleepy_lo; // threshold below which pet is sleepy
} pet_personality_traits;

// gets personality traits for a given personality
const pet_personality_traits *get_pet_traits(pet_personality per);

// pet state representation
typedef struct {
	char name[PET_NAME_SIZE];
	pet_personality pers;

	int hunger;		// current hunger     (0 to PET_STAT_MAX * PET_STAT_MULTI)
	int dirtiness;	// current dirtiness  (0 to PET_STAT_MAX * PET_STAT_MULTI)
	int sleepiness; // current sleepiness (0 to PET_STAT_MAX * PET_STAT_MULTI)
} pet;

// global main pet instance
extern pet main_pet;

// updates pet statistics based on elapsed time deltas
void pet_update(pet *p, uint64_t rtc_delta, uint64_t igc_delta);

// checks if pet is hungry
int pet_is_hungry(pet *p);

// checks if pet is willing to eat
int pet_will_eat(pet *p);

// checks if pet is dirty
int pet_is_dirty(pet *p);

// checks if pet is willing to shower
int pet_will_shower(pet *p);

// checks if pet is sleepy
int pet_is_sleepy(pet *p);

// checks if pet is sad (any need unsatisfied)
int pet_is_sad(pet *p);

// evaluates pet reaction for a given menu option
// (-1: dislike, 0: neutral, 1: like)
int pet_game_option_preference(pet *p, game_option *opt);

// gets mood string representation ("felice" or "triste")
const char *get_pet_mood(pet *p);

// gets personality string representation
const char *get_pet_personality(pet_personality pers);

// have pet eating item
// (-1: dislike, 0: neutral, 1: like)
int pet_eat(pet *p, edible_item *food);

// have pet shower with item
// (-1: dislike, 0: neutral, 1: like)
int pet_shower(pet *p, shower_item *shower);

// get reaction to kisses
const char *get_kiss_reaction(pet *p, uint32_t kiss_count);

// quick pet status line
const char *get_pet_status_line(pet *p);

#endif // PET_H
