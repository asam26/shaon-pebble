// Checks when the prayer buzzes come, on a computer.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "prayer_times.h"

#define HOUR 3600
#define MINUTE 60

// Midnight in New York, 22 December 2026, a Tuesday.
static const time_t TUESDAY = 1797915600;

static time_t prv_at(int day, int hour, int minute) {
  return TUESDAY + day * DAY_SECONDS + hour * HOUR + minute * MINUTE;
}

static Times prv_times(int sunset_hour, int sunset_minute) {
  Times times = {.day_count = 2};
  for (int i = 0; i < 2; i++) {
    const time_t sunrise = prv_at(i, 7, 17);
    times.sun[i] = (SunDay){sunrise, prv_at(i, sunset_hour, sunset_minute)};
    int16_t *minutes = times.minutes[i];
    minutes[ZmanDawn] = -88;
    minutes[ZmanSunrise] = 0;
    minutes[ZmanShema] = 139;
    minutes[ZmanTefillah] = 185;
    minutes[ZmanMidday] = 278;
    minutes[ZmanMincha] = 301;
    minutes[ZmanSunset] = (int16_t)((times.sun[i].sunset - sunrise) / 60);
    minutes[ZmanNightfall] = (int16_t)(minutes[ZmanSunset] + 46);
  }
  return times;
}

static void prv_check_window(const Times *times, int day, Prayer prayer, time_t start, time_t end) {
  time_t from, to;
  assert(prayer_window(times, times_civil_day(prv_at(day, 12, 0)), prayer, &from, &to));
  assert(from == start && to == end);
}

static void prv_check_no_window(const Times *times, int day, Prayer prayer) {
  time_t from, to;
  assert(!prayer_window(times, times_civil_day(prv_at(day, 12, 0)), prayer, &from, &to));
}

int main(void) {
  Times times = prv_times(16, 32);
  prv_check_window(&times, 0, Shacharit, prv_at(0, 7, 17), prv_at(0, 10, 22));
  prv_check_window(&times, 0, Mincha, prv_at(0, 12, 18), prv_at(0, 16, 32));
  prv_check_window(&times, 0, Maariv, prv_at(0, 16, 32), prv_at(0, 21, 0));
  // Days past the stored ones repeat the last.
  prv_check_window(&times, 9, Maariv, prv_at(9, 16, 32), prv_at(9, 21, 0));

  // Shabbat, from candle lighting on Friday to nightfall.
  times.quiet[0] = (QuietSpan){prv_at(3, 16, 16), prv_at(4, 17, 20)};
  times.quiet_count = 1;
  prv_check_window(&times, 3, Mincha, prv_at(3, 12, 18), prv_at(3, 16, 16));
  prv_check_no_window(&times, 3, Maariv);
  prv_check_no_window(&times, 4, Shacharit);
  prv_check_no_window(&times, 4, Mincha);
  prv_check_window(&times, 4, Maariv, prv_at(4, 17, 20), prv_at(4, 21, 0));

  // The nightly update at 3 AM skips Shabbat.
  assert(times_next_night(&times, 3, 0, prv_at(0, 2, 59)) == prv_at(0, 3, 0));
  assert(times_next_night(&times, 3, 0, prv_at(0, 3, 0)) == prv_at(1, 3, 0));
  assert(times_next_night(&times, 3, 0, prv_at(3, 12, 0)) == prv_at(5, 3, 0));

  // In a far northern summer the sun sets after 9 PM.
  const Times summer = prv_times(21, 30);
  prv_check_no_window(&summer, 0, Maariv);

  // The buzzes stay in their windows, in order, and spread over them.
  int64_t earliest[PrayerCount] = {DAY_SECONDS, DAY_SECONDS, DAY_SECONDS};
  int64_t latest[PrayerCount] = {0};
  for (uint32_t seed = 1; seed < 5000; seed++) {
    const BuzzPlan plan = {.seed = seed};
    Buzz buzzes[6];
    assert(prayer_next_buzzes(&times, &plan, prv_at(3, 0, 0), buzzes, 6) == 6);
    for (int i = 0; i < 6; i++) {
      time_t start, end;
      assert(prayer_window(&times, buzzes[i].civil_day, buzzes[i].prayer, &start, &end));
      assert(buzzes[i].moment >= start && buzzes[i].moment <= end - 5 * MINUTE);
      assert(!times_shabbat_mode(&times, buzzes[i].moment));
      assert(i == 0 || buzzes[i].moment > buzzes[i - 1].moment);
      const int64_t share = (int64_t)(buzzes[i].moment - start) * 1000 / (end - start);
      if (share < earliest[buzzes[i].prayer]) earliest[buzzes[i].prayer] = share;
      if (share > latest[buzzes[i].prayer]) latest[buzzes[i].prayer] = share;
    }
    // Setting them again later the same day moves nothing.
    Buzz again[6];
    prayer_next_buzzes(&times, &plan, buzzes[0].moment, again, 6);
    assert(memcmp(&again[0], &buzzes[1], sizeof(Buzz) * 5) == 0);
  }
  for (int i = 0; i < PrayerCount; i++) assert(earliest[i] < 20 && latest[i] > 940);

  // A new day has new moments.
  const BuzzPlan plan = {.seed = 7};
  Buzz week[6];
  prayer_next_buzzes(&times, &plan, prv_at(0, 0, 0), week, 6);
  assert(week[3].prayer == Shacharit && week[3].moment != week[0].moment + DAY_SECONDS);

  // A prayer that already buzzed today does not buzz again.
  BuzzPlan buzzed = plan;
  buzzed.last_buzzed[Mincha] = times_civil_day(prv_at(0, 12, 0));
  prayer_next_buzzes(&times, &buzzed, prv_at(0, 0, 0), week, 6);
  assert(week[0].prayer == Shacharit && week[1].prayer == Maariv);

  // Without times from the phone there are no buzzes.
  const Times none = {.day_count = 0};
  assert(prayer_next_buzzes(&none, &plan, prv_at(0, 0, 0), week, 6) == 0);

  printf("All prayer checks passed\n");
}
