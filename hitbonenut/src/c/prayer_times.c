#include "prayer_times.h"

#ifdef PBL_SDK_3
#include <pebble.h>
#endif

#define MAARIV_ENDS_HOUR 21
// Leaves time to pray after the latest possible buzz.
#define LAST_BUZZ_BEFORE_END (5 * 60)
#define SHORTEST_WINDOW (10 * 60)
// Long enough to look past a three-day holiday.
#define DAYS_AHEAD 7

bool prayer_window(const Times *times, int32_t civil_day, Prayer prayer, time_t *start, time_t *end) {
  time_t day[ZmanCount];
  if (!times_on_day(times, civil_day, day)) return false;
  switch (prayer) {
    case Shacharit:
      *start = day[ZmanSunrise];
      *end = day[ZmanTefillah];
      break;
    case Mincha:
      *start = day[ZmanMincha];
      *end = day[ZmanSunset];
      break;
    default: {
      *start = day[ZmanSunset];
      const struct tm *sunset = localtime(start);
      *end = *start + (MAARIV_ENDS_HOUR - sunset->tm_hour) * 3600 - sunset->tm_min * 60 - sunset->tm_sec;
      break;
    }
  }
  for (size_t i = 0; i < times->quiet_count; i++) {
    const QuietSpan quiet = times->quiet[i];
    if (*start >= quiet.start && *start < quiet.end) *start = quiet.end;
    if (*end > quiet.start && *start < quiet.start) *end = quiet.start;
  }
  return *end - *start >= SHORTEST_WINDOW;
}

// Always the same for one watch, day and prayer, so setting the buzzes again
// never moves them.
static uint32_t prv_random(uint32_t seed, int32_t civil_day, Prayer prayer) {
  uint32_t value = seed ^ ((uint32_t)civil_day * PrayerCount + prayer) * 2654435761u;
  value = (value ^ value >> 16) * 0x85ebca6bu;
  value = (value ^ value >> 13) * 0xc2b2ae35u;
  return value ^ value >> 16;
}

size_t prayer_next_buzzes(const Times *times, const BuzzPlan *plan, time_t now, Buzz *buzzes, size_t max) {
  const int32_t today = times_civil_day(now);
  size_t count = 0;
  for (int32_t civil_day = today; civil_day <= today + DAYS_AHEAD; civil_day++) {
    for (int prayer = 0; prayer < PrayerCount; prayer++) {
      if (count == max) return count;
      time_t start, end;
      if (plan->last_buzzed[prayer] == civil_day) continue;
      if (!prayer_window(times, civil_day, (Prayer)prayer, &start, &end)) continue;
      const uint32_t room = (uint32_t)(end - start - LAST_BUZZ_BEFORE_END);
      const time_t moment = start + prv_random(plan->seed, civil_day, (Prayer)prayer) % room;
      if (moment > now) buzzes[count++] = (Buzz){(Prayer)prayer, civil_day, moment};
    }
  }
  return count;
}
