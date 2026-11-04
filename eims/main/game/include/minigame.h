#ifndef MINIGAME_H
#define MINIGAME_H

#include <stdint.h>

// guess the direction the character's going to look
// 1. timeout starts, as it ticks down you have to decide left / right
// 2. if choice is right, increase score. keep track of high score
int left_right_minigame(uint64_t, uint64_t, int, int, int);

// fruit falls from the top of the screen, you have to catch it
// 1. have fruit fall from the screen, as well as "bad" items 
// 2. when you catch a fruit, increase score. if a fruit is missed or a "bad"
//    item is caught, decrease it. keep track of high score
// 3. (bonus) have game items fall down (food, furniture). when caught, they
//     get added to the inventory
int catch_fruit_minigame(uint64_t, uint64_t, int, int, int);

#endif
