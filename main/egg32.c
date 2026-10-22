#include "game/include/core.h"
#include "include/display.h"
#include "include/gpio.h"
#include "include/time.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdint.h>

#include "include/pet.h"

/* system messages */

// status messages
#define AWAKE_MSG " ~ Buongiorno ~ "
#define SLEEP_MSG " ~ Buonanotte ~ "
#define MSG_TIME  1000

/* time counters */

// total game time (counting sleep) 
RTC_DATA_ATTR int64_t rtc_time = 0;

// last fame time
int64_t last_frame_time = 0;

// last alive time 
int64_t last_alive_time = 0;

// current frame idx
uint64_t frame_idx = 0;

/* main routine */ 

// shows a message
void signal_msg(const char* msg) {
	display_clear(0x00);
	display_text(0, 16, msg);
	display_flush();
	vTaskDelay(pdMS_TO_TICKS(MSG_TIME));
}

#include "esp_sleep.h"

// main application routine
void app_main(void) {	
	// get awake cause
	awake_cause cause = time_awake_cause();
    
	// initialize gpio pins (here, as they trigger wakeup)
	gpio_init();
	
	// if timer wakeup, update RTC time and go back to sleep
	if(cause == CAUSE_TIMER) {
		rtc_time += SLEEP_TIME;
		time_deep_sleep();
	}

	if(cause == CAUSE_NONE) {
		// TODO: temporary, store to persistent storage
		pet_init(&main_pet);
	}

	// initialize display
	display_init();
	display_clear(0x00);

	// signal awake
	signal_msg(AWAKE_MSG);

	// hook to game awake
	game_awake();

	// main loop 
    for(;;) {
		// get current time
        int64_t now = time();

		// mantain constant framerate
        if (now - last_frame_time >= FRAME_PERIOD) {
            last_frame_time = now;

			display_clear(0x00);

			// calculate real time delta
			uint64_t delta = (FRAME_PERIOD + rtc_time) / 1000LL;
			rtc_time = 0;

			// hook to game update
            int alive = game_update(frame_idx++, delta);
			if(alive > 0) last_alive_time = now;
			
			// check if should sleep 
			if(alive < 0 || now - last_alive_time > SLEEP_TIMEOUT) {
				// hook to game sleep 
				game_sleep();

				signal_msg(SLEEP_MSG);
				time_deep_sleep();
			}

			display_flush();
        }

		// wait
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
