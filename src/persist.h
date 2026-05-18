#pragma once
#include "state.h"

void persist_init();
void persist_load(MeterState& s);
void persist_save(const MeterState& s);
