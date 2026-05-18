#include "ui.h"
#include "icons.h"
#include "glyphs.h"
#include "glyph_data.h"
#include "exposure.h"
#include <cmath>
#include <cstdio>

#define RGB565(r, g, b) ((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))

struct Theme {
    uint16_t bg;
    uint16_t fg;
    uint16_t dim;
    uint16_t darkGreen;
};

static const uint16_t DARK_GREEN = RGB565(0x2d, 0x2a, 0x2a);

static const Theme THEMES[] = {
    // THEME_DARK: dark green bg, light green text, dim secondary
    {
        RGB565(0x2d, 0x2a, 0x2a),  // bg: #2d2a2a
        RGB565(0xb1, 0xbc, 0xa9),  // fg: #b1bca9
        RGB565(0x6a, 0x71, 0x65),  // dim: #6a7165
        DARK_GREEN,
    },
    // THEME_LIGHT: light green bg, dark green text, dim secondary
    {
        RGB565(0xb1, 0xbc, 0xa9),  // bg: #b1bca9
        RGB565(0x2d, 0x2a, 0x2a),  // fg: #2d2a2a
        RGB565(0x6a, 0x71, 0x65),  // dim: #6a7165
        DARK_GREEN,
    },
};

static M5Canvas canvas(&M5Cardputer.Display);

// Layout constants
static const int SCREEN_W = 240;
static const int SCREEN_H = 135;
static const int TOPBAR_Y = 16;
static const int MODE_X = 16;
static const int EV_CENTER_X = 120;
static const int BATT_X = 212;
static const int ISO_X = 16;
static const int ISO_Y = 53;
static const int USER_PARAM_X = 16;
static const int USER_PARAM_Y = 83;
static const int RESULT_X = 114;
static const int RESULT_Y = 63;
static const int EV_SCALE_Y = 127;

void ui_init() {
    canvas.createSprite(SCREEN_W, SCREEN_H);
}

static void draw_topbar(const MeterState& s, const Theme& t) {
    int tx = MODE_X;
    int ty = TOPBAR_Y;

    // Mode indicators: 13x13 box, text size 8px
    canvas.setFont(&fonts::Font0);
    canvas.setTextSize(1);

    // "A" indicator
    if (s.mode == MODE_APERTURE) {
        canvas.fillRoundRect(tx, ty, 13, 13, 2, t.fg);
        canvas.setTextColor(t.bg);
    } else {
        canvas.setTextColor(t.fg);
    }
    canvas.setCursor(tx + 4, ty + 3);
    canvas.print("A");

    // "S" indicator (Shutter priority)
    tx += 17;
    if (s.mode == MODE_SHUTTER) {
        canvas.fillRoundRect(tx, ty, 13, 13, 2, t.fg);
        canvas.setTextColor(t.bg);
    } else {
        canvas.setTextColor(t.fg);
    }
    canvas.setCursor(tx + 4, ty + 3);
    canvas.print("S");

    // EV readout centered — only show when there's a reading
    if (s.hasReading) {
        char evBuf[16];
        format_ev(s.currentEV, evBuf, sizeof(evBuf));
        char evLabel[] = "EV:";
        int labelWidth = strlen(evLabel) * 6;
        int valWidth = strlen(evBuf) * 6;
        int totalWidth = labelWidth + valWidth;
        int evStartX = EV_CENTER_X - totalWidth / 2;
        int evY = ty + 3;
        canvas.setTextColor(t.dim);
        canvas.setCursor(evStartX, evY);
        canvas.print(evLabel);
        canvas.setTextColor(t.fg);
        canvas.print(evBuf);
    }

    // Battery icon (2-bit indexed, 24x24)
    // Only check battery every 30 seconds to avoid I2C interference with keyboard
    static int cachedLevel = -1;
    static unsigned long lastBattCheck = 0;
    unsigned long now = millis();
    if (cachedLevel < 0 || (now - lastBattCheck > 30000)) {
        cachedLevel = M5Cardputer.Power.getBatteryLevel();
        lastBattCheck = now;
    }

    const unsigned char* battIcon;
    if (cachedLevel < 10) battIcon = ICON_BATTERY_0;
    else if (cachedLevel < 50) battIcon = ICON_BATTERY_10;
    else if (cachedLevel < 90) battIcon = ICON_BATTERY_50;
    else battIcon = ICON_BATTERY_90;

    // val 1 = body (fg), val 2 = bars (bg)
    int bx = SCREEN_W - 16 - 16; // 16px from right edge
    int by = 17;                  // 16px from top + 1
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 16; col++) {
            int pixelIndex = row * 16 + col;
            int byteIndex = pixelIndex / 4;
            int bitShift = (3 - (pixelIndex % 4)) * 2;
            uint8_t val = (pgm_read_byte(&battIcon[byteIndex]) >> bitShift) & 0x03;
            if (val == 1) canvas.drawPixel(bx + col, by + row, t.fg);
            else if (val == 2) canvas.drawPixel(bx + col, by + row, t.bg);
        }
    }
}

static void draw_left_column(const MeterState& s, const Theme& t) {
    // "ISO" in dim, number in fg
    int cx = ISO_X;
    draw_medium_glyph_string(canvas, cx, ISO_Y, "ISO ", t.dim);
    // Measure "ISO " width to position the number
    const char* isoLabel = "ISO ";
    int labelW = 0;
    for (const char* p = isoLabel; *p; p++) {
        if (*p == ' ') { labelW += 5; continue; }
        const GlyphDef* g = get_glyph(*p);
        if (g) labelW += g->width + 2;
    }
    char numBuf[8];
    snprintf(numBuf, sizeof(numBuf), "%d", ISO_STOPS[s.isoIndex]);
    draw_medium_glyph_string(canvas, cx + labelW, ISO_Y, numBuf, t.fg);

    // User-controlled parameter with up/down arrow
    char paramBuf[16];
    if (s.mode == MODE_SHUTTER) {
        snprintf(paramBuf, sizeof(paramBuf), "^ %s", SHUTTER_LABELS[s.shutterIndex]);
    } else {
        snprintf(paramBuf, sizeof(paramBuf), "^ f/%s", APERTURE_LABELS[s.apertureIndex]);
    }
    draw_medium_glyph_string(canvas, USER_PARAM_X, USER_PARAM_Y, paramBuf, t.fg);
}

static int measure_large_string(const char* str) {
    int w = 0;
    while (*str) {
        if (*str == ' ') { w += 10; str++; continue; }
        const GlyphDef* g = get_glyph(*str);
        if (g) w += g->width * 2 + 4;
        str++;
    }
    if (w > 0) w -= 4; // remove trailing spacing
    return w;
}

static void draw_result(const MeterState& s, const Theme& t) {
    char resultBuf[16];
    if (!s.hasReading) {
        snprintf(resultBuf, sizeof(resultBuf), "g0");
    } else if (s.mode == MODE_SHUTTER) {
        snprintf(resultBuf, sizeof(resultBuf), "f/%s", APERTURE_LABELS[s.computedApertureIndex]);
    } else {
        snprintf(resultBuf, sizeof(resultBuf), "%s", SHUTTER_LABELS[s.computedShutterIndex]);
    }

    int textWidth = measure_large_string(resultBuf);
    int areaWidth = SCREEN_W - 16 - RESULT_X;
    int x;
    if (!s.hasReading || s.mode == MODE_SHUTTER) {
        // Center aperture result and placeholder
        x = RESULT_X + (areaWidth - textWidth) / 2;
    } else {
        // Right-align shutter result
        x = SCREEN_W - 16 - textWidth;
        if (x < RESULT_X) x = RESULT_X;
    }
    draw_large_glyph_string(canvas, x, RESULT_Y, resultBuf, t.fg);
}

static void draw_ev_scale(const MeterState& s, const Theme& t) {
    if (!s.evScaleVisible) return;

    int bottom = SCREEN_H - 1;
    int xStart = 30;
    int xEnd = SCREEN_W - 30;
    float evRange = 16.0f - 8.0f; // EV 8 to 16
    int majorH = 8;
    int minorH = 4;

    // Major ticks at EV 8, 10, 12, 14, 16
    canvas.setFont(&fonts::Font0);
    canvas.setTextSize(1);
    canvas.setTextColor(t.dim);

    for (int ev = 8; ev <= 16; ev += 2) {
        int x = xStart + (int)(((float)(ev - 8) / evRange) * (xEnd - xStart));
        canvas.drawLine(x, bottom - majorH, x, bottom, t.dim);
        char label[4];
        snprintf(label, sizeof(label), "%d", ev);
        int labelW = strlen(label) * 6;
        canvas.setCursor(x - labelW / 2, bottom - majorH - 10);
        canvas.print(label);
    }

    // Minor ticks (2 per major interval, splitting each 2-EV span into thirds)
    for (int major = 8; major < 16; major += 2) {
        for (int i = 1; i <= 2; i++) {
            float ev = major + i * (2.0f / 3.0f);
            int x = xStart + (int)(((ev - 8.0f) / evRange) * (xEnd - xStart));
            canvas.drawLine(x, bottom - minorH, x, bottom, t.dim);
        }
    }

    // Current EV marker
    if (!std::isnan(s.currentEV) && s.currentEV >= 8.0f && s.currentEV <= 16.0f) {
        int x = xStart + (int)(((s.currentEV - 8.0f) / evRange) * (xEnd - xStart));
        int markerTop = bottom - majorH - 6;
        canvas.fillTriangle(x - 3, markerTop, x + 3, markerTop, x, markerTop + 4, t.fg);
    }
}


static void draw_corners() {
    uint16_t black = 0x0000;
    // Top-left
    canvas.drawPixel(0, 0, black); canvas.drawPixel(1, 0, black); canvas.drawPixel(2, 0, black);
    canvas.drawPixel(0, 1, black); canvas.drawPixel(1, 1, black);
    canvas.drawPixel(0, 2, black);
    // Top-right
    int r = SCREEN_W - 1;
    canvas.drawPixel(r, 0, black); canvas.drawPixel(r-1, 0, black); canvas.drawPixel(r-2, 0, black);
    canvas.drawPixel(r, 1, black); canvas.drawPixel(r-1, 1, black);
    canvas.drawPixel(r, 2, black);
    // Bottom-left
    int b = SCREEN_H - 1;
    canvas.drawPixel(0, b, black); canvas.drawPixel(1, b, black); canvas.drawPixel(2, b, black);
    canvas.drawPixel(0, b-1, black); canvas.drawPixel(1, b-1, black);
    canvas.drawPixel(0, b-2, black);
    // Bottom-right
    canvas.drawPixel(r, b, black); canvas.drawPixel(r-1, b, black); canvas.drawPixel(r-2, b, black);
    canvas.drawPixel(r, b-1, black); canvas.drawPixel(r-1, b-1, black);
    canvas.drawPixel(r, b-2, black);
}

void ui_render(const MeterState& state) {
    const Theme& t = THEMES[state.theme];

    canvas.fillSprite(t.bg);
    draw_topbar(state, t);
    draw_left_column(state, t);
    draw_result(state, t);
    draw_ev_scale(state, t);
    draw_corners();
    canvas.pushSprite(0, 0);
}
