// ===================================================================
// app_state.h - Kiểu dữ liệu, biến trạng thái dùng chung và đồng bộ 2 core
// ===================================================================
#pragma once

#include <Arduino.h>
#include "config.h"

// ---- Kiểu dữ liệu ----
enum State { ST_IDLE, ST_SETTLING, ST_MEASURING };
extern const char* const STATE_NAMES[];

struct Limits {
  int   bpmLow;
  int   bpmHigh;
  int   spo2Low;
  float tempLow;
  float tempHigh;
  float humHigh;
};

struct Snapshot {
  const char*   state;
  const char*   message;
  int           bpm;
  int           spo2;
  int           finger;
  float         tempC;
  float         humidity;
  int           bpmAbnormal;
  int           spo2Abnormal;
  int           envAbnormal;
  int           alarm;
  const char*   alarmReason;
  int           sos;
  int           snoozed;
  int           maxOk;
  int           dhtOk;
  int           wifiAp;
  unsigned long uptimeS;
  Limits        limits;
};

// ---- Biến trạng thái dùng chung ----
extern State               state;
extern const char*         lastMessage;
extern SemaphoreHandle_t   nvsMutex;

extern volatile bool wifiConnected;
extern volatile bool mqttConnected;
extern volatile bool wifiPortalActive;
extern volatile bool reqSnooze;
extern volatile bool reqClearSos;
extern volatile bool reqWifiPortal;
extern volatile bool reqWifiReset;

extern bool oledOk;
extern bool maxOk;
extern bool dhtOk;

extern byte          ledBrightness;
extern int           beatAvg;
extern int           spo2Avg;
extern long          lastIrValue;
extern unsigned long lastBeatFlashMs;
extern unsigned long stateStartMs;

extern int16_t       waveBuf[WAVE_WIDTH];
extern uint8_t       waveHead;

#if SIMULATION_MODE
extern int           simOverrideBpm;
extern int           simOverrideSpo2;
#endif

extern float         tempC;
extern float         humidity;
extern bool          bpmAbnormal;
extern bool          spo2Abnormal;
extern bool          envAbnormal;
extern bool          alarmActive;
extern bool          buzzerToggle;
extern const char*   alarmReason;
extern bool          sosActive;
extern unsigned long sosStartMs;
extern unsigned long snoozeUntilMs;

// ---- Khai báo hàm ----
void appStateInit();
void setState(State s, const char* msg, unsigned long ts);
bool isValidLimits(const Limits& l);
Limits getLimits();
void setLimits(const Limits& l);
void updateSnapshot();
Snapshot readSnapshot();
