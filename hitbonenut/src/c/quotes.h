#pragma once

#include <stdint.h>

#define PARASHA_COUNT 54

typedef struct {
  const char *parasha;
  const char *hebrew_parasha;
  const char *english;
  const char *hebrew;
  uint8_t book;
  uint8_t chapter;
  uint8_t verse;
} Quote;

extern const Quote QUOTES[PARASHA_COUNT];
extern const char *const BOOKS_ENGLISH[];
extern const char *const BOOKS_HEBREW[];
