#ifndef TIME_H
#define TIME_H

#include <stdint.h>

// timing constants
#define FRAME_RATE_HZ 10                          // target framerate
#define FRAME_PERIOD  (1000000LL / FRAME_RATE_HZ) // resulting frame period

// sleep constants
#define SLEEP_TIMEOUT_S 10                            // seconds before sleep
#define SLEEP_TIMEOUT   (SLEEP_TIMEOUT_S * 1000000LL) // resulting timeout 
#define SLEEP_TIME_S    10                            // seconds to sleep for
#define SLEEP_TIME      (SLEEP_TIME_S * 1000000LL)    // resulting sleep time 

// get current time
int64_t time();

// fall in deep sleep
void time_deep_sleep();

// enum for awake causes
typedef enum {
	CAUSE_GPIO,  // GPIO pin
	CAUSE_TIMER, // RTC timer
	CAUSE_NONE   // normal reset 
} awake_cause;

// fall in deep sleep
awake_cause time_awake_cause();

#endif
