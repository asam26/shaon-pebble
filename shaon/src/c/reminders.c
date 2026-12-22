#include "reminders.h"

// Pebble allows eight wakeups for one app, enough for two candle lightings.
#define LIGHTINGS_AHEAD 2
// Another app may already hold a minute. Going earlier is safer than later.
#define ATTEMPTS 3

static const uint8_t MINUTES_BEFORE[] = {60, 18, 3};
#define KINDS ARRAY_LENGTH(MINUTES_BEFORE)

static void prv_schedule(time_t moment, int32_t cookie) {
  WakeupId id = E_RANGE;
  for (int i = 0; i < ATTEMPTS && id == E_RANGE; i++) id = wakeup_schedule(moment - i * 60, cookie, false);
  if (id < 0) APP_LOG(APP_LOG_LEVEL_WARNING, "Could not set a buzz: %d", (int)id);
}

void reminders_schedule(const Model *model, time_t now) {
  wakeup_cancel_all();
  time_t after = now;
  for (int lighting = 0; lighting < LIGHTINGS_AHEAD; lighting++) {
    time_t candles;
    if (!times_next_candles(&model->times, after, &candles)) return;
    for (size_t kind = 0; kind < KINDS; kind++) {
      const time_t moment = candles - MINUTES_BEFORE[kind] * 60;
      if (moment > now) prv_schedule(moment, (int32_t)(candles / 60 * KINDS + kind));
    }
    after = candles;
  }
}

Reminder reminder_from_cookie(int32_t cookie) {
  return (Reminder){MINUTES_BEFORE[cookie % KINDS], (time_t)(cookie / (int32_t)KINDS) * 60};
}

void reminder_vibrate(const Reminder *reminder) {
  static const uint32_t GENTLE[] = {200, 200, 200};
  static const uint32_t FIRM[] = {400, 200, 400, 200, 400};
  const bool last = reminder->minutes < 18;
  vibes_enqueue_custom_pattern((VibePattern){.durations = last ? FIRM : GENTLE,
                                             .num_segments = last ? ARRAY_LENGTH(FIRM) : ARRAY_LENGTH(GENTLE)});
}
