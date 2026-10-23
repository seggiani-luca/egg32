#include "include/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// configures a gpio pin as input with pulldown and enables wakeup
static void pin_init(gpio_num_t pin) {
	ESP_ERROR_CHECK(gpio_reset_pin(pin));
	ESP_ERROR_CHECK(gpio_set_direction(pin, GPIO_MODE_INPUT));
	ESP_ERROR_CHECK(gpio_set_pull_mode(pin, GPIO_PULLDOWN_ONLY));

	ESP_ERROR_CHECK(
		esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(
			1ULL << pin,
			ESP_GPIO_WAKEUP_GPIO_HIGH
		)
	);
}

void gpio_init(void) {
	ESP_LOGI("gpio", "initializing pins");
	pin_init(BUTTON_A_PIN);
	pin_init(BUTTON_B_PIN);
	pin_init(BUTTON_C_PIN);
}

int gpio_get_pin(gpio_num_t pin) {
	return gpio_get_level(pin);
}

int gpio_wait_pin(gpio_num_t pin) {
	int lvl = gpio_get_level(pin);

	// busy-wait with small delay until state change
	while (gpio_get_level(pin) == lvl) {
		vTaskDelay(pdMS_TO_TICKS(10));
	}

	return !lvl;
}
