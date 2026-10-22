#include "include/state.h"
#include "include/pet.h"
#include "include/animation.h"
#include "include/menu.h"
#include "include/gui.h"
#include "include/display.h"
#include <stddef.h>

// current game function
game_func cur_game_func = base_game_func;

void enter_game_func(game_func func) {
	cur_game_func = func;
}

void exit_game_func(void) {
	cur_game_func = base_game_func;
	
	// reset animation
	set_pet_anim(get_base_anim());
}
