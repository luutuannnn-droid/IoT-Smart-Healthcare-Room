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
#include "config.h"
#include "app_state.h"
#include "storage_nvs.h"
#include "sensors.h"
#include "alarm_manager.h"
#include "oled_ui.h"
#include "network_mqtt.h"
#include "serial_cli.h"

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
