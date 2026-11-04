#include "include/state.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "include/animation.h"
#include "include/display.h"
#include "include/menu.h"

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

	cur_game_func = base_game_func;

	// reset pet animation to base mood
	set_pet_anim(get_base_anim());
}
