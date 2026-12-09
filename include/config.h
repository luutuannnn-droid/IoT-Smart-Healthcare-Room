// ===================================================================
// config.h - Cấu hình chung: WiFi, MQTT, GPIO, MAX30102, ngưỡng, mô phỏng
// ===================================================================
#pragma once

// ---- Chế độ mô phỏng (0 = phần cứng thật MAX30102, 1 = mô phỏng Wokwi) ----
#ifndef SIMULATION_MODE
#define SIMULATION_MODE     0
#endif

// ---- Wi-Fi ----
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
