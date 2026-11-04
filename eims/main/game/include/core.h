#ifndef CORE_H
#define CORE_H

#include <stdint.h>

// game initialization hook on wakeup
int game_awake(void);

// game update hook run each frame
// frame:     current frame index since wakeup
// rtc_delta: real-time delta in milliseconds
// igc_delta: in-game active time delta in milliseconds
int game_update(uint64_t frame, uint64_t rtc_delta, uint64_t igc_delta);

// game sleep hook run before entering sleep
int game_sleep(void);

#endif // CORE_H
