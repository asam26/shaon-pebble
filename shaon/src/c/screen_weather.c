#include "icons.h"
#include "screens.h"

#define COLUMN_WIDTH 36
#define LABEL_GAP 5
#define GROUP_GAP 12

// The forecast comes at night, so the top line says when.
static void prv_draw_updated(const Canvas *canvas, time_t updated, bool today) {
  char when[16];
  char hebrew[32];
  char english[32];
  if (today) {
    format_time(canvas, updated, true, when, sizeof(when));
    snprintf(hebrew, sizeof(hebrew), "עודכן %s", when);
    snprintf(english, sizeof(english), "Updated %s", when);
  } else {
    const int weekday = weekday_of(times_civil_day(updated));
    snprintf(hebrew, sizeof(hebrew), weekday == 6 ? "עודכן ב%s" : "עודכן ביום %s", weekday_name(weekday, true));
    snprintf(english, sizeof(english), "Updated %s", weekday_name(weekday, false));
  }
  canvas_text(canvas, 38, hebrew, canvas->fonts->he20, english, canvas->fonts->en15);
}

static void prv_draw_today(const Canvas *canvas, const Forecast *today) {
  static const char *const DIRECTIONS[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  const Fonts *fonts = canvas->fonts;
  char high[8];
  char low[8];
  char rain[8];
  char wind[8];
  snprintf(high, sizeof(high), "%d°", today->high);
  snprintf(low, sizeof(low), "%d°", today->low);
  snprintf(rain, sizeof(rain), "%d%%", today->rain);
  snprintf(wind, sizeof(wind), "%d %s", today->wind_speed, DIRECTIONS[today->wind_direction]);
  icon_sky(canvas, today->sky, 90, 80, 28);
  text_draw(canvas->ctx, high, fonts->en_bold44, 160, 97, TextCenter);

  static const char *const LABELS[] = {"Low", "Rain", "Wind"};
  static const char *const HEBREW_LABELS[] = {"נמוך", "גשם", "רוח"};
  const char *const values[] = {low, rain, wind};
  const TextFont label_font = canvas->model->hebrew ? fonts->he20 : fonts->en15;
  const char *const *labels = canvas->model->hebrew ? HEBREW_LABELS : LABELS;
  int width = 2 * GROUP_GAP;
  for (int i = 0; i < 3; i++) {
    width += text_width(labels[i], label_font) + LABEL_GAP + text_width(values[i], fonts->en_bold15);
  }
  // Hebrew runs from the right, each label before its value.
  const int direction = canvas->model->hebrew ? -1 : 1;
  const TextAlign align = canvas->model->hebrew ? TextRight : TextLeft;
  int x = CENTER - direction * width / 2;
  for (int i = 0; i < 3; i++) {
    text_draw(canvas->ctx, labels[i], label_font, x, 129, align);
    x += direction * (text_width(labels[i], label_font) + LABEL_GAP);
    text_draw(canvas->ctx, values[i], fonts->en_bold15, x, 129, align);
    x += direction * (text_width(values[i], fonts->en_bold15) + GROUP_GAP);
  }
}

void screen_weather(const Canvas *canvas) {
  const Weather *weather = &canvas->model->weather;
  const int32_t today = times_civil_day(canvas->now);
  const int days_old = weather->updated ? today - times_civil_day(weather->updated) : FORECAST_DAYS;
  if (days_old < 0 || days_old >= FORECAST_DAYS) {
    canvas_message(canvas, (const char *const[]){"ממתין לטלפון", "לקבלת מזג האוויר"},
                   (const char *const[]){"Waiting for your phone", "to send the weather"});
    return;
  }

  prv_draw_updated(canvas, weather->updated, days_old == 0);
  prv_draw_today(canvas, &weather->days[days_old]);
  draw_rule(canvas->ctx, 138, 10);

  // Days that have passed drop off, and the rest stay centered.
  const int count = FORECAST_DAYS - days_old;
  for (int i = 0; i < count; i++) {
    const Forecast *day = &weather->days[days_old + i];
    const int column = canvas->model->hebrew ? count - 1 - i : i;
    const int x = CENTER + (2 * column - (count - 1)) * COLUMN_WIDTH / 2;
    const int weekday = weekday_of(today + i);
    char text[16];
    canvas_text_at(canvas, x, 161, weekday_name(weekday, true), canvas->fonts->he20, weekday_name(weekday, false),
                   canvas->fonts->en15);
    icon_sky(canvas, day->sky, x, 179, 12);
    snprintf(text, sizeof(text), "%d°", day->high);
    text_draw(canvas->ctx, text, canvas->fonts->en_bold15, x + 2, 208, TextCenter);
    if (column > 0) {
      graphics_fill_rect(canvas->ctx, GRect(x - COLUMN_WIDTH / 2, 150, 1, 60), 0, GCornerNone);
    }
  }
}
