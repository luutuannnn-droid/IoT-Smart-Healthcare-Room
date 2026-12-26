// ===================================================================
// sensors.cpp - Xử lý cảm biến MAX30102 (BPM + SpO2 + sóng PPG) & DHT22
// ===================================================================
#include "sensors.h"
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
