#include "screens.h"

#define SHABBAT 6

static void prv_draw_holiday(const Canvas *canvas) {
  const Fonts *fonts = canvas->fonts;
  const Holiday holiday = next_holiday(times_hebrew_day(&canvas->model->times, canvas->now), canvas->model->israel);
  if (holiday.fast) {
    canvas_text(canvas, 42, "הצום הבא", fonts->he24, "Next fast", fonts->en15);
  } else {
    canvas_text(canvas, 42, "החג הבא", fonts->he24, "Next holiday", fonts->en15);
  }
  draw_rule(canvas->ctx, 52, 14);
  canvas_text(canvas, 84, holiday.hebrew, fonts->he34, holiday.english, fonts->en_bold28);

  char when[40];
  const int days = holiday.day_number - times_civil_day(canvas->now);
  if (days == 1) {
    // Holidays open at sunset, so the day before is already the evening of.
    snprintf(when, sizeof(when), "%s", canvas->model->hebrew ? "הערב" : "begins tonight");
  } else {
    format_days_away(canvas->model->hebrew, days, when, sizeof(when));
  }
  canvas_text(canvas, 108, when, fonts->he20, when, fonts->en15);
}

static void prv_draw_candles(const Canvas *canvas) {
  const Fonts *fonts = canvas->fonts;
  const bool hebrew = canvas->model->hebrew;
  canvas_text(canvas, 147, "הדלקת נרות", fonts->he24, "Candle lighting", fonts->en15);

  time_t candles;
  if (!times_next_lighting(&canvas->model->times, canvas->now, &candles)) {
    canvas_text(canvas, 180, "ממתין לטלפון", fonts->he24, "Waiting for your phone", fonts->en_bold15);
    return;
  }
  char text[48];
  format_time(canvas, candles, true, text, sizeof(text));
  canvas_text(canvas, 186, text, fonts->he44, text, fonts->en_bold28);

  const int32_t evening = times_civil_day(candles);
  Holiday holiday;
  const char *name = hebrew ? "שבת" : "Shabbat";
  if (weekday_of(evening + 1) != SHABBAT && holiday_on(evening + 1, canvas->model->israel, &holiday)) {
    name = hebrew ? holiday.hebrew : holiday.english;
  }
  char when[32];
  format_days_away(hebrew, evening - times_civil_day(canvas->now), when, sizeof(when));
  snprintf(text, sizeof(text), "%s, %s", name, when);
  canvas_text(canvas, 210, text, fonts->he20, text, fonts->en15);
}

void screen_calendar(const Canvas *canvas) {
  prv_draw_holiday(canvas);
  draw_rule(canvas->ctx, 124, 14);
  prv_draw_candles(canvas);
}
