// ===================================================================
// storage_nvs.cpp - Lưu và nạp ngưỡng cảnh báo trong bộ nhớ Flash NVS
// ===================================================================
#include "storage_nvs.h"
#include <Preferences.h>

static Preferences prefs;

// ---- Nạp ngưỡng từ Flash NVS ----
void loadLimitsFromNvs() {
  if (nvsMutex) xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (prefs.begin(NVS_NAMESPACE, true)) {
    Limits saved;
    saved.bpmLow   = prefs.getInt("bpm_low",    BPM_LOW_DEFAULT);
    saved.bpmHigh  = prefs.getInt("bpm_high",   BPM_HIGH_DEFAULT);
    saved.spo2Low  = prefs.getInt("spo2_low",   SPO2_LOW_DEFAULT);
    saved.tempLow  = prefs.getFloat("temp_low", TEMP_LOW_DEFAULT);
    saved.tempHigh = prefs.getFloat("temp_high", TEMP_HIGH_DEFAULT);
    saved.humHigh  = prefs.getFloat("hum_high", HUM_HIGH_DEFAULT);
    prefs.end();

    if (isValidLimits(saved)) {
      setLimits(saved);
      if (SHOW_DEBUG) {
        Serial.printf("[NVS] Da nap nguong: BPM %d-%d, SpO2>=%d%%, T=%.1f..%.1fC, H<=%.0f%%\n",
                      saved.bpmLow, saved.bpmHigh, saved.spo2Low, saved.tempLow, saved.tempHigh, saved.humHigh);
      }
    }
  }
  if (nvsMutex) xSemaphoreGive(nvsMutex);
}

// ---- Lưu ngưỡng xuống Flash NVS ----
void saveLimitsToNvs(const Limits& l) {
  if (nvsMutex) xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putInt("bpm_low",    l.bpmLow);
    prefs.putInt("bpm_high",   l.bpmHigh);
    prefs.putInt("spo2_low",   l.spo2Low);
    prefs.putFloat("temp_low", l.tempLow);
    prefs.putFloat("temp_high", l.tempHigh);
    prefs.putFloat("hum_high", l.humHigh);
    prefs.end();
  }
  if (nvsMutex) xSemaphoreGive(nvsMutex);
}
