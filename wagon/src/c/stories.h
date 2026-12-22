#pragma once

#include <stdint.h>

// What the wagon arrives to: a town and a line from Shivchei HaBesht (Kopys, 1815).
typedef struct {
  const char *hebrew_town;
  const char *town;
  const char *hebrew;
  const char *english;
  uint8_t number;  // of the story in the book, as Sefaria counts them
} Story;

#define STORY_COUNT 9
extern const Story STORIES[STORY_COUNT];
