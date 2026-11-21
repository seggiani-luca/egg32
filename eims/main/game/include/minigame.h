#ifndef MINIGAME_H
#define MINIGAME_H

#include "input.h"

#include <stdint.h>

// high score tags for NVS
#define LEFT_RIGHT_TAG "left_right"
#define CATCH_FRUIT_TAG "catch_fruit"

// guess the direction the character's going to look
// 1. timeout starts, as it ticks down you have to decide left / right
// 2. if choice is right, increase score. keep track of high score
int left_right_minigame(uint64_t frame, uint64_t rtc_delta,
						const game_input *in);

// fruit falls from the top of the screen, you have to catch it
// 1. have fruit fall from the screen, as well as "bad" items
// 2. when you catch a fruit, increase score. if a fruit is missed or a "bad"
//    item is caught, decrease it. keep track of high score
int catch_fruit_minigame(uint64_t frame, uint64_t rtc_delta,
						 const game_input *in);

#endif // MINIGAME_H
