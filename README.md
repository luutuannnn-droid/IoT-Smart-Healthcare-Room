# PHY3640 - Smart Healthcare Room Monitor
**Hệ thống IoT Giám sát Nhịp tim và Môi trường Phòng bệnh Thời gian thực qua MQTT & Node-RED**

> **Đề tài cuối kỳ môn học:** PHY3640 – Phát triển ứng dụng IoT  
> **Giảng viên hướng dẫn:** TS. Nguyễn Anh Tuấn  
> **Sinh viên thực hiện:** Lưu Minh Tuân – 23001637  
> **Nền tảng:** ESP32 CP2102 · PlatformIO/Arduino (Dual-Core FreeRTOS) · MAX30102 · DHT22 · OLED SSD1306 · MQTT · Node-RED Dashboard 2.0 · Wokwi

---

## 1. Đặt bài toán & Cơ sở kỹ thuật (Problem Statement & Physics)

### Nhu cầu thực tế & Cảm hứng
Việc chăm sóc người cao tuổi hoặc bệnh nhân tim mạch tại nhà gặp hai thách thức lớn:
1. **Phân mảnh thiết bị & thiếu cảnh báo từ xa:** Các sự cố tim mạch có mối liên hệ chặt chẽ với môi trường phòng bệnh (trời quá lạnh $< 18^\circ\text{C}$ dễ gây co mạch/đột quỵ; phòng quá nóng $> 32^\circ\text{C}$ hoặc độ ẩm $> 80\%$ gây mệt mỏi, khó thở). Tuy nhiên các thiết bị gia dụng thường đo rời rạc và không thể cảnh báo ngay cho người nhà đi làm.
2. **Bài toán nhiễu & báo động giả (False Alarm):** Cảm biến quang thể tích PPG (MAX30102) rất nhạy với nhiễu chuyển động ngón tay (motion artifact). Nếu hệ thống phát tin nhắn Email/SMS ngay khi xuất hiện nhiễu tức thời $1\text{–}2\text{ giây}$, người nhà sẽ liên tục nhận cảnh báo giả gây hoang mang và spam hộp thư.

Lấy cảm hứng từ mô hình **"Phòng bệnh thông minh" (Smart Healthcare Room)**, dự án xây dựng hệ thống giám sát liên tục tích hợp **kiến trúc lọc cảnh báo 2 tầng (Edge + Cloud)**:
- **Nguyên lý quang thể tích (PPG – MAX30102):** Đèn LED hồng ngoại (IR) chiếu xuyên qua mô đầu ngón tay; theo định luật Beer–Lambert, lượng ánh sáng phản xạ biến thiên theo thể tích máu bơm qua mao mạch ở mỗi nhịp đập tim. Firmware cấu hình tốc độ lấy mẫu $200\text{ Hz}$ với trung bình phần cứng $4$ mẫu ($\Rightarrow 50\text{ SPS}$, chu kỳ mẫu $\Delta t = 20\text{ ms}$), bù trễ thời gian cho các mẫu tồn trong FIFO rồi áp dụng **bộ lọc cắt ngoại lai (Trimmed Mean trên cửa sổ 5 nhịp)** nhằm triệt tiêu xung nhiễu khi rung tay.
- **Lọc cảnh báo 2 tầng chống báo động giả:**
  - **Tầng 1 – Tại chỗ trên ESP32 (Edge Debounce $2\text{ s}$):** Chỉ số vượt ngưỡng (BPM thấp/cao, phòng quá nóng/quá lạnh, độ ẩm cao) kéo dài liên tục $\ge 2\text{ giây}$ mới kích hoạt còi Buzzer và đèn LED tại phòng; tách biệt hoàn toàn biến trạng thái cảnh báo `alarm` (gửi MQTT ổn định) khỏi xung nháy còi `300 ms`.
  - **Tầng 2 – Trên Node-RED (Sustained Filter $\ge 15\text{ s}$ + Cooldown $60\text{ s}$):** Node-RED chỉ xác nhận và phát cảnh báo **Email/SMS** cho người nhà khi tình trạng nhịp tim (hoặc môi trường) bất thường **kéo dài liên tục ít nhất $15\text{ giây}$**. Nếu chỉ là nhiễu thoáng qua $1\text{–}5\text{ giây}$, bộ đếm tự hủy về $0$ và ghi nhận đã lọc nhiễu thành công. Riêng tín hiệu **SOS khẩn cấp** (nhấn giữ nút `BOOT` $\ge 2\text{ s}$) bỏ qua độ trễ $15\text{ s}$ để gọi cứu hộ ngay lập tức.

---

## 2. Nội dung chính & Tính năng hệ thống (Key Features)

1. **Thu thập dữ liệu đa nhân thời gian thực (Dual-Core FreeRTOS trên ESP32):**
   - **Core 1 (`loop`):** Quét FIFO cảm biến MAX30102 ($50\text{ SPS}$), đọc nhiệt độ/độ ẩm DHT22, xử lý bộ lọc nhịp tim, cảnh báo tại chỗ, đọc nút nhấn và cập nhật màn hình OLED.
   - **Core 0 (`networkTask`):** Quản lý kết nối Wi-Fi tự phục hồi, giao tiếp MQTT (gửi telemetry $1\text{ Hz}$, nhận lệnh từ xa) đồng bộ qua `Snapshot` và khóa `portMUX_TYPE` không làm nghẽn vòng đo nhịp tim.
2. **Hiển thị & tương tác trực quan tại phòng bệnh:**
   - Màn hình OLED SSD1306 hiển thị BPM, nhiệt độ ($^\circ\text{C}$), độ ẩm ($\%$), ký hiệu nhịp tim `<3`, trạng thái mạng `W/M` (Wi-Fi/MQTT) và mã cảnh báo cụ thể (`BPM_HIGH`, `TEMP_LOW`, `HUM_HIGH`, `SOS`).
   - Tận dụng nút **`BOOT` (GPIO 0)** tích hợp sẵn trên ESP32: **nhấn ngắn** để tạm tắt tiếng còi trong $120\text{ s}$ (*Snooze* – tránh làm bệnh nhân giật mình trong khi LED & MQTT vẫn cảnh báo), **nhấn giữ $\ge 2\text{ s}$** để kích hoạt **SOS khẩn cấp**.
3. **Lưu trữ bền vững & vận hành an toàn (Fault Tolerance):**
   - Ngưỡng cảnh báo cập nhật từ Node-RED được kiểm tra hợp lệ (`bpm_low < bpm_high`, `temp_low < temp_high`) và lưu vào **Flash NVS (`Preferences.h`)** — mất điện không mất cấu hình.
   - **Degraded Mode:** Không treo cứng bằng `while(1)` nếu lỏng dây OLED hay MAX30102; mạch vẫn duy trì Wi-Fi/MQTT để báo lỗi cảm biến (`max_ok = 0`) và tiếp tục giám sát DHT22.
4. **Trực quan hóa, Điều khiển & Lọc cảnh báo $\ge 15\text{ s}$ trên Node-RED Dashboard 2.0:**
   - Hiển thị đồng hồ kim (Gauge) & đồ thị thời gian thực (Chart) cho Nhịp tim, Nhiệt độ, Độ ẩm, trạng thái thiết bị Online/Offline (MQTT Last Will).
   - Hiển thị trực tiếp tiến độ bộ lọc cảnh báo `⏳ Đang lọc nhiễu BPM: X/15s`, lịch sử các cảnh báo đã gửi, Form thay đổi 5 ngưỡng + thời gian lọc từ xa, nút Snooze/Reset và sẵn sàng kết nối Gmail & SMS/Webhook.

---

## 3. Sơ đồ khối & Máy trạng thái (System Architecture & State Machines)

### Sơ đồ khối hệ thống

```mermaid
graph TB
    subgraph "Khối Thu Thập Tín Hiệu (Sensors & Input)"
        MAX[Cảm biến MAX30102<br/>PPG I2C - Nhịp tim BPM]
        DHT[Cảm biến DHT22<br/>1-Wire - Nhiệt độ & Độ ẩm]
        BTN[Nút BOOT tích hợp GPIO0<br/>Snooze còi / SOS khẩn cấp]
    end

    subgraph "Khối Xử Lý Trung Tâm (ESP32 CP2102 Dual-Core)"
        C1[Core 1: Real-time Loop<br/>FIFO Timestamp + Trimmed Mean<br/>State Machine + Debounce 2s + NVS]
        C0[Core 0: Network Task<br/>Wi-Fi Auto-Reconnect + MQTT Client<br/>Snapshot Thread-Safe Sync]
        C1 <-->|portMUX Snapshot| C0
    end

    subgraph "Khối Hiển Thị & Báo Hiệu Tại Chỗ"
        OLED[OLED SSD1306 0.96 inch<br/>BPM, Temp, Hum, WiFi/MQTT]
        ALARM[Active Buzzer & LED<br/>Cảnh báo tại chỗ / Snooze]
    end

    subgraph "Tầng IoT Cloud & Lọc Cảnh Báo (Node-RED)"
        BROKER((MQTT Broker<br/>broker.hivemq.com))
        FILTER[Node-RED Server<br/>Bộ lọc duy trì liên tục >= 15s<br/>+ Cooldown chống spam 60s]
        DASH[Node-RED Dashboard 2.0<br/>Gauge, Chart, Form SET_LIMIT]
        NOTIFY[Cảnh báo khẩn cấp<br/>Email Gmail / SMS Webhook]
    end

    MAX -->|I2C 100kHz| C1
    DHT -->|GPIO32| C1
    BTN -->|GPIO0| C1
    C1 -->|I2C 0x3C| OLED
    C1 -->|GPIO18/19| ALARM

    C0 <==>|"Wi-Fi / MQTT JSON (1Hz)"| BROKER
    BROKER <==>|"Pub / Sub + LWT"| FILTER
    FILTER -->|WebSocket| DASH
    FILTER -->|"Bất thường >= 15s hoặc SOS"| NOTIFY
```

### Máy trạng thái đo nhịp tim (Firmware) & Bộ lọc cảnh báo 15 giây (Node-RED)

```mermaid
stateDiagram-v2
    state "Tầng 1: Firmware ESP32 (Đo nhịp tim)" as ESP {
        [*] --> IDLE
        IDLE --> SETTLING: IR > 30000 (Đặt ngón tay)
        SETTLING --> MEASURING: Đủ 1s ổn định & có nhịp đập
        MEASURING --> SETTLING: > 5s không có nhịp (Tín hiệu yếu)
        SETTLING --> IDLE: > 1s mất tín hiệu (Nhấc tay)
        MEASURING --> IDLE: > 1s mất tín hiệu (Nhấc tay)
    }

    state "Tầng 2: Node-RED (Lọc Email/SMS >= 15s)" as NR {
        [*] --> NORMAL
        NORMAL --> FILTERING_15S: Phát hiện BPM hoặc Môi trường vượt ngưỡng
        FILTERING_15S --> NORMAL: Trở lại an toàn < 15s (Lọc bỏ nhiễu)
        FILTERING_15S --> CONFIRMED_ALERT: Duy trì liên tục >= 15s -> Gửi Email/SMS
        NORMAL --> CONFIRMED_ALERT: Nhận SOS khẩn cấp -> Gửi tức thì
        CONFIRMED_ALERT --> NORMAL: Chỉ số về an toàn / Reset
    }
```

---

## 4. Danh sách phần cứng, Sơ đồ chân & Hình ảnh (Hardware & Pinout)

| Thành phần | Linh kiện cụ thể | Chân kết nối ESP32 CP2102 | Vai trò trong hệ thống |
| :--- | :--- | :--- | :--- |
| **Vi điều khiển** | ESP32 DevKit CP2102 (Dual-Core 240MHz, 4MB Flash) | — | Xử lý cảm biến thời gian thực (Core 1), Wi-Fi/MQTT (Core 0), lưu NVS |
| **Cảm biến nhịp tim** | Module MAX30102 | `GPIO 21` (SDA), `GPIO 22` (SCL), `3V3`, `GND` | Thu tín hiệu PPG hồng ngoại (địa chỉ I2C `0x57`), tính nhịp tim BPM |
| **Cảm biến môi trường** | Module DHT22 | `GPIO 32` (DATA), `3V3`, `GND` | Đo nhiệt độ ($^\circ\text{C}$) và độ ẩm không khí ($\%$) mỗi 3 giây |
| **Màn hình hiển thị** | OLED SSD1306 0.96" (128×64) | `GPIO 21` (SDA), `GPIO 22` (SCL), `3V3`, `GND` | Dùng chung bus I2C (địa chỉ `0x3C`), hiển thị thông số & trạng thái `W/M` |
| **Cảnh báo âm thanh** | Active Buzzer | `GPIO 19`, `GND` | Hú còi ngắt quãng `300 ms` sau debounce `2 s` (tắt tạm được bằng Snooze) |
| **Cảnh báo ánh sáng** | Đèn LED + trở `220 Ω` | `GPIO 18`, `GND` | Nháy cảnh báo trực quan ngay cả khi còi đang ở chế độ Snooze |
| **Nút nhấn đa năng** | Nút `BOOT` tích hợp trên mạch | `GPIO 0` (`INPUT_PULLUP`) | Nhấn ngắn: Snooze còi 120s; Nhấn giữ $\ge 2\text{ s}$: Gọi SOS khẩn cấp |
| **Cấp nguồn & Kết nối** | Cáp Micro-USB 5V, Breadboard, dây Jumper | Cổng Micro-USB | Cấp nguồn 5V và nạp firmware / theo dõi Serial Monitor |

### Sơ đồ đấu dây chi tiết (Vector SVG)
![Wiring Diagram](assets/wiring_diagram.svg)

### Hình ảnh linh kiện phần cứng thực tế

<table>
  <tr>
    <td align="center">
      <img src="images/ESP32_CP2102.webp" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Mạch ESP32 CP2102</b>
    </td>
    <td align="center">
      <img src="images/MAX30102.jpg" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Cảm biến MAX30102</b>
    </td>
    <td align="center">
      <img src="images/DHT22.webp" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Cảm biến DHT22</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="images/OLED_0.96.jpg" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Màn hình OLED 0.96"</b>
    </td>
    <td align="center">
      <img src="images/BUZZ.jpg" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Còi báo động Buzzer</b>
    </td>
    <td align="center">
      <img src="images/LED.webp" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Đèn LED cảnh báo</b>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="images/Breadboard.jpg" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Breadboard</b>
    </td>
    <td align="center">
      <img src="images/MICRO_B.png" width="170" height="170" style="object-fit: contain;"/><br/>
      <b>Cáp Micro-USB</b>
    </td>
    <td align="center">
      <img src="images/Jumper.webp" width="170" height="150" style="object-fit: contain;"/><br/>
      <b>Dây cắm Jumper</b>
    </td>
  </tr>
</table>

---

## 5. Thiết kế Giao thức MQTT (MQTT Topic Architecture)

- **MQTT Broker:** `broker.hivemq.com`, Port `1883` (TCP).
- **Topic Publish (ESP32 gửi dữ liệu mỗi `1000 ms`):**
  - Topic: `phy3640/tuan23001637/smart_room/telemetry`
  ```json
  {
    "state": "MEASURING",
    "message": "Dang do nhip tim...",
    "bpm": 76,
    "finger": 1,
    "temp": 28.5,
    "hum": 65.0,
    "bpm_abnormal": 0,
    "env_abnormal": 0,
    "alarm": 0,
    "alarm_reason": "NONE",
    "sos": 0,
    "snoozed": 0,
    "max_ok": 1,
    "dht_ok": 1,
    "bpm_low": 50,
    "bpm_high": 100,
    "temp_low": 18.0,
    "temp_high": 32.0,
    "temp_alarm": 32.0,
    "hum_high": 80.0,
    "uptime_s": 142
  }
  ```
- **Topic Subscribe (Node-RED gửi lệnh cấu hình & điều khiển xuống ESP32):**
  - Topic: `phy3640/tuan23001637/smart_room/command`
  ```json
  {
    "action": "SET_LIMIT",
    "token": "tuan23001637",
    "bpm_low": 50,
    "bpm_high": 100,
    "temp_low": 18.0,
    "temp_high": 32.0,
    "hum_high": 80.0
  }
  ```
  Các `action` hỗ trợ khác (cũng yêu cầu đúng `token`): `"SNOOZE"` (tắt còi 120s), `"CLEAR_SOS"` (tắt SOS).
- **Topic Trạng thái kết nối (Last Will & Testament, retained):**
  - Topic: `phy3640/tuan23001637/smart_room/status` → `"online"` khi kết nối, tự động chuyển `"offline"` khi ESP32 mất điện/mất mạng.

---

## 6. Cấu trúc dự án & Hướng dẫn chạy thử

```
├── platformio.ini              # 2 môi trường: esp32dev (mạch thật) và wokwi (SIMULATION_MODE=1)
├── include/config.h            # Cấu hình Wi-Fi, MQTT, GPIO, MAX30102, ngưỡng cảnh báo & mô phỏng
├── src/main.cpp                # Firmware Dual-Core: MAX30102, DHT22, Trimmed Mean, NVS, OLED, MQTT
├── nodered/flows.json          # Flow Node-RED Dashboard 2.0 + Bộ lọc cảnh báo liên tục >= 15s
├── assets/wiring_diagram.svg   # Sơ đồ đấu dây vector sắc nét
├── images/                     # Hình ảnh linh kiện phần cứng thực tế
├── diagram.json                # Sơ đồ mạch mô phỏng Wokwi (ESP32 + OLED + DHT22 + Pot BPM + SOS)
├── wokwi.toml                  # Cấu hình Wokwi for VS Code
├── tools/make_wokwi_sketch.py  # Script tự sinh gói wokwi/ từ include/config.h + src/main.cpp
└── wokwi/                      # Gói chạy trên Wokwi Web (tự sinh, không sửa tay)
```

### 6.1. Nạp firmware cho phần cứng thật (ESP32 CP2102)
1. Kiểm tra Wi-Fi trong `include/config.h` (`WIFI_SSID`, `WIFI_PASS`).
2. Build & Upload trên PlatformIO:
   ```bash
   pio run -e esp32dev
   pio run -e esp32dev -t upload
   pio device monitor -b 115200
   ```
3. Các lệnh hiệu chuẩn nhanh qua Serial Monitor:
   - `+` / `-`: tăng/giảm cường độ LED hồng ngoại MAX30102 (từng bước `5`, tránh bão hòa ánh sáng).
   - `LIMIT 50 100 18 32 80`: đặt nhanh ngưỡng và lưu xuống Flash NVS.
   - `RESET_LIMIT`: khôi phục ngưỡng mặc định.
   - `SOS` / `SNOOZE`: thử nghiệm cảnh báo khẩn cấp / tắt còi tạm.

### 6.2. Chạy Node-RED Dashboard 2.0 & Kiểm thử bộ lọc cảnh báo 15 giây
1. Cài gói Dashboard 2.0: Menu ☰ → *Manage palette* → *Install* → cài `@flowfuse/node-red-dashboard`.
2. Menu ☰ → *Import* → chọn file [`nodered/flows.json`](nodered/flows.json) → bấm **Deploy**, sau đó mở `http://localhost:1880/dashboard/smart-room`.
   *(Lưu ý: Dashboard 2.0 chỉ dùng 1 node cấu hình `ui-base`; nếu máy đã có sẵn `ui-base` cũ, hãy gán trang "Giám sát Phòng bệnh" vào `ui-base` đó).*
3. **Kịch bản kiểm thử bộ lọc 15 giây (dùng mạch thật hoặc Wokwi):**
   - **Test 1 – Lọc nhiễu tức thời ($< 15\text{ s}$):** Đưa nhịp tim vượt ngưỡng (VD: `130 BPM`) trong **$3\text{–}5\text{ giây}$** rồi quay về bình thường (`75 BPM`). Dashboard hiện `⏳ Đang lọc nhiễu BPM: 4s / 15s` sau đó chuyển `✅ Đã lọc bỏ nhiễu BPM tức thời` — **không gửi Email/SMS**.
   - **Test 2 – Cảnh báo thật ($\ge 15\text{ s}$):** Duy trì nhịp tim `130 BPM` liên tục đủ **$15\text{ giây}$**. Node-RED kích hoạt Popup đỏ, ghi vào Lịch sử cảnh báo và đẩy payload sang nhánh **Email Alert** & **SMS / Webhook Alert**.
   - **Test 3 – SOS khẩn cấp:** Nhấn giữ nút `BOOT` $\ge 2\text{ s}$ → bỏ qua chờ 15s, phát cảnh báo tức thì.
4. **Kết nối gửi Gmail / SMS thật:**
   - **Gmail:** Cài `node-red-node-email` trong *Manage palette*, kéo node `email out` nối trực tiếp vào đầu ra thứ 4 của node *"Bộ lọc cảnh báo liên tục >= 15s"* (đã đóng gói sẵn `msg.to`, `msg.topic`, `msg.payload`).
   - **SMS / Telegram:** Kéo node `http request` (`POST`) nối vào đầu ra thứ 5 tới API Twilio / CallMeBot / Telegram Bot.

### 6.3. Chạy mô phỏng nhanh trên Wokwi (không cần mạch thật)
- **Cách 1 (Wokwi Web):** Mở [wokwi.com/projects/new/esp32](https://wokwi.com/projects/new/esp32), copy 3 file trong thư mục [`wokwi/`](wokwi/) (`sketch.ino`, `diagram.json`, `libraries.txt`) vào dự án rồi bấm **Play ▶**. Xoay chiết áp `SIM BPM` (hoặc gõ `SIM 130` trên Serial) để kiểm thử trọn vẹn bộ lọc 15 giây trên Node-RED!
- **Cách 2 (VS Code):** Chạy `pio run -e wokwi`, mở `diagram.json` và chọn *Wokwi: Start Simulator*.
- Khi sửa code ở `src/` hoặc `include/`, chạy `python tools/make_wokwi_sketch.py` để đồng bộ lại thư mục `wokwi/`.

---

## 7. Ba mẹo kỹ thuật nổi bật áp dụng trong dự án

1. **Tách Dual-Core FreeRTOS + Snapshot Spinlock:** Xử lý I2C MAX30102 & DHT22 ở Core 1, tách toàn bộ kết nối Wi-Fi/MQTT sang Core 0 giúp độ trễ mạng không bao giờ làm rớt mẫu FIFO $50\text{ Hz}$ của cảm biến nhịp tim.
2. **Bù trễ thời gian FIFO + Lọc cắt ngoại lai (Trimmed Mean 5 nhịp):** Tính lùi dấu thời gian từng mẫu trong FIFO MAX30102 và loại bỏ giá trị cực đại/cực tiểu trong cửa sổ 5 nhịp giúp triệt tiêu nhiễu rung tay ngay tại vi điều khiển.
3. **Lọc cảnh báo 2 tầng (2s Edge + 15s Cloud) & tách biến `alarmActive`/`buzzerToggle`:** Giải quyết dứt điểm lỗi nhấp nháy cờ `alarm` theo chu kỳ còi $300\text{ ms}$, ngăn chặn spam Email/SMS khi có nhiễu thoáng qua $1\text{–}2\text{ giây}$ mà vẫn giữ phản hồi tức thời cho nút cấp cứu SOS.

---

## 8. Tài liệu tham khảo (References)

1. Maxim Integrated (Analog Devices), *MAX30102 High-Sensitivity Pulse Oximeter and Heart-Rate Sensor Datasheet*.
2. Aosong Electronics, *AM2302 / DHT22 Digital Relative Humidity & Temperature Sensor Datasheet*.
3. Solomon Systech, *SSD1306 128×64 Dot Matrix OLED/PLED Segment/Common Driver Datasheet*.
4. [PlatformIO Documentation – Espressif 32 Platform](https://docs.platformio.org/en/latest/platforms/espressif32.html).
5. [FlowFuse Node-RED Dashboard 2.0 Documentation](https://dashboard.flowfuse.com/).
