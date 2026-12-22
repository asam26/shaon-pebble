#!/bin/sh
# Checks that need no watch and no emulator. Run `pebble build` first.
set -e
cd "$(dirname "$0")/.."
cc -std=gnu11 -Wall -Wextra -Werror -I../common/c -Isrc/c -o build/test_prayers test/test_prayers.c \
  src/c/prayer_times.c ../common/c/times.c ../common/c/halachic.c ../common/c/hebrew_calendar.c
TZ=America/New_York ./build/test_prayers
node test/test_phone.js
