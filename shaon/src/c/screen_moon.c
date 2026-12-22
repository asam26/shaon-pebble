#include "screens.h"

#define MOON_X CENTER
#define MOON_Y 62
#define MOON_RADIUS 42

// The new moon of 6 January 2000, and the average time between new moons.
#define KNOWN_NEW_MOON 947182440
#define LUNAR_MONTH_SECONDS 2551443
// Kiddush Levana closes halfway from one molad to the next.
#define LEVANA_CLOSES_SECONDS (14 * DAY_SECONDS + 18 * 3600 + 22 * 60)

typedef struct {
  int8_t x;
  int8_t y;
  int8_t radius;
} Crater;

static const Crater CRATERS[] = {{-12, -14, 13}, {10, -6, 10}, {-16, 10, 9}, {4, 16, 7}, {18, -20, 5}};

static bool prv_in_crater(int x, int y) {
  for (size_t i = 0; i < ARRAY_LENGTH(CRATERS); i++) {
    const int dx = x - CRATERS[i].x;
    const int dy = y - CRATERS[i].y;
    if (dx * dx + dy * dy <= CRATERS[i].radius * CRATERS[i].radius) return true;
  }
  return false;
}

static void prv_draw_moon(const Canvas *canvas) {
  const int64_t age = (canvas->now - KNOWN_NEW_MOON) % LUNAR_MONTH_SECONDS;
  const int32_t turn = (int32_t)(age * TRIG_MAX_ANGLE / LUNAR_MONTH_SECONDS);
  const bool waxing = turn < TRIG_MAX_ANGLE / 2;
  const int32_t edge_ratio = cos_lookup(turn);

  for (int y = -MOON_RADIUS; y <= MOON_RADIUS; y++) {
    int half = 0;
    while ((half + 1) * (half + 1) + y * y <= MOON_RADIUS * MOON_RADIUS) half++;
    // The edge of the light, on the side the moon is growing or shrinking from.
    const int edge = edge_ratio * half / TRIG_MAX_RATIO;
    for (int x = -half; x <= half; x++) {
      const bool lit = waxing ? x > edge : x < -edge;
      const bool speck = ((x + MOON_X) & 1) == 0 && ((y + MOON_Y) & 1) == 0 && prv_in_crater(x, y);
      if (!lit || speck) graphics_draw_pixel(canvas->ctx, GPoint(MOON_X + x, MOON_Y + y));
    }
  }
  graphics_context_set_stroke_width(canvas->ctx, 2);
  graphics_draw_circle(canvas->ctx, GPoint(MOON_X, MOON_Y), MOON_RADIUS);
  graphics_context_set_stroke_width(canvas->ctx, 1);
}

// The night a moment belongs to, named by the weekday it opens on. By day, that
// is the coming night, or the one just past when `before` is set.
static int prv_night_weekday(const Canvas *canvas, time_t moment, bool before) {
  SunPhase phase;
  time_t evening = moment;
  if (sun_phase_at(canvas->model->times.sun, canvas->model->times.day_count, moment, &phase)) {
    if (!phase.is_day) {
      evening = phase.start;
    } else {
      evening = before ? phase.start - DAY_SECONDS / 2 : phase.end;
    }
  }
  return weekday_of(times_civil_day(evening));
}

static void prv_draw_levana(const Canvas *canvas, HebrewDate today) {
  static const char *const ENGLISH[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  // A Hebrew night takes the name of the day that follows it.
  static const char *const HEBREW[] = {"ליל ב׳", "ליל ג׳", "ליל ד׳", "ליל ה׳", "ליל ו׳", "ליל שבת", "מוצאי שבת"};

  time_t molad = hebrew_molad(today.year, today.month);
  if (canvas->now >= molad + LEVANA_CLOSES_SECONDS) {
    const HebrewDate next = hebrew_next_month(today);
    molad = hebrew_molad(next.year, next.month);
  }
  const time_t opens = molad + canvas->model->levana_days * DAY_SECONDS;
  const bool open = canvas->now >= opens;
  const int night = open ? prv_night_weekday(canvas, molad + LEVANA_CLOSES_SECONDS, true)
                         : prv_night_weekday(canvas, opens, false);

  char hebrew[40];
  char english[32];
  snprintf(hebrew, sizeof(hebrew), "%s%s", open ? "עד " : "מ", HEBREW[night]);
  snprintf(english, sizeof(english), "%s %s night", open ? "until" : "from", ENGLISH[night]);
  canvas_text(canvas, 168, "קידוש לבנה", canvas->fonts->he24, "Kiddush Levana", canvas->fonts->en_bold15);
  canvas_text(canvas, 187, hebrew, canvas->fonts->he20, english, canvas->fonts->en15);
}

static void prv_draw_rosh_chodesh(const Canvas *canvas, HebrewDate today, int32_t today_number) {
  // A month of 30 days gives its last day to the next Rosh Chodesh.
  int32_t first = today_number;
  HebrewDate month = today;
  if (today.day != 1) {
    month = hebrew_next_month(today);
    first = hebrew_day_number(month);
    if (hebrew_month_length(today.year, today.month) == 30) first--;
  }
  const bool new_year = month.month == TISHREI;
  if (new_year) first = hebrew_day_number(month);

  char hebrew[40];
  char english[32];
  char when[32];
  snprintf(hebrew, sizeof(hebrew), "ראש חודש %s", hebrew_month_name(month, true));
  snprintf(english, sizeof(english), "Rosh Chodesh %s", hebrew_month_name(month, false));
  if (first <= today_number) {
    format_days_away(canvas->model->hebrew, 0, when, sizeof(when));
  } else {
    format_days_away(canvas->model->hebrew, first - times_civil_day(canvas->now), when, sizeof(when));
  }
  canvas_text(canvas, 212, new_year ? "ראש השנה" : hebrew, canvas->fonts->he20,
              new_year ? "Rosh Hashanah" : english, canvas->fonts->en_bold15);
  canvas_text(canvas, 231, when, canvas->fonts->he20, when, canvas->fonts->en15);
}

void screen_moon(const Canvas *canvas) {
  const int32_t today_number = times_hebrew_day(&canvas->model->times, canvas->now);
  const HebrewDate today = hebrew_date(today_number);
  prv_draw_moon(canvas);

  char numeral[16];
  char hebrew[40];
  char english[24];
  hebrew_marked_numeral(today.day, numeral, sizeof(numeral));
  snprintf(hebrew, sizeof(hebrew), "%s %s", numeral, hebrew_month_name(today, true));
  snprintf(english, sizeof(english), "%d %s", today.day, hebrew_month_name(today, false));
  canvas_text(canvas, 134, hebrew, canvas->fonts->he28, english, canvas->fonts->en_bold20);
  draw_rule(canvas->ctx, 145, 14);
  prv_draw_levana(canvas, today);
  prv_draw_rosh_chodesh(canvas, today, today_number);
}
