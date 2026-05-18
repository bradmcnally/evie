#include "persist.h"
#include <Preferences.h>

static Preferences prefs;
static uint8_t lastSavedIso = 0xFF;
static uint8_t lastSavedMode = 0xFF;
static uint8_t lastSavedTheme = 0xFF;
static uint8_t lastSavedEvScale = 0xFF;

void persist_init() {
    prefs.begin("meter", false);
}

void persist_load(MeterState& s) {
    s.isoIndex = prefs.getUChar("iso", 4);
    s.mode = (PriorityMode)prefs.getUChar("mode", 0);
    s.theme = (ThemeMode)prefs.getUChar("theme", 0);
    s.evScaleVisible = prefs.getUChar("evscale", 0) != 0;

    if (s.isoIndex >= ISO_COUNT) s.isoIndex = 4;
    lastSavedIso = s.isoIndex;
    lastSavedMode = s.mode;
    lastSavedTheme = s.theme;
    lastSavedEvScale = s.evScaleVisible ? 1 : 0;
}

void persist_save(const MeterState& s) {
    if (s.isoIndex != lastSavedIso) {
        prefs.putUChar("iso", s.isoIndex);
        lastSavedIso = s.isoIndex;
    }
    if ((uint8_t)s.mode != lastSavedMode) {
        prefs.putUChar("mode", (uint8_t)s.mode);
        lastSavedMode = s.mode;
    }
    if ((uint8_t)s.theme != lastSavedTheme) {
        prefs.putUChar("theme", (uint8_t)s.theme);
        lastSavedTheme = s.theme;
    }
    uint8_t evScale = s.evScaleVisible ? 1 : 0;
    if (evScale != lastSavedEvScale) {
        prefs.putUChar("evscale", evScale);
        lastSavedEvScale = evScale;
    }
}
