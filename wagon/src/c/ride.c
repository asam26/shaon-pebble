#include "ride.h"

#define SPEED 62        // pixels a second, or thousandths of a pixel a millisecond
#define SLOW_SPEED 18
#define SLOW_MS 1100
#define STEER_SPEED 170

#define FIRST_THING 300
#define THING_GAP 128
// The part of the wagon that bumps into things is the horse's front.
#define HORSE_LEFT 94
#define HORSE_RIGHT 126
#define SAME_LANE_ROWS 18

static const int LANE_ROWS[LANES] = {126, 162, 198};

static uint32_t prv_random(uint32_t *state) {
  *state = *state * 1664525u + 1013904223u;
  return *state >> 16;
}

void ride_start(Ride *ride, uint32_t seed) {
  *ride = (Ride){.lane = 1, .height = LANE_ROWS[1] * 1000};
  int last_lane = -1;
  for (int i = 0; i < MAX_THINGS; i++) {
    int lane = prv_random(&seed) % LANES;
    // Never twice in one lane, so there is always something to steer around.
    if (lane == last_lane) lane = (lane + 1) % LANES;
    last_lane = lane;
    ride->things[i] = (Thing){.x = FIRST_THING + i * THING_GAP, .kind = prv_random(&seed) % 3, .lane = lane};
  }
}

void ride_steer(Ride *ride, int step) {
  const int lane = ride->lane + step;
  if (lane >= 0 && lane < LANES) ride->lane = lane;
}

static bool prv_check_bumps(Ride *ride) {
  bool bumped = false;
  for (int i = 0; i < MAX_THINGS; i++) {
    Thing *thing = &ride->things[i];
    const int x = thing->x - ride_distance(ride);
    if (thing->bumped || x > HORSE_RIGHT || x + ride_thing_width(thing->kind) < HORSE_LEFT) continue;
    int apart = ride_wagon_row(ride) - LANE_ROWS[thing->lane];
    if (apart < 0) apart = -apart;
    // A river is crossed in the bridge's lane, and anything else in the others.
    if ((apart < SAME_LANE_ROWS) == (thing->kind == ThingRiver)) continue;
    thing->bumped = true;
    bumped = true;
  }
  if (bumped) ride->slow_ms = SLOW_MS;
  return bumped;
}

bool ride_step(Ride *ride, int milliseconds) {
  ride->elapsed_ms += milliseconds;
  ride->slow_ms = ride->slow_ms > milliseconds ? ride->slow_ms - milliseconds : 0;
  ride->traveled += milliseconds * (ride->slow_ms ? SLOW_SPEED : SPEED);

  const int32_t target = LANE_ROWS[ride->lane] * 1000;
  const int32_t most = milliseconds * STEER_SPEED;
  const int32_t left = target - ride->height;
  ride->height += left > most ? most : left < -most ? -most : left;
  return prv_check_bumps(ride);
}

bool ride_arrived(const Ride *ride) { return ride_distance(ride) >= RIDE_LENGTH; }

int ride_distance(const Ride *ride) { return ride->traveled / 1000; }

int ride_wagon_row(const Ride *ride) { return ride->height / 1000; }

int ride_lane_row(int lane) { return LANE_ROWS[lane]; }

int ride_thing_width(ThingKind kind) {
  static const int WIDTHS[] = {[ThingTree] = 30, [ThingDrift] = 51, [ThingRiver] = RIVER_WIDTH};
  return WIDTHS[kind];
}
