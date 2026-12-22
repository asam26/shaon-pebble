#pragma once

#include <pebble.h>

#include "common/hebrew_calendar.h"
#include "common/times.h"

#define FORECAST_DAYS 6
#define LOCATION_SIZE 32

typedef enum { SkyClear, SkyCloud, SkyRain, SkySnow } Sky;

typedef struct {
  Sky sky;
  int high;
  int low;
  int rain;  // chance in percent
  int wind_speed;
  int wind_direction;  // 0 for north to 7 for northwest
} Forecast;

typedef struct {
  time_t updated;  // 0 when there is none
  Forecast days[FORECAST_DAYS];  // from the day of the update
} Weather;

typedef struct {
  bool running;
  int64_t started_ms;  // when running, the moment it would have read zero
  int64_t stopped_ms;  // when stopped, what it reads
} Stopwatch;

// Everything the watch remembers.
typedef struct {
  bool hebrew;
  bool israel;
  int levana_days;  // days after the molad when Kiddush Levana opens, 3 or 7
  int night_hour;   // when the nightly update comes

  time_t updated;                // the last complete update, 0 for none
  char location[LOCATION_SIZE];  // a city or coordinates, in Latin letters
  int32_t utc_offset;            // where the times are for

  Times times;
  Weather weather;
  Stopwatch stopwatch;
} Model;

void model_load(Model *model);
void model_set_hebrew(Model *model, bool hebrew);
void model_set_zmanim(Model *model, const uint8_t *bytes, size_t length);
void model_set_quiet(Model *model, const uint8_t *bytes, size_t length);
void model_set_israel(Model *model, bool israel);
void model_set_levana_days(Model *model, int days);
void model_set_weather(Model *model, const uint8_t *bytes, size_t length);
void model_set_night_hour(Model *model, int hour);
void model_set_updated(Model *model, time_t updated);
void model_set_location(Model *model, const char *location);
void model_save_stopwatch(const Model *model);

// True when the watch is missing something the phone should send, or has not had
// an update for a while.
bool model_needs_update(const Model *model, time_t now);

// The Omer is counted from nightfall. 0 outside it.
int model_omer_day(const Model *model, time_t now);

int64_t stopwatch_elapsed(const Stopwatch *stopwatch, int64_t now_ms);
int64_t stopwatch_now_ms(void);
