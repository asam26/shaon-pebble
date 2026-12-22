#include "common/update.h"
#include "screens.h"

#define FIRST_BASELINE 104
#define ROW_HEIGHT 26
#define ROW_HALF_WIDTH 97
#define LABEL_GAP 10
#define WEEK_DAYS 7

// "Jan 3", or the Hebrew date.
static void prv_format_date(const Canvas *canvas, int32_t civil_day, char *buffer, size_t size) {
  if (canvas->model->hebrew) {
    const HebrewDate date = hebrew_date(civil_day);
    char numeral[12];
    hebrew_marked_numeral(date.day, numeral, sizeof(numeral));
    snprintf(buffer, size, "%s %s", numeral, hebrew_month_name(date, true));
  } else {
    // Noon, so that no time zone turns it into another day.
    const time_t noon = (time_t)(civil_day - times_civil_day(canvas->now)) * SECONDS_PER_DAY +
                        time_start_of_today() + SECONDS_PER_DAY / 2;
    const struct tm *local = localtime(&noon);
    char month[8];
    strftime(month, sizeof(month), "%b", local);
    snprintf(buffer, size, "%s %d", month, local->tm_mday);
  }
}

static void prv_format_updated(const Canvas *canvas, char *buffer, size_t size) {
  const bool hebrew = canvas->model->hebrew;
  const time_t updated = canvas->model->updated;
  const int days_ago = times_civil_day(canvas->now) - times_civil_day(updated);
  if (!updated) {
    snprintf(buffer, size, "%s", hebrew ? "עוד לא" : "Never");
  } else if (days_ago == 0) {
    format_time(canvas, updated, true, buffer, size);
  } else if (days_ago > 0 && days_ago < WEEK_DAYS) {
    char when[16];
    format_time(canvas, updated, true, when, sizeof(when));
    snprintf(buffer, size, "%s %s", weekday_name(weekday_of(times_civil_day(updated)), hebrew), when);
  } else {
    prv_format_date(canvas, times_civil_day(updated), buffer, size);
  }
}

// The value may be in Latin letters in either language. A long one is cut to fit.
static void prv_draw_row(const Canvas *canvas, int row, const char *hebrew, const char *english, char *value,
                         TextFont value_font) {
  const bool in_hebrew = canvas->model->hebrew;
  const TextFont label_font = in_hebrew ? canvas->fonts->he20 : canvas->fonts->en15;
  const char *label = in_hebrew ? hebrew : english;
  const int baseline = FIRST_BASELINE + row * ROW_HEIGHT;
  const int room = 2 * ROW_HALF_WIDTH - LABEL_GAP - text_width(label, label_font);
  for (size_t length = strlen(value); length > 3 && text_width(value, value_font) > room; length--) {
    snprintf(value + length - 4, 4, "...");
  }
  text_draw(canvas->ctx, label, label_font, CENTER + (in_hebrew ? ROW_HALF_WIDTH : -ROW_HALF_WIDTH), baseline,
            in_hebrew ? TextRight : TextLeft);
  text_draw(canvas->ctx, value, value_font, CENTER + (in_hebrew ? -ROW_HALF_WIDTH : ROW_HALF_WIDTH), baseline,
            in_hebrew ? TextLeft : TextRight);
}

static void prv_draw_action(const Canvas *canvas, bool connected) {
  const Fonts *fonts = canvas->fonts;
  if (update_running()) {
    canvas_text(canvas, 216, "מתעדכן", fonts->he20, "Updating", fonts->en15);
  } else if (!connected) {
    canvas_text(canvas, 216, "לעדכון יש לחבר טלפון", fonts->he20, "Connect to update", fonts->en15);
  } else if (update_failed()) {
    canvas_text(canvas, 212, "העדכון לא הושלם", fonts->he20, "Update did not finish", fonts->en15);
    canvas_text(canvas, 232, "לחיצה לניסיון נוסף", fonts->he20, "Select to retry", fonts->en15);
  } else {
    canvas_text(canvas, 216, "לחיצה לעדכון", fonts->he20, "Select to update now", fonts->en15);
  }
}

void screen_utilities(const Canvas *canvas) {
  const Fonts *fonts = canvas->fonts;
  const Model *model = canvas->model;
  const TextFont value_font = model->hebrew ? fonts->he20 : fonts->en_bold15;
  // Apps cannot see airplane mode, only whether the phone is there.
  const bool connected = connection_service_peek_pebble_app_connection();
  char value[40];

  canvas_text(canvas, 44, "כלים", fonts->he20, "Utilities", fonts->en15);
  canvas_text(canvas, 70, connected ? "הטלפון מחובר" : "אין חיבור לטלפון", fonts->he28,
              connected ? "Phone connected" : "No phone connection", fonts->en_bold20);
  draw_rule(canvas->ctx, 80, 10);

  prv_format_updated(canvas, value, sizeof(value));
  prv_draw_row(canvas, 0, "עודכן", "Updated", value, value_font);

  if (model->location[0]) {
    snprintf(value, sizeof(value), "%s", model->location);
    prv_draw_row(canvas, 1, "מיקום", "Location", value, fonts->en_bold15);
  } else {
    snprintf(value, sizeof(value), "%s", model->hebrew ? "לא ידוע" : "Unknown");
    prv_draw_row(canvas, 1, "מיקום", "Location", value, value_font);
  }

  int32_t last_day;
  if (times_last_day(&model->times, &last_day)) {
    prv_format_date(canvas, last_day, value, sizeof(value));
  } else {
    snprintf(value, sizeof(value), "%s", model->hebrew ? "אין" : "None");
  }
  prv_draw_row(canvas, 2, "זמנים עד", "Times through", value, value_font);

  snprintf(value, sizeof(value), "%d%%", battery_state_service_peek().charge_percent);
  prv_draw_row(canvas, 3, "סוללה", "Battery", value, fonts->en_bold15);

  prv_draw_action(canvas, connected);
}
