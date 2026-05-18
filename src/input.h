#pragma once
#include "state.h"

enum InputEvent : uint8_t {
    INPUT_NONE = 0,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_MODE_SHUTTER,
    INPUT_MODE_APERTURE,
    INPUT_ISO_TAP,
    INPUT_METER_SINGLE,
    INPUT_METER_START,
    INPUT_METER_STOP,
    INPUT_TOGGLE_THEME,
    INPUT_TOGGLE_EV_SCALE,
    INPUT_SCREENSHOT,
};

void input_init();
InputEvent input_poll(MeterState& state);
