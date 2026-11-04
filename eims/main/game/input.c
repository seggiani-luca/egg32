#include "include/input.h"
#include "include/gpio.h"

// previous button levels for edge detection
static int lastA = 0;
static int lastB = 0;
static int lastC = 0;

void input_poll(game_input *input) {
	if (!input)
		return;

	// sample current button levels
	int curA = gpio_get_pin(BUTTON_A_PIN);
	int curB = gpio_get_pin(BUTTON_B_PIN);
	int curC = gpio_get_pin(BUTTON_C_PIN);

	// detect rising edges (pressed this frame)
	int a = curA && !lastA;
	int b = curB && !lastB;
	int c = curC && !lastC;

	// update previous states
	lastA = curA;
	lastB = curB;
	lastC = curC;

	// populate output struct
	input->curA = curA;
	input->curB = curB;
	input->curC = curC;
	input->a = a;
	input->b = b;
	input->c = c;
	input->active = curA || curB || curC;
}
