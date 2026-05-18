#pragma once
#include <cstdint>
#include <cmath>

enum PriorityMode : uint8_t { MODE_SHUTTER = 0, MODE_APERTURE = 1 };
enum ThemeMode : uint8_t { THEME_DARK = 0, THEME_LIGHT = 1 };

// ISO full stops: 25–3200
static const uint16_t ISO_STOPS[] = { 25, 50, 100, 200, 400, 800, 1600, 3200 };
static const uint8_t ISO_COUNT = 8;

// Shutter speeds in full stops (seconds)
static const float SHUTTER_SPEEDS[] = {
    1.0f/1000, 1.0f/500, 1.0f/250, 1.0f/125, 1.0f/60,
    1.0f/30, 1.0f/15, 1.0f/8, 1.0f/4, 1.0f/2, 1.0f
};
static const char* SHUTTER_LABELS[] = {
    "1/1000", "1/500", "1/250", "1/125", "1/60",
    "1/30", "1/15", "1/8", "1/4", "1/2", "1"
};
static const uint8_t SHUTTER_COUNT = 11;

// Aperture values in full stops
static const float APERTURE_VALUES[] = {
    1.4f, 2.0f, 2.8f, 4.0f, 5.6f, 8.0f, 11.0f, 16.0f, 22.0f
};
static const char* APERTURE_LABELS[] = {
    "1.4", "2", "2.8", "4", "5.6", "8", "11", "16", "22"
};
static const uint8_t APERTURE_COUNT = 9;

struct MeterState;

void state_cycle_iso(MeterState& s);
void state_adjust_iso(MeterState& s, int dir);
void state_adjust_user_param(MeterState& s, int dir);
void state_set_mode(MeterState& s, PriorityMode mode);
void state_toggle_theme(MeterState& s);
void state_toggle_ev_scale(MeterState& s);

struct MeterState {
    PriorityMode mode = MODE_SHUTTER;
    ThemeMode theme = THEME_DARK;
    bool evScaleVisible = false;

    uint8_t isoIndex = 4;       // ISO 400
    uint8_t shutterIndex = 2;   // 1/250
    uint8_t apertureIndex = 4;  // f/5.6

    float currentEV = NAN;
    bool metering = false;
    bool hasReading = false;

    uint8_t computedShutterIndex = 2;
    uint8_t computedApertureIndex = 4;

    bool dirty = true;
    bool iHeld = false;
};
