// ===================================================================
// config.h - Cấu hình chung: WiFi, WiFiManager, MQTT, GPIO, MAX30102 (BPM+SpO2), ngưỡng
// ===================================================================
#pragma once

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
