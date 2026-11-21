#ifndef INPUT_H
#define INPUT_H

// game input states for physical buttons
typedef struct {
	int a, b, c;          // button rising edges (pressed this frame)
	int curA, curB, curC; // current button logic levels (held down)
	int active;           // any button currently held (curA || curB || curC)
} game_input;

// reads button inputs and computes rising edges
void input_poll(game_input *input);

#endif // INPUT_H
