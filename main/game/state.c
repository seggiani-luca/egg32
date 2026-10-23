#include "include/state.h"
#include "include/animation.h"
#include "include/menu.h"

game_func cur_game_func = base_game_func;

void enter_game_func(game_func func) {
	cur_game_func = func;
}

void exit_game_func(void) {
	cur_game_func = base_game_func;

	// reset pet animation to base mood
	set_pet_anim(get_base_anim());
}
