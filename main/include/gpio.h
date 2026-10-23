#ifndef GPIO_H
#define GPIO_H

#include "driver/gpio.h"

// button pin definitions
#define BUTTON_A_PIN GPIO_NUM_3 // A button (leftmost)
#define BUTTON_B_PIN GPIO_NUM_1 // B button (middle)
#define BUTTON_C_PIN GPIO_NUM_0 // C button (rightmost)

// initializes gpio pins
void gpio_init(void);

// returns current logic level of a pin
int gpio_get_pin(gpio_num_t pin);

// waits for a pin to transition, returns new logic level
int gpio_wait_pin(gpio_num_t pin);

#endif // GPIO_H
