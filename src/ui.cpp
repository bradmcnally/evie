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
};

static const Theme THEMES[] = {
    {
        RGB565(0x2d, 0x2a, 0x2a),  // bg: #2d2a2a
        RGB565(0xac, 0xbc, 0xa0),  // fg: #acbca0
        RGB565(0x6a, 0x71, 0x65),  // dim: #6a7165
    },
    {
        RGB565(0xac, 0xbc, 0xa0),  // bg: #acbca0
        RGB565(0x2d, 0x2a, 0x2a),  // fg: #2d2a2a
        RGB565(0x6a, 0x71, 0x65),  // dim: #6a7165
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

void ui_splash() {
    const Theme& t = THEMES[0];
    canvas.fillSprite(t.bg);

    // "Evie" centered
    canvas.setFont(&fonts::Font0);
    canvas.setTextSize(3);
    canvas.setTextColor(t.fg);
    const char* logo = "Evie";
    int logoW = strlen(logo) * 6 * 3;
    canvas.setCursor((SCREEN_W - logoW) / 2, (SCREEN_H - 24) / 2);
    canvas.print(logo);

    // Version in lower-left
    canvas.setTextSize(1);
    canvas.setTextColor(t.dim);
    canvas.setCursor(4, SCREEN_H - 10);
    canvas.print("v0.1");

    // "beepbot" in lower-right
    const char* maker = "beepbot";
    int makerW = strlen(maker) * 6;
    canvas.setCursor(SCREEN_W - makerW - 4, SCREEN_H - 10);
    canvas.print(maker);

    canvas.pushSprite(0, 0);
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
    bool first = true;
    while (*str) {
        if (*str == ' ') { w += 10; first = false; str++; continue; }
        const GlyphDef* g = get_glyph(*str);
        if (g) {
            if (!first) w += 4;
            w += g->width * 2;
            first = false;
        }
        str++;
    }
    return w;
}

static void draw_result(const MeterState& s, const Theme& t) {
    char resultBuf[16];
    if (s.sensorError) {
        snprintf(resultBuf, sizeof(resultBuf), "err");
    } else if (!s.hasReading) {
        snprintf(resultBuf, sizeof(resultBuf), "g0");
    } else if (s.mode == MODE_SHUTTER) {
        snprintf(resultBuf, sizeof(resultBuf), "f/%s", APERTURE_LABELS[s.computedApertureIndex]);
    } else {
        snprintf(resultBuf, sizeof(resultBuf), "%s", SHUTTER_LABELS[s.computedShutterIndex]);
    }

    int textWidth = measure_large_string(resultBuf);
    int areaWidth = SCREEN_W - 16 - RESULT_X;
    int x;
    if (s.sensorError || !s.hasReading || s.mode == MODE_SHUTTER) {
        x = RESULT_X + (areaWidth - textWidth) / 2;
    } else {
        x = SCREEN_W - 16 - textWidth;
        if (x < RESULT_X) x = RESULT_X;
    }
    draw_large_glyph_string(canvas, x, RESULT_Y, resultBuf, t.fg);
}

static void draw_ev_scale(const MeterState& s, const Theme& t) {
    if (!s.evScaleVisible) return;

    int bottom = SCREEN_H - 1;
    int xStart = 20;
    int xEnd = SCREEN_W - 20;
    float evMin = 6.0f;
    float evMax = 18.0f;
    float evRange = evMax - evMin;
    int majorH = 6;
    int minorH = 3;

    canvas.setFont(&fonts::Font0);
    canvas.setTextSize(1);
    canvas.setTextColor(t.dim);

    for (int ev = 6; ev <= 18; ev += 2) {
        int x = xStart + (int)(((float)(ev - (int)evMin) / evRange) * (xEnd - xStart));
        canvas.drawLine(x, bottom - majorH, x, bottom, t.dim);
        char label[4];
        snprintf(label, sizeof(label), "%d", ev);
        int labelW = strlen(label) * 6;
        canvas.setCursor(x - labelW / 2, bottom - majorH - 10);
        canvas.print(label);
    }

    for (int major = 6; major < 18; major += 2) {
        for (int i = 1; i <= 2; i++) {
            float ev = major + i * (2.0f / 3.0f);
            int x = xStart + (int)(((ev - evMin) / evRange) * (xEnd - xStart));
            canvas.drawLine(x, bottom - minorH, x, bottom, t.dim);
        }
    }

    if (!std::isnan(s.currentEV) && s.currentEV >= evMin && s.currentEV <= evMax) {
        int x = xStart + (int)(((s.currentEV - evMin) / evRange) * (xEnd - xStart));
        int markerTop = bottom - majorH - 6;
        canvas.fillTriangle(x - 3, markerTop, x + 3, markerTop, x, markerTop + 4, t.fg);
    }
}


void ui_render(const MeterState& state) {
    const Theme& t = THEMES[state.theme];

    canvas.fillSprite(t.bg);
    draw_topbar(state, t);
    draw_left_column(state, t);
    draw_result(state, t);
    draw_ev_scale(state, t);
    canvas.pushSprite(0, 0);
}
