#!/bin/sh
# Checks that need no watch and no emulator.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -I../common/c -o build/test_halachic test/test_halachic.c ../common/c/halachic.c
./build/test_halachic
node test/test_phone.js
