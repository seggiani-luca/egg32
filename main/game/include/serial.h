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
void serial_read_pet(pet* p);

// saves pet data to storage
void serial_write_pet(pet* p);

#endif // SERIAL_H
