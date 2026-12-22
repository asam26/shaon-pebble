#pragma once

#include "text.h"

// Wraps a text to the curve of the screen between two rows, in the first of the
// `count` fonts in `sizes` that fits. They run from the largest to the smallest.
void flow_draw(GContext *ctx, int top, int bottom, const char *text, bool hebrew, const TextFont *sizes, size_t count);
