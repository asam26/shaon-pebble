#include "times.h"

// The watch declares localtime here. On a computer, time.h does.
#ifdef PBL_SDK_3
#include <pebble.h>
#endif

#include "hebrew_calendar.h"

#define ZMANIM_DAY_BYTES 18
#define QUIET_SPAN_BYTES 8

// Used only without the phone's times.
#define MORNING_HOUR 6
#define EVENING_HOUR 18

uint32_t read_u32(const uint8_t *bytes) {
  return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

int16_t read_i16(const uint8_t *bytes) { return (int16_t)(bytes[0] | bytes[1] << 8); }

// A day is its sunrise, then the other times in minutes from sunrise.
void times_decode_zmanim(Times *times, const uint8_t *bytes, size_t length) {
  static const Zman ORDER[] = {ZmanDawn,   ZmanShema,  ZmanTefillah, ZmanMidday,
                               ZmanMincha, ZmanSunset, ZmanNightfall};
  size_t count = 0;
  for (size_t at = 0; at + ZMANIM_DAY_BYTES <= length && count < MAX_SUN_DAYS; at += ZMANIM_DAY_BYTES) {
    int16_t *minutes = times->minutes[count];
    minutes[ZmanSunrise] = 0;
    for (size_t i = 0; i < sizeof(ORDER) / sizeof(ORDER[0]); i++) {
      minutes[ORDER[i]] = read_i16(bytes + at + 4 + 2 * i);
    }
    if (minutes[ZmanSunset] <= 0) continue;
    const time_t sunrise = (time_t)read_u32(bytes + at);
    times->sun[count] = (SunDay){sunrise, sunrise + minutes[ZmanSunset] * 60};
    count++;
  }
  times->day_count = count;
}

void times_decode_quiet(Times *times, const uint8_t *bytes, size_t length) {
  size_t count = 0;
  for (size_t at = 0; at + QUIET_SPAN_BYTES <= length && count < MAX_QUIET_SPANS; at += QUIET_SPAN_BYTES) {
    times->quiet[count++] = (QuietSpan){(time_t)read_u32(bytes + at), (time_t)read_u32(bytes + at + 4)};
  }
  times->quiet_count = count;
}

bool times_needed(const Times *times, time_t now) {
  if (times->day_count == 0) return true;
  return times->sun[times->day_count - 1].sunset - now < MAX_SUN_DAYS / 2 * DAY_SECONDS;
}

bool times_last_day(const Times *times, int32_t *civil_day) {
  if (times->day_count == 0) return false;
  *civil_day = times_civil_day(times->sun[times->day_count - 1].sunset);
  return true;
}

bool times_shabbat_mode(const Times *times, time_t now) {
  for (size_t i = 0; i < times->quiet_count; i++) {
    if (now >= times->quiet[i].start && now < times->quiet[i].end) return true;
  }
  return false;
}

bool times_next_lighting(const Times *times, time_t now, time_t *candles) {
  for (size_t i = 0; i < times->quiet_count; i++) {
    if (times->quiet[i].start <= now) continue;
    *candles = times->quiet[i].start;
    return true;
  }
  return false;
}

bool times_next_candles(const Times *times, time_t now, time_t *candles) {
  while (times_next_lighting(times, now, candles)) {
    if (!times_shabbat_mode(times, *candles - 1)) return true;
    now = *candles;
  }
  return false;
}

// `number` counts from the first stored day.
static void prv_numbered_day(const Times *times, int number, time_t day[ZmanCount]) {
  const int last = (int)times->day_count - 1;
  const int stored = number < 0 ? 0 : (number > last ? last : number);
  const time_t sunrise = times->sun[stored].sunrise + (time_t)(number - stored) * DAY_SECONDS;
  for (int i = 0; i < ZmanCount; i++) day[i] = sunrise + times->minutes[stored][i] * 60;
}

bool times_of_day(const Times *times, time_t now, time_t day[ZmanCount]) {
  if (times->day_count == 0) return false;
  int number = 0;
  do {
    prv_numbered_day(times, number++, day);
  } while (day[ZmanNightfall] <= now);
  return true;
}

bool times_on_day(const Times *times, int32_t civil_day, time_t day[ZmanCount]) {
  if (times->day_count == 0) return false;
  prv_numbered_day(times, civil_day - times_civil_day(times->sun[0].sunrise), day);
  return true;
}

bool times_is_night(const Times *times, time_t now) {
  SunPhase phase;
  if (sun_phase_at(times->sun, times->day_count, now, &phase)) return !phase.is_day;
  const int hour = localtime(&now)->tm_hour;
  return hour < MORNING_HOUR || hour >= EVENING_HOUR;
}

time_t times_next_night(const Times *times, int hour, int minute, time_t now) {
  const struct tm *local = localtime(&now);
  const time_t midnight = now - local->tm_hour * 3600 - local->tm_min * 60 - local->tm_sec;
  time_t moment = midnight + hour * 3600 + minute * 60;
  while (moment <= now || times_shabbat_mode(times, moment)) moment += DAY_SECONDS;
  return moment;
}

int32_t times_civil_day(time_t moment) {
  const struct tm *local = localtime(&moment);
  return civil_day_number(local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
}

int32_t times_hebrew_day(const Times *times, time_t now) {
  const bool evening = localtime(&now)->tm_hour >= 12 && times_is_night(times, now);
  return times_civil_day(now) + (evening ? 1 : 0);
}

int32_t times_utc_offset(time_t now) { return localtime(&now)->tm_gmtoff; }
