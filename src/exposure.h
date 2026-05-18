#pragma once
#include "state.h"

// Simulated sensor reading (random drift for testing)
float sensor_read_ev();

// Compute the calculated parameter after metering
void recalculate_exposure(MeterState& s);

// Find nearest 1/3-stop index in shutter table for a given speed in seconds
int find_nearest_shutter(float speed_sec);

// Find nearest 1/3-stop index in aperture table for a given f-number
int find_nearest_aperture(float fnum);

// Format EV for display with photographic 1/3-stop rounding (.0, .3, .7)
void format_ev(float ev, char* buf, int bufSize);
