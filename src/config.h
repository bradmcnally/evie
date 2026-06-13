#pragma once

// Debug/development features — set to 0 for release builds
#define ENABLE_SCREENSHOTS 0

// GPIO0 meter button — disable if no external button connected,
// as raw GPIO0 access can conflict with keyboard on some boards
#define ENABLE_GPIO0_BUTTON 1

// Set to 1 to use real BH1750 sensor on I2C (Grove Port A: G1/G2), 0 for simulated data
#define USE_REAL_SENSOR 1
