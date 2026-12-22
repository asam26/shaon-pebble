#include "icons.h"
#include "screens.h"

void screen_steps(const Canvas *canvas) {
  const Fonts *fonts = canvas->fonts;
  const time_t midnight = time_start_of_today();
  icon_footprint(canvas, CENTER - 17, 72);
  icon_footprint(canvas, CENTER + 17, 56);

  if (!(health_service_metric_accessible(HealthMetricStepCount, midnight, canvas->now) &
        HealthServiceAccessibilityMaskAvailable)) {
    canvas_text(canvas, 142, "אין ספירת צעדים", fonts->he28, "No step count", fonts->en_bold20);
    canvas_text(canvas, 168, "יש להפעיל מעקב בריאות", fonts->he20, "Turn on Pebble Health", fonts->en15);
    return;
  }

  const int steps = (int)health_service_sum_today(HealthMetricStepCount);
  char text[16];
  if (steps >= 1000) {
    snprintf(text, sizeof(text), "%d,%03d", steps / 1000, steps % 1000);
  } else {
    snprintf(text, sizeof(text), "%d", steps);
  }
  text_draw(canvas->ctx, text, fonts->en_bold44, CENTER, 148, TextCenter);
  canvas_text(canvas, 182, "צעדים היום", fonts->he28, "steps today", fonts->en15);
}
