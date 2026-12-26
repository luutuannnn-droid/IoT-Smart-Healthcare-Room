// ===================================================================
// app_state.cpp - Quản lý trạng thái toàn cục và đồng bộ dữ liệu giữa 2 core
// ===================================================================
#include "app_state.h"

// ---- Biến trạng thái ----
const char* const STATE_NAMES[] = {"IDLE", "SETTLING", "MEASURING"};

State               state       = ST_IDLE;
const char*         lastMessage = "Dat ngon tay vao...";
SemaphoreHandle_t   nvsMutex    = nullptr;

static Limits       limits      = {
  BPM_LOW_DEFAULT, BPM_HIGH_DEFAULT, SPO2_LOW_DEFAULT,
  TEMP_LOW_DEFAULT, TEMP_HIGH_DEFAULT, HUM_HIGH_DEFAULT
};
static Snapshot     snap;
static portMUX_TYPE sharedMux   = portMUX_INITIALIZER_UNLOCKED;

volatile bool wifiConnected    = false;
volatile bool mqttConnected    = false;
volatile bool wifiPortalActive = false;
volatile bool reqSnooze        = false;
volatile bool reqClearSos      = false;
volatile bool reqWifiPortal    = false;
volatile bool reqWifiReset     = false;

bool oledOk = false;
bool maxOk  = false;
bool dhtOk  = false;

byte          ledBrightness   = MAX_LED_BRIGHTNESS;
int           beatAvg         = 0;
int           spo2Avg         = 0;
long          lastIrValue     = 0;
unsigned long lastBeatFlashMs = 0;
unsigned long stateStartMs    = 0;

int16_t       waveBuf[WAVE_WIDTH];
uint8_t       waveHead        = 0;

#if SIMULATION_MODE
int           simOverrideBpm  = -1;
int           simOverrideSpo2 = -1;
#endif

float         tempC          = NAN;
float         humidity       = NAN;
bool          bpmAbnormal    = false;
bool          spo2Abnormal   = false;
bool          envAbnormal    = false;
bool          alarmActive    = false;
bool          buzzerToggle   = false;
const char*   alarmReason    = "NONE";
bool          sosActive      = false;
unsigned long sosStartMs     = 0;
unsigned long snoozeUntilMs  = 0;

// ---- Hàm khởi tạo & tiện ích trạng thái ----
void appStateInit() {
  nvsMutex = xSemaphoreCreateMutex();
}

void setState(State s, const char* msg, unsigned long ts) {
  state        = s;
  stateStartMs = ts;
  lastMessage  = msg;
  if (SHOW_DEBUG) Serial.printf("[STATE] %s - %s\n", STATE_NAMES[s], msg);
}

// ---- Quản lý ngưỡng an toàn (Thread-safe) ----
bool isValidLimits(const Limits& l) {
  return (l.bpmLow >= 30 && l.bpmHigh <= 200 && l.bpmLow < l.bpmHigh) &&
         (l.spo2Low >= SPO2_MIN_VALID && l.spo2Low <= 99) &&
         (l.tempLow >= 0.0f && l.tempHigh <= 60.0f && l.tempLow < l.tempHigh) &&
         (l.humHigh >= 20.0f && l.humHigh <= 100.0f);
}

Limits getLimits() {
  Limits l;
  portENTER_CRITICAL(&sharedMux);
  l = limits;
  portEXIT_CRITICAL(&sharedMux);
  return l;
}

void setLimits(const Limits& l) {
  portENTER_CRITICAL(&sharedMux);
  limits      = l;
  snap.limits = l;
  portEXIT_CRITICAL(&sharedMux);
}

// ---- Đồng bộ dữ liệu Snapshot giữa Core 1 và Core 0 ----
void updateSnapshot() {
  unsigned long now = millis();
  bool isSnoozed = (!sosActive) && (snoozeUntilMs != 0) && ((long)(snoozeUntilMs - now) > 0);

  portENTER_CRITICAL(&sharedMux);
  snap.state        = STATE_NAMES[state];
  snap.message      = maxOk ? lastMessage : "Loi cam bien MAX30102!";
  snap.bpm          = (state == ST_MEASURING) ? beatAvg : 0;
  snap.spo2         = (state == ST_MEASURING) ? spo2Avg : 0;
  snap.finger       = (state != ST_IDLE) ? 1 : 0;
  snap.tempC        = tempC;
  snap.humidity     = humidity;
  snap.bpmAbnormal  = bpmAbnormal ? 1 : 0;
  snap.spo2Abnormal = spo2Abnormal ? 1 : 0;
  snap.envAbnormal  = envAbnormal ? 1 : 0;
  snap.alarm        = alarmActive ? 1 : 0;
  snap.alarmReason  = alarmReason;
  snap.sos          = sosActive ? 1 : 0;
  snap.snoozed      = isSnoozed ? 1 : 0;
  snap.maxOk        = maxOk ? 1 : 0;
  snap.dhtOk        = dhtOk ? 1 : 0;
  snap.wifiAp       = wifiPortalActive ? 1 : 0;
  snap.uptimeS      = now / 1000;
  snap.limits       = limits;
  portEXIT_CRITICAL(&sharedMux);
}

Snapshot readSnapshot() {
  Snapshot s;
  portENTER_CRITICAL(&sharedMux);
  s = snap;
  portEXIT_CRITICAL(&sharedMux);
  return s;
}
