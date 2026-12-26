// =====================================================================
// FILE TỰ ĐỘNG SINH bởi tools/make_wokwi_sketch.py - KHÔNG SỬA TAY.
// Nguồn: include/config.h + các module trong src/
// =====================================================================
#define SIMULATION_MODE 1

// ---------------- include/config.h ----------------
// ===================================================================
// config.h - Cấu hình chung: WiFi, WiFiManager, MQTT, GPIO, MAX30102 (BPM+SpO2), ngưỡng
// ===================================================================

// ---- Chế độ mô phỏng (0 = phần cứng thật MAX30102, 1 = mô phỏng Wokwi) ----
#ifndef SIMULATION_MODE
#define SIMULATION_MODE     0
#endif

// ---- Wi-Fi & WiFiManager (Cấu hình động qua điện thoại khi đổi Wi-Fi) ----
#if SIMULATION_MODE
  #define WIFI_SSID         "Wokwi-GUEST"
  #define WIFI_PASS         ""
#else
  #if __has_include("secrets.h")
    #include "secrets.h"
  #else
    #define WIFI_SSID       "YOUR_WIFI_SSID"
    #define WIFI_PASS       "YOUR_WIFI_PASSWORD"
  #endif
#endif
#define WIFI_AP_NAME            "SmartRoom_WiFi_Setup"
#define WIFI_AP_PASS            "12345678"
#define WIFI_CONNECT_TIMEOUT_MS 12000

// ---- MQTT (định danh riêng theo môn học tránh trùng trên broker công cộng) ----
#define MQTT_HOST           "broker.hivemq.com"
#define MQTT_PORT           1883
#define TOPIC_TELEMETRY     "phy3640/tuan23001637/smart_room/telemetry"
#define TOPIC_COMMAND       "phy3640/tuan23001637/smart_room/command"
#define TOPIC_STATUS        "phy3640/tuan23001637/smart_room/status"
#define CMD_TOKEN           "tuan23001637"

// ---- Chân phần cứng (ESP32 CP2102) ----
#define PIN_I2C_SDA         21
#define PIN_I2C_SCL         22
#define PIN_DHT             32
#define DHT_TYPE            DHT22
#define PIN_BUZZER          27
#define PIN_LED             26
#define PIN_BTN_BOOT        0
#define PIN_SIM_BPM         34

// ---- OLED SSD1306 ----
#define SCREEN_WIDTH        128
#define SCREEN_HEIGHT       64
#define OLED_RESET          -1
#define OLED_ADDR           0x3C

// ---- MAX30102 (Đo song song Nhịp tim BPM + Nồng độ oxy SpO2) ----
#define MAX_LED_BRIGHTNESS  0x24
#define MAX_SAMPLE_AVERAGE  4
#define MAX_LED_MODE        2
#define MAX_SAMPLE_RATE     200
#define MAX_PULSE_WIDTH     411
#define MAX_ADC_RANGE       4096
#define MAX_RED_AMPLITUDE   0x16

// ---- Thuật toán nhịp tim, SpO2 & đồ thị sóng PPG ----
#define FINGER_THRESHOLD    30000
#define FINGER_TIMEOUT_MS   1000
#define SETTLE_MS           1000
#define BEAT_TIMEOUT_MS     10000
#define RATE_WINDOW_SIZE    5
#define BPM_MIN_VALID       40
#define BPM_MAX_VALID       160
#define SPO2_MIN_VALID      70
#define SPO2_MAX_VALID      100
#define WAVE_WIDTH          128

// ---- Ngưỡng cảnh báo mặc định (lưu vào Flash NVS, đổi được từ xa qua Node-RED) ----
#define BPM_LOW_DEFAULT     50
#define BPM_HIGH_DEFAULT    100
#define SPO2_LOW_DEFAULT    94
#define TEMP_LOW_DEFAULT    18.0f
#define TEMP_HIGH_DEFAULT   32.0f
#define HUM_HIGH_DEFAULT    80.0f

// ---- Cơ chế cảnh báo tại chỗ (Tầng 1 trên ESP32; Tầng 2 lọc >= 15s trên Node-RED) ----
#define ALARM_DELAY_MS      2000
#define ALARM_SNOOZE_MS     120000
#define SOS_HOLD_MS         2000
#define SOS_DURATION_MS     15000
#define NVS_NAMESPACE       "smart_room"

// ---- Chu kỳ (ms) ----
#define TELEMETRY_PERIOD_MS 1000
#define DHT_PERIOD_MS       3000
#define OLED_IDLE_PERIOD_MS 1000
#define OLED_WAVE_PERIOD_MS 350
#define ALARM_BLINK_MS      300
#define WIFI_RETRY_MS       10000
#define MQTT_RETRY_MS       3000

// ---- Debug ----
#define SHOW_DEBUG          1

// ---------------- src/app_state.h ----------------
// ===================================================================
// app_state.h - Kiểu dữ liệu, biến trạng thái dùng chung và đồng bộ 2 core
// ===================================================================

#include <Arduino.h>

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

// ---------------- src/storage_nvs.h ----------------
// ===================================================================
// storage_nvs.h - Lưu và nạp ngưỡng cảnh báo trong bộ nhớ Flash NVS
// ===================================================================


void loadLimitsFromNvs();
void saveLimitsToNvs(const Limits& l);

// ---------------- src/sensors.h ----------------
// ===================================================================
// sensors.h - Cảm biến sinh tồn MAX30102 (BPM + SpO2 + sóng PPG) & DHT22
// ===================================================================


void sensorsInit();
void updateDht();
void resetMeasurementBuffers();
void readHeartRateSensor();
void checkFingerTimeout();

#if !SIMULATION_MODE
void sensorsAdjustLed(int delta);
#endif

// ---------------- src/alarm_manager.h ----------------
// ===================================================================
// alarm_manager.h - Cảnh báo tầng 1 tại chỗ (Còi, LED) & nút BOOT (Snooze/SOS)
// ===================================================================


void alarmInit();
void setOutputs(bool ledOn, bool buzzOn);
void handleBootButton();
void updateAlarm();

// ---------------- src/oled_ui.h ----------------
// ===================================================================
// oled_ui.h - Hiển thị màn hình OLED SSD1306 & đồ thị sóng mạch PPG
// ===================================================================


void oledInit();
void updateOled();

// ---------------- src/network_mqtt.h ----------------
// ===================================================================
// network_mqtt.h - WiFiManager, MQTT 1Hz, LWT & tác vụ mạng trên Core 0
// ===================================================================


void networkInit();
void publishTelemetry();

// ---------------- src/serial_cli.h ----------------
// ===================================================================
// serial_cli.h - Giao diện lệnh Serial Debug & hiệu chuẩn cảm biến
// ===================================================================


void handleSerial();

// ---------------- src/app_state.cpp ----------------
// ===================================================================
// app_state.cpp - Quản lý trạng thái toàn cục và đồng bộ dữ liệu giữa 2 core
// ===================================================================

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

// ---------------- src/storage_nvs.cpp ----------------
// ===================================================================
// storage_nvs.cpp - Lưu và nạp ngưỡng cảnh báo trong bộ nhớ Flash NVS
// ===================================================================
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

// ---------------- src/sensors.cpp ----------------
// ===================================================================
// sensors.cpp - Xử lý cảm biến MAX30102 (BPM + SpO2 + sóng PPG) & DHT22
// ===================================================================
#include <Wire.h>
#include <DHT.h>
#if !SIMULATION_MODE
  #include "MAX30105.h"
  #include "heartRate.h"
  #include "spo2_algorithm.h"
#endif

// ---- Đối tượng & biến nội bộ cảm biến ----
static DHT dht(PIN_DHT, DHT_TYPE);
#if !SIMULATION_MODE
static MAX30105 particleSensor;
static uint32_t spo2IrBuf[BUFFER_SIZE];
static uint32_t spo2RedBuf[BUFFER_SIZE];
static uint8_t  spo2Count   = 0;
static uint8_t  sampleDecim = 0;
#endif

static const unsigned long SAMPLE_PERIOD_MS = 1000UL * MAX_SAMPLE_AVERAGE / MAX_SAMPLE_RATE;

static byte          rates[RATE_WINDOW_SIZE];
static byte          rateSpot          = 0;
static byte          rateCount         = 0;
static bool          firstBeatDetected = false;
static unsigned long lastBeatTime      = 0;
static unsigned long lastFingerSeen    = 0;
static float         waveDc            = 0.0f;
static bool          waveDcInit        = false;

// ---- Xử lý bộ đệm sóng PPG & lọc BPM ----
static void pushWaveSample(long rawIr) {
  if (!waveDcInit) {
    waveDc = (float)rawIr;
    waveDcInit = true;
  } else {
    waveDc = 0.92f * waveDc + 0.08f * (float)rawIr;
  }
  long ac = (long)((float)rawIr - waveDc);
  waveBuf[waveHead] = (int16_t)constrain(ac, -30000L, 30000L);
  waveHead = (waveHead + 1) % WAVE_WIDTH;
}

void resetMeasurementBuffers() {
  beatAvg           = 0;
  spo2Avg           = 0;
  rateSpot          = 0;
  rateCount         = 0;
  firstBeatDetected = false;
  waveDcInit        = false;
  waveHead          = 0;
  memset(waveBuf, 0, sizeof(waveBuf));
#if !SIMULATION_MODE
  spo2Count   = 0;
  sampleDecim = 0;
#endif
}

static int computeFilteredBpm() {
  if (rateCount == 0) return 0;
  byte sorted[RATE_WINDOW_SIZE];
  for (byte i = 0; i < rateCount; i++) sorted[i] = rates[i];

  for (byte i = 1; i < rateCount; i++) {
    byte key = sorted[i];
    int j = i - 1;
    while (j >= 0 && sorted[j] > key) {
      sorted[j + 1] = sorted[j];
      j--;
    }
    sorted[j + 1] = key;
  }

  if (rateCount <= 2) {
    int sum = 0;
    for (byte i = 0; i < rateCount; i++) sum += sorted[i];
    return sum / rateCount;
  }

  int sum = 0;
  for (byte i = 1; i < rateCount - 1; i++) sum += sorted[i];
  return sum / (rateCount - 2);
}

// ---- Khởi tạo cảm biến ----
void sensorsInit() {
  resetMeasurementBuffers();

#if SIMULATION_MODE
  maxOk = true;
  pinMode(PIN_SIM_BPM, INPUT);
  Serial.println("[SIM] SIMULATION_MODE = 1: xoay chiet ap GPIO 34 (hoac go 'SIM 120', 'SIM_SPO2 91')");
#else
  if (particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    maxOk = true;
    particleSensor.setup(ledBrightness, MAX_SAMPLE_AVERAGE, MAX_LED_MODE, MAX_SAMPLE_RATE, MAX_PULSE_WIDTH, MAX_ADC_RANGE);
    particleSensor.setPulseAmplitudeIR(ledBrightness);
    particleSensor.setPulseAmplitudeRed(MAX_RED_AMPLITUDE);
    particleSensor.clearFIFO();
  } else {
    maxOk = false;
    Serial.println("[MAX30102] Khong tim thay cam bien! Chay che do Degraded (van giam sat DHT22 & MQTT)");
  }
#endif

  dht.begin();
  updateDht();
}

// ---- Cảm biến môi trường DHT22 ----
void updateDht() {
  static uint32_t lastRead = 0;
  if (lastRead != 0 && millis() - lastRead < DHT_PERIOD_MS) return;
  lastRead = millis();

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h) && !isnan(t)) {
    humidity = h;
    tempC    = t;
    dhtOk    = true;
  } else {
    dhtOk = false;
    if (SHOW_DEBUG) Serial.println("[DHT22] Doc loi, giu gia tri cu");
  }
}

// ---- Cảm biến nhịp tim & SpO2 (MAX30102 / Mô phỏng Wokwi) ----
#if SIMULATION_MODE
void readHeartRateSensor() {
  static unsigned long lastSimSample = 0;
  unsigned long now = millis();
  if (now - lastSimSample < 40) return;
  lastSimSample = now;

  int targetBpm = 0;
  if (simOverrideBpm >= 0) {
    targetBpm = simOverrideBpm;
  } else {
    int adc = analogRead(PIN_SIM_BPM);
    targetBpm = (adc < 250) ? 0 : map(adc, 250, 4095, BPM_MIN_VALID, BPM_MAX_VALID);
  }

  if (targetBpm <= 0) {
    lastIrValue = 8000;
    return;
  }

  lastIrValue    = 65000;
  lastFingerSeen = now;

  if (state == ST_IDLE) {
    resetMeasurementBuffers();
    setState(ST_SETTLING, "Dang on dinh...", now);
  }

  unsigned long beatIntervalMs = 60000UL / (unsigned long)constrain(targetBpm, BPM_MIN_VALID, BPM_MAX_VALID);
  float phase = (float)(now % beatIntervalMs) / (float)beatIntervalMs;
  float wave = 0.0f;
  if (phase < 0.18f)       wave = sinf(phase / 0.18f * 3.14159f) * 900.0f;
  else if (phase < 0.36f)  wave = sinf((phase - 0.18f) / 0.18f * 3.14159f) * 320.0f;
  else                     wave = -80.0f * (phase - 0.36f);
  pushWaveSample(65000L + (long)wave);

  if (now - stateStartMs < SETTLE_MS) return;
  if (state == ST_SETTLING) setState(ST_MEASURING, "Dang do BPM/SpO2...", now);

  if (!firstBeatDetected || (now - lastBeatTime >= beatIntervalMs)) {
    firstBeatDetected = true;
    lastBeatTime      = now;
    lastBeatFlashMs   = now;
    int noisyBpm = constrain(targetBpm + (int)random(-1, 2), BPM_MIN_VALID, BPM_MAX_VALID);
    rates[rateSpot++] = (byte)noisyBpm;
    rateSpot %= RATE_WINDOW_SIZE;
    if (rateCount < RATE_WINDOW_SIZE) rateCount++;
    beatAvg = computeFilteredBpm();

    if (simOverrideSpo2 >= SPO2_MIN_VALID) {
      spo2Avg = constrain(simOverrideSpo2, SPO2_MIN_VALID, SPO2_MAX_VALID);
    } else {
      int baseO2 = (targetBpm > 135) ? 91 : 98;
      spo2Avg = constrain(baseO2 + (int)random(-1, 2), SPO2_MIN_VALID, SPO2_MAX_VALID);
    }
  }
}
#else
static void processSample(long irValue, long redValue, unsigned long sampleTime) {
  lastIrValue = irValue;

#if SHOW_DEBUG
  static long irMin = 999999, irMax = 0;
  static unsigned long lastIrLogMs = 0;
  if (irValue < irMin) irMin = irValue;
  if (irValue > irMax) irMax = irValue;
  if (sampleTime - lastIrLogMs >= 1000) {
    Serial.printf("[IR] val=%ld min=%ld max=%ld diff=%ld | BPM=%d SpO2=%d%% | state=%s LED=0x%02X\n",
                  irValue, irMin, irMax, (irMax - irMin), beatAvg, spo2Avg, STATE_NAMES[state], ledBrightness);
    irMin = 999999;
    irMax = 0;
    lastIrLogMs = sampleTime;
  }
#endif

  if (irValue <= FINGER_THRESHOLD) return;
  lastFingerSeen = sampleTime;

  if (state == ST_IDLE) {
    resetMeasurementBuffers();
    setState(ST_SETTLING, "Dang on dinh...", sampleTime);
  }

  sampleDecim++;
  if ((sampleDecim & 1) == 0) {
    pushWaveSample(irValue);

    if (spo2Count < BUFFER_SIZE) {
      spo2IrBuf[spo2Count]  = (uint32_t)irValue;
      spo2RedBuf[spo2Count] = (uint32_t)redValue;
      spo2Count++;
    }
    if (spo2Count >= BUFFER_SIZE) {
      int32_t calcSpo2 = 0, calcHr = 0;
      int8_t  validSpo2 = 0, validHr = 0;
      maxim_heart_rate_and_oxygen_saturation(
        spo2IrBuf, BUFFER_SIZE, spo2RedBuf,
        &calcSpo2, &validSpo2, &calcHr, &validHr
      );

      if (validSpo2 == 1 && calcSpo2 >= SPO2_MIN_VALID && calcSpo2 <= SPO2_MAX_VALID) {
        spo2Avg = (spo2Avg == 0) ? (int)calcSpo2 : (int)roundf(0.35f * (float)calcSpo2 + 0.65f * (float)spo2Avg);
        if (SHOW_DEBUG) Serial.printf("[SpO2] raw=%ld%% -> avg=%d%%\n", (long)calcSpo2, spo2Avg);
      }

      if (validHr == 1 && calcHr >= BPM_MIN_VALID && calcHr <= BPM_MAX_VALID) {
        bool beatStale = (!firstBeatDetected) || ((long)(sampleTime - lastBeatTime) >= 2500L);
        if (beatStale && ((long)(sampleTime - stateStartMs) >= (long)SETTLE_MS)) {
          if (state == ST_SETTLING) setState(ST_MEASURING, "Dang do BPM/SpO2...", sampleTime);
          firstBeatDetected = true;
          lastBeatTime      = sampleTime;
          lastBeatFlashMs   = sampleTime;
          rates[rateSpot++] = (byte)calcHr;
          rateSpot %= RATE_WINDOW_SIZE;
          if (rateCount < RATE_WINDOW_SIZE) rateCount++;
          beatAvg = computeFilteredBpm();
          if (SHOW_DEBUG) Serial.printf("[HR-Maxim] %ld BPM -> avg=%d\n", (long)calcHr, beatAvg);
        }
      }

      memmove(spo2IrBuf,  spo2IrBuf  + FreqS, (BUFFER_SIZE - FreqS) * sizeof(uint32_t));
      memmove(spo2RedBuf, spo2RedBuf + FreqS, (BUFFER_SIZE - FreqS) * sizeof(uint32_t));
      spo2Count = BUFFER_SIZE - FreqS;
    }
  }

  if (!checkForBeat(irValue)) return;
  lastBeatFlashMs = sampleTime;
  if ((long)(sampleTime - stateStartMs) < (long)SETTLE_MS) return;

  if (state == ST_SETTLING) setState(ST_MEASURING, "Dang do BPM/SpO2...", sampleTime);

  if (!firstBeatDetected) {
    firstBeatDetected = true;
    lastBeatTime = sampleTime;
    return;
  }

  long deltaSigned = (long)(sampleTime - lastBeatTime);
  if (deltaSigned <= 0) return;
  unsigned long delta = (unsigned long)deltaSigned;
  lastBeatTime = sampleTime;

  float bpm = 60000.0f / (float)delta;
  bool valid = (bpm >= BPM_MIN_VALID && bpm <= BPM_MAX_VALID);

  if (SHOW_DEBUG) Serial.printf("[BEAT] %lu ms -> %.0f BPM %s\n", delta, bpm, valid ? "" : "(bo qua)");
  if (!valid) return;

  rates[rateSpot++] = (byte)bpm;
  rateSpot %= RATE_WINDOW_SIZE;
  if (rateCount < RATE_WINDOW_SIZE) rateCount++;
  beatAvg = computeFilteredBpm();
}

void readHeartRateSensor() {
  if (!maxOk) return;
  particleSensor.check();
  unsigned long now = millis();
  while (particleSensor.available()) {
    long redValue = (long)particleSensor.getFIFORed();
    long irValue  = (long)particleSensor.getFIFOIR();
    particleSensor.nextSample();

    unsigned long age = (unsigned long)particleSensor.available() * SAMPLE_PERIOD_MS;
    unsigned long sampleTime = (now > age) ? (now - age) : now;
    processSample(irValue, redValue, sampleTime);
  }
}

void sensorsAdjustLed(int delta) {
  int v = (int)ledBrightness + delta;
  ledBrightness = (byte)constrain(v, 0x05, 0xFF);
  if (maxOk) {
    particleSensor.setPulseAmplitudeIR(ledBrightness);
    particleSensor.setPulseAmplitudeRed((byte)max(0x0A, (int)(ledBrightness * 7 / 10)));
  }
  Serial.printf(">>> LED IR = 0x%02X (~%.1f mA)\n", ledBrightness, ledBrightness * 0.2);
}
#endif

// ---- Giám sát nhấc tay & timeout nhịp đập ----
void checkFingerTimeout() {
  if (state == ST_IDLE) return;
  unsigned long now = millis();

  if (now - lastFingerSeen >= FINGER_TIMEOUT_MS) {
    resetMeasurementBuffers();
    setState(ST_IDLE, "Dat ngon tay vao...", now);
    return;
  }

  if (state == ST_MEASURING && firstBeatDetected && (now - lastBeatTime >= BEAT_TIMEOUT_MS)) {
    beatAvg  = 0;
    spo2Avg  = 0;
    rateSpot = rateCount = 0;
    firstBeatDetected = false;
#if !SIMULATION_MODE
    spo2Count = 0;
#endif
    setState(ST_SETTLING, "Tin hieu yeu...", now);
  }
}

// ---------------- src/alarm_manager.cpp ----------------
// ===================================================================
// alarm_manager.cpp - Cảnh báo tầng 1 tại chỗ (Còi, LED) & nút BOOT (Snooze/SOS)
// ===================================================================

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

// ---------------- src/oled_ui.cpp ----------------
// ===================================================================
// oled_ui.cpp - Hiển thị màn hình OLED SSD1306 & đồ thị sóng mạch PPG
// ===================================================================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET, 100000UL, 100000UL);

// ---- Khởi tạo màn hình OLED ----
void oledInit() {
  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    oledOk = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 10);
    display.print("Khoi tao he thong...");
    display.setCursor(0, 26);
    display.print("BPM + SpO2 + PPG Wave");
    display.display();
  } else {
    Serial.println("[OLED] Khong tim thay SSD1306 - tiep tuc chay khong man hinh");
  }
}

// ---- Vẽ đồ thị sóng mạch PPG thời gian thực ----
static void drawPpgWaveform(int topY, int bottomY) {
  for (int x = 0; x < WAVE_WIDTH; x += 4) {
    display.drawPixel(x, topY - 1, SSD1306_WHITE);
  }

  int16_t minV = 32767, maxV = -32768;
  for (int i = 0; i < WAVE_WIDTH; i++) {
    int16_t v = waveBuf[i];
    if (v < minV) minV = v;
    if (v > maxV) maxV = v;
  }

  int32_t span = (int32_t)maxV - (int32_t)minV;
  if (span < 120) {
    int32_t mid = ((int32_t)maxV + (int32_t)minV) / 2;
    minV = (int16_t)(mid - 60);
    maxV = (int16_t)(mid + 60);
    span = 120;
  }

  int height = bottomY - topY;
  int prevY = bottomY - (int)(((int32_t)waveBuf[waveHead] - minV) * height / span);
  prevY = constrain(prevY, topY, bottomY);

  for (int x = 1; x < WAVE_WIDTH; x++) {
    int idx = (waveHead + x) % WAVE_WIDTH;
    int y = bottomY - (int)(((int32_t)waveBuf[idx] - minV) * height / span);
    y = constrain(y, topY, bottomY);
    display.drawLine(x - 1, prevY, x, y, SSD1306_WHITE);
    prevY = y;
  }
}

// ---- Cập nhật giao diện OLED theo trạng thái ----
void updateOled() {
  if (!oledOk) return;
  static unsigned long lastUpdateOLED = 0;
  unsigned long now = millis();

  unsigned long interval = (state == ST_IDLE && !alarmActive) ? OLED_IDLE_PERIOD_MS : OLED_WAVE_PERIOD_MS;
  if (now - lastUpdateOLED < interval) return;
  lastUpdateOLED = now;

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);

  if (sosActive) {
    display.print("!! SOS KHAN !!");
  } else if (wifiPortalActive) {
    display.print("AP:SmartRoom");
  } else if (!maxOk) {
    display.print("Loi MAX30102!");
  } else if (state == ST_IDLE) {
    display.print("Dat ngon tay...");
  } else if (state == ST_SETTLING) {
    display.print(lastMessage);
  } else {
    display.print("Monitor PPG");
  }

  display.setCursor(104, 0);
  display.print(wifiPortalActive ? "A" : (wifiConnected ? "W" : "-"));
  display.print(mqttConnected ? "M" : "-");
  if (alarmActive && (now / 500) % 2 == 0) {
    display.print("!");
  }

  if (state == ST_IDLE) {
    display.setCursor(0, 16);
    display.print("Nhiet do: ");
    if (isnan(tempC)) display.print("N/A"); else { display.print(tempC, 1); display.print(" C"); }

    display.setCursor(0, 30);
    display.print("Do am   : ");
    if (isnan(humidity)) display.print("N/A"); else { display.print(humidity, 0); display.print(" %"); }

    display.setCursor(0, 44);
    if (wifiPortalActive) {
      display.print("WiFi:192.168.4.1");
    } else if (alarmActive) {
      display.print("ALARM: "); display.print(alarmReason);
    } else if (SHOW_DEBUG) {
      display.print("IR:"); display.print(lastIrValue);
    }

    display.setCursor(0, 55);
    display.print("Giu BOOT 2s = SOS");
  } else {
    display.setTextSize(2);
    display.setCursor(0, 11);
    if (state == ST_MEASURING && beatAvg > 0) display.print(beatAvg);
    else display.print("--");

    display.setTextSize(1);
    display.setCursor(38, 18);
    display.print("BPM");

    if (now - lastBeatFlashMs < 250) {
      display.setCursor(58, 11);
      display.print("<3");
    }

    display.setTextSize(2);
    display.setCursor(74, 11);
    if (state == ST_MEASURING && spo2Avg >= SPO2_MIN_VALID) {
      display.print(spo2Avg);
      display.setTextSize(1);
      display.print("%");
    } else {
      display.print("--");
      display.setTextSize(1);
      display.print("%");
    }

    display.setTextSize(1);
    display.setCursor(0, 29);
    if (alarmActive) {
      bool isSnoozed = (!sosActive) && (snoozeUntilMs != 0) && ((long)(snoozeUntilMs - now) > 0);
      display.print(isSnoozed ? "SNOOZE: " : "ALARM: ");
      display.print(alarmReason);
    } else {
      display.print("T:");
      if (isnan(tempC)) display.print("--"); else display.print(tempC, 1);
      display.print("C  H:");
      if (isnan(humidity)) display.print("--"); else { display.print(humidity, 0); display.print("%"); }
      display.print("  O2");
    }

    drawPpgWaveform(40, 63);
  }

  display.display();
}

// ---------------- src/network_mqtt.cpp ----------------
// ===================================================================
// network_mqtt.cpp - WiFiManager, MQTT 1Hz, LWT & tác vụ mạng trên Core 0
// ===================================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#if !SIMULATION_MODE
  #include <WiFiManager.h>
#endif

// ---- Đối tượng mạng ----
static WiFiClient   wifiClient;
static PubSubClient mqtt(wifiClient);
#if !SIMULATION_MODE
static WiFiManager  wm;
#endif

// ---- Gửi dữ liệu Telemetry JSON 1Hz ----
void publishTelemetry() {
  Snapshot s = readSnapshot();

  JsonDocument doc;
  doc["state"]         = s.state;
  doc["message"]       = s.message;
  doc["bpm"]           = s.bpm;
  doc["spo2"]          = s.spo2;
  doc["finger"]        = s.finger;
  if (!isnan(s.tempC))    doc["temp"] = roundf(s.tempC * 10.0f) / 10.0f;
  if (!isnan(s.humidity)) doc["hum"]  = roundf(s.humidity * 10.0f) / 10.0f;
  doc["bpm_abnormal"]  = s.bpmAbnormal;
  doc["spo2_abnormal"] = s.spo2Abnormal;
  doc["env_abnormal"]  = s.envAbnormal;
  doc["alarm"]         = s.alarm;
  doc["alarm_reason"]  = s.alarmReason;
  doc["sos"]           = s.sos;
  doc["snoozed"]       = s.snoozed;
  doc["max_ok"]        = s.maxOk;
  doc["dht_ok"]        = s.dhtOk;
  doc["bpm_low"]       = s.limits.bpmLow;
  doc["bpm_high"]      = s.limits.bpmHigh;
  doc["spo2_low"]      = s.limits.spo2Low;
  doc["temp_low"]      = s.limits.tempLow;
  doc["temp_high"]     = s.limits.tempHigh;
  doc["temp_alarm"]    = s.limits.tempHigh;
  doc["hum_high"]      = s.limits.humHigh;
  doc["uptime_s"]      = s.uptimeS;

  char buf[576];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(TOPIC_TELEMETRY, (const uint8_t*)buf, n, false);
}

// ---- Nhận lệnh cấu hình & điều khiển từ Node-RED ----
static void onMqtt(char* topic, byte* payload, unsigned int len) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, len)) {
    Serial.println("[MQTT] JSON loi");
    return;
  }

  String action = doc["action"] | "";
  Serial.printf("[MQTT] action=%s\n", action.c_str());

  if (action == "SET_LIMIT") {
    if (String(doc["token"] | "") != CMD_TOKEN) {
      Serial.println("[MQTT] Sai token, bo qua lenh SET_LIMIT");
      return;
    }

    Limits next = getLimits();
    if (!doc["bpm_low"].isNull())    next.bpmLow   = doc["bpm_low"].as<int>();
    if (!doc["bpm_high"].isNull())   next.bpmHigh  = doc["bpm_high"].as<int>();
    if (!doc["spo2_low"].isNull())   next.spo2Low  = doc["spo2_low"].as<int>();
    if (!doc["temp_low"].isNull())   next.tempLow  = doc["temp_low"].as<float>();
    if (!doc["temp_high"].isNull())  next.tempHigh = doc["temp_high"].as<float>();
    else if (!doc["temp_alarm"].isNull()) next.tempHigh = doc["temp_alarm"].as<float>();
    if (!doc["hum_high"].isNull())   next.humHigh  = doc["hum_high"].as<float>();

    if (!isValidLimits(next)) {
      Serial.println("[MQTT] Nguong khong hop le!");
      return;
    }

    setLimits(next);
    saveLimitsToNvs(next);

    Serial.printf("[MQTT] Da luu nguong: BPM %d-%d, SpO2>=%d%%, T=%.1f..%.1fC, H<=%.0f%%\n",
                  next.bpmLow, next.bpmHigh, next.spo2Low, next.tempLow, next.tempHigh, next.humHigh);
    publishTelemetry();
  } else if (action == "SNOOZE") {
    if (String(doc["token"] | "") == CMD_TOKEN) reqSnooze = true;
    else Serial.println("[MQTT] Sai token, bo qua lenh SNOOZE");
  } else if (action == "CLEAR_SOS") {
    if (String(doc["token"] | "") == CMD_TOKEN) reqClearSos = true;
    else Serial.println("[MQTT] Sai token, bo qua lenh CLEAR_SOS");
  }
}

// ---- Tác vụ mạng & WiFiManager trên Core 0 ----
#if !SIMULATION_MODE
static void openWifiPortal(bool resetSaved) {
  mqtt.disconnect();
  mqttConnected = false;
  wifiConnected = false;
  if (wm.getConfigPortalActive()) {
    wm.stopConfigPortal();
  }
  if (resetSaved) {
    wm.resetSettings();
    Serial.println("[WiFiManager] Da xoa Wi-Fi cu! Mo cong cau hinh: " WIFI_AP_NAME);
  } else {
    Serial.println("[WiFiManager] Mo cong cau hinh: " WIFI_AP_NAME " (MK: " WIFI_AP_PASS ") tai 192.168.4.1");
  }
  WiFi.disconnect(false);
  vTaskDelay(pdMS_TO_TICKS(150));
  wm.startConfigPortal(WIFI_AP_NAME, WIFI_AP_PASS);
  wifiPortalActive = wm.getConfigPortalActive();
}
#endif

static void networkTask(void* parameter) {
  unsigned long lastWifiTry = 0, lastMqttTry = 0, lastSend = 0;
  bool wifiWasUp = false;

  WiFi.mode(WIFI_STA);

#if SIMULATION_MODE
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
#else
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(180);
  wm.setWiFiAPChannel(1);
  wm.setShowInfoUpdate(false);
  wm.setDebugOutput(false);

  String savedSsid = wm.getWiFiSSID(true);
  if (savedSsid.length() > 0) {
    Serial.printf("[WiFi] Ket noi mang da luu: %s\n", savedSsid.c_str());
    WiFi.begin();
  } else if (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0 && strlen(WIFI_SSID) > 0) {
    Serial.printf("[WiFi] Ket noi mang mac dinh: %s\n", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }
  WiFi.setTxPower(WIFI_POWER_11dBm);

  unsigned long bootWifiStart = millis();
  bool autoPortalOpened = false;
#endif

  for (;;) {
    unsigned long now = millis();

#if !SIMULATION_MODE
    if (reqWifiReset) {
      reqWifiReset = false;
      autoPortalOpened = true;
      wifiWasUp = false;
      openWifiPortal(true);
    }
    if (reqWifiPortal) {
      reqWifiPortal = false;
      autoPortalOpened = true;
      wifiWasUp = false;
      openWifiPortal(false);
    }

    if (wifiPortalActive) {
      wm.process();
      if (!wm.getConfigPortalActive()) {
        wifiPortalActive = false;
        WiFi.mode(WIFI_STA);
        WiFi.setTxPower(WIFI_POWER_11dBm);
        if (WiFi.status() != WL_CONNECTED && wm.getWiFiSSID(true).length() > 0) {
          WiFi.begin();
        }
        Serial.println("[WiFiManager] Da dong cong cau hinh Wi-Fi");
      }
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
#endif

    bool wifiUp = (WiFi.status() == WL_CONNECTED);
    wifiConnected = wifiUp;

    if (wifiUp && !wifiWasUp) {
      if (SHOW_DEBUG) Serial.printf("[WiFi] Da ket noi! IP: %s\n", WiFi.localIP().toString().c_str());
    }
    wifiWasUp = wifiUp;

    if (!wifiUp) {
      mqttConnected = false;
#if !SIMULATION_MODE
      if (!autoPortalOpened && (now - bootWifiStart >= WIFI_CONNECT_TIMEOUT_MS)) {
        autoPortalOpened = true;
        openWifiPortal(false);
      } else if (now - lastWifiTry > WIFI_RETRY_MS) {
        lastWifiTry = now;
        if (SHOW_DEBUG) Serial.println("[WiFi] Dang thu ket noi lai...");
        WiFi.reconnect();
      }
#else
      if (now - lastWifiTry > WIFI_RETRY_MS) {
        lastWifiTry = now;
        WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
      }
#endif
    } else if (!mqtt.connected()) {
      mqttConnected = false;
      if (now - lastMqttTry > MQTT_RETRY_MS) {
        lastMqttTry = now;
        String cid = "phy3640-hr-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
        if (mqtt.connect(cid.c_str(), nullptr, nullptr, TOPIC_STATUS, 0, true, "offline")) {
          mqttConnected = true;
          mqtt.subscribe(TOPIC_COMMAND);
          mqtt.publish(TOPIC_STATUS, "online", true);
          if (SHOW_DEBUG) Serial.println("[MQTT] Da ket noi broker thanh cong");
        } else if (SHOW_DEBUG) {
          Serial.printf("[MQTT] Loi ket noi, rc=%d\n", mqtt.state());
        }
      }
    } else {
      mqttConnected = true;
      mqtt.loop();
      if (now - lastSend >= TELEMETRY_PERIOD_MS) {
        lastSend = now;
        publishTelemetry();
      }
    }

    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ---- Khởi chạy dịch vụ mạng & FreeRTOS Task ----
void networkInit() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqtt);
  mqtt.setBufferSize(768);

  xTaskCreatePinnedToCore(networkTask, "networkTask", 10240, NULL, 1, NULL, 0);
}

// ---------------- src/serial_cli.cpp ----------------
// ===================================================================
// serial_cli.cpp - Giao diện lệnh Serial Debug & hiệu chuẩn cảm biến
// ===================================================================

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

// ---------------- src/main.cpp ----------------
/*
 * PHY3640 - Hệ thống Giám sát Nhịp tim, SpO2 & Môi trường Phòng bệnh (ESP32 CP2102)
 * Core 1 (loop):        MAX30102 (BPM + SpO2 + sóng PPG), DHT22, cảnh báo tầng 1, nút BOOT, OLED Waveform
 * Core 0 (networkTask): WiFiManager (cấu hình Wi-Fi động bằng điện thoại), MQTT 1Hz, nhận lệnh Node-RED
 *
 * Kiến trúc lọc cảnh báo 2 tầng:
 *   - Tầng 1 (ESP32):    Trimmed Mean 5 nhịp + thuật toán Maxim SpO2 (25Hz) + debounce 2s kêu còi/LED tại chỗ.
 *   - Tầng 2 (Node-RED): Lọc bất thường kéo dài liên tục >= 15s mới gửi Email (Gmail) & lưu báo cáo Excel (trừ SOS).
 */
#include <Arduino.h>
#include <Wire.h>

// ===================== Setup =====================
void setup() {
  Serial.begin(115200);

  alarmInit();
  appStateInit();
  loadLimitsFromNvs();

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);

  oledInit();
  sensorsInit();
  updateSnapshot();
  networkInit();

  Serial.println("San sang. Dat ngon tay len cam bien MAX30102.");
  if (SHOW_DEBUG) {
    Serial.println("Lenh Serial: '+', '-', 'LIMIT <bL> <bH> <o2L> <tL> <tH> <hH>', 'WIFI_PORTAL', 'WIFI_RESET', 'SOS', 'SNOOZE'");
  }
}

// ===================== Loop (Core 1) =====================
void loop() {
  if (SHOW_DEBUG) handleSerial();
  handleBootButton();
  readHeartRateSensor();
  checkFingerTimeout();
  updateDht();
  updateAlarm();
  updateOled();
  updateSnapshot();

#if SIMULATION_MODE
  delay(10);
#else
  delay(2);
#endif
}
