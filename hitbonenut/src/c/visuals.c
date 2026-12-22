#include "letters.h"
#include "screens.h"

static void prv_night_sky(GContext *ctx) {
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(0, 0, SCREEN_SIZE, SCREEN_SIZE), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_context_set_text_color(ctx, GColorWhite);
}

void screen_visual(const Canvas *canvas, int visual, uint32_t ms) {
  static void (*const VISUALS[VISUAL_COUNT])(const Canvas *, uint32_t) = {visual_star, visual_gates, visual_tree};
  VISUALS[visual](canvas, ms);
}

// ---- Star of David: stars open out of the center, each turning against the last ----

#define STARS 10
#define STAR_MS 6250
#define FIRST_STAR (-5)
// Each star is 1.62 times the one inside it. In 256ths.
#define STAR_GROWTH 415
#define STAR_TURN_PER_SECOND 1252

// Radius of the innermost star at 17 moments of its growth, in 256ths of a pixel:
// 34 * 1.62 ^ (i / 16 - 5).
static const uint16_t INNER_RADIUS[] = {780, 804, 828, 854, 880, 907, 935, 963, 993, 1023, 1055, 1087, 1120, 1155, 1190, 1226, 1264};

typedef struct {
  int left;
  int right;
} Span;

// Narrows a row of the screen to one side of a line. Positions are doubled and
// counted from the middle of the screen, which falls between pixels.
static void prv_clip(Span *span, int32_t slope, int32_t limit) {
  if (slope == 0) {
    if (limit < 0) *span = (Span){1, 0};
    return;
  }
  // position * slope <= limit
  int32_t at = limit / slope;
  if (slope > 0) {
    if (limit < 0 && at * slope > limit) at--;
    if (at < span->right) span->right = at;
  } else {
    if (limit < 0 && at * slope > limit) at++;
    if (at > span->left) span->left = at;
  }
}

// The columns that one of a star's two triangles covers in a row, right end not
// included.
static Span prv_triangle_columns(int row, int32_t angle, int32_t reach) {
  Span span = {-(SCREEN_SIZE - 1), SCREEN_SIZE - 1};
  const int y = 2 * row - (SCREEN_SIZE - 1);
  for (int side = 0; side < 3; side++) {
    const int32_t normal = angle + side * TRIG_MAX_ANGLE / 3;
    prv_clip(&span, sin_lookup(normal), reach - cos_lookup(normal) * y);
  }
  if (span.left > span.right) return (Span){0, 0};
  // Columns sit on the odd positions.
  const Span columns = {(span.left + SCREEN_SIZE) >> 1, ((span.right - 1 + SCREEN_SIZE) >> 1) + 1};
  return columns.left < columns.right ? columns : (Span){0, 0};
}

static void prv_add(int8_t steps[SCREEN_SIZE + 1], Span columns) {
  steps[columns.left]++;
  steps[columns.right]--;
}

// Adds a star to a row of counts, which are kept as steps up and down.
static void prv_add_star(int8_t steps[SCREEN_SIZE + 1], int row, int32_t angle, int32_t reach) {
  const Span up = prv_triangle_columns(row, angle, reach);
  const Span down = prv_triangle_columns(row, angle + TRIG_MAX_ANGLE / 2, reach);
  const Span shared = {up.left > down.left ? up.left : down.left, up.right < down.right ? up.right : down.right};
  prv_add(steps, up);
  prv_add(steps, down);
  if (shared.left < shared.right) {
    steps[shared.left]--;
    steps[shared.right]++;
  }
}

void visual_star(const Canvas *canvas, uint32_t ms) {
  static const uint8_t COLORS[] = {GColorWhiteARGB8, GColorBlackARGB8, GColorCobaltBlueARGB8};
  const int turn = ms / STAR_MS;
  const int step = (ms % STAR_MS) * 256 / STAR_MS;
  const int from = INNER_RADIUS[step / 16];
  uint32_t radius = from + (INNER_RADIUS[step / 16 + 1] - from) * (step % 16) / 16;
  const int32_t turned = (int32_t)((uint64_t)ms * STAR_TURN_PER_SECOND / 1000 % TRIG_MAX_ANGLE);

  int32_t angles[STARS];
  int32_t reaches[STARS];
  for (int i = 0; i < STARS; i++) {
    angles[i] = (i + FIRST_STAR - turn) % 2 ? turned : TRIG_MAX_ANGLE - turned;
    reaches[i] = (int32_t)(radius * (TRIG_MAX_RATIO / 256));
    radius = radius * STAR_GROWTH / 256;
  }

  GBitmap *screen = graphics_capture_frame_buffer(canvas->ctx);
  if (!screen) return;
  for (int y = 0; y < SCREEN_SIZE; y++) {
    int8_t steps[SCREEN_SIZE + 1] = {0};
    for (int i = 0; i < STARS; i++) prv_add_star(steps, y, angles[i], reaches[i]);
    const GBitmapDataRowInfo row = gbitmap_get_data_row_info(screen, y);
    for (int x = 0, stars = 0; x < SCREEN_SIZE; x++) {
      stars += steps[x];
      if (x >= row.min_x && x <= row.max_x) row.data[x] = COLORS[(stars + turn) % 3];
    }
  }
  graphics_release_frame_buffer(canvas->ctx, screen);
}

// ---- The 231 gates: lines join every pair of the 22 letters, as in Sefer Yetzirah ----

#define GATES 231
#define GATES_DRAW_MS 14000
#define GATES_REST_MS 4000
#define GATES_CYCLE_MS 34000
#define GATE_RADIUS 99
#define GATE_LETTER_RADIUS 114

static int prv_gates_open(uint32_t ms) {
  ms %= GATES_CYCLE_MS;
  if (ms < GATES_DRAW_MS) return ms * GATES / GATES_DRAW_MS;
  ms -= GATES_DRAW_MS;
  if (ms < GATES_REST_MS) return GATES;
  ms -= GATES_REST_MS;
  return ms < GATES_DRAW_MS ? GATES - (int)(ms * GATES / GATES_DRAW_MS) : 0;
}

void visual_gates(const Canvas *canvas, uint32_t ms) {
  prv_night_sky(canvas->ctx);
  GPoint points[LETTER_COUNT];
  for (int i = 0; i < LETTER_COUNT; i++) {
    const int32_t angle = TRIG_MAX_ANGLE - (2 * i + 1) * TRIG_MAX_ANGLE / (2 * LETTER_COUNT);
    points[i] = draw_polar(angle, GATE_RADIUS);
    const GPoint at = draw_polar(angle, GATE_LETTER_RADIUS);
    text_draw(canvas->ctx, LETTERS[i], canvas->fonts->he20, at.x, at.y + 6, TextCenter);
  }
  int left = prv_gates_open(ms);
  // From the letters straight across, which have half as many pairs, to neighbors.
  for (int apart = LETTER_COUNT / 2; apart > 0; apart--) {
    const int pairs = apart == LETTER_COUNT / 2 ? apart : LETTER_COUNT;
    for (int i = 0; i < pairs; i++) {
      if (left-- <= 0) return;
      graphics_draw_line(canvas->ctx, points[i], points[(i + apart) % LETTER_COUNT]);
    }
  }
}

// ---- The tree of the sefirot: light passes down from Keter to Malchut and back ----

#define SEFIROT 10
#define HIDDEN_SEFIROT 3  // the top three show nothing until the light reaches them
#define STEP_MS 1111
#define BEAT_MS 3142
#define SEFIRAH_RADIUS 14

typedef struct {
  uint8_t from;
  uint8_t to;
} Path;

static const GPoint TREE[SEFIROT] = {{130, 24},  {186, 56},  {74, 56},   {186, 108}, {74, 108},
                                     {130, 136}, {186, 166}, {74, 166}, {130, 194}, {130, 236}};
static const Path PATHS[] = {{1, 2}, {3, 4}, {6, 7}, {1, 3}, {2, 4}, {3, 6}, {4, 7}, {0, 5},
                             {5, 8}, {8, 9}, {0, 1}, {0, 2}, {1, 5}, {2, 5}, {1, 4}, {2, 3},
                             {3, 5}, {4, 5}, {5, 6}, {5, 7}, {6, 8}, {7, 8}};
// The Omer colors.
static const uint32_t SEFIRAH_COLORS[SEFIROT] = {0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xAAFFFF, 0xFF0000,
                                                 0x00AA00, 0xFFFF00, 0xFFAA00, 0x5500AA, 0x000000};

void visual_tree(const Canvas *canvas, uint32_t ms) {
  GContext *ctx = canvas->ctx;
  prv_night_sky(ctx);
  const uint32_t trip = SEFIROT * STEP_MS;
  const uint32_t along = ms % (2 * trip);
  uint32_t light = along < trip ? along : 2 * trip - along;
  if (light > (SEFIROT - 1) * STEP_MS) light = (SEFIROT - 1) * STEP_MS;
  const int reached = light / STEP_MS;

  for (size_t i = 0; i < ARRAY_LENGTH(PATHS); i++) graphics_draw_line(ctx, TREE[PATHS[i].from], TREE[PATHS[i].to]);
  graphics_context_set_stroke_width(ctx, 3);
  for (int i = 0; i < reached; i++) graphics_draw_line(ctx, TREE[i], TREE[i + 1]);
  if (reached < SEFIROT - 1) {
    const GPoint from = TREE[reached];
    const GPoint to = TREE[reached + 1];
    const int part = light % STEP_MS;
    const GPoint at = GPoint(from.x + (to.x - from.x) * part / STEP_MS, from.y + (to.y - from.y) * part / STEP_MS);
    graphics_draw_line(ctx, from, at);
    graphics_fill_circle(ctx, at, 5);
  }
  graphics_context_set_stroke_width(ctx, 1);

  for (int i = 0; i < SEFIROT; i++) {
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_circle(ctx, TREE[i], SEFIRAH_RADIUS);
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, TREE[i], SEFIRAH_RADIUS - 2);
    if (i < HIDDEN_SEFIROT && i > reached) continue;
    // A sefirah the light has reached is larger, and beats slowly.
    const int32_t beat = (int32_t)((uint64_t)ms * TRIG_MAX_ANGLE / BEAT_MS % TRIG_MAX_ANGLE) + i * TRIG_MAX_ANGLE / 6;
    const int swell = (sin_lookup(beat) + TRIG_MAX_RATIO * 3 / 2) / TRIG_MAX_RATIO - 1;
    graphics_context_set_fill_color(ctx, GColorFromHEX(SEFIRAH_COLORS[i]));
    graphics_fill_circle(ctx, TREE[i], i > reached ? 7 : 11 + swell);
  }
}
