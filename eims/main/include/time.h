#ifndef TIME_H
#define TIME_H

#include <stdint.h>

// timing constants
#define FRAME_RATE_HZ   12                            // target framerate
#define FRAME_PERIOD    (1000000LL / FRAME_RATE_HZ)   // frame period in microseconds

// sleep constants
#define SLEEP_TIMEOUT_S 60                            // seconds before idle sleep
#define SLEEP_TIMEOUT   (SLEEP_TIMEOUT_S * 1000000LL) // sleep timeout in microseconds
#define SLEEP_TIME_S    10                            // seconds to sleep per wakeup cycle
#define SLEEP_TIME      (SLEEP_TIME_S * 1000000LL)    // sleep duration in microseconds

// awake causes
typedef enum {
	CAUSE_GPIO,  // waken by GPIO button press
	CAUSE_TIMER, // waken by RTC timer
	CAUSE_NONE   // normal boot or reset
} awake_cause;

// gets current monotonic time in microseconds
int64_t time(void);

// puts device into deep sleep with timer wakeup
void time_deep_sleep(void);

// gets the wakeup cause
awake_cause time_awake_cause(void);

#endif // TIME_H
