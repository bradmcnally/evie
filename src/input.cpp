#include "input.h"
#include "config.h"
#include "state.h"
#include <M5Cardputer.h>

static const uint32_t KEY_REPEAT_INITIAL = 400;
static const uint32_t KEY_REPEAT_INTERVAL = 150;
static const uint32_t I_HOLD_THRESHOLD = 300;

#if ENABLE_GPIO0_BUTTON
static const uint32_t G0_DEBOUNCE = 50;
static bool g0State = false;
static bool g0LastRaw = false;
static uint32_t g0LastChange = 0;
#endif

static uint32_t upHeldSince = 0;
static uint32_t downHeldSince = 0;
static uint32_t lastRepeatUp = 0;
static uint32_t lastRepeatDown = 0;
static uint32_t iPressedAt = 0;
static bool iWasHeld = false;

static bool upHeld = false;
static bool downHeld = false;
static bool iHeld = false;
static bool enterHeld = false;

void input_init() {
#if ENABLE_GPIO0_BUTTON
    pinMode(0, INPUT_PULLUP);
#endif
}

InputEvent input_poll(MeterState& state) {
    uint32_t now = millis();

#if ENABLE_GPIO0_BUTTON
    // GPIO0 button with debounce
    bool g0Raw = (digitalRead(0) == LOW);
    if (g0Raw != g0LastRaw) {
        g0LastChange = now;
        g0LastRaw = g0Raw;
    }
    if ((now - g0LastChange) > G0_DEBOUNCE) {
        if (g0Raw != g0State) {
            g0State = g0Raw;
            if (g0State) {
                state.metering = true;
                return INPUT_METER_START;
            } else {
                state.metering = false;
                return INPUT_METER_STOP;
            }
        }
    }
#endif

    // Always read current keyboard state for held-key detection
    Keyboard_Class::KeysState keys = M5Cardputer.Keyboard.keysState();

    // Check for key repeat on held up/down
    if (upHeld && (now - upHeldSince > KEY_REPEAT_INITIAL) &&
        (now - lastRepeatUp > KEY_REPEAT_INTERVAL)) {
        lastRepeatUp = now;
        return INPUT_UP;
    }
    if (downHeld && (now - downHeldSince > KEY_REPEAT_INITIAL) &&
        (now - lastRepeatDown > KEY_REPEAT_INTERVAL)) {
        lastRepeatDown = now;
        return INPUT_DOWN;
    }

    // Enter held = continuous metering
    bool curEnter = keys.enter;
    if (!curEnter && enterHeld) {
        enterHeld = false;
        state.metering = false;
        return INPUT_METER_STOP;
    }

    // Only process new key presses
    if (!M5Cardputer.Keyboard.isChange()) {
        return INPUT_NONE;
    }

    if (M5Cardputer.Keyboard.isPressed()) {
        // Detect current keys
        bool curUp = false, curDown = false, curI = false;

        for (auto c : keys.word) {
            if (c == ';') curUp = true;
            if (c == '.') curDown = true;
            if (c == 'i' || c == 'I') curI = true;
        }

        // Enter key = meter trigger
        if (curEnter && !enterHeld) {
            enterHeld = true;
            state.metering = true;
            return INPUT_METER_START;
        }

        // 'I' key handling
        if (curI && !iHeld) {
            iHeld = true;
            iPressedAt = now;
            iWasHeld = false;
        }
        if (curI && iHeld && (now - iPressedAt) > I_HOLD_THRESHOLD) {
            if (!state.iHeld) {
                state.iHeld = true;
                state.dirty = true;
            }
            iWasHeld = true;
            if (curUp && !upHeld) {
                state_adjust_iso(state, 1);
                return INPUT_NONE;
            }
            if (curDown && !downHeld) {
                state_adjust_iso(state, -1);
                return INPUT_NONE;
            }
            return INPUT_NONE;
        }

        // Up key
        if (curUp && !upHeld && !state.iHeld) {
            upHeld = true;
            upHeldSince = now;
            lastRepeatUp = now;
            return INPUT_UP;
        }

        // Down key
        if (curDown && !downHeld && !state.iHeld) {
            downHeld = true;
            downHeldSince = now;
            lastRepeatDown = now;
            return INPUT_DOWN;
        }

        // Mode and feature keys
        for (auto c : keys.word) {
            if (c == 's' || c == 'S') return INPUT_MODE_SHUTTER;
            if (c == 'a' || c == 'A') return INPUT_MODE_APERTURE;
            if (c == 'e' || c == 'E') return INPUT_TOGGLE_EV_SCALE;
            if (c == 'y' || c == 'Y') return INPUT_SCREENSHOT;
        }

        // ALT for theme toggle
        if (keys.alt) return INPUT_TOGGLE_THEME;
    } else {
        // Key released — update held states
        bool curUp = false, curDown = false, curI = false;
        for (auto c : keys.word) {
            if (c == ';') curUp = true;
            if (c == '.') curDown = true;
            if (c == 'i' || c == 'I') curI = true;
        }

        if (!curUp) upHeld = false;
        if (!curDown) downHeld = false;

        if (!curI && iHeld) {
            iHeld = false;
            if (state.iHeld) {
                state.iHeld = false;
                state.dirty = true;
            } else if (!iWasHeld) {
                return INPUT_ISO_TAP;
            }
        }
    }

    return INPUT_NONE;
}
