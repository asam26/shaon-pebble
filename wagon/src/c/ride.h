#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// One night's ride, without any drawing. No Pebble calls here, so it also builds
// and runs on a computer (see wagon/test/). Distances are in pixels.

#define RIDE_LENGTH 3700
#define LANES 3
#define MAX_THINGS 28
#define RIVER_WIDTH 34

typedef enum { ThingTree, ThingDrift, ThingRiver } ThingKind;

typedef struct {
  int16_t x;  // from the start of the road
  uint8_t kind;
  uint8_t lane;  // where it stands or, for a river, where the bridge is
  bool bumped;
} Thing;

typedef struct {
  Thing things[MAX_THINGS];
  int32_t traveled;  // in thousandths of a pixel
  int32_t height;    // in thousandths of a pixel, the row under the wheels
  int lane;
  int elapsed_ms;
  int slow_ms;  // left after a bump
} Ride;

void ride_start(Ride *ride, uint32_t seed);
void ride_steer(Ride *ride, int step);

// Moves on by some milliseconds. Returns true at the moment of a bump.
bool ride_step(Ride *ride, int milliseconds);

bool ride_arrived(const Ride *ride);
int ride_distance(const Ride *ride);
int ride_wagon_row(const Ride *ride);
int ride_lane_row(int lane);
int ride_thing_width(ThingKind kind);
