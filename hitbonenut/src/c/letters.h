#pragma once

#include <stdint.h>

#define LETTER_COUNT 22
#define PALEO_WIDTH 32
#define PALEO_HEIGHT 26

extern const char *const LETTERS[LETTER_COUNT];
extern const char *const LETTER_NAMES[LETTER_COUNT];
extern const uint32_t PALEO_ROWS[LETTER_COUNT][PALEO_HEIGHT];
