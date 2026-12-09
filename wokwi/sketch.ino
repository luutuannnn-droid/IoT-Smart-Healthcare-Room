// =====================================================================
// FILE TỰ ĐỘNG SINH bởi tools/make_wokwi_sketch.py - KHÔNG SỬA TAY.
// Nguồn: include/config.h + src/main.cpp
// =====================================================================
#define SIMULATION_MODE 1  // Wokwi: mô phỏng nhịp tim qua chiết áp GPIO 34

// ---------------- include/config.h ----------------
// ===================================================================
// config.h - Cấu hình chung: WiFi, MQTT, GPIO, MAX30102, ngưỡng, mô phỏng
// ===================================================================

// ---- Chế độ mô phỏng (0 = phần cứng thật MAX30102, 1 = mô phỏng Wokwi) ----
#ifndef SIMULATION_MODE
#define SIMULATION_MODE     0
#endif

// ---- Wi-Fi ----
#if SIMULATION_MODE
  #define WIFI_SSID         "Wokwi-GUEST"
  #define WIFI_PASS         ""
#else
  #define WIFI_SSID         "YOUR_WIFI_SSID"
  #define WIFI_PASS         "YOUR_WIFI_PASSWORD"
#endif

// ---- MQTT (định danh riêng theo môn học tránh trùng trên broker công cộng) ----
#define MQTT_HOST           "broker.hivemq.com"
#define MQTT_PORT           1883
#define TOPIC_TELEMETRY     "phy3640/tuan23001637/smart_room/telemetry"
#define TOPIC_COMMAND       "phy3640/tuan23001637/smart_room/command"
#define TOPIC_STATUS        "phy3640/tuan23001637/smart_room/status"
#define CMD_TOKEN           "tuan23001637"   // Lệnh SET_LIMIT từ Node-RED phải kèm đúng token này

// ---- Chân phần cứng (ESP32 CP2102) ----
#define PIN_I2C_SDA         21
#define PIN_I2C_SCL         22
#define PIN_DHT             32
#define DHT_TYPE            DHT22
#define PIN_BUZZER          19
#define PIN_LED             18
#define PIN_BTN_BOOT        0        // Nút BOOT tích hợp trên mạch (nhấn ngắn: Snooze, nhấn giữ 2s: SOS)
#define PIN_SIM_BPM         34       // Chỉ dùng trong SIMULATION_MODE (chiết áp mô phỏng nhịp tim 0..160 BPM)

// ---- OLED SSD1306 ----
#define SCREEN_WIDTH        128
#define SCREEN_HEIGHT       64
#define OLED_RESET          -1
#define OLED_ADDR           0x3C

// ---- MAX30102 ----
#define MAX_LED_BRIGHTNESS  0x1F     // ~6 mA, tránh bão hòa ánh sáng gây mất nhịp
#define MAX_SAMPLE_AVERAGE  4
#define MAX_LED_MODE        2        // 2 = Red + IR
#define MAX_SAMPLE_RATE     200      // 200 / 4 = 50 mẫu/giây
#define MAX_PULSE_WIDTH     411
#define MAX_ADC_RANGE       16384    // Dải ADC rộng hơn để tránh bão hòa ánh sáng
#define MAX_RED_AMPLITUDE   0x00     // Tắt LED đỏ (chỉ dùng IR đo BPM) để giảm sụt áp nguồn 3.3V

// ---- Thuật toán nhịp tim & lọc nhiễu ----
#define FINGER_THRESHOLD    30000    // IR > ngưỡng => có ngón tay
#define FINGER_TIMEOUT_MS   1000     // Mất tín hiệu > 1 giây => coi như nhấc tay
#define SETTLE_MS           1000     // Chờ ổn định 1 giây đầu khi mới đặt tay
#define BEAT_TIMEOUT_MS     5000     // Có tay nhưng > 5 giây không bắt được nhịp => reset tránh treo số cũ
#define RATE_WINDOW_SIZE    5        // Cửa sổ lọc cắt ngoại lai (Trimmed Mean) cho BPM
#define BPM_MIN_VALID       40
#define BPM_MAX_VALID       160

// ---- Ngưỡng cảnh báo mặc định (lưu vào Flash NVS, đổi được từ xa qua Node-RED) ----
#define BPM_LOW_DEFAULT     50
#define BPM_HIGH_DEFAULT    100      // Chuẩn nhịp tim nghỉ người trưởng thành (60-100 BPM)
#define TEMP_LOW_DEFAULT    18.0f    // Phòng quá lạnh (nguy cơ co mạch/đột quỵ)
#define TEMP_HIGH_DEFAULT   32.0f    // Phòng quá nóng
#define HUM_HIGH_DEFAULT    80.0f    // Độ ẩm quá cao (gây bí/khó thở)

// ---- Cơ chế cảnh báo tại chỗ (Tầng 1 trên ESP32; Tầng 2 lọc >= 15s trên Node-RED) ----
#define ALARM_DELAY_MS      2000     // Vượt ngưỡng liên tục 2 giây mới kêu còi tại chỗ
#define ALARM_SNOOZE_MS     120000   // Tạm tắt tiếng còi 120 giây khi nhấn nút BOOT (LED & MQTT vẫn cảnh báo)
#define SOS_HOLD_MS         2000     // Nhấn giữ nút BOOT >= 2 giây để kích hoạt SOS khẩn cấp
#define SOS_DURATION_MS     15000    // Giữ trạng thái SOS tối thiểu 15 giây (hoặc tắt bằng nút / lệnh MQTT)
#define NVS_NAMESPACE       "smart_room"

// ---- Chu kỳ (ms) ----
#define TELEMETRY_PERIOD_MS 1000
#define DHT_PERIOD_MS       3000
#define OLED_PERIOD_MS      500
#define ALARM_BLINK_MS      300
#define WIFI_RETRY_MS       10000
#define MQTT_RETRY_MS       3000

// ---- Debug ----
#define SHOW_DEBUG          1

// ---------------- src/main.cpp ----------------
/*
 * PHY3640 - Hệ thống Giám sát Nhịp tim & Môi trường Phòng bệnh (ESP32 CP2102)
 * Core 1 (loop):        MAX30102 (hoặc mô phỏng Wokwi), DHT22, lọc nhịp tim, cảnh báo tầng 1, nút BOOT, OLED
 * Core 0 (networkTask): WiFi, MQTT, gửi telemetry JSON, nhận lệnh điều khiển ngưỡng từ Node-RED
 *
 * Kiến trúc lọc cảnh báo 2 tầng:
 *   - Tầng 1 (ESP32):    Trimmed Mean 5 nhịp + debounce 2s mới kêu còi/LED tại chỗ; gửi cờ ổn định lên MQTT.
 *   - Tầng 2 (Node-RED): Lọc bất thường kéo dài liên tục >= 15 giây mới gửi Email/SMS (trừ SOS khẩn cấp).
 */
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#if !SIMULATION_MODE
  #include "MAX30105.h"
  #include "heartRate.h"
#endif

// ===================== Kiểu dữ liệu & trạng thái =====================
enum State { ST_IDLE, ST_SETTLING, ST_MEASURING };
static const char* STATE_NAMES[] = {"IDLE", "SETTLING", "MEASURING"};

struct Limits {
  int   bpmLow;
  int   bpmHigh;
  float tempLow;
  float tempHigh;
  float humHigh;
};

struct Snapshot {
  const char*   state;
  const char*   message;
  int           bpm;
  int           finger;
  float         tempC;
  float         humidity;
  int           bpmAbnormal;
  int           envAbnormal;
  int           alarm;
  const char*   alarmReason;
  int           sos;
  int           snoozed;
  int           maxOk;
  int           dhtOk;
  unsigned long uptimeS;
  Limits        limits;
};

State               state       = ST_IDLE;
const char*         lastMessage = "Dat ngon tay vao...";
static Limits       limits      = {
  BPM_LOW_DEFAULT, BPM_HIGH_DEFAULT,
  TEMP_LOW_DEFAULT, TEMP_HIGH_DEFAULT, HUM_HIGH_DEFAULT
};
static Snapshot     snap;
static portMUX_TYPE sharedMux   = portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t nvsMutex = nullptr;

// Cờ đồng bộ an toàn giữa Core 0 (MQTT) và Core 1 (Loop)
volatile bool wifiConnected = false;
volatile bool mqttConnected = false;
volatile bool reqSnooze     = false;
volatile bool reqClearSos   = false;

// ===================== Đối tượng phần cứng & mạng =====================
WiFiClient       wifiClient;
PubSubClient     mqtt(wifiClient);
Preferences      prefs;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET, 100000UL, 100000UL);
DHT              dht(PIN_DHT, DHT_TYPE);
#if !SIMULATION_MODE
MAX30105         particleSensor;
#endif

// Trạng thái phần cứng (Degraded Mode - không treo while(1) khi lỏng dây)
bool oledOk = false;
bool maxOk  = false;
bool dhtOk  = false;

// ===================== Biến đo & thuật toán =====================
byte          ledBrightness = MAX_LED_BRIGHTNESS;
const unsigned long SAMPLE_PERIOD_MS = 1000UL * MAX_SAMPLE_AVERAGE / MAX_SAMPLE_RATE;

byte          rates[RATE_WINDOW_SIZE];
byte          rateSpot = 0, rateCount = 0;
int           beatAvg  = 0;
bool          firstBeatDetected = false;
long          lastIrValue       = 0;
unsigned long lastBeatTime      = 0;
unsigned long lastBeatFlashMs   = 0;
unsigned long lastFingerSeen    = 0;
unsigned long stateStartMs      = 0;

float         tempC          = NAN;
float         humidity       = NAN;
bool          bpmAbnormal    = false;
bool          envAbnormal    = false;
bool          alarmActive    = false;   // Trạng thái cảnh báo thật (gửi MQTT ổn định, không nhấp nháy)
bool          buzzerToggle   = false;   // Nhịp nháy còi/LED mỗi 300ms tại chỗ
const char*   alarmReason    = "NONE";
bool          sosActive      = false;
unsigned long sosStartMs     = 0;
unsigned long snoozeUntilMs  = 0;
unsigned long alarmSinceMs   = 0;
unsigned long beepToggleMs   = 0;

#if SIMULATION_MODE
int           simOverrideBpm = -1;      // -1 = đọc từ chiết áp GPIO 34; >= 0 = ép BPM qua Serial
#endif

// ===================== Khai báo hàm (Function Prototypes) =====================
void setOutputs(bool ledOn, bool buzzOn);
void setState(State s, const char* msg, unsigned long ts);
bool isValidLimits(const Limits& l);
void loadLimitsFromNvs();
void saveLimitsToNvs(const Limits& l);
Limits getLimits();
void updateDht();
int computeFilteredBpm();
void readHeartRateSensor();
#if !SIMULATION_MODE
void processSample(long irValue, unsigned long sampleTime);
#endif
void checkFingerTimeout();
void handleBootButton();
void updateAlarm();
void updateSnapshot();
Snapshot readSnapshot();
void onMqtt(char* topic, byte* payload, unsigned int len);
void beginWifi();
void networkTask(void* parameter);
void publishTelemetry();
void handleSerial();
void updateOled();

// ===================== Tiện ích phần cứng & trạng thái =====================
void setOutputs(bool ledOn, bool buzzOn) {
  digitalWrite(PIN_LED, ledOn ? HIGH : LOW);
#if SIMULATION_MODE
  if (buzzOn) tone(PIN_BUZZER, 2000);
  else        noTone(PIN_BUZZER);
#else
  digitalWrite(PIN_BUZZER, buzzOn ? HIGH : LOW);
#endif
}

void setState(State s, const char* msg, unsigned long ts) {
  state        = s;
  stateStartMs = ts;
  lastMessage  = msg;
  if (SHOW_DEBUG) Serial.printf("[STATE] %s - %s\n", STATE_NAMES[s], msg);
}

// ===================== Quản lý ngưỡng & lưu trữ Flash NVS =====================
bool isValidLimits(const Limits& l) {
  return (l.bpmLow >= 30 && l.bpmHigh <= 200 && l.bpmLow < l.bpmHigh) &&
         (l.tempLow >= 0.0f && l.tempHigh <= 60.0f && l.tempLow < l.tempHigh) &&
         (l.humHigh >= 20.0f && l.humHigh <= 100.0f);
}

void loadLimitsFromNvs() {
  if (nvsMutex) xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (prefs.begin(NVS_NAMESPACE, true)) {
    Limits saved;
    saved.bpmLow   = prefs.getInt("bpm_low",    BPM_LOW_DEFAULT);
    saved.bpmHigh  = prefs.getInt("bpm_high",   BPM_HIGH_DEFAULT);
    saved.tempLow  = prefs.getFloat("temp_low", TEMP_LOW_DEFAULT);
    saved.tempHigh = prefs.getFloat("temp_high", TEMP_HIGH_DEFAULT);
    saved.humHigh  = prefs.getFloat("hum_high", HUM_HIGH_DEFAULT);
    prefs.end();

    if (isValidLimits(saved)) {
      portENTER_CRITICAL(&sharedMux);
      limits = saved;
      portEXIT_CRITICAL(&sharedMux);
      if (SHOW_DEBUG) {
        Serial.printf("[NVS] Da nap nguong: BPM %d-%d, T=%.1f..%.1fC, H<=%.0f%%\n",
                      saved.bpmLow, saved.bpmHigh, saved.tempLow, saved.tempHigh, saved.humHigh);
      }
    }
  }
  if (nvsMutex) xSemaphoreGive(nvsMutex);
}

void saveLimitsToNvs(const Limits& l) {
  if (nvsMutex) xSemaphoreTake(nvsMutex, portMAX_DELAY);
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putInt("bpm_low",    l.bpmLow);
    prefs.putInt("bpm_high",   l.bpmHigh);
    prefs.putFloat("temp_low", l.tempLow);
    prefs.putFloat("temp_high", l.tempHigh);
    prefs.putFloat("hum_high", l.humHigh);
    prefs.end();
  }
  if (nvsMutex) xSemaphoreGive(nvsMutex);
}

Limits getLimits() {
  Limits l;
  portENTER_CRITICAL(&sharedMux);
  l = limits;
  portEXIT_CRITICAL(&sharedMux);
  return l;
}

// ===================== Cảm biến môi trường: DHT22 =====================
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

// ===================== Cảm biến nhịp tim: MAX30102 / Mô phỏng =====================
int computeFilteredBpm() {
  if (rateCount == 0) return 0;
  byte sorted[RATE_WINDOW_SIZE];
  for (byte i = 0; i < rateCount; i++) sorted[i] = rates[i];

  // Sắp xếp chèn tăng dần để lọc ngoại lai (Trimmed Mean / Median)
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

  // Bỏ giá trị thấp nhất và cao nhất (loại xung nhiễu chuyển động tức thời)
  int sum = 0;
  for (byte i = 1; i < rateCount - 1; i++) sum += sorted[i];
  return sum / (rateCount - 2);
}

#if SIMULATION_MODE
void readHeartRateSensor() {
  static unsigned long lastSimSample = 0;
  unsigned long now = millis();
  if (now - lastSimSample < 100) return;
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
    rateSpot = rateCount = 0;
    beatAvg  = 0;
    firstBeatDetected = false;
    setState(ST_SETTLING, "Dang on dinh...", now);
  }
  if (now - stateStartMs < SETTLE_MS) return;

  if (state == ST_SETTLING) setState(ST_MEASURING, "Dang do nhip tim...", now);

  unsigned long beatIntervalMs = 60000UL / (unsigned long)constrain(targetBpm, BPM_MIN_VALID, BPM_MAX_VALID);
  if (!firstBeatDetected || (now - lastBeatTime >= beatIntervalMs)) {
    firstBeatDetected = true;
    lastBeatTime      = now;
    lastBeatFlashMs   = now;
    int noisyBpm = constrain(targetBpm + (int)random(-1, 2), BPM_MIN_VALID, BPM_MAX_VALID);
    rates[rateSpot++] = (byte)noisyBpm;
    rateSpot %= RATE_WINDOW_SIZE;
    if (rateCount < RATE_WINDOW_SIZE) rateCount++;
    beatAvg = computeFilteredBpm();
  }
}
#else
void readHeartRateSensor() {
  if (!maxOk) return;
  particleSensor.check();
  unsigned long now = millis();
  while (particleSensor.available()) {
    long irValue = (long)particleSensor.getFIFOIR();
    particleSensor.nextSample();

    unsigned long age = (unsigned long)particleSensor.available() * SAMPLE_PERIOD_MS;
    unsigned long sampleTime = (now > age) ? (now - age) : now;
    processSample(irValue, sampleTime);
  }
}

void processSample(long irValue, unsigned long sampleTime) {
  lastIrValue = irValue;

#if SHOW_DEBUG
  static long irMin = 999999, irMax = 0;
  static unsigned long lastIrLogMs = 0;
  if (irValue < irMin) irMin = irValue;
  if (irValue > irMax) irMax = irValue;
  if (sampleTime - lastIrLogMs >= 1000) {
    Serial.printf("[IR] val=%ld min=%ld max=%ld diff=%ld state=%s LED=0x%02X\n",
                  irValue, irMin, irMax, (irMax - irMin), STATE_NAMES[state], ledBrightness);
    irMin = 999999;
    irMax = 0;
    lastIrLogMs = sampleTime;
  }
#endif

  if (irValue <= FINGER_THRESHOLD) return;
  lastFingerSeen = sampleTime;

  if (state == ST_IDLE) {
    rateSpot = rateCount = 0;
    beatAvg  = 0;
    firstBeatDetected = false;
    setState(ST_SETTLING, "Dang on dinh...", sampleTime);
  }

  if (!checkForBeat(irValue)) return;
  lastBeatFlashMs = sampleTime;
  if (sampleTime - stateStartMs < SETTLE_MS) return;

  if (state == ST_SETTLING) setState(ST_MEASURING, "Dang do nhip tim...", sampleTime);

  if (!firstBeatDetected) {
    firstBeatDetected = true;
    lastBeatTime = sampleTime;
    return;
  }

  unsigned long delta = sampleTime - lastBeatTime;
  lastBeatTime = sampleTime;
  if (delta == 0) return;

  float bpm = 60000.0f / (float)delta;
  bool valid = (bpm > BPM_MIN_VALID && bpm < BPM_MAX_VALID);

  if (SHOW_DEBUG) Serial.printf("[BEAT] %lu ms -> %.0f BPM %s\n", delta, bpm, valid ? "" : "(bo qua)");
  if (!valid) return;

  rates[rateSpot++] = (byte)bpm;
  rateSpot %= RATE_WINDOW_SIZE;
  if (rateCount < RATE_WINDOW_SIZE) rateCount++;
  beatAvg = computeFilteredBpm();
}
#endif

void checkFingerTimeout() {
  if (state == ST_IDLE) return;
  unsigned long now = millis();

  if (now - lastFingerSeen >= FINGER_TIMEOUT_MS) {
    beatAvg  = 0;
    rateSpot = rateCount = 0;
    firstBeatDetected = false;
    setState(ST_IDLE, "Dat ngon tay vao...", now);
    return;
  }

  // Có đặt tay nhưng > 5s không bắt được đỉnh sóng mạch -> tránh treo số BPM cũ
  if (state == ST_MEASURING && firstBeatDetected && (now - lastBeatTime >= BEAT_TIMEOUT_MS)) {
    beatAvg  = 0;
    rateSpot = rateCount = 0;
    firstBeatDetected = false;
    setState(ST_SETTLING, "Tin hieu yeu...", now);
  }
}

// ===================== Nút BOOT (Snooze còi & SOS khẩn cấp) =====================
void handleBootButton() {
  unsigned long now = millis();

  // Xử lý yêu cầu từ xa qua MQTT trên cùng Core 1 để tránh race condition
  if (reqSnooze) {
    reqSnooze = false;
    snoozeUntilMs = now + ALARM_SNOOZE_MS;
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
        Serial.println("[ALARM] Tam tat tieng coi 120s (LED & MQTT van canh bao)");
      }
    }
  }
}

// ===================== Cảnh báo tầng 1 tại chỗ (ESP32) =====================
void updateAlarm() {
  unsigned long now = millis();
  if (sosActive && (now - sosStartMs >= SOS_DURATION_MS)) {
    sosActive = false;
  }

  Limits l = getLimits();
  bpmAbnormal = (state == ST_MEASURING) && (beatAvg > 0) &&
                (beatAvg < l.bpmLow || beatAvg > l.bpmHigh);

  bool tempLowBad  = !isnan(tempC) && (tempC < l.tempLow);
  bool tempHighBad = !isnan(tempC) && (tempC > l.tempHigh);
  bool humHighBad  = !isnan(humidity) && (humidity > l.humHigh);
  envAbnormal = tempLowBad || tempHighBad || humHighBad;

  const char* reason = "NONE";
  if (sosActive)        reason = "SOS";
  else if (bpmAbnormal) reason = (beatAvg < l.bpmLow) ? "BPM_LOW" : "BPM_HIGH";
  else if (tempHighBad) reason = "TEMP_HIGH";
  else if (tempLowBad)  reason = "TEMP_LOW";
  else if (humHighBad)  reason = "HUM_HIGH";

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

  // SOS kích hoạt tức thì; cảnh báo cảm biến cần vượt ngưỡng liên tục >= ALARM_DELAY_MS (2s)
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

// ===================== Đồng bộ dữ liệu giữa 2 core =====================
void updateSnapshot() {
  unsigned long now = millis();
  bool isSnoozed = (!sosActive) && (snoozeUntilMs != 0) && ((long)(snoozeUntilMs - now) > 0);

  portENTER_CRITICAL(&sharedMux);
  snap.state       = STATE_NAMES[state];
  snap.message     = maxOk ? lastMessage : "Loi cam bien MAX30102!";
  snap.bpm         = (state == ST_MEASURING) ? beatAvg : 0;
  snap.finger      = (state != ST_IDLE) ? 1 : 0;
  snap.tempC       = tempC;
  snap.humidity    = humidity;
  snap.bpmAbnormal = bpmAbnormal ? 1 : 0;
  snap.envAbnormal = envAbnormal ? 1 : 0;
  snap.alarm       = alarmActive ? 1 : 0;
  snap.alarmReason = alarmReason;
  snap.sos         = sosActive ? 1 : 0;
  snap.snoozed     = isSnoozed ? 1 : 0;
  snap.maxOk       = maxOk ? 1 : 0;
  snap.dhtOk       = dhtOk ? 1 : 0;
  snap.uptimeS     = now / 1000;
  snap.limits      = limits;
  portEXIT_CRITICAL(&sharedMux);
}

Snapshot readSnapshot() {
  Snapshot s;
  portENTER_CRITICAL(&sharedMux);
  s = snap;
  portEXIT_CRITICAL(&sharedMux);
  return s;
}

// ===================== MQTT: Nhận lệnh từ Node-RED =====================
void onMqtt(char* topic, byte* payload, unsigned int len) {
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
    if (!doc["temp_low"].isNull())   next.tempLow  = doc["temp_low"].as<float>();
    if (!doc["temp_high"].isNull())  next.tempHigh = doc["temp_high"].as<float>();
    else if (!doc["temp_alarm"].isNull()) next.tempHigh = doc["temp_alarm"].as<float>();
    if (!doc["hum_high"].isNull())   next.humHigh  = doc["hum_high"].as<float>();

    if (!isValidLimits(next)) {
      Serial.println("[MQTT] Nguong khong hop le (yeu cau bpm_low < bpm_high, temp_low < temp_high)");
      return;
    }

    portENTER_CRITICAL(&sharedMux);
    limits      = next;
    snap.limits = next;
    portEXIT_CRITICAL(&sharedMux);

    saveLimitsToNvs(next);

    Serial.printf("[MQTT] Da luu nguong moi: BPM %d-%d, T=%.1f..%.1fC, H<=%.0f%%\n",
                  next.bpmLow, next.bpmHigh, next.tempLow, next.tempHigh, next.humHigh);
    publishTelemetry();
  } else if (action == "SNOOZE") {
    if (String(doc["token"] | "") == CMD_TOKEN) reqSnooze = true;
  } else if (action == "CLEAR_SOS") {
    if (String(doc["token"] | "") == CMD_TOKEN) reqClearSos = true;
  }
}

// ===================== Mạng (Chạy trên Core 0) =====================
void beginWifi() {
#if SIMULATION_MODE
  // Kênh 6 là kênh AP ảo của Wokwi -> kết nối tức thì
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
#else
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  // Giảm công suất phát Wi-Fi vừa đủ dùng trong nhà để tránh sụt áp nguồn 3.3V gây nhiễu MAX30102
  WiFi.setTxPower(WIFI_POWER_11dBm);
#endif
}

void networkTask(void* parameter) {
  unsigned long lastWifiTry = 0, lastMqttTry = 0, lastSend = 0;
  bool wifiWasUp = false;

  for (;;) {
    unsigned long now = millis();
    bool wifiUp = (WiFi.status() == WL_CONNECTED);
    wifiConnected = wifiUp;

    if (wifiUp && !wifiWasUp && SHOW_DEBUG) {
      Serial.printf("[WiFi] Da ket noi! IP: %s\n", WiFi.localIP().toString().c_str());
    }
    wifiWasUp = wifiUp;

    if (!wifiUp) {
      mqttConnected = false;
      if (now - lastWifiTry > WIFI_RETRY_MS) {
        lastWifiTry = now;
        if (SHOW_DEBUG) Serial.printf("[WiFi] Dang ket noi lai %s...\n", WIFI_SSID);
        beginWifi();
      }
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

void publishTelemetry() {
  Snapshot s = readSnapshot();

  JsonDocument doc;
  doc["state"]        = s.state;
  doc["message"]      = s.message;
  doc["bpm"]          = s.bpm;
  doc["finger"]       = s.finger;
  if (!isnan(s.tempC))    doc["temp"] = roundf(s.tempC * 10) / 10;
  if (!isnan(s.humidity)) doc["hum"]  = roundf(s.humidity * 10) / 10;
  doc["bpm_abnormal"] = s.bpmAbnormal;
  doc["env_abnormal"] = s.envAbnormal;
  doc["alarm"]        = s.alarm;
  doc["alarm_reason"] = s.alarmReason;
  doc["sos"]          = s.sos;
  doc["snoozed"]      = s.snoozed;
  doc["max_ok"]       = s.maxOk;
  doc["dht_ok"]       = s.dhtOk;
  doc["bpm_low"]      = s.limits.bpmLow;
  doc["bpm_high"]     = s.limits.bpmHigh;
  doc["temp_low"]     = s.limits.tempLow;
  doc["temp_high"]    = s.limits.tempHigh;
  doc["temp_alarm"]   = s.limits.tempHigh; // Giữ tương thích ngược với Dashboard cũ
  doc["hum_high"]     = s.limits.humHigh;
  doc["uptime_s"]     = s.uptimeS;

  char buf[512];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(TOPIC_TELEMETRY, (const uint8_t*)buf, n, false);
}

// ===================== Serial Debug & Hiệu chuẩn =====================
void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

#if !SIMULATION_MODE
  if (line == "+" || line == "-") {
    int v = (int)ledBrightness + (line == "+" ? 5 : -5);
    ledBrightness = (byte)constrain(v, 0x05, 0xFF);
    if (maxOk) particleSensor.setPulseAmplitudeIR(ledBrightness);
    Serial.printf(">>> LED IR = 0x%02X (~%.1f mA)\n", ledBrightness, ledBrightness * 0.2);
    return;
  }
#else
  if (line.startsWith("SIM")) {
    if (line.indexOf("AUTO") >= 0) {
      simOverrideBpm = -1;
      Serial.println("[SIM] Chuyen ve doc chiet ap GPIO 34");
    } else {
      int v = -1;
      if (sscanf(line.c_str(), "SIM %d", &v) == 1 && v >= 0 && v <= 200) {
        simOverrideBpm = v;
        Serial.printf("[SIM] Ep BPM mo phong = %d\n", v);
      } else {
        Serial.println("[SIM] Cu phap: SIM <0..200> hoac SIM AUTO");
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
    Serial.println("[SERIAL] Tam tat coi 120s");
    return;
  }
  if (line.equalsIgnoreCase("RESET_LIMIT")) {
    Limits def = { BPM_LOW_DEFAULT, BPM_HIGH_DEFAULT, TEMP_LOW_DEFAULT, TEMP_HIGH_DEFAULT, HUM_HIGH_DEFAULT };
    portENTER_CRITICAL(&sharedMux);
    limits = def;
    snap.limits = def;
    portEXIT_CRITICAL(&sharedMux);
    saveLimitsToNvs(def);
    Serial.println("[SERIAL] Da khoi phuc nguong mac dinh va luu Flash");
    return;
  }

  if (line.startsWith("LIMIT")) {
    int bl, bh; float tl, th, hh;
    Limits next = getLimits();
    if (sscanf(line.c_str(), "LIMIT %d %d %f %f %f", &bl, &bh, &tl, &th, &hh) == 5) {
      next = { bl, bh, tl, th, hh };
    } else if (sscanf(line.c_str(), "LIMIT %d %d %f", &bl, &bh, &th) == 3) {
      next.bpmLow = bl; next.bpmHigh = bh; next.tempHigh = th;
    } else {
      Serial.println("[SERIAL] Cu phap: LIMIT <bpm_low> <bpm_high> <temp_low> <temp_high> <hum_high>");
      return;
    }
    if (!isValidLimits(next)) {
      Serial.println("[SERIAL] Gia tri nguong khong hop le!");
      return;
    }
    portENTER_CRITICAL(&sharedMux);
    limits = next;
    snap.limits = next;
    portEXIT_CRITICAL(&sharedMux);
    saveLimitsToNvs(next);
    Serial.printf("[SERIAL] Da luu nguong: BPM %d-%d, T=%.1f..%.1fC, H<=%.0f%%\n",
                  next.bpmLow, next.bpmHigh, next.tempLow, next.tempHigh, next.humHigh);
  }
}

// ===================== Màn hình OLED SSD1306 =====================
void updateOled() {
  if (!oledOk) return;
  static unsigned long lastUpdateOLED = 0;
  unsigned long now = millis();

  unsigned long interval = (state == ST_IDLE && !alarmActive) ? 1000 : OLED_PERIOD_MS;
  if (now - lastUpdateOLED < interval) return;
  lastUpdateOLED = now;

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);

  // Thanh trạng thái trên cùng: Chế độ + [W M] (WiFi/MQTT)
  if (sosActive) {
    display.print("!! SOS KHAN !!");
  } else if (!maxOk) {
    display.print("Loi MAX30102!");
  } else if (state == ST_IDLE) {
    display.print("Dat ngon tay...");
  } else if (state == ST_SETTLING) {
    display.print(lastMessage);
  } else {
    display.print("Dang do BPM");
  }

  // Chỉ báo trạng thái kết nối WiFi (W) & MQTT (M) ở góc trên phải
  display.setCursor(104, 0);
  display.print(wifiConnected ? "W" : "-");
  display.print(mqttConnected ? "M" : "-");
  if (alarmActive && (now / 500) % 2 == 0) {
    display.print("!");
  }

  if (state == ST_IDLE) {
    display.setCursor(0, 20);
    display.print("Nhiet do: ");
    if (isnan(tempC)) display.print("N/A"); else { display.print(tempC, 1); display.print(" C"); }

    display.setCursor(0, 35);
    display.print("Do am   : ");
    if (isnan(humidity)) display.print("N/A"); else { display.print(humidity, 0); display.print(" %"); }

    display.setCursor(0, 52);
    if (alarmActive) {
      display.print("CANH BAO: "); display.print(alarmReason);
    } else if (SHOW_DEBUG) {
      display.print("IR:"); display.print(lastIrValue);
    }
  } else {
    display.setTextSize(2);
    display.setCursor(0, 16);
    display.print("BPM:");
    if (state == ST_MEASURING && beatAvg > 0) {
      display.print(beatAvg);
    } else {
      display.print("--");
    }

    // Nháy ký hiệu nhịp tim khi bắt được đỉnh sóng mạch
    display.setTextSize(1);
    if (now - lastBeatFlashMs < 250) {
      display.setCursor(108, 20);
      display.print("<3");
    }

    display.setCursor(0, 38);
    display.print("T:");
    if (isnan(tempC)) display.print("--"); else display.print(tempC, 1);
    display.print("C  H:");
    if (isnan(humidity)) display.print("--"); else { display.print(humidity, 0); display.print("%"); }

    display.setCursor(0, 52);
    if (alarmActive) {
      bool isSnoozed = (!sosActive) && (snoozeUntilMs != 0) && ((long)(snoozeUntilMs - now) > 0);
      display.print(isSnoozed ? "SNOOZE: " : "ALARM: ");
      display.print(alarmReason);
    } else if (SHOW_DEBUG) {
      display.print("IR:");   display.print(lastIrValue);
      display.print(" LED:"); display.print(ledBrightness, HEX);
    }
  }

  display.display();
}

// ===================== Setup =====================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
  setOutputs(false, false);

  nvsMutex = xSemaphoreCreateMutex();
  loadLimitsFromNvs();

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000); // 100kHz ổn định trên dây jumper breadboard dùng chung OLED + MAX30102

  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    oledOk = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 10);
    display.print("Khoi tao he thong...");
    display.display();
  } else {
    Serial.println("[OLED] Khong tim thay SSD1306 - tiep tuc chay khong man hinh");
  }

#if SIMULATION_MODE
  maxOk = true;
  pinMode(PIN_SIM_BPM, INPUT);
  Serial.println("[SIM] SIMULATION_MODE = 1: xoay chiet ap GPIO 34 (hoac go 'SIM 120') de gia lap BPM");
#else
  if (particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    maxOk = true;
    particleSensor.setup(ledBrightness, MAX_SAMPLE_AVERAGE, MAX_LED_MODE, MAX_SAMPLE_RATE, MAX_PULSE_WIDTH, MAX_ADC_RANGE);
    particleSensor.setPulseAmplitudeRed(MAX_RED_AMPLITUDE);
    particleSensor.clearFIFO();
  } else {
    maxOk = false;
    Serial.println("[MAX30102] Khong tim thay cam bien! Chay che do Degraded (van giam sat DHT22 & MQTT)");
  }
#endif

  dht.begin();
  updateDht();
  updateSnapshot();

  WiFi.mode(WIFI_STA);
  beginWifi();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqtt);
  mqtt.setBufferSize(640);

  xTaskCreatePinnedToCore(networkTask, "networkTask", 8192, NULL, 1, NULL, 0);

  Serial.println("San sang. Dat ngon tay len cam bien MAX30102.");
  if (SHOW_DEBUG) {
    Serial.println("Lenh Serial: '+', '-', 'LIMIT <bL> <bH> <tL> <tH> <hH>', 'RESET_LIMIT', 'SOS', 'SNOOZE'");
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
  delay(10); // Giúp Wokwi đạt tốc độ mô phỏng mượt ~100%
#else
  delay(2);  // Quét FIFO MAX30102 tần số cao không rớt mẫu
#endif
}
