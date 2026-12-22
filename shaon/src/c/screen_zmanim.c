#include "screens.h"

#define FIRST_BASELINE 69
#define ROW_HEIGHT 23
#define ROW_HALF_WIDTH 90

typedef struct {
  Zman zman;
  const char *hebrew;
  const char *english;
} Row;

static const Row ROWS[] = {
    {ZmanDawn, "עלות השחר", "Dawn"},
    {ZmanSunrise, "נץ החמה", "Sunrise"},
    {ZmanShema, "סוף זמן ק״ש", "Latest Shema"},
    {ZmanMidday, "חצות", "Midday"},
    {ZmanMincha, "מנחה גדולה", "Earliest Mincha"},
    {ZmanSunset, "שקיעה", "Sunset"},
    {ZmanNightfall, "צאת הכוכבים", "Nightfall"},
};

void screen_zmanim(const Canvas *canvas) {
  time_t times[ZmanCount];
  if (!times_of_day(&canvas->model->times, canvas->now, times)) {
    canvas_waiting_for_phone(canvas);
    return;
  }
  const Fonts *fonts = canvas->fonts;
  canvas_text(canvas, 38, "זמנים", fonts->he28, "Zmanim", fonts->en_bold20);
  draw_rule(canvas->ctx, 48, 14);

  bool found_next = false;
  for (int i = 0; i < (int)ARRAY_LENGTH(ROWS); i++) {
    const time_t moment = times[ROWS[i].zman];
    const int baseline = FIRST_BASELINE + i * ROW_HEIGHT;
    const bool next = !found_next && moment > canvas->now;
    if (next) {
      found_next = true;
      graphics_fill_rect(canvas->ctx, GRect(CENTER - ROW_HALF_WIDTH - 10, baseline - 17, ROW_HALF_WIDTH * 2 + 21, 24),
                         4, GCornersAll);
      graphics_context_set_text_color(canvas->ctx, GColorWhite);
    }
    char time_text[16];
    format_time(canvas, moment, false, time_text, sizeof(time_text));
    if (canvas->model->hebrew) {
      text_draw(canvas->ctx, ROWS[i].hebrew, fonts->he20, CENTER + ROW_HALF_WIDTH, baseline, TextRight);
      text_draw(canvas->ctx, time_text, fonts->he20, CENTER - ROW_HALF_WIDTH, baseline, TextLeft);
    } else {
      text_draw(canvas->ctx, ROWS[i].english, next ? fonts->en_bold15 : fonts->en15, CENTER - ROW_HALF_WIDTH, baseline,
                TextLeft);
      text_draw(canvas->ctx, time_text, fonts->en_bold15, CENTER + ROW_HALF_WIDTH, baseline, TextRight);
    }
    graphics_context_set_text_color(canvas->ctx, GColorBlack);
  }
}
