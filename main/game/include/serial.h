#ifndef SERIAL_H
#define SERIAL_H

#include "pet.h"

// initialize storage 
void serial_init(); 

// is a pet defined?
int serial_pet_defined();

// reset pet in storage 
void serial_reset_pet();

// get pet from storage
void serial_read_pet(pet* p);

// write pet to storage
void serial_write_pet(pet* p);

#endif
