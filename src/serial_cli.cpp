// ===================================================================
// serial_cli.cpp - Giao diện lệnh Serial Debug & hiệu chuẩn cảm biến
// ===================================================================
#include "serial_cli.h"
#include "sensors.h"
#include "alarm_manager.h"
#include "storage_nvs.h"

// ---- Xử lý lệnh nhập từ Serial Monitor ----
void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

#if !SIMULATION_MODE
  if (line == "+" || line == "-") {
    sensorsAdjustLed(line == "+" ? 5 : -5);
    return;
  }
  if (line.equalsIgnoreCase("WIFI_PORTAL")) { reqWifiPortal = true; return; }
  if (line.equalsIgnoreCase("WIFI_RESET"))  { reqWifiReset  = true; return; }
#else
  if (line.startsWith("SIM_SPO2")) {
    int v = -1;
    if (sscanf(line.c_str(), "SIM_SPO2 %d", &v) == 1) {
      simOverrideSpo2 = (v <= 0) ? -1 : constrain(v, SPO2_MIN_VALID, SPO2_MAX_VALID);
      Serial.printf("[SIM] Ep SpO2 = %d\n", simOverrideSpo2);
    }
    return;
  }
  if (line.startsWith("SIM")) {
    if (line.indexOf("AUTO") >= 0) {
      simOverrideBpm = -1;
      simOverrideSpo2 = -1;
      Serial.println("[SIM] Chuyen ve doc chiet ap GPIO 34");
    } else {
      int v = -1;
      if (sscanf(line.c_str(), "SIM %d", &v) == 1 && (v == 0 || (v >= BPM_MIN_VALID && v <= BPM_MAX_VALID))) {
        simOverrideBpm = v;
        Serial.printf("[SIM] Ep BPM mo phong = %d\n", v);
      } else {
        Serial.println("[SIM] Cu phap: SIM <0 hoac 40..160>, SIM_SPO2 <70..100>, hoac SIM AUTO");
      }
    }
    return;
  }
#endif

  if (line.equalsIgnoreCase("SOS")) {
    sosActive = true;
    sosStartMs = millis();
    snoozeUntilMs = 0;
    Serial.println("[SERIAL] Da kich hoat SOS khan cap");
    return;
  }
  if (line.equalsIgnoreCase("SNOOZE")) {
    snoozeUntilMs = millis() + ALARM_SNOOZE_MS;
    if (buzzerToggle) setOutputs(true, false);
    Serial.println("[SERIAL] Tam tat coi 120s");
    return;
  }
  if (line.equalsIgnoreCase("RESET_LIMIT")) {
    Limits def = {
      BPM_LOW_DEFAULT, BPM_HIGH_DEFAULT, SPO2_LOW_DEFAULT,
      TEMP_LOW_DEFAULT, TEMP_HIGH_DEFAULT, HUM_HIGH_DEFAULT
    };
    setLimits(def);
    saveLimitsToNvs(def);
    Serial.println("[SERIAL] Da khoi phuc nguong mac dinh va luu Flash");
    return;
  }

  if (line.startsWith("LIMIT")) {
    int bl, bh, o2;
    float tl, th, hh;
    Limits next = getLimits();
    if (sscanf(line.c_str(), "LIMIT %d %d %d %f %f %f", &bl, &bh, &o2, &tl, &th, &hh) == 6) {
      next = { bl, bh, o2, tl, th, hh };
    } else if (sscanf(line.c_str(), "LIMIT %d %d %f %f %f", &bl, &bh, &tl, &th, &hh) == 5) {
      next.bpmLow = bl;
      next.bpmHigh = bh;
      next.tempLow = tl;
      next.tempHigh = th;
      next.humHigh = hh;
    } else {
      Serial.println("[SERIAL] Cu phap: LIMIT <bpmL> <bpmH> <spo2L> <tL> <tH> <hH>");
      return;
    }
    if (!isValidLimits(next)) {
      Serial.println("[SERIAL] Gia tri nguong khong hop le!");
      return;
    }
    setLimits(next);
    saveLimitsToNvs(next);
    Serial.printf("[SERIAL] Da luu nguong: BPM %d-%d, SpO2>=%d%%, T=%.1f..%.1fC, H<=%.0f%%\n",
                  next.bpmLow, next.bpmHigh, next.spo2Low, next.tempLow, next.tempHigh, next.humHigh);
  }
}
