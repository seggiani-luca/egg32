#ifndef INPUT_H
#define INPUT_H

// struct for game input
typedef struct {
	int a, b, c;          // button rising edges (pressed this frame)
	int curA, curB, curC; // current button levels (held down)
	int active;           // any button currently held (curA || curB || curC)
} game_input;

// reads buttons and computes rising edges
void input_poll(game_input* input);

#endif
