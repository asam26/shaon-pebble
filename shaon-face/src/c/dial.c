#include "dial.h"

// The dial keeps the proportions of Shaon's second screen, scaled to 260 pixels.
#define ARC_RADIUS 118
#define ARC_WIDTH 4
#define DOTS_PER_TURN 125
#define NUMERAL_RADIUS 90
#define COVERED_ANGLE DEG_TO_TRIGANGLE(12)

#define TIME_OFFSET 34

// The hand is a yad, the pointer used for reading the Torah. All of these are
// distances from the center along the hand.
#define SHAFT_HALF_WIDTH 5
#define SHAFT_END 60
#define HUB_RADIUS 8

static GFont s_he_numeral;
static GFont s_he_time;
static GFont s_en_numeral;
static GFont s_en_time;

static GFont prv_font(uint32_t resource) {
  return fonts_load_custom_font(resource_get_handle(resource));
}

void dial_init(void) {
  s_he_numeral = prv_font(RESOURCE_ID_FONT_HE_24);
  s_he_time = prv_font(RESOURCE_ID_FONT_HE_TIME_48);
  s_en_numeral = prv_font(RESOURCE_ID_FONT_EN_NUM_17);
  s_en_time = prv_font(RESOURCE_ID_FONT_EN_TIME_36);
}

void dial_deinit(void) {
  fonts_unload_custom_font(s_he_numeral);
  fonts_unload_custom_font(s_he_time);
  fonts_unload_custom_font(s_en_numeral);
  fonts_unload_custom_font(s_en_time);
}

// ---- Geometry. Angles are Pebble angles: 0 at the top, clockwise. ----

static int prv_round_ratio(int32_t value) {
  return (value + (value >= 0 ? TRIG_MAX_RATIO / 2 : -TRIG_MAX_RATIO / 2)) / TRIG_MAX_RATIO;
}

// The point `along` pixels out from the center and `across` pixels to the side.
static GPoint prv_point(GPoint center, int32_t angle, int along, int across) {
  const int32_t sine = sin_lookup(angle);
  const int32_t cosine = cos_lookup(angle);
  return GPoint(center.x + prv_round_ratio(sine * along + cosine * across),
                center.y + prv_round_ratio(-cosine * along + sine * across));
}

static int32_t prv_wrap(int32_t angle) {
  angle %= TRIG_MAX_ANGLE;
  return angle < 0 ? angle + TRIG_MAX_ANGLE : angle;
}

// Noon at the top and midnight at the bottom.
static int32_t prv_clock_angle(time_t moment) {
  const struct tm *local = localtime(&moment);
  const int32_t seconds = local->tm_hour * 3600 + local->tm_min * 60 + local->tm_sec;
  return prv_wrap((int32_t)((int64_t)seconds * TRIG_MAX_ANGLE / DAY_SECONDS) - TRIG_MAX_ANGLE / 2);
}

typedef struct {
  int32_t sunrise;
  int32_t day_sweep;  // clockwise from sunrise to sunset, through the top
  bool halachic;
} DialShape;

// Angle for a position on the dial, in thousandths of an hour. On the halachic
// dial 0 is sunrise and 12000 is sunset; on the clock dial 0 is midnight.
static int32_t prv_hour_angle(const DialShape *shape, int32_t millihours) {
  if (!shape->halachic) {
    return prv_wrap((int32_t)((int64_t)millihours * TRIG_MAX_ANGLE / 24000) - TRIG_MAX_ANGLE / 2);
  }
  if (millihours < 12000) {
    return prv_wrap(shape->sunrise + (int32_t)((int64_t)millihours * shape->day_sweep / 12000));
  }
  const int32_t night_sweep = TRIG_MAX_ANGLE - shape->day_sweep;
  return prv_wrap(shape->sunrise + shape->day_sweep +
                  (int32_t)((int64_t)(millihours - 12000) * night_sweep / 12000));
}

// ---- Text ----

// Draws `text` centered on `x` with its middle at `y`. `height` is the line
// height that puts the middle of this font's letters at `y`. Hebrew is placed letter
// by letter from the right, so it does not depend on the firmware's own
// right-to-left support.
static void prv_draw_text(GContext *ctx, const char *text, GFont font, int x, int y, int height,
                          bool rtl) {
  const GRect room = GRect(0, 0, 260, 80);
  char glyph[5];
  if (!rtl) {
    const GSize size = graphics_text_layout_get_content_size(
        text, font, room, GTextOverflowModeWordWrap, GTextAlignmentLeft);
    graphics_draw_text(ctx, text, font, GRect(x - size.w / 2 - 2, y - height / 2, size.w + 4, height + 12),
                       GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    return;
  }

  for (int pass = 0, right = 0, width = 0; pass < 2; pass++) {
    if (pass == 1) right = x + width / 2;
    for (const char *at = text; *at;) {
      const int bytes = (*at & 0x80) ? 2 : 1;
      memcpy(glyph, at, bytes);
      glyph[bytes] = '\0';
      at += bytes;
      const GSize size = graphics_text_layout_get_content_size(
          glyph, font, room, GTextOverflowModeWordWrap, GTextAlignmentLeft);
      if (pass == 0) {
        width += size.w;
      } else {
        right -= size.w;
        graphics_draw_text(ctx, glyph, font, GRect(right - 3, y - height / 2, size.w + 6, height + 12),
                           GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
      }
    }
  }
}

// ---- Parts of the dial ----

static void prv_draw_arcs(GContext *ctx, GPoint center, const DialShape *shape) {
  graphics_context_set_fill_color(ctx, GColorBlack);
  const int32_t sunset = shape->sunrise + shape->day_sweep;
  const int outer = ARC_RADIUS + ARC_WIDTH / 2;
  const GRect circle = GRect(center.x - outer, center.y - outer, outer * 2 + 1, outer * 2 + 1);
  graphics_fill_radial(ctx, circle, GOvalScaleModeFitCircle, ARC_WIDTH, sunset,
                       shape->sunrise + TRIG_MAX_ANGLE);

  const int dots = DOTS_PER_TURN * shape->day_sweep / TRIG_MAX_ANGLE;
  for (int i = 1; i < dots; i++) {
    const int32_t angle = shape->sunrise + (int32_t)((int64_t)shape->day_sweep * i / dots);
    const GPoint dot = prv_point(center, angle, ARC_RADIUS, 0);
    graphics_fill_rect(ctx, GRect(dot.x - 1, dot.y - 1, 3, 3), 0, GCornerNone);
  }
}

static void prv_draw_tick(GContext *ctx, GPoint center, int32_t angle, int from, int to, int width) {
  graphics_context_set_stroke_width(ctx, width);
  graphics_draw_line(ctx, prv_point(center, angle, from, 0), prv_point(center, angle, to, 0));
}

// Numerals the hand is resting on are left out, so no scraps of them show around it.
static void prv_draw_hours(GContext *ctx, GPoint center, const DialShape *shape, int32_t hand) {
  for (int i = 0; i < DIAL_HOURS; i++) {
    const bool labelled = i % 3 == 0;
    const int32_t angle = prv_hour_angle(shape, i * 1000);
    prv_draw_tick(ctx, center, angle, ARC_RADIUS - 5, ARC_RADIUS - 13, labelled ? 3 : 1);
    const int32_t gap = prv_wrap(angle - hand);
    const bool covered = gap < COVERED_ANGLE || gap > TRIG_MAX_ANGLE - COVERED_ANGLE;
    if (!labelled || covered) continue;

    char label[8];
    const GPoint at = prv_point(center, angle, NUMERAL_RADIUS, 0);
    if (shape->halachic) {
      hebrew_numeral(i % 12 + 1, label, sizeof(label));
      prv_draw_text(ctx, label, s_he_numeral, at.x, at.y, 33, true);
    } else {
      snprintf(label, sizeof(label), "%d", i % 12 ? i % 12 : 12);
      prv_draw_text(ctx, label, s_en_numeral, at.x, at.y, 22, false);
    }
  }
}

typedef struct {
  int8_t along;
  int8_t across;
} HandPoint;

// The yad's own hand: a cuff, a fist with the thumb on one side and three
// curled fingers on the other, and the index finger that points at the time.
// The finger lies on the center line, so it is what marks the hour.
static const HandPoint POINTING_HAND[] = {
    {60, -5}, {62, -8}, {66, -8}, {67, -5}, {71, -6}, {76, -9}, {81, -9}, {83, -6},
    {86, -3}, {103, -2}, {105, 0}, {103, 2}, {89, 2}, {91, 4}, {90, 7}, {88, 8},
    {87, 10}, {83, 12}, {74, 11}, {69, 7}, {67, 5}, {66, 8}, {62, 8}, {60, 5},
};

// White lines that part the curled fingers, as from-to pairs.
static const HandPoint KNUCKLES[] = {{77, 3}, {89, 3}, {77, 7}, {88, 7}};

static void prv_fill_shape(GContext *ctx, GPoint center, int32_t angle, const HandPoint *shape, int count) {
  GPoint points[ARRAY_LENGTH(POINTING_HAND)];
  for (int i = 0; i < count; i++) points[i] = prv_point(center, angle, shape[i].along, shape[i].across);
  GPath path = {.num_points = count, .points = points};
  gpath_draw_filled(ctx, &path);
}

// One hand, one turn a day. The shaft is the battery: it is solid black to the
// cuff at full charge, and empties toward the center as the charge drops. The
// pointing hand stays solid, so the time reads at any charge.
static void prv_draw_yad(GContext *ctx, GPoint center, int32_t angle, int battery_percent) {
  static const HandPoint SHAFT[] = {
      {0, -SHAFT_HALF_WIDTH}, {SHAFT_END, -SHAFT_HALF_WIDTH}, {SHAFT_END, SHAFT_HALF_WIDTH}, {0, SHAFT_HALF_WIDTH}};
  graphics_context_set_fill_color(ctx, GColorWhite);
  prv_fill_shape(ctx, center, angle, SHAFT, ARRAY_LENGTH(SHAFT));

  const int filled = HUB_RADIUS + ((SHAFT_END - HUB_RADIUS) * battery_percent + 50) / 100;
  const HandPoint charge[] = {
      {0, -SHAFT_HALF_WIDTH}, {filled, -SHAFT_HALF_WIDTH}, {filled, SHAFT_HALF_WIDTH}, {0, SHAFT_HALF_WIDTH}};
  graphics_context_set_fill_color(ctx, GColorBlack);
  prv_fill_shape(ctx, center, angle, charge, ARRAY_LENGTH(charge));
  graphics_context_set_stroke_width(ctx, 1);
  for (int across = SHAFT_HALF_WIDTH - 1; across <= SHAFT_HALF_WIDTH; across++) {
    graphics_draw_line(ctx, prv_point(center, angle, 0, across), prv_point(center, angle, SHAFT_END, across));
    graphics_draw_line(ctx, prv_point(center, angle, 0, -across), prv_point(center, angle, SHAFT_END, -across));
  }

  // A white edge keeps the hand apart from a numeral it passes over.
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_context_set_stroke_width(ctx, 5);
  for (size_t i = 1; i < ARRAY_LENGTH(POINTING_HAND); i++) {
    graphics_draw_line(ctx, prv_point(center, angle, POINTING_HAND[i - 1].along, POINTING_HAND[i - 1].across),
                       prv_point(center, angle, POINTING_HAND[i].along, POINTING_HAND[i].across));
  }
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_fill_color(ctx, GColorBlack);
  prv_fill_shape(ctx, center, angle, POINTING_HAND, ARRAY_LENGTH(POINTING_HAND));
  for (size_t i = 0; i < ARRAY_LENGTH(KNUCKLES); i += 2) {
    graphics_draw_line(ctx, prv_point(center, angle, KNUCKLES[i].along, KNUCKLES[i].across),
                       prv_point(center, angle, KNUCKLES[i + 1].along, KNUCKLES[i + 1].across));
  }
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, center, HUB_RADIUS);
}

static void prv_clock_string(time_t now, char *buffer, size_t size) {
  const struct tm *local = localtime(&now);
  const int hour = clock_is_24h_style() ? local->tm_hour : (local->tm_hour + 11) % 12 + 1;
  snprintf(buffer, size, "%d:%02d", hour, local->tm_min);
}

void dial_draw(GContext *ctx, GRect bounds, const Store *store, time_t now, int battery_percent) {
  const GPoint center = GPoint(bounds.origin.x + bounds.size.w / 2, bounds.origin.y + bounds.size.h / 2);
  graphics_context_set_antialiased(ctx, false);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_text_color(ctx, GColorBlack);

  SunPhase phase;
  const bool have_sun = sun_phase_at(store->days, store->day_count, now, &phase);
  // Halachic hours need sunrise and sunset, so until the phone has sent them the
  // face shows the plain 24-hour clock in either language.
  const bool halachic = store->hebrew && have_sun;

  DialShape shape = {.halachic = halachic};
  int32_t hand;
  char digits[16];
  if (halachic) {
    shape.day_sweep = (int32_t)((int64_t)(phase.sunset - phase.sunrise) * TRIG_MAX_ANGLE / DAY_SECONDS);
    shape.sunrise = prv_wrap(-shape.day_sweep / 2);
    hand = prv_hour_angle(&shape, halachic_millihours(&phase, now));
    halachic_time_string(&phase, now, digits, sizeof(digits));
  } else {
    if (have_sun) {
      shape.sunrise = prv_clock_angle(phase.sunrise);
      shape.day_sweep = prv_wrap(prv_clock_angle(phase.sunset) - shape.sunrise);
    }
    hand = prv_clock_angle(now);
    prv_clock_string(now, digits, sizeof(digits));
  }

  if (have_sun) {
    prv_draw_arcs(ctx, center, &shape);
    prv_draw_tick(ctx, center, shape.sunrise, 127, ARC_RADIUS - 13, 3);
    prv_draw_tick(ctx, center, shape.sunrise + shape.day_sweep, 127, ARC_RADIUS - 13, 3);
  }
  prv_draw_hours(ctx, center, &shape, hand);

  // The digital time goes in the half the hand is not in, close to the center.
  const int time_y = center.y + (cos_lookup(hand) > 0 ? TIME_OFFSET : -TIME_OFFSET);
  if (halachic) {
    prv_draw_text(ctx, digits, s_he_time, center.x, time_y, 64, true);
  } else {
    prv_draw_text(ctx, digits, s_en_time, center.x, time_y, 45, false);
  }

  prv_draw_yad(ctx, center, hand, battery_percent);
}
