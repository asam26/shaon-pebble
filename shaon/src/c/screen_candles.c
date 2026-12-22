#include "icons.h"
#include "screens.h"

void screen_candles(const Canvas *canvas, int minutes, time_t candles) {
  const Fonts *fonts = canvas->fonts;
  icon_candle(canvas, 108, 92);
  icon_candle(canvas, 152, 92);
  if (minutes >= 60) {
    canvas_text(canvas, 146, "שעה", fonts->he44, "1 hour", fonts->en_bold44);
  } else if (minutes >= 18) {
    canvas_text(canvas, 146, "יח דקות", fonts->he44, "18 min", fonts->en_bold44);
  } else {
    canvas_text(canvas, 146, "ג דקות", fonts->he44, "3 min", fonts->en_bold44);
  }
  canvas_text(canvas, 178, "להדלקת נרות", fonts->he24, "to candle lighting", fonts->en_bold20);
  char text[16];
  format_time(canvas, candles, true, text, sizeof(text));
  canvas_text(canvas, 206, text, fonts->he24, text, fonts->en_bold20);
}
