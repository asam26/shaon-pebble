#pragma once

#include "model.h"

// The prayer buzzes, set as Pebble wakeups. The watch sets them itself, so they
// come even when Hitbonenut is closed and the phone is away.

typedef struct {
  Prayer prayer;
  int32_t civil_day;
} BuzzedPrayer;

// Replaces every buzz already set. Call it on each launch, after a buzz and
// whenever the times change.
void buzzes_schedule(const Model *model, time_t now);

// Reads back which prayer a wakeup is for.
BuzzedPrayer buzz_from_cookie(int32_t cookie);

// Whether it is still that prayer's time.
bool buzz_is_timely(const Model *model, BuzzedPrayer buzzed, time_t now);

void buzz_vibrate(void);
