#include "update.h"

#define LONGEST_UPDATE_MS (60 * 1000)
// Another app may already hold a minute.
#define ATTEMPTS 3

static AppTimer *s_timer;
static uint8_t s_missing;
static bool s_failed;
static UpdateDone s_done;

void update_schedule_night(const Times *times, int hour, int minute, time_t now) {
  const time_t moment = times_next_night(times, hour, minute, now);
  WakeupId id = E_RANGE;
  for (int i = 0; i < ATTEMPTS && id == E_RANGE; i++) id = wakeup_schedule(moment + i * 60, NIGHT_COOKIE, false);
  if (id < 0) APP_LOG(APP_LOG_LEVEL_WARNING, "Could not set the nightly update: %d", (int)id);
}

static void prv_end(void *context) {
  s_timer = NULL;
  s_failed = s_missing != 0;
  s_missing = 0;
  if (s_done) s_done(!s_failed);
}

void update_begin(uint8_t parts, UpdateDone done) {
  if (s_timer) app_timer_cancel(s_timer);
  s_missing = parts;
  s_failed = false;
  s_done = done;
  s_timer = app_timer_register(LONGEST_UPDATE_MS, prv_end, NULL);
}

void update_received(uint8_t parts) {
  if (!s_missing) return;
  s_missing &= ~parts;
  if (s_missing) return;
  app_timer_cancel(s_timer);
  prv_end(NULL);
}

bool update_running(void) { return s_missing != 0; }

bool update_failed(void) { return s_failed; }
