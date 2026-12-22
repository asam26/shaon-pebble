#pragma once

#include "model.h"

// Candle lighting buzzes at 1 hour, 18 minutes and 3 minutes. The watch sets
// them itself, so they come even when Shaon is closed and the phone is away.
typedef struct {
  int minutes;
  time_t candles;
} Reminder;

// Replaces every buzz already set with those for the next candle lightings. Call
// it on each launch and whenever the times change.
void reminders_schedule(const Model *model, time_t now);

// Reads back which reminder a wakeup is for.
Reminder reminder_from_cookie(int32_t cookie);

void reminder_vibrate(const Reminder *reminder);
