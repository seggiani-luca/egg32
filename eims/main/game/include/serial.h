#ifndef SERIAL_H
#define SERIAL_H

#include "pet.h"

/* NVS handling */

// initializes NVS non-volatile storage
void serial_init(void);

/* pet serialization */

// checks if valid pet data exists in storage
int serial_pet_defined(void);

// erases pet data from storage
void serial_reset_pet(void);

// loads pet data from storage
void serial_read_pet(pet *p);

// saves pet data to storage
void serial_write_pet(pet *p);

/* furniture serialization */

// loads furniture data from storage
void serial_read_furniture(void);

// saves furniture data to storage
void serial_write_furniture(void);

/* hiscore serialization */

// loads minigame high score from storage
int serial_read_hiscore(const char *game);

// saves minigame high score to storage
void serial_write_hiscore(const char *game, int val);

/* minigame unlock serialization */

// checks if minigame is unlocked in storage
int serial_read_minigame_unlocked(const char *game);

// saves minigame unlock status to storage
void serial_write_minigame_unlocked(const char *game, int unlocked);

// unlocks a minigame in storage
void serial_unlock_minigame(const char *game);

/* item serialization */

// read list of all edible items
edible_item* serial_read_edible_items(int* num);

// add one edible item to list
int serial_write_edible_item(edible_item itm);

// read list of all shower items
shower_item* serial_read_shower_items(int* num);

// add one shower item to list
int serial_write_shower_item(shower_item itm);

// read list of all furniture items
furniture_item* serial_read_furniture_items(int* num);

// add one furniture item to list
int serial_write_furniture_item(furniture_item itm);

/* state wipe */

// completely wipes all state (pet, furniture, hiscores, items, unlocks) from storage
void serial_wipe_state(void);

#endif // SERIAL_H
