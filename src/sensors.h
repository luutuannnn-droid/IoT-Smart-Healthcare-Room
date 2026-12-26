// ===================================================================
// sensors.h - Cảm biến sinh tồn MAX30102 (BPM + SpO2 + sóng PPG) & DHT22
// ===================================================================
#pragma once

#include "app_state.h"

void sensorsInit();
void updateDht();
void resetMeasurementBuffers();
void readHeartRateSensor();
void checkFingerTimeout();

#if !SIMULATION_MODE
void sensorsAdjustLed(int delta);
#endif
