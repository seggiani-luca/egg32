#ifndef CORE_H
#define CORE_H

#include <stdint.h>

// game initialization hook
int game_awake(void);

// game update hook
// frame:     current frame (from wakeup)
// rtc_delta: real time delta in ms 
// igc_delta: in game time delta in ms 
int game_update(uint64_t frame, uint64_t rtc_delta, uint64_t igc_delta);

// game quit hook
int game_sleep(void);

#endif
