#include "pet.h"

#include "esp_random.h"

#include <stdio.h>

furniture_set furniture_living = {
	.name = "Salotto",
};
furniture_set furniture_kitchen = {
	.name = "Cucina",
};
furniture_set furniture_bathroom = {
	.name = "Bagno",
};
furniture_set furniture_bedroom = {
	.name = "Camera",
};

furniture_set *furniture_sets[NUM_FURNITURE_SETS] = {
	&furniture_living,
	&furniture_kitchen,
	&furniture_bathroom,
	&furniture_bedroom,
};

pet main_pet;

// personality trait configuration table
static const pet_personality_traits personality_trait_table[] = {
	[SCRUFFY] = {.hunger_div = 14,
				 .dirtiness_div = 12,
				 .sleepiness_div = 8,

				 .hungry_lo = 50,
				 .hungry_hi = 100,
				 .dirty_lo = 85,
				 .dirty_hi = 95,
				 .sleepy_lo = 75},
	[FUSSY] = {.hunger_div = 9,
			   .dirtiness_div = 11,
			   .sleepiness_div = 12,

			   .hungry_lo = 80,
			   .hungry_hi = 90,
			   .dirty_lo = 45,
			   .dirty_hi = 100,
			   .sleepy_lo = 70},
	[TIMID] = {.hunger_div = 8,
			   .dirtiness_div = 11,
			   .sleepiness_div = 12,

			   .hungry_lo = 60,
			   .hungry_hi = 95,
			   .dirty_lo = 60,
			   .dirty_hi = 95,
			   .sleepy_lo = 45},
	[POLITE] = {.hunger_div = 8,
				.dirtiness_div = 9,
				.sleepiness_div = 11,

				.hungry_lo = 65,
				.hungry_hi = 90,
				.dirty_lo = 65,
				.dirty_hi = 95,
				.sleepy_lo = 70},
	[ROWDY] = {.hunger_div = 20,
			   .dirtiness_div = 20,
			   .sleepiness_div = 5,

			   .hungry_lo = 45,
			   .hungry_hi = 90,
			   .dirty_lo = 45,
			   .dirty_hi = 90,
			   .sleepy_lo = 55},
};

// clamps value within [min, max] range
static int clamp(int val, int min, int max) {
	if (val < min)
		return min;
	if (val > max)
		return max;
	return val;
}

const pet_personality_traits *get_pet_traits(pet_personality per) {
	return &personality_trait_table[per];
}

int pet_is_hungry(pet *p) {
	return p->hunger < get_pet_traits(p->pers)->hungry_lo * PET_STAT_MULTI;
}

int pet_will_eat(pet *p) {
	return p->hunger < get_pet_traits(p->pers)->hungry_hi * PET_STAT_MULTI;
}

int pet_is_dirty(pet *p) {
	return p->dirtiness < get_pet_traits(p->pers)->dirty_lo * PET_STAT_MULTI;
}

int pet_will_shower(pet *p) {
	return p->dirtiness < get_pet_traits(p->pers)->dirty_hi * PET_STAT_MULTI;
}

int pet_is_sleepy(pet *p) {
	return p->sleepiness < get_pet_traits(p->pers)->sleepy_lo * PET_STAT_MULTI;
}

int pet_is_sad(pet *p) {
	return pet_is_hungry(p) || pet_is_dirty(p) || pet_is_sleepy(p);
}

int pet_game_option_preference(pet *p, game_option *opt) {
	// eating: happy when hungry, annoyed when already full
	if (opt->func == eat_game_func) {
		if (!pet_will_eat(p))
			return -1;
		if (pet_is_hungry(p))
			return 1;
	}

	// shower: happy when dirty, annoyed when already clean
	if (opt->func == shower_game_func) {
		if (pet_will_shower(p))
			return 1;
		if (!pet_is_dirty(p))
			return -1;
	}

	// sleep: happy when sleepy
	if (opt->func == sleep_game_func) {
		if (pet_is_sleepy(p))
			return 1;
	}

	// always ready for kisses!
	if (opt->func == kiss_game_func) {
		return 1;
	}

	// ready to play only when happy
	if (opt->func == play_game_func && !pet_is_sad(p)) {
		return 1;
	}

	return 0;
}

void pet_update(pet *p, uint64_t rtc_delta, uint64_t igc_delta) {
	const pet_personality_traits *traits = get_pet_traits(p->pers);

	p->hunger -= rtc_delta / traits->hunger_div;
	p->dirtiness -= rtc_delta / traits->dirtiness_div;
	p->sleepiness -= igc_delta / traits->sleepiness_div;

	// recover sleepiness during sleep offtime
	uint64_t off_delta = rtc_delta - igc_delta;
	p->sleepiness += off_delta / traits->sleepiness_div;

	p->hunger = clamp(p->hunger, 0, PET_STAT_MAX * PET_STAT_MULTI);
	p->dirtiness = clamp(p->dirtiness, 0, PET_STAT_MAX * PET_STAT_MULTI);
	p->sleepiness = clamp(p->sleepiness, 0, PET_STAT_MAX * PET_STAT_MULTI);
}

const char *get_pet_mood(pet *p) {
	if (pet_is_sad(p))
		return "triste";
	return "felice";
}

const char *get_pet_personality(pet_personality pers) {
	switch (pers) {
	case SCRUFFY:
		return "trasandato";
	case FUSSY:
		return "schizzinoso";
	case TIMID:
		return "timido";
	case POLITE:
		return "educato";
	case ROWDY:
		return "litigioso";
	default:
		break;
	}

	return "boh";
}

int pet_eat(pet *p, edible_item *food) {
	const pet_personality_traits *traits = get_pet_traits(p->pers);

	if (p->hunger > traits->hungry_hi * PET_STAT_MULTI)
		return -1;
	int happy = p->hunger < traits->hungry_lo * PET_STAT_MULTI;

	p->hunger += food->replenish * PET_STAT_MULTI;
	p->hunger = clamp(p->hunger, 0, PET_STAT_MAX * PET_STAT_MULTI);

	return happy;
}

int pet_shower(pet *p, shower_item *shower) {
	const pet_personality_traits *traits = get_pet_traits(p->pers);

	if (p->dirtiness > traits->dirty_hi * PET_STAT_MULTI)
		return -1;
	int happy = p->dirtiness < traits->dirty_lo * PET_STAT_MULTI;

	p->dirtiness += shower->replenish * PET_STAT_MULTI;
	p->dirtiness = clamp(p->dirtiness, 0, PET_STAT_MAX * PET_STAT_MULTI);

	return happy;
}

// number of normal (progressing) kiss reactions
#define KISS_REACTION_COUNT 5

// number of categories for kiss reactions
#define KISS_CATEGORY_COUNT 5

// number of variations per each kiss category (except normal)
#define KISS_VARIATIONS 3

// kiss reaction categories
typedef enum {
	KISS_FIRST,
	KISS_HUNGRY,
	KISS_DIRTY,
	KISS_SLEEPY,
	KISS_NORMAL
} kiss_category;

// [personality][category][variation]
static const char *kiss_reactions
	[NUM_PERSONALITIES][KISS_CATEGORY_COUNT][KISS_REACTION_COUNT] = {
		[SCRUFFY] = {[KISS_FIRST] = {"Allora?", "Bacini??", "Ciao!", "", ""},
					 [KISS_HUNGRY] = {"Prima la pappa!", "Ho fame...",
									  "Poi si mangia?", "", ""},
					 [KISS_DIRTY] = {"Che puzza...", "Sono sporco!",
									 "Serve la doccia!", "", ""},
					 [KISS_SLEEPY] = {"Sb-adiglio...", "Bacino e nanna?",
									  "Ho sonno...", "", ""},
					 [KISS_NORMAL] = {"Smack!", "Ancora!", "Mwahaha!",
									  "Bacini!!!", "<3 <3 <3"}},
		[FUSSY] = {[KISS_FIRST] = {"Ehm... si'?", "Un bacino?", "Piano, eh!",
								   "", ""},
				   [KISS_HUNGRY] = {"Prima si mangia.", "Ho fame, sai?",
									"Ora mangiare!", "", ""},
				   [KISS_DIRTY] = {"Sono sporco!", "Prima la doccia!",
								   "Cosi' sporchi!", "", ""},
				   [KISS_SLEEPY] = {"Che sonno...", "Con calma...",
									"Domani, magari.", "", ""},
				   [KISS_NORMAL] = {"Uhm...", "Va bene.", "Solo uno.",
									"Ancora..!", "@_@"}},
		[TIMID] = {[KISS_FIRST] = {"...Ciao?", "B-bacini?", "Per me?", "", ""},
				   [KISS_HUNGRY] = {"Posso mangiare?", "Ho un po' fame.",
									"D-dopo la pappa?", "", ""},
				   [KISS_DIRTY] = {"Sono sporco...", "Non guardarmi!",
								   "Voglio doccia...", "", ""},
				   [KISS_SLEEPY] = {"S-sbadiglio...", "Tanto sonno...",
									"P-posso dormire?", "", ""},
				   [KISS_NORMAL] = {"...!", "Ah! >//<", "Ancora...?", "Bacini!",
									"Bacini..."}},
		[POLITE] = {[KISS_FIRST] = {"Buongiorno!", "Che gentile!", "Un bacino?",
									"", ""},
					[KISS_HUNGRY] = {"Posso mangiare?", "Avrei fame.",
									 "Grazie! Mngiamo?", "", ""},
					[KISS_DIRTY] = {"La doccia!", "Sono sporco.",
									"Prima, pulizia!", "", ""},
					[KISS_SLEEPY] = {"Voglio riposare.", "Che sonno...",
									 "A domani!", "", ""},
					[KISS_NORMAL] = {"Grazie!", "Ricambio!", "Che piacere!",
									 "Volentieri!", "Ancora!"}},
		[ROWDY] = {
			[KISS_FIRST] = {"OH!", "BACINI?!", "SI PARTE!", "", ""},
			[KISS_HUNGRY] = {"CIBO! SUBITO!", "HO FAME!", "PRIMA LA PAPPA!", "",
							 ""},
			[KISS_DIRTY] = {"ACQUA! SAPONE!", "CHE PUZZA!", "DOCCIA TIME!", "",
							""},
			[KISS_SLEEPY] = {"CROLLO!", "NANNA!", "CINQUE MINUTI...", "", ""},
			[KISS_NORMAL] = {"YEAH!", "ANCORA!", "GODO!", "DAJE!", "UEE!!!"}}};

const char *get_kiss_reaction(pet *p, uint32_t kiss_count) {
	kiss_category category;

	if (kiss_count == 0)
		category = KISS_FIRST;
	else if (pet_is_sleepy(p))
		category = KISS_SLEEPY;
	else if (pet_is_hungry(p))
		category = KISS_HUNGRY;
	else if (pet_is_dirty(p))
		category = KISS_DIRTY;
	else
		category = KISS_NORMAL;

	uint32_t variation;

	if (category == KISS_NORMAL) {
		// five progression levels, each lasting three kisses
		variation = ((kiss_count - 1) / 3) % KISS_REACTION_COUNT;
	} else {
		// three variations for each unmet need
		variation = esp_random() % KISS_VARIATIONS;
	}

	return kiss_reactions[p->pers][category][variation];
}

const char *get_pet_status_line(pet *p) {
	if (pet_is_sleepy(p))
		return "Voglio dormire...";
	if (pet_is_hungry(p))
		return "Ho fame!";
	if (pet_is_dirty(p))
		return "Che puzza!";
	return "Tutto bene :)";
}
