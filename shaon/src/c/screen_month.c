#include "screens.h"

#define MONTHS 12
#define RING_RADIUS 120
#define ARC_HALF_SWEEP DEG_TO_TRIGANGLE(12)

typedef struct {
  const char *letter;
  const char *english_quality;
  const char *hebrew_quality;
  const char *english_sign;
  const char *hebrew_sign;
} MonthLetter;

// Sefer Yetzirah, Gra version, chapter 5. From Nisan.
static const MonthLetter LETTERS[MONTHS] = {
    {"ה", "Speech", "שיחה", "Sign: Lamb", "מזל טלה"},       {"ו", "Thought", "הרהור", "Sign: Ox", "מזל שור"},
    {"ז", "Walking", "הלוך", "Sign: Twins", "מזל תאומים"},  {"ח", "Sight", "ראיה", "Sign: Crab", "מזל סרטן"},
    {"ט", "Hearing", "שמיעה", "Sign: Lion", "מזל אריה"},    {"י", "Action", "מעשה", "Sign: Maiden", "מזל בתולה"},
    {"ל", "Intimacy", "תשמיש", "Sign: Scales", "מזל מאזנים"}, {"נ", "Smell", "ריח", "Sign: Scorpion", "מזל עקרב"},
    {"ס", "Sleep", "שינה", "Sign: Bow", "מזל קשת"},         {"ע", "Anger", "רוגז", "Sign: Goat", "מזל גדי"},
    {"צ", "Taste", "לעיטה", "Sign: Bucket", "מזל דלי"},     {"ק", "Laughter", "שחוק", "Sign: Fish", "מזל דגים"},
};

static void prv_draw_ring(const Canvas *canvas, int month) {
  for (int i = 0; i < MONTHS; i++) {
    const int width = i == month ? 9 : 2;
    const int outer = RING_RADIUS + width / 2;
    const int32_t middle = canvas_ring_angle(canvas, (2 * i + 1) * TRIG_MAX_ANGLE / (2 * MONTHS));
    graphics_fill_radial(canvas->ctx, GRect(CENTER - outer, CENTER - outer, outer * 2 + 1, outer * 2 + 1),
                         GOvalScaleModeFitCircle, width, middle - ARC_HALF_SWEEP, middle + ARC_HALF_SWEEP);
  }
}

void screen_month(const Canvas *canvas) {
  const HebrewDate today = hebrew_date(times_hebrew_day(&canvas->model->times, canvas->now));
  const int month = (today.month > ADAR ? ADAR : today.month) - 1;  // both Adars share one letter
  const MonthLetter *letter = &LETTERS[month];
  const Fonts *fonts = canvas->fonts;

  prv_draw_ring(canvas, month);
  canvas_text(canvas, 62, hebrew_month_name(today, true), fonts->he28, hebrew_month_name(today, false),
              fonts->en_bold20);
  text_draw(canvas->ctx, letter->letter, fonts->he_letter, CENTER, 150, TextCenter);
  canvas_text(canvas, 188, letter->hebrew_quality, fonts->he34, letter->english_quality, fonts->en_bold28);
  canvas_text(canvas, 214, letter->hebrew_sign, fonts->he20, letter->english_sign, fonts->en15);
}
