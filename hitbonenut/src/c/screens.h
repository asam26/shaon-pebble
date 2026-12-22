#pragma once

#include "canvas.h"

// The drawing for each screen. Every one starts from a white screen with black
// ink.

void screen_modeh_ani(const Canvas *canvas);
void screen_shema(const Canvas *canvas);
void screen_vahavta_love(const Canvas *canvas);
void screen_vahavta_teach(const Canvas *canvas);
void screen_vahavta_bind(const Canvas *canvas);
void screen_tefillah_ketzarah(const Canvas *canvas, Prayer prayer);

void screen_shiviti(const Canvas *canvas);
void screen_letter(const Canvas *canvas, int letter);
void screen_quote(const Canvas *canvas);

// Hitbodedut: its page, choosing the time, sitting, and the end.
void screen_hitbodedut(const Canvas *canvas);
void screen_minutes(const Canvas *canvas, int minutes);
void screen_trees(const Canvas *canvas);
void screen_gently(const Canvas *canvas);

void screen_mizrach(const Canvas *canvas, const CompassHeadingData *heading);

// The visualizer's patterns, `ms` after each one started.
#define VISUAL_COUNT 3
void screen_visual(const Canvas *canvas, int visual, uint32_t ms);
void visual_star(const Canvas *canvas, uint32_t ms);
void visual_gates(const Canvas *canvas, uint32_t ms);
void visual_tree(const Canvas *canvas, uint32_t ms);
