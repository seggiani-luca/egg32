#include "state.h"
#include "animation.h"
#include "include/display.h"
#include "menu.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

game_func cur_game_func = base_game_func;

void enter_game_func(game_func func) {
	cur_game_func = func;

	display_clear(0x00);
	display_flush();
	vTaskDelay(pdMS_TO_TICKS(TRANS_TIME));
}

void exit_game_func(void) {
	display_clear(0x00);
	display_flush();
	vTaskDelay(pdMS_TO_TICKS(TRANS_TIME));

	anim_stop_walk();
	cur_game_func = base_game_func;

	// reset pet animation to base mood
	set_pet_anim(get_base_anim());
}
