#include "state.h"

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
