#include "halachic.h"

#include <stdio.h>
#include <string.h>

static int s_failures;

#define CHECK(condition)                                   \
  do {                                                     \
    if (!(condition)) {                                    \
      printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
      s_failures++;                                        \
    }                                                      \
  } while (0)

// New York, 22 to 24 December 2026, from Hebcal.
#define RISE_22 ((time_t)1797941820)
#define SET_22 ((time_t)1797975120)
static const SunDay DAYS[] = {
    {RISE_22, SET_22},
    {RISE_22 + DAY_SECONDS + 60, SET_22 + DAY_SECONDS},
    {RISE_22 + 2 * DAY_SECONDS + 60, SET_22 + 2 * DAY_SECONDS + 60},
};

static const char *prv_time(const SunDay *days, size_t count, time_t now) {
  static char text[16];
  SunPhase phase;
  CHECK(sun_phase_at(days, count, now, &phase));
  halachic_time_string(&phase, now, text, sizeof(text));
  return text;
}

static void test_day(void) {
  SunPhase phase;
  CHECK(sun_phase_at(DAYS, 3, RISE_22, &phase));
  CHECK(phase.is_day);
  CHECK(halachic_millihours(&phase, RISE_22) == 0);
  CHECK(halachic_millihours(&phase, (RISE_22 + SET_22) / 2) == 6000);
  CHECK(halachic_millihours(&phase, SET_22 - 1) < 12000);
  CHECK(strcmp(prv_time(DAYS, 3, RISE_22), "א:א") == 0);
  CHECK(strcmp(prv_time(DAYS, 3, SET_22 - 1), "יב:נט") == 0);
  // 10:34:36, read off the emulator.
  CHECK(strcmp(prv_time(DAYS, 3, 1797953676), "ה:טז") == 0);
}

static void test_night(void) {
  SunPhase phase;
  CHECK(sun_phase_at(DAYS, 3, SET_22, &phase));
  CHECK(!phase.is_day);
  CHECK(phase.start == SET_22 && phase.end == DAYS[1].sunrise);
  CHECK(halachic_millihours(&phase, SET_22) == 12000);
  // The second before sunrise still belongs to the night that began at sunset.
  CHECK(sun_phase_at(DAYS, 3, DAYS[1].sunrise - 1, &phase));
  CHECK(!phase.is_day);
  CHECK(phase.start == SET_22);
  CHECK(halachic_millihours(&phase, DAYS[1].sunrise - 1) < 24000);
}

static void test_never_steps_back(void) {
  int32_t last = -1;
  for (time_t now = RISE_22; now < DAYS[1].sunrise; now += 30) {
    SunPhase phase;
    CHECK(sun_phase_at(DAYS, 3, now, &phase));
    const int32_t position = halachic_millihours(&phase, now);
    CHECK(position >= last);
    last = position;
  }
}

static void test_outside_stored_days(void) {
  CHECK(!sun_phase_at(DAYS, 0, RISE_22, &(SunPhase){0}));
  for (int offset = -30; offset <= 60; offset++) {
    SunPhase phase;
    const time_t noon = (RISE_22 + SET_22) / 2 + (time_t)offset * DAY_SECONDS;
    CHECK(sun_phase_at(DAYS, 3, noon, &phase));
    CHECK(phase.is_day);
    CHECK(sun_phase_at(DAYS, 3, noon + DAY_SECONDS / 2, &phase));
    CHECK(!phase.is_day);
    CHECK(noon + DAY_SECONDS / 2 >= phase.start && noon + DAY_SECONDS / 2 < phase.end);
  }
}

static void test_numerals(void) {
  static const struct {
    int n;
    const char *text;
  } CASES[] = {{1, "א"}, {10, "י"}, {12, "יב"}, {15, "טו"}, {16, "טז"}, {17, "יז"}, {30, "ל"}, {59, "נט"}, {0, ""}, {60, "ס"}, {99, "צט"},
               {100, "ק"}, {115, "קטו"}, {138, "קלח"}, {200, ""}};
  char text[8];
  for (size_t i = 0; i < sizeof(CASES) / sizeof(CASES[0]); i++) {
    hebrew_numeral(CASES[i].n, text, sizeof(text));
    CHECK(strcmp(text, CASES[i].text) == 0);
  }
  char marked[12];
  hebrew_marked_numeral(5, marked, sizeof(marked));
  CHECK(strcmp(marked, "ה׳") == 0);
  hebrew_marked_numeral(53, marked, sizeof(marked));
  CHECK(strcmp(marked, "נ״ג") == 0);
  hebrew_marked_numeral(138, marked, sizeof(marked));
  CHECK(strcmp(marked, "קל״ח") == 0);
}

static void test_decoding(void) {
  // One good day, one with sunset before sunrise, and half of a third.
  const uint8_t bytes[] = {1, 2, 3, 4, 2, 2, 3, 4, 9, 0, 0, 0, 8, 0, 0, 0, 1, 2, 3};
  SunDay days[MAX_SUN_DAYS];
  CHECK(decode_sun_days(bytes, sizeof(bytes), days, MAX_SUN_DAYS) == 1);
  CHECK(days[0].sunrise == 0x04030201 && days[0].sunset == 0x04030202);
}

int main(void) {
  test_day();
  test_night();
  test_never_steps_back();
  test_outside_stored_days();
  test_numerals();
  test_decoding();
  printf(s_failures ? "%d checks failed\n" : "All clock checks passed\n", s_failures);
  return s_failures != 0;
}
