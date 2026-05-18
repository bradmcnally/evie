#pragma once
#include <M5Cardputer.h>

// Placeholder: custom bitmap glyphs will replace system fonts in Phase 4.
// For now this module provides the rendering interface that ui.cpp will call
// once glyph data exists.

void glyphs_init();

// Draw a string using large custom glyphs (for the dominant result value)
void draw_large_glyph_string(M5Canvas& canvas, int x, int y, const char* str, uint16_t color);

// Draw a string using medium custom glyphs (for ISO and user param)
void draw_medium_glyph_string(M5Canvas& canvas, int x, int y, const char* str, uint16_t color);
