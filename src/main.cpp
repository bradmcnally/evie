#include <M5Cardputer.h>
#include "config.h"
#include "state.h"
#include "input.h"
#include "exposure.h"
#include "ui.h"
#include "glyphs.h"
#include "persist.h"
#if ENABLE_SCREENSHOTS
#include "screenshot.h"
#endif

static MeterState state;

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg);

    persist_init();
    persist_load(state);
    exposure_init();
    input_init();
    glyphs_init();
    ui_init();
    ui_splash();
    delay(2500);

    state.currentEV = NAN;
    state.hasReading = false;
    state.metering = false;
    state.dirty = true;
}

void loop() {
    M5Cardputer.update();

    InputEvent event = input_poll();

    switch (event) {
        case INPUT_UP:
            state_adjust_user_param(state, -1);
            break;
        case INPUT_DOWN:
            state_adjust_user_param(state, 1);
            break;
        case INPUT_MODE_SHUTTER:
            state_set_mode(state, MODE_SHUTTER);
            break;
        case INPUT_MODE_APERTURE:
            state_set_mode(state, MODE_APERTURE);
            break;
        case INPUT_ISO_TAP:
            state_cycle_iso(state);
            break;
        case INPUT_ISO_UP:
            state_adjust_iso(state, 1);
            break;
        case INPUT_ISO_DOWN:
            state_adjust_iso(state, -1);
            break;
        case INPUT_METER_START:
            state.metering = true;
            state.currentEV = sensor_read_ev();
            if (std::isnan(state.currentEV)) {
                state.sensorError = true;
                state.dirty = true;
            } else {
                state.sensorError = false;
                recalculate_exposure(state);
            }
            break;
        case INPUT_METER_STOP:
            state.metering = false;
            break;
        case INPUT_I_HOLD_START:
            state.iHeld = true;
            state.dirty = true;
            break;
        case INPUT_I_HOLD_END:
            state.iHeld = false;
            state.dirty = true;
            break;
        case INPUT_TOGGLE_THEME:
            state_toggle_theme(state);
            break;
        case INPUT_TOGGLE_EV_SCALE:
            state_toggle_ev_scale(state);
            break;
        case INPUT_SCREENSHOT:
#if ENABLE_SCREENSHOTS
            takeScreenshot();
#endif
            break;
        case INPUT_NONE:
        default:
            break;
    }

    if (state.metering) {
        state.currentEV = sensor_read_ev();
        if (std::isnan(state.currentEV)) {
            state.sensorError = true;
            state.dirty = true;
        } else {
            state.sensorError = false;
            recalculate_exposure(state);
        }
    }

    if (state.dirty) {
        persist_save(state);
        ui_render(state);
        state.dirty = false;
    }

    delay(16);
}
