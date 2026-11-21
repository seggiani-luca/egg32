#ifndef EVENT_H
#define EVENT_H

#include "animation.h"
#include "item.h"

// time threshold before small event is triggered
// (1 hour)
#define SMALL_EVENT_THRESH (60 * 60 * 1000LL)

// time threshold before big event is triggered
// (6 hours)
#define BIG_EVENT_THRESH   (6 * 60 * 60 * 1000LL)

// the character first greets the player
void get_first_event(void);

// gets a small event:
// - chance of finding some item
// - otherwise a recap of status
// - or a little blurb
void get_small_event(void);

// gets a big event:
// 1. dream / story sequence
// 2. game or special item found
void get_big_event(void);

/* stories */

// max lines per story page
#define MAX_LINES 3

// story page line size (16 + null terminator)
#define LINE_SIZE 17

// enum for page modes
typedef enum {
	SMALL_CHARACTER,
	BIG_CHARACTER
} page_mode;

// single page (base component of a story)
typedef struct {
	char lines[MAX_LINES][LINE_SIZE];
	page_mode mode;
	anim animation;
} story_page;

// max pages per story
#define MAX_PAGES 128

// enum for item types
typedef enum {
	ITEM_NONE,
	ITEM_EDIBLE,
	ITEM_SHOWER,
	ITEM_FURNITURE
} item_type;

// story
typedef struct {
	story_page pages[MAX_PAGES];
	int num_pages;

	// unlocked item
	item_type unlocked_type;
	union {
		edible_item edible;
		shower_item shower;
		furniture_item furn;
	} unlocked;
} story;

#endif // EVENT_H
