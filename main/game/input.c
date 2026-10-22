#include "include/input.h"
#include "include/gpio.h"

// previous button values
static int lastA = 0;
static int lastB = 0;
static int lastC = 0;

void input_poll(game_input* input) {
	if (!input) return;

	// get buttons
	int curA = gpio_get_pin(BUTTON_A_PIN);
	int curB = gpio_get_pin(BUTTON_B_PIN);
	int curC = gpio_get_pin(BUTTON_C_PIN);

	// get button rising edges
	int a = curA && !lastA;
	int b = curB && !lastB;
	int c = curC && !lastC;

	// update last button values
	lastA = curA;
	lastB = curB;
	lastC = curC;

	// modify struct
	input->curA = curA;
	input->curB = curB;
	input->curC = curC;
	input->a = a;
	input->b = b;
	input->c = c;
	input->active = curA || curB || curC;
}
