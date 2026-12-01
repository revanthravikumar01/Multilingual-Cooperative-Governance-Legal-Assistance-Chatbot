// INMP441 microphone on I2S: 16 kHz, 16-bit mono blocks for the backend.
#pragma once

#include <Arduino.h>

namespace mic {

constexpr int kRate = 16000;
constexpr int kBlock = 512;  // samples per read (32 ms)

bool begin();
// Fills `out` with up to kBlock samples; returns how many (0 on error).
int read(int16_t* out);
// Call before each recording: drops stale audio and re-learns the offset quickly.
void start();

}  // namespace mic
