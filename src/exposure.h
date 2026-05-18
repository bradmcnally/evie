#pragma once
#include "state.h"

void exposure_init();
float sensor_read_ev();
void recalculate_exposure(MeterState& s);
int find_nearest_shutter(float speed_sec);
int find_nearest_aperture(float fnum);
void format_ev(float ev, char* buf, int bufSize);
