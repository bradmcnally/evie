#include "state.h"

const uint16_t ISO_STOPS[] = { 25, 50, 100, 200, 400, 800, 1600, 3200 };

const float SHUTTER_SPEEDS[] = {
    1.0f/1000, 1.0f/750, 1.0f/500, 1.0f/350, 1.0f/250, 1.0f/180,
    1.0f/125, 1.0f/90, 1.0f/60, 1.0f/45, 1.0f/30, 1.0f/20,
    1.0f/15, 1.0f/10, 1.0f/8, 1.0f/6, 1.0f/4, 1.0f/3,
    1.0f/2, 1.0f/1.5f, 1.0f
};
const char* SHUTTER_LABELS[] = {
    "1/1000", "1/750", "1/500", "1/350", "1/250", "1/180",
    "1/125", "1/90", "1/60", "1/45", "1/30", "1/20",
    "1/15", "1/10", "1/8", "1/6", "1/4", "1/3",
    "1/2", "1/1.5", "1"
};

const float APERTURE_VALUES[] = {
    1.4f, 1.7f, 2.0f, 2.4f, 2.8f, 3.5f, 4.0f, 4.8f, 5.6f,
    6.7f, 8.0f, 9.5f, 11.0f, 13.0f, 16.0f, 19.0f, 22.0f
};
const char* APERTURE_LABELS[] = {
    "1.4", "1.7", "2", "2.4", "2.8", "3.5", "4", "4.8", "5.6",
    "6.7", "8", "9.5", "11", "13", "16", "19", "22"
};

void state_cycle_iso(MeterState& s) {
    s.isoIndex = (s.isoIndex + 1) % ISO_COUNT;
    s.dirty = true;
}

void state_adjust_iso(MeterState& s, int dir) {
    int next = (int)s.isoIndex + dir;
    if (next >= 0 && next < ISO_COUNT) {
        s.isoIndex = next;
        s.dirty = true;
    }
}

void state_adjust_user_param(MeterState& s, int dir) {
    if (s.mode == MODE_SHUTTER) {
        int next = (int)s.shutterIndex + dir;
        if (next >= 0 && next < SHUTTER_COUNT) {
            s.shutterIndex = next;
            s.dirty = true;
        }
    } else {
        int next = (int)s.apertureIndex - dir;
        if (next >= 0 && next < APERTURE_COUNT) {
            s.apertureIndex = next;
            s.dirty = true;
        }
    }
}

void state_set_mode(MeterState& s, PriorityMode mode) {
    if (s.mode != mode) {
        s.mode = mode;
        s.dirty = true;
    }
}

void state_toggle_theme(MeterState& s) {
    s.theme = (s.theme == THEME_DARK) ? THEME_LIGHT : THEME_DARK;
    s.dirty = true;
}

void state_toggle_ev_scale(MeterState& s) {
    s.evScaleVisible = !s.evScaleVisible;
    s.dirty = true;
}
