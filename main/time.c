#include "include/time.h"
#include "include/display.h"
#include "esp_timer.h"
#include "esp_sleep.h"
#include "esp_log.h"

int64_t time(void) {
	return esp_timer_get_time();
}

void time_deep_sleep(void) {
	ESP_LOGI("sleep", "going into deep sleep");

	display_off();
	ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(SLEEP_TIME));
	esp_deep_sleep_start();
}

awake_cause time_awake_cause(void) {
	esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

	switch (cause) {
		case ESP_SLEEP_WAKEUP_TIMER:
			ESP_LOGI("sleep", "waken by timer");
			return CAUSE_TIMER;
		case ESP_SLEEP_WAKEUP_GPIO:
			ESP_LOGI("sleep", "waken by gpio");
			return CAUSE_GPIO;
		default:
			ESP_LOGI("sleep", "waken by reset");
			return CAUSE_NONE;
	}
}
