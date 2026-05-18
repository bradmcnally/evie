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
    input_init();
    glyphs_init();
    ui_init();

    state.currentEV = NAN;
    state.hasReading = false;
    state.metering = false;
    state.dirty = true;
}

void loop() {
    M5Cardputer.update();

    InputEvent event = input_poll(state);

    switch (event) {
        case INPUT_UP:
            state_adjust_user_param(state, -1); // up = faster shutter / wider aperture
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
        case INPUT_METER_START:
            state.currentEV = sensor_read_ev();
            recalculate_exposure(state);
            break;
        case INPUT_METER_STOP:
            // Reading is locked on release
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

    // Continuous metering while GPIO0 held
    if (state.metering) {
        state.currentEV = sensor_read_ev();
        recalculate_exposure(state);
    }

    // Persist settings when they change
    persist_save(state);

    // Only redraw when state changed
    if (state.dirty) {
        ui_render(state);
        state.dirty = false;
    }

    delay(16); // ~60fps cap
}
