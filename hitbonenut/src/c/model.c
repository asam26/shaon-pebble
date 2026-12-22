#include "model.h"

#include "common/update.h"

enum {
  KEY_HEBREW = 1, KEY_ZMANIM, KEY_QUIET, KEY_ISRAEL, KEY_PARASHOT, KEY_MIZRACH, KEY_BUZZES, KEY_NIGHT_HOUR,
  KEY_UTC_OFFSET
};

#define PARASHA_BYTES 3
#define DOUBLED_FLAG 0x80
#define MIZRACH_BYTES 4
#define WEEK_DAYS 7

#define MORNING_HOUR 6
#define LATE_MORNING_HOUR 10
#define EVENING_HOUR 18

// ---- Bytes from the phone ----

// A week is its Shabbat, in days since 1970, and the number of its portion.
static void prv_decode_parashot(Model *model, const uint8_t *bytes, size_t length) {
  const int32_t first_day = civil_day_number(1970, 1, 1);
  size_t count = 0;
  for (size_t at = 0; at + PARASHA_BYTES <= length && count < MAX_PARASHOT; at += PARASHA_BYTES) {
    const uint8_t parasha = bytes[at + 2] & ~DOUBLED_FLAG;
    if (parasha >= PARASHA_COUNT) continue;
    model->weeks[count++] = (ParashaWeek){
        .shabbat = first_day + (uint16_t)read_i16(bytes + at),
        .parasha = parasha,
        .doubled = (bytes[at + 2] & DOUBLED_FLAG) && parasha + 1 < PARASHA_COUNT,
    };
  }
  model->week_count = count;
}

// Both directions come in tenths of a degree.
static void prv_decode_mizrach(Model *model, const uint8_t *bytes, size_t length) {
  if (length < MIZRACH_BYTES) return;
  model->jerusalem = read_i16(bytes) * TRIG_MAX_ANGLE / 3600;
  model->declination = read_i16(bytes + 2) * TRIG_MAX_ANGLE / 3600;
  model->has_place = true;
}

// ---- Loading and saving ----

static void prv_save(uint32_t key, const void *bytes, size_t length) {
  const int written = persist_write_data(key, bytes, length);
  if (written != (int)length) APP_LOG(APP_LOG_LEVEL_ERROR, "Could not save key %d: %d", (int)key, written);
}

static void prv_load_buzzes(Model *model) {
  if (persist_read_data(KEY_BUZZES, &model->buzzes, sizeof(model->buzzes)) == sizeof(model->buzzes)) return;
  model->buzzes = (BuzzPlan){.seed = (uint32_t)rand() ^ (uint32_t)time(NULL)};
  prv_save(KEY_BUZZES, &model->buzzes, sizeof(model->buzzes));
}

void model_load(Model *model) {
  static uint8_t bytes[PERSIST_DATA_MAX_LENGTH];
  *model = (Model){.hebrew = true, .night_hour = DEFAULT_NIGHT_HOUR};
  if (persist_exists(KEY_HEBREW)) model->hebrew = persist_read_bool(KEY_HEBREW);
  if (persist_exists(KEY_NIGHT_HOUR)) model->night_hour = persist_read_int(KEY_NIGHT_HOUR);
  model->utc_offset = persist_read_int(KEY_UTC_OFFSET);
  model->israel = persist_read_bool(KEY_ISRAEL);

  int length = persist_read_data(KEY_ZMANIM, bytes, sizeof(bytes));
  if (length > 0) times_decode_zmanim(&model->times, bytes, length);
  length = persist_read_data(KEY_QUIET, bytes, sizeof(bytes));
  if (length > 0) times_decode_quiet(&model->times, bytes, length);
  length = persist_read_data(KEY_PARASHOT, bytes, sizeof(bytes));
  if (length > 0) prv_decode_parashot(model, bytes, length);
  length = persist_read_data(KEY_MIZRACH, bytes, sizeof(bytes));
  if (length > 0) prv_decode_mizrach(model, bytes, length);
  prv_load_buzzes(model);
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

void model_set_night_hour(Model *model, int hour) {
  persist_write_int(KEY_NIGHT_HOUR, hour);
  model->night_hour = hour;
}

void model_set_parashot(Model *model, const uint8_t *bytes, size_t length) {
  prv_save(KEY_PARASHOT, bytes, length);
  prv_decode_parashot(model, bytes, length);
}

void model_set_mizrach(Model *model, const uint8_t *bytes, size_t length) {
  prv_save(KEY_MIZRACH, bytes, length);
  prv_decode_mizrach(model, bytes, length);
}

void model_mark_buzzed(Model *model, Prayer prayer, int32_t civil_day) {
  model->buzzes.last_buzzed[prayer] = civil_day;
  prv_save(KEY_BUZZES, &model->buzzes, sizeof(model->buzzes));
}

// ---- Questions ----

bool model_needs_update(const Model *model, time_t now) {
  return times_needed(&model->times, now) || model->utc_offset != times_utc_offset(now) || !model->has_place || model->week_count == 0;
}

Period model_period(const Model *model, time_t now) {
  time_t day[ZmanCount];
  if (times_of_day(&model->times, now, day)) {
    // After nightfall the times are already tomorrow's.
    if (now < day[ZmanDawn]) return PeriodNight;
    return now < day[ZmanShema] ? PeriodMorning : PeriodDay;
  }
  const int hour = localtime(&now)->tm_hour;
  if (hour < MORNING_HOUR || hour >= EVENING_HOUR) return PeriodNight;
  return hour < LATE_MORNING_HOUR ? PeriodMorning : PeriodDay;
}

const Quote *model_quote(const Model *model, time_t now) {
  const int32_t today = times_hebrew_day(&model->times, now);
  for (size_t i = 0; i < model->week_count; i++) {
    const ParashaWeek week = model->weeks[i];
    if (week.shabbat < today) continue;
    // The last portion is read on Simchat Torah, never on a Shabbat of its own.
    const HebrewDate date = hebrew_date(today);
    if (week.parasha == 0 && date.month == TISHREI && date.day <= (model->israel ? 22 : 23)) {
      return &QUOTES[PARASHA_COUNT - 1];
    }
    const bool second_part = week.doubled && week.shabbat - today < WEEK_DAYS - 3;
    return &QUOTES[week.parasha + (second_part ? 1 : 0)];
  }
  return NULL;
}
