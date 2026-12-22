#!/bin/sh
# Checks that need no watch and no emulator. Run `pebble build` first.
set -e
cd "$(dirname "$0")/.."
cc -std=gnu11 -Wall -Wextra -Werror -Isrc/c -o build/test_ride test/test_ride.c src/c/ride.c
./build/test_ride
node test/test_phone.js
