#include "canvas.h"

void fonts_load(Fonts *fonts) {
  *fonts = (Fonts){
      .he20 = text_font_load(RESOURCE_ID_FONT_HE_20, 20),
      .he24 = text_font_load(RESOURCE_ID_FONT_HE_24, 24),
      .he28 = text_font_load(RESOURCE_ID_FONT_HE_28, 28),
      .he34 = text_font_load(RESOURCE_ID_FONT_HE_34, 34),
      .he44 = text_font_load(RESOURCE_ID_FONT_HE_44, 44),
      .he70 = text_font_load(RESOURCE_ID_FONT_HE_70, 70),
      .he_letter = text_font_load(RESOURCE_ID_FONT_HE_LETTER_108, 108),
      .en15 = text_font_load(RESOURCE_ID_FONT_EN_15, 15),
      .en_bold15 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_15, 15),
      .en_bold20 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_20, 20),
      .en_bold28 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_28, 28),
      .en_bold44 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_44, 44),
      .en_bold62 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_62, 62),
  };
}

void fonts_unload(Fonts *fonts) {
  TextFont *const all[] = {&fonts->he20,      &fonts->he24,      &fonts->he28,      &fonts->he34,
                           &fonts->he44,      &fonts->he70,      &fonts->he_letter, &fonts->en15,
                           &fonts->en_bold15, &fonts->en_bold20, &fonts->en_bold28, &fonts->en_bold44,
                           &fonts->en_bold62};
  for (size_t i = 0; i < ARRAY_LENGTH(all); i++) text_font_unload(all[i]);
}

void canvas_text_at(const Canvas *canvas, int x, int baseline, const char *hebrew, TextFont hebrew_font,
                    const char *english, TextFont english_font) {
  if (canvas->model->hebrew) {
    text_draw(canvas->ctx, hebrew, hebrew_font, x, baseline, TextCenter);
  } else {
    text_draw(canvas->ctx, english, english_font, x, baseline, TextCenter);
  }
}

void canvas_text(const Canvas *canvas, int baseline, const char *hebrew, TextFont hebrew_font,
                 const char *english, TextFont english_font) {
  canvas_text_at(canvas, CENTER, baseline, hebrew, hebrew_font, english, english_font);
}

int32_t canvas_ring_angle(const Canvas *canvas, int32_t angle) {
  return canvas->model->hebrew ? TRIG_MAX_ANGLE - angle : angle;
}

void canvas_message(const Canvas *canvas, const char *const hebrew[2], const char *const english[2]) {
  canvas_text(canvas, 128, hebrew[0], canvas->fonts->he28, english[0], canvas->fonts->en_bold20);
  canvas_text(canvas, 156, hebrew[1], canvas->fonts->he24, english[1], canvas->fonts->en15);
}

void canvas_waiting_for_phone(const Canvas *canvas) {
  canvas_message(canvas, (const char *const[]){"ממתין לטלפון", "לקבלת הזמנים"},
                 (const char *const[]){"Waiting for your phone", "to send the times"});
}

void format_time(const Canvas *canvas, time_t moment, bool with_am_pm, char *buffer, size_t size) {
  SunPhase phase;
  if (canvas->model->hebrew &&
      sun_phase_at(canvas->model->times.sun, canvas->model->times.day_count, moment, &phase)) {
    halachic_time_string(&phase, moment, buffer, size);
    return;
  }
  const struct tm *local = localtime(&moment);
  if (clock_is_24h_style()) {
    snprintf(buffer, size, "%d:%02d", local->tm_hour, local->tm_min);
  } else {
    snprintf(buffer, size, "%d:%02d%s", (local->tm_hour + 11) % 12 + 1, local->tm_min,
             with_am_pm ? (local->tm_hour < 12 ? " AM" : " PM") : "");
  }
}

void format_days_away(bool hebrew, int days, char *buffer, size_t size) {
  if (days <= 0) {
    snprintf(buffer, size, "%s", hebrew ? "היום" : "today");
  } else if (days == 1) {
    snprintf(buffer, size, "%s", hebrew ? "מחר" : "tomorrow");
  } else if (!hebrew) {
    snprintf(buffer, size, "in %d days", days);
  } else if (days == 2) {
    snprintf(buffer, size, "בעוד יומיים");
  } else {
    char numeral[8];
    hebrew_numeral(days, numeral, sizeof(numeral));
    snprintf(buffer, size, "בעוד %s ימים", numeral);
  }
}

const char *weekday_name(int weekday, bool hebrew) {
  static const char *const ENGLISH[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char *const HEBREW[] = {"א׳", "ב׳", "ג׳", "ד׳", "ה׳", "ו׳", "שבת"};
  return (hebrew ? HEBREW : ENGLISH)[weekday];
}

const char *hebrew_month_name(HebrewDate date, bool hebrew) {
  static const char *const ENGLISH[] = {"Nisan", "Iyar", "Sivan", "Tammuz", "Av", "Elul", "Tishrei",
                                        "Cheshvan", "Kislev", "Tevet", "Shevat", "Adar", "Adar II"};
  static const char *const HEBREW[] = {"ניסן", "אייר", "סיון", "תמוז", "אב", "אלול", "תשרי",
                                       "חשון", "כסלו", "טבת", "שבט", "אדר", "אדר ב׳"};
  if (date.month == ADAR && hebrew_leap_year(date.year)) return hebrew ? "אדר א׳" : "Adar I";
  return (hebrew ? HEBREW : ENGLISH)[date.month - 1];
}
