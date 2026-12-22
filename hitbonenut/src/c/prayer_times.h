#pragma once

#include "common/times.h"

// When the three daily prayer buzzes come: once in each prayer's time, at a
// moment that is new every day. No Pebble calls here, so it also builds on a
// computer (see test/).

typedef enum { Shacharit, Mincha, Maariv, PrayerCount } Prayer;

typedef struct {
  uint32_t seed;                     // random, chosen once per watch
  int32_t last_buzzed[PrayerCount];  // civil day of each prayer's last buzz
} BuzzPlan;

typedef struct {
  Prayer prayer;
  int32_t civil_day;
  time_t moment;
} Buzz;

// A prayer's time on one day: Shacharit from sunrise to the latest time for the
// morning Amidah, Mincha from Mincha Gedolah to sunset, and Maariv from sunset to
// 9 PM. What falls in Shabbat mode is left out. Returns false when nothing is
// left.
bool prayer_window(const Times *times, int32_t civil_day, Prayer prayer, time_t *start, time_t *end);

// Finds up to `max` buzzes after `now`, soonest first.
size_t prayer_next_buzzes(const Times *times, const BuzzPlan *plan, time_t now, Buzz *buzzes, size_t max);
