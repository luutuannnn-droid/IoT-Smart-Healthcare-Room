// ===================================================================
// oled_ui.cpp - Hiển thị màn hình OLED SSD1306 & đồ thị sóng mạch PPG
// ===================================================================
#include "oled_ui.h"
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
