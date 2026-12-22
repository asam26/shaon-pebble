#!/bin/sh
# Checks that need no watch and no emulator. Run `pebble build` first.
set -e
cd "$(dirname "$0")/.."
cc -std=c11 -Wall -Wextra -Werror -I../common/c -o build/test_calendar test/test_calendar.c ../common/c/hebrew_calendar.c
./build/test_calendar test/hebcal_months.txt
node test/test_phone.js
