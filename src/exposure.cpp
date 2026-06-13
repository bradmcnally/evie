#include "exposure.h"
#include "config.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

#if USE_REAL_SENSOR

#include <Wire.h>
#include <M5Cardputer.h>

static const uint8_t BH1750_ADDR = 0x23;

void exposure_init() {
    M5.Ex_I2C.begin();
    Wire.begin(1, 2, 400000);
    delay(50);

    Wire.beginTransmission(BH1750_ADDR);
    Wire.write(0x01);
    Wire.endTransmission();
    delay(10);
    Wire.beginTransmission(BH1750_ADDR);
    Wire.write(0x10);
    Wire.endTransmission();
    delay(180);
}

float sensor_read_ev() {
    uint8_t n = Wire.requestFrom(BH1750_ADDR, (uint8_t)2);
    if (n < 2) return NAN;

    uint8_t high = Wire.read();
    uint8_t low = Wire.read();
    float lux = (float)((high << 8) | low) / 1.2f;

    if (lux <= 0.0f) return NAN;

    float ev = log2f(lux / 2.5f) + 3.0f;
    if (ev < 0.0f) ev = 0.0f;
    if (ev > 18.0f) ev = 18.0f;

    float thirds = roundf(ev * 3.0f) / 3.0f;
    return thirds;
}

#else

#include <esp_random.h>

static float simulated_ev = 12.0f;
static float drift_velocity = 0.0f;

void exposure_init() {
    srand(esp_random());
}

float sensor_read_ev() {
    drift_velocity += ((float)(rand() % 100 - 50) / 500.0f);
    drift_velocity += (12.0f - simulated_ev) * 0.01f;
    drift_velocity *= 0.9f;

    simulated_ev += drift_velocity;
    if (simulated_ev < 6.0f) simulated_ev = 6.0f;
    if (simulated_ev > 18.0f) simulated_ev = 18.0f;

    float thirds = roundf(simulated_ev * 3.0f) / 3.0f;
    return thirds;
}

#endif

int find_nearest_shutter(float speed_sec) {
    int best = 0;
    float bestDist = fabsf(logf(SHUTTER_SPEEDS[0]) - logf(speed_sec));
    for (int i = 1; i < SHUTTER_COUNT; i++) {
        float dist = fabsf(logf(SHUTTER_SPEEDS[i]) - logf(speed_sec));
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

int find_nearest_aperture(float fnum) {
    int best = 0;
    float bestDist = fabsf(logf(APERTURE_VALUES[0]) - logf(fnum));
    for (int i = 1; i < APERTURE_COUNT; i++) {
        float dist = fabsf(logf(APERTURE_VALUES[i]) - logf(fnum));
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

void recalculate_exposure(MeterState& s) {
    if (std::isnan(s.currentEV)) return;

    float ev = s.currentEV;
    uint16_t iso = ISO_STOPS[s.isoIndex];

    // N^2 / t = 2^(EV + log2(ISO/100))
    float ev_at_iso = ev + log2f((float)iso / 100.0f);

    if (s.mode == MODE_SHUTTER) {
        float shutter_sec = SHUTTER_SPEEDS[s.shutterIndex];
        float n = sqrtf(shutter_sec * powf(2.0f, ev_at_iso));
        int idx = find_nearest_aperture(n);
        if (idx < 0) idx = 0;
        if (idx >= APERTURE_COUNT) idx = APERTURE_COUNT - 1;
        s.computedApertureIndex = idx;
    } else {
        float aperture = APERTURE_VALUES[s.apertureIndex];
        float t = (aperture * aperture) / powf(2.0f, ev_at_iso);
        int idx = find_nearest_shutter(t);
        if (idx < 0) idx = 0;
        if (idx >= SHUTTER_COUNT) idx = SHUTTER_COUNT - 1;
        s.computedShutterIndex = idx;
    }

    s.hasReading = true;
    s.dirty = true;
}

void format_ev(float ev, char* buf, int bufSize) {
    if (std::isnan(ev)) {
        snprintf(buf, bufSize, "--");
        return;
    }
    int whole = (int)floorf(ev);
    float frac = ev - whole;
    // Map to photographic thirds: .0, .3, .7
    int third = (int)roundf(frac * 3.0f);
    if (third == 0) {
        snprintf(buf, bufSize, "%d", whole);
    } else if (third == 1) {
        snprintf(buf, bufSize, "%d.3", whole);
    } else if (third == 2) {
        snprintf(buf, bufSize, "%d.7", whole);
    } else {
        snprintf(buf, bufSize, "%d", whole + 1);
    }
}
