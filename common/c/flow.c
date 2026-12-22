#include "flow.h"

#include "draw.h"

#define MAX_WORDS 64
#define MAX_LINES 9
#define LINE_BYTES 96
// Space kept between a wrapped line and the edge of the screen.
#define FLOW_MARGIN 12

typedef struct {
  const char *start;
  uint8_t bytes;
  int16_t width;
} Word;

static size_t prv_split(const char *text, Word words[MAX_WORDS]) {
  size_t count = 0;
  while (*text && count < MAX_WORDS) {
    const char *end = strchr(text, ' ');
    if (!end) end = text + strlen(text);
    words[count++] = (Word){.start = text, .bytes = (uint8_t)(end - text)};
    text = *end ? end + 1 : end;
  }
  return count;
}

static void prv_copy(char line[LINE_BYTES], const Word *first, const Word *last) {
  size_t bytes = last->start + last->bytes - first->start;
  if (bytes >= LINE_BYTES) bytes = LINE_BYTES - 1;
  memcpy(line, first->start, bytes);
  line[bytes] = '\0';
}

// Fills `count` lines from the top one down. `breaks[i]` is the first word after
// line i. Returns false when a word is left over or a line stays empty.
static bool prv_break_lines(const Word *words, size_t word_count, int space, int top, int line_height, int count,
                            size_t breaks[MAX_LINES]) {
  size_t word = 0;
  for (int line = 0; line < count; line++) {
    const int upper = draw_half_width(top + line * line_height);
    const int lower = draw_half_width(top + (line + 1) * line_height);
    const int room = 2 * ((upper < lower ? upper : lower) - FLOW_MARGIN);
    int width = -space;
    const size_t first = word;
    while (word < word_count && width + space + words[word].width <= room) width += space + words[word++].width;
    if (word == first) return false;
    breaks[line] = word;
  }
  return word == word_count;
}

static bool prv_flow(GContext *ctx, int top, int bottom, const char *text, bool hebrew, TextFont font, int line_height) {
  Word words[MAX_WORDS];
  char line[LINE_BYTES];
  const size_t word_count = prv_split(text, words);
  for (size_t i = 0; i < word_count; i++) {
    prv_copy(line, &words[i], &words[i]);
    words[i].width = text_width(line, font);
  }
  const int space = hebrew ? text_width("א א", font) - 2 * text_width("א", font)
                           : text_width("n n", font) - 2 * text_width("n", font);
  for (int count = 1; count <= MAX_LINES; count++) {
    size_t breaks[MAX_LINES];
    const int first_top = (top + bottom - count * line_height) / 2;
    if (first_top < top) return false;
    if (!prv_break_lines(words, word_count, space, first_top, line_height, count, breaks)) continue;
    for (int i = 0; i < count; i++) {
      prv_copy(line, &words[i ? breaks[i - 1] : 0], &words[breaks[i] - 1]);
      text_draw(ctx, line, font, CENTER, first_top + i * line_height + line_height * 78 / 100, TextCenter);
    }
    return true;
  }
  return false;
}

void flow_draw(GContext *ctx, int top, int bottom, const char *text, bool hebrew, const TextFont *sizes, size_t count) {
  const int percent = hebrew ? 112 : 120;
  for (size_t i = 0; i < count; i++) {
    if (prv_flow(ctx, top, bottom, text, hebrew, sizes[i], sizes[i].size * percent / 100)) return;
  }
  APP_LOG(APP_LOG_LEVEL_ERROR, "Text too long for its screen");
}
