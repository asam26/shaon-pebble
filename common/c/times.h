#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "halachic.h"

// The times of the day and of Shabbat mode, as the phone sends them. This also
// builds on a computer (see hitbonenut/test/).

#define MAX_QUIET_SPANS 24

typedef enum {
  ZmanDawn, ZmanSunrise, ZmanShema, ZmanTefillah, ZmanMidday, ZmanMincha, ZmanSunset, ZmanNightfall, ZmanCount
} Zman;

// From candle lighting to nightfall, or to the next candle lighting when a
// holiday and Shabbat run together.
typedef struct {
  time_t start;
  time_t end;
} QuietSpan;

typedef struct {
  SunDay sun[MAX_SUN_DAYS];
  int16_t minutes[MAX_SUN_DAYS][ZmanCount];  // from that day's sunrise
  size_t day_count;

  QuietSpan quiet[MAX_QUIET_SPANS];
  size_t quiet_count;
} Times;

// ---- Bytes from the phone, all little-endian ----

uint32_t read_u32(const uint8_t *bytes);
int16_t read_i16(const uint8_t *bytes);
void times_decode_zmanim(Times *times, const uint8_t *bytes, size_t length);
void times_decode_quiet(Times *times, const uint8_t *bytes, size_t length);

// ---- Questions ----

// True when the phone has never sent the times, or they are running out.
bool times_needed(const Times *times, time_t now);

// The last civil day with stored times. Returns false when no times are stored.
bool times_last_day(const Times *times, int32_t *civil_day);

bool times_shabbat_mode(const Times *times, time_t now);

// The first candle lighting after `now` that opens a quiet span from an ordinary
// day. Returns false when none is stored.
bool times_next_candles(const Times *times, time_t now, time_t *candles);

// The next candle lighting of any kind, also during a holiday.
bool times_next_lighting(const Times *times, time_t now, time_t *candles);

// The times of the day that `now` belongs to. After nightfall that is tomorrow.
// Returns false when no times are stored.
bool times_of_day(const Times *times, time_t now, time_t day[ZmanCount]);

// The times of one civil day (see times_civil_day). Days that are not stored take
// the nearest stored day's. Returns false when no times are stored.
bool times_on_day(const Times *times, int32_t civil_day, time_t day[ZmanCount]);

// Whether `now` is between sunset and sunrise. Without stored times, night is
// taken to be from six to six.
bool times_is_night(const Times *times, time_t now);

// The next moment after `now` at this time of night that is not in Shabbat mode.
time_t times_next_night(const Times *times, int hour, int minute, time_t now);

// Day numbers, as in hebrew_calendar.h. The Hebrew day opens at sunset.
int32_t times_civil_day(time_t moment);
int32_t times_hebrew_day(const Times *times, time_t now);

// Seconds east of Greenwich. A change means a trip or a clock change, and that the
// stored times may be for another place.
int32_t times_utc_offset(time_t now);
