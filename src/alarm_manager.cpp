// ===================================================================
// alarm_manager.cpp - Cảnh báo tầng 1 tại chỗ (Còi, LED) & nút BOOT (Snooze/SOS)
// ===================================================================
#include "alarm_manager.h"

static unsigned long alarmSinceMs = 0;
static unsigned long beepToggleMs = 0;

// ---- Khởi tạo & điều khiển ngõ ra cảnh báo ----
void setOutputs(bool ledOn, bool buzzOn) {
  digitalWrite(PIN_LED, ledOn ? HIGH : LOW);
#if SIMULATION_MODE
  if (buzzOn) tone(PIN_BUZZER, 2000);
  else        noTone(PIN_BUZZER);
#else
  digitalWrite(PIN_BUZZER, buzzOn ? HIGH : LOW);
#endif
}

void alarmInit() {
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
  setOutputs(false, false);
}

// ---- Xử lý nút BOOT (Snooze còi & SOS khẩn cấp) ----
void handleBootButton() {
  unsigned long now = millis();

  if (reqSnooze) {
    reqSnooze = false;
    snoozeUntilMs = now + ALARM_SNOOZE_MS;
    if (buzzerToggle) setOutputs(true, false);
    if (SHOW_DEBUG) Serial.println("[ALARM] Da tam tat coi 120s (lenh MQTT)");
  }
  if (reqClearSos) {
    reqClearSos = false;
    sosActive = false;
    if (SHOW_DEBUG) Serial.println("[SOS] Da tat SOS (lenh MQTT)");
  }

  static bool btnDown = false;
  static bool holdHandled = false;
  static unsigned long downMs = 0;

  bool pressed = (digitalRead(PIN_BTN_BOOT) == LOW);
  if (pressed && !btnDown) {
    btnDown = true;
    holdHandled = false;
    downMs = now;
  } else if (pressed && btnDown && !holdHandled && (now - downMs >= SOS_HOLD_MS)) {
    holdHandled = true;
    sosActive = true;
    sosStartMs = now;
    snoozeUntilMs = 0;
    Serial.println("[SOS] KICH HOAT CAP CUU KHAN CAP (giu nut BOOT >= 2s)!");
  } else if (!pressed && btnDown) {
    unsigned long held = now - downMs;
    btnDown = false;
    if (!holdHandled && held >= 50) {
      if (sosActive) {
        sosActive = false;
        Serial.println("[SOS] Da tat che do SOS bang nut BOOT");
      } else if (alarmActive) {
        snoozeUntilMs = now + ALARM_SNOOZE_MS;
        if (buzzerToggle) setOutputs(true, false);
        Serial.println("[ALARM] Tam tat tieng coi 120s (LED & MQTT van canh bao)");
      }
    }
  }
}

// ---- Cập nhật trạng thái cảnh báo tầng 1 (Debounce 2s) ----
void updateAlarm() {
  unsigned long now = millis();
  if (sosActive && (now - sosStartMs >= SOS_DURATION_MS)) {
    sosActive = false;
  }
  if (snoozeUntilMs != 0 && (long)(snoozeUntilMs - now) <= 0) {
    snoozeUntilMs = 0;
  }

  Limits l = getLimits();
  bpmAbnormal = (state == ST_MEASURING) && (beatAvg > 0) &&
                (beatAvg < l.bpmLow || beatAvg > l.bpmHigh);
  spo2Abnormal = (state == ST_MEASURING) && (spo2Avg >= SPO2_MIN_VALID) &&
                 (spo2Avg < l.spo2Low);

  bool tempLowBad  = !isnan(tempC) && (tempC < l.tempLow);
  bool tempHighBad = !isnan(tempC) && (tempC > l.tempHigh);
  bool humHighBad  = !isnan(humidity) && (humidity > l.humHigh);
  envAbnormal = tempLowBad || tempHighBad || humHighBad;

  const char* reason = "NONE";
  if (sosActive)         reason = "SOS";
  else if (spo2Abnormal) reason = "SPO2_LOW";
  else if (bpmAbnormal)  reason = (beatAvg < l.bpmLow) ? "BPM_LOW" : "BPM_HIGH";
  else if (tempHighBad)  reason = "TEMP_HIGH";
  else if (tempLowBad)   reason = "TEMP_LOW";
  else if (humHighBad)   reason = "HUM_HIGH";

  if (strcmp(reason, "NONE") == 0) {
    alarmSinceMs = 0;
    alarmActive  = false;
    alarmReason  = "NONE";
    if (buzzerToggle) {
      buzzerToggle = false;
      setOutputs(false, false);
    }
    return;
  }

  if (!sosActive) {
    if (alarmSinceMs == 0) { alarmSinceMs = now; return; }
    if (now - alarmSinceMs < ALARM_DELAY_MS) return;
  }

  alarmActive = true;
  alarmReason = reason;

  bool isSnoozed = (!sosActive) && (snoozeUntilMs != 0) && ((long)(snoozeUntilMs - now) > 0);
  if (now - beepToggleMs >= ALARM_BLINK_MS) {
    beepToggleMs = now;
    buzzerToggle = !buzzerToggle;
    setOutputs(buzzerToggle, buzzerToggle && !isSnoozed);
  }
}
