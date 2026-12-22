#include "buzzes.h"

// Pebble allows eight wakeups for one app. Six are two days of prayers.
#define BUZZES_AHEAD 6
// Another app may already hold a minute.
#define ATTEMPTS 3

void buzzes_schedule(const Model *model, time_t now) {
  Buzz buzzes[BUZZES_AHEAD];
  wakeup_cancel_all();
  const size_t count = prayer_next_buzzes(&model->times, &model->buzzes, now, buzzes, BUZZES_AHEAD);
  for (size_t i = 0; i < count; i++) {
    const int32_t cookie = buzzes[i].civil_day * PrayerCount + buzzes[i].prayer;
    WakeupId id = E_RANGE;
    for (int attempt = 0; attempt < ATTEMPTS && id == E_RANGE; attempt++) {
      id = wakeup_schedule(buzzes[i].moment + attempt * 60, cookie, false);
    }
    if (id < 0) APP_LOG(APP_LOG_LEVEL_WARNING, "Could not set a buzz: %d", (int)id);
  }
}

BuzzedPrayer buzz_from_cookie(int32_t cookie) {
  return (BuzzedPrayer){(Prayer)(cookie % PrayerCount), cookie / PrayerCount};
}

bool buzz_is_timely(const Model *model, BuzzedPrayer buzzed, time_t now) {
  time_t start, end;
  return prayer_window(&model->times, buzzed.civil_day, buzzed.prayer, &start, &end) && now >= start && now < end;
}

void buzz_vibrate(void) {
  static const uint32_t GENTLE[] = {150, 250, 150};
  vibes_enqueue_custom_pattern((VibePattern){.durations = GENTLE, .num_segments = ARRAY_LENGTH(GENTLE)});
}
