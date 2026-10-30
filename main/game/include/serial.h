#ifndef SERIAL_H
#define SERIAL_H

#include "pet.h"

// initializes NVS non-volatile storage
void serial_init(void);

// checks if valid pet data exists in storage
int serial_pet_defined(void);

// erases pet data from storage
void serial_reset_pet(void);

// loads pet data from storage
void serial_read_pet(pet *p);

// saves pet data to storage
void serial_write_pet(pet *p);

// loads furniture data from storage
void serial_read_furniture(void);

// saves furniture data to storage
void serial_write_furniture(void);

// loads minigame high score from storage
int serial_read_hiscore(const char* game);

// saves minigame high score to storage
void serial_write_hiscore(const char* game, int val);

#endif
