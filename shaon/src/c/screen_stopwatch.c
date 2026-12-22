#include "screens.h"

#define MARKS 60
#define MARK_OUTER 124
#define MARK_INNER 119
#define FILLED_INNER 111

void screen_stopwatch(const Canvas *canvas) {
  const Fonts *fonts = canvas->fonts;
  const Stopwatch *stopwatch = &canvas->model->stopwatch;
  const int64_t elapsed = stopwatch_elapsed(stopwatch, stopwatch_now_ms());
  const int seconds = (int)(elapsed / 1000);
  const bool used = elapsed > 0 || stopwatch->running;

  for (int i = 0; i < MARKS; i++) {
    const bool filled = used && i <= seconds % 60;
    const int32_t angle = i * TRIG_MAX_ANGLE / MARKS;
    graphics_context_set_stroke_width(canvas->ctx, filled ? 3 : 1);
    graphics_draw_line(canvas->ctx, draw_polar(angle, filled ? FILLED_INNER : MARK_INNER),
                       draw_polar(angle, MARK_OUTER));
  }
  graphics_context_set_stroke_width(canvas->ctx, 1);

  canvas_text(canvas, 76, "שעון עצר", fonts->he24, "Stopwatch", fonts->en_bold20);
  char text[24];
  if (seconds < 3600) {
    snprintf(text, sizeof(text), "%02d:%02d", seconds / 60, seconds % 60);
    text_draw(canvas->ctx, text, fonts->en_bold62, CENTER, 151, TextCenter);
  } else {
    snprintf(text, sizeof(text), "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
    text_draw(canvas->ctx, text, fonts->en_bold44, CENTER, 145, TextCenter);
  }

  if (stopwatch->running) {
    canvas_text(canvas, 194, "לחיצה לעצירה", fonts->he20, "Select to stop", fonts->en15);
  } else if (used) {
    canvas_text(canvas, 194, "לחיצה ארוכה לאיפוס", fonts->he20, "Hold Select to reset", fonts->en15);
  } else {
    canvas_text(canvas, 194, "לחיצה להתחלה", fonts->he20, "Select to start", fonts->en15);
  }
}
