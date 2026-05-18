#include "glyphs.h"
#include "glyph_data.h"

void glyphs_init() {
}

static void draw_glyph(M5Canvas& canvas, int x, int y, const GlyphDef* g, uint16_t color, int scale) {
    if (!g) return;
    uint8_t w = g->width;
    uint8_t h = g->height;
    int rowBytes = (w + 7) / 8;

    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int byteIdx = row * rowBytes + (col / 8);
            int bitIdx = 7 - (col % 8);
            uint8_t byte = pgm_read_byte(&g->data[byteIdx]);
            if (byte & (1 << bitIdx)) {
                if (scale == 1) {
                    canvas.drawPixel(x + col, y + row, color);
                } else {
                    canvas.fillRect(x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
    }
}

void draw_medium_glyph_string(M5Canvas& canvas, int x, int y, const char* str, uint16_t color) {
    int cx = x;
    while (*str) {
        if (*str == ' ') {
            cx += 5;
            str++;
            continue;
        }
        const GlyphDef* g = get_glyph(*str);
        if (g) {
            int yOff = (GLYPH_HEIGHT - g->height) / 2;
            draw_glyph(canvas, cx, y + yOff, g, color, 1);
            cx += g->width + 2;
        }
        str++;
    }
}

static int descender_offset(char c) {
    if (c == 'g') return 4;
    return 0;
}

void draw_large_glyph_string(M5Canvas& canvas, int x, int y, const char* str, uint16_t color) {
    int cx = x;
    bool first = true;
    while (*str) {
        if (*str == ' ') {
            cx += 10;
            first = false;
            str++;
            continue;
        }
        const GlyphDef* g = get_glyph(*str);
        if (g) {
            if (!first) cx += 4;
            int yOff = (GLYPH_HEIGHT - g->height) + descender_offset(*str);
            draw_glyph(canvas, cx, y + yOff * 2, g, color, 2);
            cx += g->width * 2;
            first = false;
        }
        str++;
    }
}
