#pragma once

#include <pebble.h>

#include "times.h"

// Updates from the phone. Shaon's apps ask for everything once a night, so that
// the watch can be offline by day. Each app wakes by itself, asks, and closes
// again. Nights in Shabbat mode are skipped.

#define DEFAULT_NIGHT_HOUR 3
// Marks the nightly wakeup among an app's others, whose cookies are positive.
#define NIGHT_COOKIE (-1)

// Called when an update is over. It is complete when every part came.
typedef void (*UpdateDone)(bool complete);

// Sets the next nightly wakeup. Apps use different minutes, so they take turns.
void update_schedule_night(const Times *times, int hour, int minute, time_t now);

// Starts an update that is over when every part in the bit mask `parts` has come,
// or after a minute. `done` may be NULL.
void update_begin(uint8_t parts, UpdateDone done);
void update_received(uint8_t parts);
bool update_running(void);

// Whether the last update ended with parts missing.
bool update_failed(void);
