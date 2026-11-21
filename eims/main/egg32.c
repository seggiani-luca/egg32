#include "game/include/core.h"
#include "game/include/pet.h"
#include "include/display.h"
#include "include/gpio.h"
#include "include/time.h"

#include "esp_attr.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdint.h>

/* system messages */

#define AWAKE_MSG " ~ Buongiorno ~ "
#define SLEEP_MSG " ~ Buonanotte ~ "
#define MSG_TIME  1000

/* time counters */

// total accumulated sleep time in rtc memory across timer wakeups
RTC_DATA_ATTR int64_t rtc_time = 0;

// timestamp of previous frame
int64_t last_frame_time = 0;

// timestamp of last user input activity
int64_t last_alive_time = 0;

// monotonic frame counter
uint64_t frame_idx = 0;

// displays a splash message and pauses briefly
static void signal_msg(const char *msg) {
	display_clear(0x00);
	display_text(0, 16, msg);
	display_flush();
	vTaskDelay(pdMS_TO_TICKS(MSG_TIME));
}

// main application routine
void app_main(void) {
	awake_cause cause = time_awake_cause();

	// initialize gpio pins early as they trigger wakeup
	gpio_init();

	// if woke up via timer, accumulate rtc sleep time and go back to sleep
	if (cause == CAUSE_TIMER) {
		rtc_time += SLEEP_TIME;
		time_deep_sleep();
	}

	// initialize and clear display
	display_init();
	display_clear(0x00);

	signal_msg(AWAKE_MSG);
	game_awake();

	// main application loop
	for (;;) {
		int64_t now = time();

		// maintain constant framerate
		if (now - last_frame_time >= FRAME_PERIOD) {
			last_frame_time = now;

			display_clear(0x00);

			// calculate real-time delta (including sleep duration) in ms
			uint64_t rtc_delta = (FRAME_PERIOD + rtc_time) / 1000LL;
			rtc_time = 0;

			// calculate active in-game delta in ms
			uint64_t igc_delta = FRAME_PERIOD / 1000LL;

			// tick game logic
			int alive = game_update(frame_idx++, rtc_delta, igc_delta);
			if (alive > 0) {
				last_alive_time = now;
			}

			// enter sleep on explicit request or inactivity timeout
			if (alive < 0 || now - last_alive_time > SLEEP_TIMEOUT) {
				game_sleep();
				signal_msg(SLEEP_MSG);
				time_deep_sleep();
			}

			display_flush();
		}

		vTaskDelay(pdMS_TO_TICKS(1));
	}
}
