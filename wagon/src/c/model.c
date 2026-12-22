#include "model.h"

#include "common/hebrew_calendar.h"
#include "common/update.h"

enum { KEY_HEBREW = 1, KEY_NIGHT_HOUR, KEY_QUIET, KEY_TOLD, KEY_STORY };

#define ENOUGH_AHEAD_SECONDS (30 * SECONDS_PER_DAY)
// Without candle lighting times, rest begins and ends at these hours.
#define REST_BEGINS_HOUR 15
#define REST_ENDS_HOUR 22
#define SHABBAT 6

void model_load(Model *model) {
  static uint8_t bytes[PERSIST_DATA_MAX_LENGTH];
  *model = (Model){.hebrew = true, .night_hour = DEFAULT_NIGHT_HOUR, .story = -1};
  if (persist_exists(KEY_HEBREW)) model->hebrew = persist_read_bool(KEY_HEBREW);
  if (persist_exists(KEY_NIGHT_HOUR)) model->night_hour = persist_read_int(KEY_NIGHT_HOUR);
  if (persist_exists(KEY_STORY)) model->story = persist_read_int(KEY_STORY);
  model->told = (uint32_t)persist_read_int(KEY_TOLD);
  const int length = persist_read_data(KEY_QUIET, bytes, sizeof(bytes));
  if (length > 0) times_decode_quiet(&model->times, bytes, length);
}

void model_set_hebrew(Model *model, bool hebrew) {
  persist_write_bool(KEY_HEBREW, hebrew);
  model->hebrew = hebrew;
}

void model_set_night_hour(Model *model, int hour) {
  persist_write_int(KEY_NIGHT_HOUR, hour);
  model->night_hour = hour;
}

void model_set_quiet(Model *model, const uint8_t *bytes, size_t length) {
  const int written = persist_write_data(KEY_QUIET, bytes, length);
  if (written != (int)length) APP_LOG(APP_LOG_LEVEL_ERROR, "Could not save the candle lightings: %d", written);
  times_decode_quiet(&model->times, bytes, length);
}

void model_tell_story(Model *model) {
  const uint32_t all = (1u << STORY_COUNT) - 1;
  if ((model->told & all) == all) model->told = 0;
  int story;
  do {
    story = rand() % STORY_COUNT;
  } while (model->told & (1u << story) || story == model->story);
  model->told |= 1u << story;
  model->story = story;
  persist_write_int(KEY_TOLD, (int32_t)model->told);
  persist_write_int(KEY_STORY, story);
}

static time_t prv_last_known(const Model *model) {
  const size_t count = model->times.quiet_count;
  return count ? model->times.quiet[count - 1].end : 0;
}

bool model_needs_update(const Model *model, time_t now) {
  return prv_last_known(model) - now < ENOUGH_AHEAD_SECONDS;
}

static bool prv_rest_day(int32_t civil_day) {
  Holiday holiday;
  return weekday_of(civil_day) == SHABBAT || (holiday_on(civil_day, false, &holiday) && !holiday.fast);
}

bool model_resting(const Model *model, time_t now) {
  if (now < prv_last_known(model)) return times_shabbat_mode(&model->times, now);
  const int32_t today = times_civil_day(now);
  const int hour = localtime(&now)->tm_hour;
  return (prv_rest_day(today) && hour < REST_ENDS_HOUR) || (prv_rest_day(today + 1) && hour >= REST_BEGINS_HOUR);
}
