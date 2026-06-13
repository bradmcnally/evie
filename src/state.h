#pragma once
#include <cstdint>
#include <cmath>

enum PriorityMode : uint8_t { MODE_SHUTTER = 0, MODE_APERTURE = 1 };
enum ThemeMode : uint8_t { THEME_DARK = 0, THEME_LIGHT = 1 };

static const uint8_t ISO_COUNT = 8;
static const uint8_t SHUTTER_COUNT = 21;
static const uint8_t APERTURE_COUNT = 17;

extern const uint16_t ISO_STOPS[];
extern const float SHUTTER_SPEEDS[];
extern const char* SHUTTER_LABELS[];
extern const float APERTURE_VALUES[];
extern const char* APERTURE_LABELS[];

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
    uint8_t shutterIndex = 4;   // 1/250
    uint8_t apertureIndex = 8;  // f/5.6

    float currentEV = NAN;
    bool metering = false;
    bool hasReading = false;
    bool sensorError = false;

    uint8_t computedShutterIndex = 4;
    uint8_t computedApertureIndex = 8;

    bool dirty = true;
    bool iHeld = false;
};
