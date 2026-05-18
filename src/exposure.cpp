#include "exposure.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

static const float K = 12.5f; // incident meter calibration constant

static float simulated_ev = 12.0f;
static float drift_velocity = 0.0f;

float sensor_read_ev() {
    // Random walk with mean reversion toward EV 12
    drift_velocity += ((float)(rand() % 100 - 50) / 500.0f);
    drift_velocity += (12.0f - simulated_ev) * 0.01f;
    drift_velocity *= 0.9f; // damping

    simulated_ev += drift_velocity;
    if (simulated_ev < 6.0f) simulated_ev = 6.0f;
    if (simulated_ev > 18.0f) simulated_ev = 18.0f;

    // Quantize to 1/3 stop
    float thirds = roundf(simulated_ev * 3.0f) / 3.0f;
    return thirds;
}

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

    if (s.mode == MODE_SHUTTER) {
        // User sets shutter, compute aperture
        float shutter_sec = SHUTTER_SPEEDS[s.shutterIndex];
        // N^2 / t = L * S / K  where L = 2^EV (for incident)
        // N = sqrt(t * 2^EV * S / K)  -- wait, standard formula:
        // EV = log2(N^2 / t) at ISO 100
        // Adjusted for ISO: EV_100 = EV_s + log2(S/100)
        // N^2 / t = 2^(EV + log2(ISO/100))
        // N = sqrt(t * 2^(EV + log2(ISO/100)))
        float ev_at_iso = ev + log2f((float)iso / 100.0f);
        float n_squared = shutter_sec * powf(2.0f, ev_at_iso);
        float n = sqrtf(n_squared);
        int idx = find_nearest_aperture(n);
        if (idx < 0) idx = 0;
        if (idx >= APERTURE_COUNT) idx = APERTURE_COUNT - 1;
        s.computedApertureIndex = idx;
    } else {
        // User sets aperture, compute shutter
        float aperture = APERTURE_VALUES[s.apertureIndex];
        float ev_at_iso = ev + log2f((float)iso / 100.0f);
        // t = N^2 / 2^EV_at_iso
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
