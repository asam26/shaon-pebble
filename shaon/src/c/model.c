#include "model.h"

#include "common/update.h"

enum {
  KEY_HEBREW = 1, KEY_ZMANIM, KEY_QUIET, KEY_ISRAEL, KEY_LEVANA, KEY_WEATHER,
  KEY_STOPWATCH = 8, KEY_NIGHT_HOUR, KEY_UTC_OFFSET, KEY_UPDATED, KEY_LOCATION  // 7 was the city
};

#define FORECAST_BYTES 8
#define WEATHER_BYTES (4 + FORECAST_BYTES * FORECAST_DAYS)
// The weather comes every night. After missing one, any time will do.
#define WEATHER_OLD_SECONDS (36 * 3600)

static void prv_decode_weather(Weather *weather, const uint8_t *bytes, size_t length) {
  if (length < WEATHER_BYTES) return;
  weather->updated = (time_t)read_u32(bytes);
  for (int i = 0; i < FORECAST_DAYS; i++) {
    const uint8_t *day = bytes + 4 + i * FORECAST_BYTES;
    weather->days[i] = (Forecast){.sky = (Sky)day[0],
                                  .high = read_i16(day + 1),
                                  .low = read_i16(day + 3),
                                  .rain = day[5],
                                  .wind_speed = day[6],
                                  .wind_direction = day[7] % 8};
  }
}

// ---- Loading and saving ----

static void prv_save(uint32_t key, const uint8_t *bytes, size_t length) {
  const int written = persist_write_data(key, bytes, length);
  if (written != (int)length) APP_LOG(APP_LOG_LEVEL_ERROR, "Could not save key %d: %d", (int)key, written);
}

void model_load(Model *model) {
  static uint8_t bytes[PERSIST_DATA_MAX_LENGTH];
  *model = (Model){.hebrew = true, .levana_days = 3, .night_hour = DEFAULT_NIGHT_HOUR};
  if (persist_exists(KEY_HEBREW)) model->hebrew = persist_read_bool(KEY_HEBREW);
  if (persist_exists(KEY_LEVANA)) model->levana_days = persist_read_int(KEY_LEVANA);
  if (persist_exists(KEY_NIGHT_HOUR)) model->night_hour = persist_read_int(KEY_NIGHT_HOUR);
  model->utc_offset = persist_read_int(KEY_UTC_OFFSET);
  model->israel = persist_read_bool(KEY_ISRAEL);

  int length = persist_read_data(KEY_ZMANIM, bytes, sizeof(bytes));
  if (length > 0) times_decode_zmanim(&model->times, bytes, length);
  length = persist_read_data(KEY_QUIET, bytes, sizeof(bytes));
  if (length > 0) times_decode_quiet(&model->times, bytes, length);
  length = persist_read_data(KEY_WEATHER, bytes, sizeof(bytes));
  if (length > 0) prv_decode_weather(&model->weather, bytes, length);

  model->updated = (time_t)persist_read_int(KEY_UPDATED);
  persist_read_string(KEY_LOCATION, model->location, sizeof(model->location));

  Stopwatch stopwatch;
  if (persist_read_data(KEY_STOPWATCH, &stopwatch, sizeof(stopwatch)) == sizeof(stopwatch)) {
    model->stopwatch = stopwatch;
  }
}

void model_set_hebrew(Model *model, bool hebrew) {
  persist_write_bool(KEY_HEBREW, hebrew);
  model->hebrew = hebrew;
}

void model_set_zmanim(Model *model, const uint8_t *bytes, size_t length) {
  prv_save(KEY_ZMANIM, bytes, length);
  times_decode_zmanim(&model->times, bytes, length);
  model->utc_offset = times_utc_offset(time(NULL));
  persist_write_int(KEY_UTC_OFFSET, model->utc_offset);
}

void model_set_quiet(Model *model, const uint8_t *bytes, size_t length) {
  prv_save(KEY_QUIET, bytes, length);
  times_decode_quiet(&model->times, bytes, length);
}

void model_set_israel(Model *model, bool israel) {
  persist_write_bool(KEY_ISRAEL, israel);
  model->israel = israel;
}

void model_set_levana_days(Model *model, int days) {
  model->levana_days = days == 7 ? 7 : 3;
  persist_write_int(KEY_LEVANA, model->levana_days);
}

void model_set_weather(Model *model, const uint8_t *bytes, size_t length) {
  prv_save(KEY_WEATHER, bytes, length);
  prv_decode_weather(&model->weather, bytes, length);
}

void model_set_night_hour(Model *model, int hour) {
  persist_write_int(KEY_NIGHT_HOUR, hour);
  model->night_hour = hour;
}

void model_set_updated(Model *model, time_t updated) {
  persist_write_int(KEY_UPDATED, (int32_t)updated);
  model->updated = updated;
}

void model_set_location(Model *model, const char *location) {
  snprintf(model->location, sizeof(model->location), "%s", location);
  persist_write_string(KEY_LOCATION, model->location);
}

void model_save_stopwatch(const Model *model) {
  persist_write_data(KEY_STOPWATCH, &model->stopwatch, sizeof(model->stopwatch));
}

// ---- Questions ----

bool model_needs_update(const Model *model, time_t now) {
  return times_needed(&model->times, now) || model->utc_offset != times_utc_offset(now) || now - model->weather.updated > WEATHER_OLD_SECONDS;
}

int model_omer_day(const Model *model, time_t now) {
  time_t day[ZmanCount];
  // After nightfall the times are already tomorrow's.
  if (times_of_day(&model->times, now, day)) return omer_day(times_civil_day(day[ZmanMidday]));
  return omer_day(times_hebrew_day(&model->times, now));
}

int64_t stopwatch_now_ms(void) {
  time_t seconds;
  uint16_t milliseconds;
  time_ms(&seconds, &milliseconds);
  return (int64_t)seconds * 1000 + milliseconds;
}

int64_t stopwatch_elapsed(const Stopwatch *stopwatch, int64_t now_ms) {
  const int64_t elapsed = stopwatch->running ? now_ms - stopwatch->started_ms : stopwatch->stopped_ms;
  return elapsed < 0 ? 0 : elapsed;
}
