#include "input.h"
#include "config.h"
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
static bool iHoldFired = false;

static bool upHeld = false;
static bool downHeld = false;
static bool iHeld = false;
static bool enterHeld = false;

void input_init() {
#if ENABLE_GPIO0_BUTTON
    pinMode(0, INPUT_PULLUP);
#endif
}

InputEvent input_poll() {
    uint32_t now = millis();

#if ENABLE_GPIO0_BUTTON
    bool g0Raw = (digitalRead(0) == LOW);
    if (g0Raw != g0LastRaw) {
        g0LastChange = now;
        g0LastRaw = g0Raw;
    }
    if ((now - g0LastChange) > G0_DEBOUNCE) {
        if (g0Raw != g0State) {
            g0State = g0Raw;
            if (g0State) return INPUT_METER_START;
            else return INPUT_METER_STOP;
        }
    }
#endif

    Keyboard_Class::KeysState keys = M5Cardputer.Keyboard.keysState();

    // Key repeat on held up/down
    if (upHeld && !iHeld && (now - upHeldSince > KEY_REPEAT_INITIAL) &&
        (now - lastRepeatUp > KEY_REPEAT_INTERVAL)) {
        lastRepeatUp = now;
        return INPUT_UP;
    }
    if (downHeld && !iHeld && (now - downHeldSince > KEY_REPEAT_INITIAL) &&
        (now - lastRepeatDown > KEY_REPEAT_INTERVAL)) {
        lastRepeatDown = now;
        return INPUT_DOWN;
    }

    // Enter held = continuous metering
    bool curEnter = keys.enter;
    if (!curEnter && enterHeld) {
        enterHeld = false;
        return INPUT_METER_STOP;
    }

    if (!M5Cardputer.Keyboard.isChange()) {
        return INPUT_NONE;
    }

    if (M5Cardputer.Keyboard.isPressed()) {
        bool curUp = false, curDown = false, curI = false;

        for (auto c : keys.word) {
            if (c == ';') curUp = true;
            if (c == '.') curDown = true;
            if (c == 'i' || c == 'I') curI = true;
        }

        // Enter key = meter trigger
        if (curEnter && !enterHeld) {
            enterHeld = true;
            return INPUT_METER_START;
        }

        // 'I' key handling
        if (curI && !iHeld) {
            iHeld = true;
            iPressedAt = now;
            iWasHeld = false;
            iHoldFired = false;
        }
        if (curI && iHeld && (now - iPressedAt) > I_HOLD_THRESHOLD) {
            if (!iHoldFired) {
                iHoldFired = true;
                iWasHeld = true;
                return INPUT_I_HOLD_START;
            }
            iWasHeld = true;
            if (curUp && !upHeld) {
                upHeld = true;
                return INPUT_ISO_UP;
            }
            if (curDown && !downHeld) {
                downHeld = true;
                return INPUT_ISO_DOWN;
            }
            return INPUT_NONE;
        }

        // Up key
        if (curUp && !upHeld && !iHeld) {
            upHeld = true;
            upHeldSince = now;
            lastRepeatUp = now;
            return INPUT_UP;
        }

        // Down key
        if (curDown && !downHeld && !iHeld) {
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

        if (keys.alt) return INPUT_TOGGLE_THEME;
    } else {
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
            if (iWasHeld) {
                return INPUT_I_HOLD_END;
            } else {
                return INPUT_ISO_TAP;
            }
        }
    }

    return INPUT_NONE;
}
