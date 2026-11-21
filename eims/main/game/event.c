#include "event.h"
#include "animation.h"
#include "include/display.h"
#include "item.h"
#include "minigame.h"
#include "pet.h"
#include "serial.h"
#include "state.h"
#include "story.h"

#include "esp_random.h"
#include "esp_system.h"

#include <string.h>

/* stories */

// the story of the current event
story cur_story;

// appends a word to a story
static void append_word(story *st, int *page, int *line,
						int *pos, const char *word, int len) {
	// should space be added?
	int space = *pos > 0 ? 1 : 0;

	// word doesn't fit: move to next line
	if (*pos + space + len > LINE_SIZE - 1) {
		*pos = 0;
		(*line)++;
	}

	// next page
	int max_lines = (st->pages[*page].mode == BIG_CHARACTER) ? 1 : 3;
	if (*line == max_lines) {
		*line = 0;
		(*page)++;

		st->pages[*page].mode = st->pages[*page - 1].mode;
		st->pages[*page].animation = st->pages[*page - 1].animation;
	}

	if (*page >= MAX_PAGES)
		// buffer overflow
		return;

	// insert separator between words
	if (*pos > 0)
		st->pages[*page].lines[*line][(*pos)++] = ' ';

	// copy word
	memcpy(&st->pages[*page].lines[*line][*pos], word, len);
	*pos += len;
}

// appends a string to a story
static void append_text(story *st, int *page, int *line,
						int *pos, const char *text) {
	while (*text) {
		// skip whitespace
		while (*text == ' ' || *text == '\n' ||
			   *text == '\t' || *text == '\r')
			text++;

		if (!*text)
			break;

		const char *word = text;
		int len = 0;

		// find end of word
		while (text[len] && text[len] != ' ' &&
			   text[len] != '\n' && text[len] != '\t' &&
			   text[len] != '\r')
			len++;

		append_word(st, page, line, pos, word, len);
		text += len;

		if (*page >= MAX_PAGES)
			return;
	}
}

// number of variations
#define GREET_VARIATIONS    5
#define SENDOFF_VARIATIONS  5
#define CRUTCH_WORDS        5

// greetings
static const char *greet_variations[NUM_PERSONALITIES][GREET_VARIATIONS] = {
	[SCRUFFY] = {
		"Oh, eccoti!",
		"Ehi, ciao!",
		"Bella li'!",
		"Come butta?",
		"Ci si vede!"
	},
	[FUSSY] = {
		"Buongiorno!",
		"Oh, salve!",
		"Che piacere!",
		"Ben trovato!",
		"Come stai?"
	},
	[TIMID] = {
		"Oh, ciao...",
		"E-ehi!",
		"Ciao...",
		"Oh, sei tu.",
		"Come va...?"
	},
	[POLITE] = {
		"Buongiorno!",
		"Ciao, come stai?",
		"Buonasera!",
		"Come procede?",
		"Bello vederti!"
	},
	[ROWDY] = {
		"OOOOH, ECCOTI!",
		"EHI, TU!",
		"COME VA?!",
		"FINALMENTE!",
		"MA CIAOOO!"
	}
};

// sendoffs
static const char *sendoff_variations[NUM_PERSONALITIES][SENDOFF_VARIATIONS] = {
	[SCRUFFY] = {
		"Ci si becca!",
		"Alla prossima!",
		"Bella!",
		"Ci vediamo!",
		"Stammi bene."
	},
	[FUSSY] = {
		"Alla prossima!",
		"Abbi cura di te.",
		"Buona partita!",
		"Buon gioco!",
		"Arrivederci!"
	},
	[TIMID] = {
		"C-ciao...",
		"A presto...",
		"Ci vediamo...",
		"Beh, io vado...",
		"Stammi bene..."
	},
	[POLITE] = {
		"Arrivederci!",
		"A presto!",
		"Buona giornata!",
		"Abbi cura di te.",
		"Arrivederci."
	},
	[ROWDY] = {
		"CIAOOOO!",
		"CI SI BECCA!",
		"ALLA PROSSIMA!",
		"NON FARE TARDI!",
		"SPACCA TUTTO!"
	}
};

// crutch words
static const char *crutch_words[NUM_PERSONALITIES][CRUTCH_WORDS] = {
	[SCRUFFY] = {
		"cioe'",
		"fra",
		"tipo",
		"boh",
		"capito?"
	},
	[FUSSY] = {
		"effettivamente",
		"naturalmente",
		"perbacco",
		"d'altronde",
		"certamente"
	},
	[TIMID] = {
		"ehm",
		"cioe' ...",
		"forse",
		"non so",
		"diciamo"
	},
	[POLITE] = {
		"insomma",
		"certamente",
		"diciamo",
		"in effetti",
		"per cosi' dire"
	},
	[ROWDY] = {
		"OH",
		"DAI",
		"ASSURDO",
		"GRANDE",
		"SPETTACOLO"
	}
};

// 0: greet
static void hook_greet(story *st, int *page, int *line, int *pos) {
	int variation = esp_random() % GREET_VARIATIONS;
	const char *text = greet_variations[main_pet.pers][variation];
	append_text(st, page, line, pos, text);
}

// 1: crutch word
static void hook_crutch_word(story *st, int *page, int *line, int *pos) {
	int variation = esp_random() % CRUTCH_WORDS;
	const char *text = crutch_words[main_pet.pers][variation];
	append_text(st, page, line, pos, text);
}

// 2: sendoff
static void hook_sendoff(story *st, int *page, int *line, int *pos) {
	int variation = esp_random() % SENDOFF_VARIATIONS;
	const char *text = sendoff_variations[main_pet.pers][variation];
	append_text(st, page, line, pos, text);
}

// 14: found edible item
static void hook_edible(story *st, int *page, int *line, int *pos) {
	int c = esp_random() % NUM_EDIBLE_ITEMS;
	st->unlocked.edible = def_edible_items[c];
	st->unlocked_type = ITEM_EDIBLE;

	serial_write_edible_item(cur_story.unlocked.edible);
}

// 15: found shower item
static void hook_shower(story *st, int *page, int *line, int *pos) {
	int c = esp_random() % NUM_SHOWER_ITEMS;
	st->unlocked.shower = def_shower_items[c];
	st->unlocked_type = ITEM_SHOWER;

	serial_write_shower_item(cur_story.unlocked.shower);
}

// 16: found furniture item
static void hook_furniture(story *st, int *page, int *line, int *pos) {
	int c = esp_random() % NUM_FURNITURE_ITEMS;
	st->unlocked.furn = def_furniture_items[c];
	st->unlocked_type = ITEM_FURNITURE;

	serial_write_furniture_item(cur_story.unlocked.furn);
}

// 4: won item name
static void hook_won_item_name(story *st, int *page, int *line, int *pos) {
	if (st->unlocked_type == ITEM_NONE) {
		return;
	}

	append_word(st, page, line, pos, "[", 1);
	append_text(st, page, line, pos, get_item_name(&st->unlocked));
	append_word(st, page, line, pos, "]", 1);
}

// 5: status
static void hook_status(story *st, int *page, int *line, int *pos) {
	append_text(st, page, line, pos, "Statistiche:");
	append_text(st, page, line, pos, get_pet_status_line(&main_pet));
}

// 6: big page
static void hook_big_page(story *st, int *page, int *line, int *pos) {
	(*page)++;
	if (*page >= MAX_PAGES)
		return;

	*line = 0;
	*pos = 0;
	st->pages[*page].mode = BIG_CHARACTER;
}

// 7: small page
static void hook_small_page(story *st, int *page, int *line, int *pos) {
	(*page)++;
	if (*page >= MAX_PAGES)
		return;

	*line = 0;
	*pos = 0;
	st->pages[*page].mode = SMALL_CHARACTER;
}

// 8: joyjump
static void hook_joyjump(story *st, int *page, int *line, int *pos) {
	st->pages[*page].animation = joyjump;
}

// 9: happy
static void hook_happy(story *st, int *page, int *line, int *pos) {
	st->pages[*page].animation = idle_happy;
}

// 10: sad
static void hook_sad(story *st, int *page, int *line, int *pos) {
	st->pages[*page].animation = idle_sad;
}

// 11: sleep
static void hook_sleep(story *st, int *page, int *line, int *pos) {
	st->pages[*page].animation = asleep;
}

// 11: apostrophe
static void hook_apos(story *st, int *page, int *line, int *pos) {
	append_word(st, page, line, pos, "'", 1);
}

// 12: own name
static void hook_name(story *st, int *page, int *line, int *pos) {
	append_text(st, page, line, pos, main_pet.name);
}

// 17: unlock game
static void hook_unlock_game_0(story *st, int *page, int *line, int *pos) {
	serial_unlock_minigame(CATCH_FRUIT_TAG);
}

// typedef for story callable hook
typedef void (*story_hook)(story *st, int *page, int *line,
						   int *pos);

// keyword hooks
static story_hook story_hooks[] = {
	hook_greet,          // 0: greet
	hook_crutch_word,    // 1: crutch word
	hook_sendoff,        // 2: sendoff
	NULL,                // 3: missing
	hook_won_item_name,  // 4: won item name
	hook_status,         // 5: status
	hook_big_page,       // 6: new big page
	hook_small_page,     // 7: new small page
	hook_joyjump,        // 8: joyjump animation
	hook_happy,          // 9: happy animation
	hook_sad,            // 10: sad animation
	hook_sleep,          // 11: sleep animation
	hook_apos,           // 12: apostrophe
	hook_name,           // 13: own name
	hook_edible,         // 14: found edible item
	hook_shower,         // 15: found shower item
	hook_furniture,      // 16: found furniture item
	
	hook_unlock_game_0,  // 17: unlock game 0
};
#define STORY_HOOK_COUNT (sizeof(story_hooks) / sizeof(story_hooks[0]))

// parses a story
void parse_story(char *buf, story *st) {
	int page = 0;
	int line = 0;
	int pos = 0;

	// start with big character
	memset(st, 0, sizeof(*st));
	cur_story.pages[0].mode = BIG_CHARACTER;
	cur_story.pages[0].animation = idle_happy;

	while (*buf) {
		// skip whitespace
		if (*buf == ' ' || *buf == '\n' ||
			*buf == '\t' || *buf == '\r') {
			buf++;
			continue;
		}

		// is keyword?
		if (*buf == '@' && *(buf + 1)) {
			// keyword reference
			char *end;
			int id = strtol(buf + 1, &end, 10);

			if (end == buf + 1)
				// invalid keyword
				return;

			if (id >= 0 && id < STORY_HOOK_COUNT && story_hooks[id]) {
				story_hooks[id](st, &page, &line, &pos);
			}

			buf = end;
			continue;
		}

		char *word = buf;
		int len = 0;

		// get word length
		while (buf[len] && buf[len] != ' ' &&
			   buf[len] != '\n' && buf[len] != '\t' &&
			   buf[len] != '\r') {
			len++;
		}
		buf += len;

		append_word(st, &page, &line, &pos, word, len);

		if (page >= MAX_PAGES)
			// buffer overflow
			return;
	}

	st->num_pages = page + (line > 0 || pos > 0);
}

/* events */

extern int event_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in);

void get_first_event(void) {
	// set story
	parse_story(first_story, &cur_story);

	// do event
	enter_game_func(event_game_func);
}

void get_small_event(void) {
	char *story = NULL;

	// choose story
	int r = esp_random() % 3;
	if (r == 0) {
		// blurb story
		int c = esp_random() % NUM_BLURB_STORIES;
		story = blurb_stories[c];
	}
	if (r == 1) {
		// status recap
		int c = esp_random() % NUM_STAT_STORIES;
		story = stat_stories[c];
	}
	if (r == 2) {
		// found something
		int c = esp_random() % NUM_ITEM_STORIES;
		story = item_stories[c];
	}

	// set story
	parse_story(story, &cur_story);

	// do event
	enter_game_func(event_game_func);
}

void get_big_event(void) {
	// set story

	// do event
	enter_game_func(event_game_func);
}

/* states */

int event_game_func(uint64_t frame, uint64_t rtc_delta, const game_input *in) {
	static int current_page = 0;

	if (in->a || in->b || in->c) {
		current_page++;

		anim_stop_walk();
		anim target = cur_story.pages[current_page].animation;
		if (target && target != get_current_anim()) {
			set_pet_anim(target);
		}

		// event finished
		if (current_page == cur_story.num_pages) {
			current_page = 0;
			anim_stop_walk();
			exit_game_func();
			return 1;
		}
	}

	// display page
	story_page *pag = &cur_story.pages[current_page];
	switch (pag->mode) {
		case SMALL_CHARACTER: {
			// animate pet
			anim_try_walk();
			animate_chibi_pet(frame);

			// display text
			display_text(0, 0,  pag->lines[0]);
			display_text(0, 16, pag->lines[1]);
			display_text(0, 32, pag->lines[2]);

			break;
		}
		case BIG_CHARACTER: {
			// animate pet
			anim_try_walk();
			animate_pet(frame);

			// display text
			display_text(0, 0, pag->lines[0]);

			break;
		}
	}

	return 1;
}
