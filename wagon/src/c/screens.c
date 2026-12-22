#include "screens.h"

#include "common/draw.h"
#include "common/flow.h"
#include "common/halachic.h"

#define SKY_ROWS 72
#define WAGON_X 20
#define WAGON_ROWS 48  // from the top of the picture to the row under the wheels
#define MOON_RADIUS 11
#define STEP_MS 143     // of the horse
#define SHAKE_MS 71

static const GPoint STARS[] = {{60, 48},  {84, 26}, {108, 54}, {142, 18}, {150, 60},
                               {206, 58}, {222, 72}, {40, 68},  {186, 34}, {120, 38}};

void art_load(Art *art) {
  *art = (Art){
      .he20 = text_font_load(RESOURCE_ID_FONT_HE_20, 20),
      .he24 = text_font_load(RESOURCE_ID_FONT_HE_24, 24),
      .he28 = text_font_load(RESOURCE_ID_FONT_HE_28, 28),
      .he36 = text_font_load(RESOURCE_ID_FONT_HE_36, 36),
      .en15 = text_font_load(RESOURCE_ID_FONT_EN_15, 15),
      .en17 = text_font_load(RESOURCE_ID_FONT_EN_17, 17),
      .en19 = text_font_load(RESOURCE_ID_FONT_EN_19, 19),
      .en_bold23 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_23, 23),
      .wagon = {gbitmap_create_with_resource(RESOURCE_ID_IMAGE_WAGON_1),
                gbitmap_create_with_resource(RESOURCE_ID_IMAGE_WAGON_2)},
      .tree = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_TREE),
      .drift = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_DRIFT),
      .town = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_TOWN),
  };
}

void art_unload(Art *art) {
  TextFont *const fonts[] = {&art->he20, &art->he24, &art->he28, &art->he36,
                             &art->en15, &art->en17, &art->en19, &art->en_bold23};
  for (size_t i = 0; i < ARRAY_LENGTH(fonts); i++) text_font_unload(fonts[i]);
  GBitmap *const pictures[] = {art->wagon[0], art->wagon[1], art->tree, art->drift, art->town};
  for (size_t i = 0; i < ARRAY_LENGTH(pictures); i++) gbitmap_destroy(pictures[i]);
}

// ---- Pieces ----

static void prv_put(GContext *ctx, const GBitmap *picture, int x, int y) {
  const GSize size = gbitmap_get_bounds(picture).size;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  graphics_draw_bitmap_in_rect(ctx, picture, GRect(x, y, size.w, size.h));
}

static void prv_box(GContext *ctx, int x, int y, int width, int height, GColor color) {
  graphics_context_set_fill_color(ctx, color);
  graphics_fill_rect(ctx, GRect(x, y, width, height), 0, GCornerNone);
}

static void prv_draw_sky(GContext *ctx, int rows, GPoint moon) {
  prv_box(ctx, 0, 0, SCREEN_SIZE, rows, GColorBlack);
  for (size_t i = 0; i < ARRAY_LENGTH(STARS); i++) {
    if (STARS[i].y < rows) prv_box(ctx, STARS[i].x, STARS[i].y, 2, 1, GColorWhite);
  }
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_circle(ctx, moon, MOON_RADIUS);
}

static void prv_text(GContext *ctx, bool hebrew, int baseline, const char *hebrew_text, TextFont hebrew_font,
                     const char *english, TextFont english_font) {
  text_draw(ctx, hebrew ? hebrew_text : english, hebrew ? hebrew_font : english_font, CENTER, baseline, TextCenter);
}

// ---- The ride ----

// The moon crosses the sky in an arch and sets on arrival.
static GPoint prv_moon(int distance) {
  const int32_t angle = TRIG_MAX_ANGLE / 2 * 12 / 100 + TRIG_MAX_ANGLE / 2 * 76 / 100 * distance / RIDE_LENGTH;
  return GPoint(58 + 144 * distance / RIDE_LENGTH, 62 - 40 * sin_lookup(angle) / TRIG_MAX_RATIO);
}

static void prv_draw_towns(GContext *ctx, const Art *art, int distance) {
  for (int i = 0; i < 4; i++) {
    const int x = ((i * 110 - distance * 6 / 10) % 440 + 440) % 440 - 80;
    prv_put(ctx, art->town, x, SKY_ROWS - 26);
  }
}

// The road is flat ahead and folds up behind the wagon.
static void prv_draw_folds(GContext *ctx, int distance) {
  graphics_context_set_stroke_width(ctx, 1);
  GPoint last = GPointZero;
  for (int corner = -(distance % 6), up = (distance / 6) % 2; corner <= SCREEN_SIZE + 6; corner += 6, up = !up) {
    const int fold = corner > 190 ? 0 : corner < 60 ? 130 : 190 - corner;
    const int height = (up ? 7 : -7) * fold / 130;
    const GPoint next = GPoint(corner, 212 + height);
    if (corner > -(distance % 6)) {
      graphics_draw_line(ctx, last, next);
      graphics_draw_line(ctx, GPoint(last.x, last.y + 1), GPoint(next.x, next.y + 1));
    }
    last = next;
  }
}

static void prv_draw_river(GContext *ctx, int x, int bridge_row, int elapsed_ms) {
  for (int y = 84; y < 204; y++) {
    const bool ripple = (y + elapsed_ms / 200) % 9 == 0;
    if (ripple) continue;
    const int bend = 3 * sin_lookup(y * TRIG_MAX_ANGLE / 44) / TRIG_MAX_RATIO;
    prv_box(ctx, x + bend, y, RIVER_WIDTH, 1, GColorBlack);
  }
  const int left = x - 6;
  const int width = RIVER_WIDTH + 14;
  prv_box(ctx, left, bridge_row - 50, width, 54, GColorWhite);
  prv_box(ctx, left, bridge_row - 15, width, 2, GColorBlack);
  prv_box(ctx, left, bridge_row + 2, width, 2, GColorBlack);
  for (int i = 0; i < width; i += 6) prv_box(ctx, left + i, bridge_row - 15, 1, 18, GColorBlack);
}

static void prv_draw_wagon(GContext *ctx, const Art *art, const Ride *ride) {
  const bool slow = ride->slow_ms > 0;
  const int step = slow ? 1 : ride->elapsed_ms / STEP_MS % 2;
  const int shake = slow ? ride->elapsed_ms / SHAKE_MS % 2 : 0;
  prv_put(ctx, art->wagon[step], WAGON_X, ride_wagon_row(ride) - WAGON_ROWS + shake);
}

// Trees and snowdrifts, either those nearer to us than the wagon, which hide it, or
// the others.
static void prv_draw_things(GContext *ctx, const Art *art, const Ride *ride, bool nearer) {
  const int distance = ride_distance(ride);
  for (int lane = 0; lane < LANES; lane++) {
    if ((ride_lane_row(lane) > ride_wagon_row(ride)) != nearer) continue;
    for (int i = 0; i < MAX_THINGS; i++) {
      const Thing *thing = &ride->things[i];
      const int x = thing->x - distance;
      if (thing->lane != lane || thing->kind == ThingRiver || x > SCREEN_SIZE || x < -60) continue;
      const GBitmap *picture = thing->kind == ThingTree ? art->tree : art->drift;
      prv_put(ctx, picture, x, ride_lane_row(lane) - gbitmap_get_bounds(picture).size.h);
    }
  }
}

void screen_ride(GContext *ctx, const Art *art, const Ride *ride) {
  const int distance = ride_distance(ride);
  prv_draw_sky(ctx, SKY_ROWS, prv_moon(distance));
  prv_draw_towns(ctx, art, distance);
  prv_box(ctx, 0, SKY_ROWS, SCREEN_SIZE, 1, GColorBlack);
  prv_draw_folds(ctx, distance);
  for (int i = 0; i < MAX_THINGS; i++) {
    const int x = ride->things[i].x - distance;
    if (ride->things[i].kind != ThingRiver || x > SCREEN_SIZE + 6 || x < -60) continue;
    prv_draw_river(ctx, x, ride_lane_row(ride->things[i].lane), ride->elapsed_ms);
  }
  prv_draw_things(ctx, art, ride, false);
  prv_draw_wagon(ctx, art, ride);
  prv_draw_things(ctx, art, ride, true);
}

// ---- The other screens ----

void screen_title(GContext *ctx, const Art *art, bool hebrew) {
  prv_draw_sky(ctx, 87, GPoint(172, 36));
  prv_put(ctx, art->town, 24, 60);
  prv_put(ctx, art->town, 172, 60);
  prv_put(ctx, art->wagon[0], CENTER - 58, 94);
  prv_box(ctx, 8, 143, SCREEN_SIZE - 16, 2, GColorBlack);
  prv_text(ctx, hebrew, 182, "קפיצת הדרך", art->he36, "The Folding Road", art->en_bold23);
  prv_text(ctx, hebrew, 210, "לחיצה לנסיעה", art->he20, "Select to ride", art->en15);
}

void screen_arrival(GContext *ctx, const Art *art, bool hebrew, const Story *story) {
  prv_put(ctx, art->town, CENTER - 64, 18);
  prv_put(ctx, art->town, CENTER, 18);
  draw_rule(ctx, 45, 17);
  text_draw(ctx, hebrew ? story->hebrew_town : story->town, hebrew ? art->he36 : art->en_bold23, CENTER,
            hebrew ? 80 : 74, TextCenter);

  const TextFont hebrew_sizes[] = {art->he28, art->he24, art->he20};
  const TextFont english_sizes[] = {art->en19, art->en17, art->en15};
  flow_draw(ctx, hebrew ? 88 : 82, 212, hebrew ? story->hebrew : story->english, hebrew, hebrew ? hebrew_sizes : english_sizes, 3);

  char numeral[12];
  char hebrew_source[40];
  char source[32];
  hebrew_marked_numeral(story->number, numeral, sizeof(numeral));
  snprintf(hebrew_source, sizeof(hebrew_source), "שבחי הבעש״ט %s", numeral);
  snprintf(source, sizeof(source), "Shivchei HaBesht %d", story->number);
  prv_text(ctx, hebrew, 231, hebrew_source, art->he20, source, art->en15);
}

void screen_rest(GContext *ctx, const Art *art, bool hebrew) {
  prv_put(ctx, art->town, CENTER - 32, 88);
  prv_box(ctx, 40, 114, SCREEN_SIZE - 80, 2, GColorBlack);
  prv_text(ctx, hebrew, 156, "הסוסים נחים", art->he36, "The horses are resting", art->en19);
}
