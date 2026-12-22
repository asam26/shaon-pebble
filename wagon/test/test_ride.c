#include <assert.h>
#include <stdio.h>

#include "ride.h"

#define FRAME_MS 50
#define RIDES 2000

// Rides like someone who looks at the next thing on the road and steers for it.
static int prv_ride_well(uint32_t seed) {
  Ride ride;
  int bumps = 0;
  ride_start(&ride, seed);
  while (!ride_arrived(&ride)) {
    for (int i = 0; i < MAX_THINGS; i++) {
      const Thing *thing = &ride.things[i];
      if (thing->x + ride_thing_width(thing->kind) - ride_distance(&ride) < 94) continue;
      int lane = ride.lane;
      if (thing->kind == ThingRiver) lane = thing->lane;
      else if (lane == thing->lane) lane = lane == 0 ? 1 : lane - 1;
      if (lane != ride.lane) ride_steer(&ride, lane > ride.lane ? 1 : -1);
      break;
    }
    bumps += ride_step(&ride, FRAME_MS);
    assert(ride.elapsed_ms < 120 * 1000);
  }
  return bumps;
}

int main(void) {
  // Every road can be ridden without a bump.
  for (uint32_t seed = 0; seed < RIDES; seed++) assert(prv_ride_well(seed) == 0);

  // Hands off, the wagon bumps along and still arrives.
  int most = 0;
  for (uint32_t seed = 0; seed < RIDES; seed++) {
    Ride ride;
    ride_start(&ride, seed);
    while (!ride_arrived(&ride)) ride_step(&ride, FRAME_MS);
    if (ride.elapsed_ms > most) most = ride.elapsed_ms;
  }
  assert(most < 100 * 1000);

  // The road ends at the edges.
  Ride ride;
  ride_start(&ride, 1);
  for (int i = 0; i < 5; i++) ride_steer(&ride, -1);
  assert(ride.lane == 0);
  for (int i = 0; i < 5; i++) ride_steer(&ride, 1);
  assert(ride.lane == LANES - 1);

  printf("All ride checks passed (the bumpiest ride takes %d seconds)\n", most / 1000);
}
