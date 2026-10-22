#include "include/pet.h"
#include <stdio.h>

pet main_pet;

// table of personality traits
const static pet_personality_traits personality_trait_table[] = {
	[SCRUFFY] = {
		.hunger_div = 14,
		.dirtiness_div = 12,
		.sleepiness_div = 8,

		.hungry_lo = 50,
		.hungry_hi = 100,
		.dirty_lo = 85,
		.dirty_hi = 95,
		.sleepy_lo = 75
	},
	[FUSSY] = {
		.hunger_div = 9,
		.dirtiness_div = 11,
		.sleepiness_div = 12,

		.hungry_lo = 80,
		.hungry_hi = 90,
		.dirty_lo = 45,
		.dirty_hi = 100,
		.sleepy_lo = 70
	},
	[TIMID] = {
		.hunger_div = 8,
		.dirtiness_div = 11,
		.sleepiness_div = 12,

		.hungry_lo = 60,
		.hungry_hi = 95,
		.dirty_lo = 60,
		.dirty_hi = 95,
		.sleepy_lo = 45
	},
	[POLITE] = {
		.hunger_div = 8,
		.dirtiness_div = 9,
		.sleepiness_div = 11,

		.hungry_lo = 65,
		.hungry_hi = 90,
		.dirty_lo = 65,
		.dirty_hi = 95,
		.sleepy_lo = 70
	},
	[ROWDY] = {
		.hunger_div = 20,
		.dirtiness_div = 20,
		.sleepiness_div = 5,

		.hungry_lo = 45,
		.hungry_hi = 90,
		.dirty_lo = 45,
		.dirty_hi = 90,
		.sleepy_lo = 55
	},
};

const pet_personality_traits* get_pet_traits(pet_personality per) {
	return &personality_trait_table[per];
}

int pet_is_hungry(pet* p) {
    return p->hunger < get_pet_traits(p->pers)->hungry_lo * PET_STAT_MULTI;
}

int pet_will_eat(pet* p) {
    return p->hunger < get_pet_traits(p->pers)->hungry_hi * PET_STAT_MULTI;
}

int pet_is_dirty(pet* p) {
    return p->dirtiness < get_pet_traits(p->pers)->dirty_lo * PET_STAT_MULTI;
}

int pet_will_shower(pet* p) {
    return p->dirtiness < get_pet_traits(p->pers)->dirty_hi * PET_STAT_MULTI;
}

int pet_is_sleepy(pet* p) {
    return p->sleepiness < get_pet_traits(p->pers)->sleepy_lo * PET_STAT_MULTI;
}

int pet_is_sad(pet* p) {
	return pet_is_hungry(p) || pet_is_dirty(p) || pet_is_sleepy(p);
}

int pet_game_option_preference(pet* p, game_option* opt) {
	// if eating, happy on hungry, sad on not hungry
	if (opt->func == eat_game_func) {
		if (!pet_will_eat(p)) return -1;
		if (pet_is_hungry(p)) return 1;
	}

	// if shower, happy on dirty, sad on not dirty
	if (opt->func == shower_game_func) {
		if (pet_will_shower(p)) return 1;
		if (!pet_is_dirty(p)) return -1;
	}

	// if shower, happy on sleepy 
	if (opt->func == sleep_game_func) {
		if (pet_is_sleepy(p)) return 1;
	}

	// always ready for kisses!
	if(opt->func == kiss_game_func) {
		return 1;
	}

	// ready to play only if happy
	if(opt->func == play_game_func && !pet_is_sad(p)) {
		return 1;
	}

	// no preference
	return 0;
}

void pet_init(pet* p) {
	// TODO: temporary, store to persistent storage
	snprintf(p->name, sizeof(p->name), "Luca");
	p->pers = TIMID;
	
	const pet_personality_traits* traits = get_pet_traits(p->pers);

	p->hunger     = traits->hungry_hi * PET_STAT_MULTI;
	p->dirtiness  = traits->dirty_hi * PET_STAT_MULTI;
	p->sleepiness = PET_STAT_MAX * PET_STAT_MULTI; 
}

// clamp value between min and max
int clamp(int val, int min, int max) {
	if(val < min) return min;
	if(val > max) return max;

	return val;
}

void pet_update(pet* p, uint64_t rtc_delta) {
	const pet_personality_traits* traits = get_pet_traits(p->pers);

	p->hunger     -= rtc_delta / traits->hunger_div; 
	p->dirtiness  -= rtc_delta / traits->dirtiness_div;
	p->sleepiness -= rtc_delta / traits->sleepiness_div;

	p->hunger = clamp(p->hunger, 0, PET_STAT_MAX * PET_STAT_MULTI);
	p->dirtiness = clamp(p->dirtiness, 0, PET_STAT_MAX * PET_STAT_MULTI);
	p->sleepiness = clamp(p->sleepiness, 0, PET_STAT_MAX * PET_STAT_MULTI);
}

const char* get_pet_mood(pet* p) {
	if(pet_is_sad(p)) return "triste";
	return "felice";
}

const char* get_pet_personality(pet* p) {
	switch(p->pers) {
		case SCRUFFY: return "trasandato";
		case FUSSY: return "schizzinoso";
		case TIMID: return "timido";
		case POLITE: return "educato";
		case ROWDY: return "litigioso";
	}

	return "boh";
}
