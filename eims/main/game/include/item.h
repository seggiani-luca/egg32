#ifndef ITEM_H
#define ITEM_H

// general item
typedef struct {
	const char *name; // name of item
	int u, v;         // cell coordinates in sprite atlas
} item;

// edible item
typedef struct {
	item base;
	int replenish; // hunger replenishment out of PET_STAT_MAX
} edible_item;

// number of edible items
#define NUM_EDIBLE_ITEMS 32

// default edible item table
extern edible_item def_edible_items[NUM_EDIBLE_ITEMS];

// shower item
typedef struct {
	item base;
	int replenish; // dirtiness replenishment out of PET_STAT_MAX
} shower_item;

// number of shower items
#define NUM_SHOWER_ITEMS 16

// default shower item table
extern shower_item def_shower_items[NUM_SHOWER_ITEMS];

// furniture item
typedef struct {
	item base;
	int u;
	int v;
	int w;
	int h;
} furniture_item;

// number of furniture items
#define NUM_FURNITURE_ITEMS 11

// default furniture item table
extern furniture_item def_furniture_items[NUM_FURNITURE_ITEMS];

// helper for item name (assuming base item overload)
inline const char *get_item_name(const void *p) {
	return ((const edible_item *)p)->base.name;
}

#endif // ITEM_H
