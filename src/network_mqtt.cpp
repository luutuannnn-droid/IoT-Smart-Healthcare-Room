// ===================================================================
// network_mqtt.cpp - WiFiManager, MQTT 1Hz, LWT & tác vụ mạng trên Core 0
// ===================================================================
#include "network_mqtt.h"
#include "storage_nvs.h"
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
