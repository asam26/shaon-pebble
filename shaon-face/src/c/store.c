#include "store.h"

#include <pebble.h>

#include "common/hebrew_calendar.h"
#include "common/times.h"

enum { KEY_SUN = 1, KEY_HEBREW, KEY_NIGHT_HOUR, KEY_UPDATED, KEY_UTC_OFFSET };

#define DEFAULT_NIGHT_HOUR 3
// After the apps, whose own updates close the watchface for a moment.
#define FIRST_NIGHT_MINUTE 10
#define ONE_NIGHT_SECONDS (12 * 3600)

void store_load(Store *store) {
  uint8_t bytes[PERSIST_DATA_MAX_LENGTH];
  *store = (Store){.hebrew = true, .night_hour = DEFAULT_NIGHT_HOUR};
  if (persist_exists(KEY_HEBREW)) store->hebrew = persist_read_bool(KEY_HEBREW);
  if (persist_exists(KEY_NIGHT_HOUR)) store->night_hour = persist_read_int(KEY_NIGHT_HOUR);
  store->updated = (time_t)persist_read_int(KEY_UPDATED);
  store->utc_offset = persist_read_int(KEY_UTC_OFFSET);

  const int length = persist_read_data(KEY_SUN, bytes, sizeof(bytes));
  if (length > 0) store->day_count = decode_sun_days(bytes, length, store->days, MAX_SUN_DAYS);
}

void store_set_sun(Store *store, const uint8_t *bytes, size_t length) {
  const int written = persist_write_data(KEY_SUN, bytes, length);
  if (written != (int)length) APP_LOG(APP_LOG_LEVEL_ERROR, "Could not save the sun times: %d", written);
  store->day_count = decode_sun_days(bytes, length, store->days, MAX_SUN_DAYS);
  store->updated = time(NULL);
  persist_write_int(KEY_UPDATED, (int32_t)store->updated);
  store->utc_offset = times_utc_offset(store->updated);
  persist_write_int(KEY_UTC_OFFSET, store->utc_offset);
}

void store_set_hebrew(Store *store, bool hebrew) {
  persist_write_bool(KEY_HEBREW, hebrew);
  store->hebrew = hebrew;
}

void store_set_night_hour(Store *store, int hour) {
  persist_write_int(KEY_NIGHT_HOUR, hour);
  store->night_hour = hour;
}

static bool prv_is_night_update(const Store *store, time_t now) {
  const struct tm *local = localtime(&now);
  if (local->tm_hour != store->night_hour || local->tm_min < FIRST_NIGHT_MINUTE) return false;
  if (now - store->updated < ONE_NIGHT_SECONDS) return false;
  // No updates on Shabbat and holidays. The stored days last two weeks.
  const int32_t today = times_civil_day(now);
  Holiday holiday;
  return weekday_of(today) != 6 && !holiday_on(today, false, &holiday);
}

bool store_needs_data(const Store *store, time_t now) {
  if (store->day_count == 0) return true;
  if (prv_is_night_update(store, now) || store->utc_offset != times_utc_offset(now)) return true;
  return store->days[store->day_count - 1].sunset - now < MAX_SUN_DAYS / 2 * DAY_SECONDS;
}
