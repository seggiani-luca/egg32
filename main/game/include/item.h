#ifndef ITEM_H
#define ITEM_H

// general item
typedef struct {
	const char* name; // name of item 
	int u, v;         // cell coordinates in sprite atlas
} item;

// edible item
typedef struct {
	item base;
	int replenish;    // hunger replenishment out of PET_STAT_MAX
} edible_item;

// number of edible items 
#define NUM_EDIBLE_ITEMS 32

// edible item table 
extern edible_item edible_items[NUM_EDIBLE_ITEMS];

// shower item
typedef struct {
	item base;
	int replenish;    // dirtiness replenishment out of PET_STAT_MAX
} shower_item;

// number of shower items 
#define NUM_SHOWER_ITEMS 16

// shower item table 
extern shower_item shower_items[NUM_SHOWER_ITEMS];

#endif
