# PHY3640 - Smart Healthcare Room Monitor
**Hệ thống IoT giám sát sinh tồn (nhịp tim, SpO2) và môi trường phòng bệnh thời gian thực qua MQTT & Node-RED**

[![Phần cứng: ESP32 Dual-Core](https://img.shields.io/badge/Ph%E1%BA%A7n%20c%E1%BB%A9ng-ESP32%20CP2102%20Dual--Core-red.svg)](https://www.espressif.com/)
[![Framework: PlatformIO](https://img.shields.io/badge/Framework-PlatformIO%20%2F%20FreeRTOS-orange.svg)](https://platformio.org/)
[![Dashboard: Node-RED 2.0](https://img.shields.io/badge/UI-Node--RED%20Dashboard%202.0-0284c7.svg)](https://dashboard.flowfuse.com/)
[![Báo cáo: ExcelJS](https://img.shields.io/badge/B%C3%A1o%20c%C3%A1o-Excel%20(.xlsx)%20%2B%20Gmail-16a34a.svg)](https://github.com/exceljs/exceljs)
[![Mô phỏng: Wokwi](https://img.shields.io/badge/M%C3%B4%20ph%E1%BB%8Fng-Wokwi%20Online-6366f1.svg)](https://wokwi.com/projects/484394569874087937)
[![Video Demo: Full HD](https://img.shields.io/badge/Video%20Demo-Full%20HD%20(04%3A06)-dc2626.svg)](https://drive.google.com/file/d/1TrFM9FUIi_7HqNiR2KW92rF2nLAZ1C8B/view?usp=sharing)

> **Đề tài cuối kỳ môn học:** PHY3640 - IoT Apps Dev (Phát triển ứng dụng IoT)  
> **Đơn vị:** Khoa Vật lý – Trường Đại học Khoa học Tự nhiên - ĐHQGHN  
> **Giảng viên hướng dẫn:** TS. Nguyễn Anh Tuấn  
> **Sinh viên thực hiện:** Lưu Minh Tuân – 23001637  
> **Kho lưu trữ công khai:** [https://github.com/luutuannnn-droid/IoT-Smart-Healthcare-Room](https://github.com/luutuannnn-droid/IoT-Smart-Healthcare-Room)  
> **Mô phỏng Wokwi trực tuyến:** [https://wokwi.com/projects/484394569874087937](https://wokwi.com/projects/484394569874087937)  
> **Video Demo sản phẩm (Full HD – 04:06):** [Xem trực tuyến trên Google Drive](https://drive.google.com/file/d/1TrFM9FUIi_7HqNiR2KW92rF2nLAZ1C8B/view?usp=sharing)

---

## 1. Đặt bài toán & Cơ sở Vật lý – Y sinh (Problem Statement & Physics)

### Nhu cầu thực tế & Cảm hứng
Việc chăm sóc người cao tuổi hoặc bệnh nhân tim mạch tại nhà gặp hai thách thức lớn:
1. **Phân mảnh thiết bị & tác động kép của môi trường lên tim mạch:** Các biến cố tim mạch – hô hấp có liên hệ trực tiếp với môi trường sống (trời quá lạnh $< 18^\circ\text{C}$ dễ gây co mạch/đột quỵ; phòng nóng ẩm làm **chỉ số cảm giác nhiệt Heat Index** tăng vọt — ví dụ $31^\circ\text{C}$ kết hợp độ ẩm $85\%$ tạo cảm giác nóng bức tương đương $\approx 42.7^\circ\text{C}$, rất nguy hiểm cho tim mạch). Song song với nhịp tim (BPM), nồng độ oxy bão hòa trong máu (**$\text{SpO}_2 < 94\%$**) là chỉ số sống còn để phát hiện sớm tình trạng khó thở/thiếu oxy.
2. **Bài toán nhiễu & báo động giả (False Alarm):** Cảm biến quang thể tích PPG (MAX30102) nhạy với rung động ngón tay (motion artifact). Nếu gửi cảnh báo ngay khi xuất hiện nhiễu $1\text{–}2\text{ giây}$, người nhà sẽ bị làm phiền liên tục bởi cảnh báo giả.

### Cơ sở vật lý & Kiến trúc xử lý tín hiệu
- **Quang thể tích 2 bước sóng (PPG Red + IR – MAX30102):** Dựa theo định luật Beer–Lambert, Oxyhemoglobin ($\text{HbO}_2$) hấp thụ ánh sáng hồng ngoại (IR, $880\text{ nm}$) mạnh hơn trong khi Deoxyhemoglobin ($\text{Hb}$) hấp thụ ánh sáng đỏ (Red, $660\text{ nm}$) mạnh hơn. Firmware lấy mẫu ở $50\text{ SPS}$ ($200\text{ Hz}$ trung bình phần cứng $4$ mẫu):
  - **Tính BPM:** Bù trễ thời gian FIFO + bộ lọc cắt ngoại lai (**Trimmed Mean** trên cửa sổ 5 nhịp) kết hợp nguồn dự phòng `calcHr` từ thuật toán Maxim khi rung tay nhẹ.
  - **Tính $\text{SpO}_2$ (%):** Giảm mẫu xuống đúng $25\text{ Hz}$ (`FreqS = 25`, cửa sổ trượt `BUFFER_SIZE = 100` mẫu, cập nhật mỗi giây) đưa qua thuật toán chuẩn **Maxim Integrated (`spo2_algorithm.h`)**.
  - **Sóng mạch PPG trên OLED:** Lọc bỏ thành phần DC bằng bộ lọc thông cao EMA ($\alpha = 0.08$) rồi tự động co giãn (auto-scale) vẽ trực tiếp 128 điểm sóng mạch đập chạy ngang ở nửa dưới màn hình OLED SSD1306.
- **Chỉ số Cảm giác nhiệt (Heat Index – NOAA Rothfusz):** Node-RED kết hợp đồng thời nhiệt độ ($T$) và độ ẩm tương đối ($RH$) từ DHT22 theo phương trình hồi quy Rothfusz của Cục Khí quyển & Đại dương Hoa Kỳ (NOAA) để phân loại 4 mức nguy cơ (*Thoải mái / Cẩn trọng / Cảnh báo cao / Nguy hiểm sốc nhiệt*).
- **Kiến trúc lọc cảnh báo 2 tầng chống báo động giả:**
  - **Tầng 1 – Tại chỗ trên ESP32 (Edge Debounce $2\text{ s}$):** Vượt ngưỡng liên tục $\ge 2\text{ s}$ mới kích hoạt còi/LED tại chỗ; tách riêng trạng thái cảnh báo thật `alarm` khỏi xung nháy còi `300 ms`.
  - **Tầng 2 – Trên Node-RED (Sustained Filter $\ge 15\text{ s}$ + Cooldown $5\text{ phút}$):** Chỉ gửi **Email cảnh báo qua Gmail (`23001637@hus.edu.vn`)** và ghi nhật ký khi bất thường BPM, $\text{SpO}_2$ hoặc môi trường **kéo dài liên tục ít nhất $15\text{ giây}$**. Nhiễu thoáng qua $1\text{–}5\text{ giây}$ bị loại bỏ hoàn toàn. Riêng nút **SOS khẩn cấp** bỏ qua độ trễ $15\text{ s}$ để báo động tức thì.

---

## 2. Nội dung chính & Tính năng nổi bật (Key Features)

1. **Máy Monitor sinh tồn mini trên ESP32 Dual-Core (FreeRTOS) — mã nguồn tách 8 module rõ ràng:**
   - **Core 1 (`loop`):** Đo song song **Nhịp tim (BPM)** + **Oxy máu ($\text{SpO}_2$)** + **DHT22**, vẽ **đồ thị sóng mạch PPG thời gian thực** trên OLED SSD1306, xử lý cảnh báo tầng 1 và nút `BOOT` (nhấn ngắn: **Snooze còi 120s**; nhấn giữ $\ge 2\text{ s}$: **SOS khẩn cấp**).
   - **Core 0 (`networkTask`):** Chạy **`WiFiManager`** (cấu hình Wi-Fi động không chặn cảm biến — khi đổi mạng hoặc mang lên phòng học không thấy Wi-Fi cũ sau 12s, ESP32 tự phát AP `SmartRoom_WiFi_Setup` để cài Wi-Fi mới bằng điện thoại qua `192.168.4.1`), duy trì MQTT $1\text{ Hz}$ + LWT, lưu 6 ngưỡng xuống **Flash NVS (`Preferences.h`)**.
2. **Node-RED Dashboard 2.0 toàn diện (Bố cục 12 cột gọn đẹp):**
   - **4 đồng hồ kim (Gauge):** Nhịp tim (BPM), Oxy máu ($\text{SpO}_2$), Nhiệt độ ($^\circ\text{C}$), Độ ẩm ($\%$) + **2 biểu đồ đường cong mượt (`bezier`)**.
   - **Thanh tiến độ bộ lọc cảnh báo $\ge 15\text{ s}$ trực quan** (`0% → 100%`, đổi màu Xanh / Cam / Đỏ).
   - **Thẻ Chỉ số Cảm giác nhiệt (Heat Index – NOAA)** + **Thẻ Tổng kết Phiên đo tự động** (tự chốt Min / Max / Trung bình BPM & $\text{SpO}_2$ + đánh giá lâm sàng ngay khi nhấc tay).
   - **Lưu nhật ký cảnh báo & Xuất báo cáo Excel (`.xlsx`) 1-click bằng `exceljs`:** Mỗi đợt cảnh báo thật qua bộ lọc $\ge 15\text{ s}$ (hoặc SOS) tự lưu đúng 1 dòng bền vững; bấm **`📊 Xuất Excel (.xlsx)`** để tải file `Bao_cao_Nhat_ky_Canh_bao.xlsx` dạng bảng 12 cột tối giản, căn sẵn độ rộng, tách riêng `Ngày` / `Giờ` (không lỗi `####` hay lỗi font) kèm dòng `Trung bình` ở cuối.
   - **Cảnh báo Email tự động (Gmail):** Tự động gửi Email chi tiết (thời gian, mã lỗi, BPM, $\text{SpO}_2$, Nhiệt độ, Độ ẩm, Heat Index, ngưỡng an toàn) tới `23001637@hus.edu.vn`.

---

## 3. Kiến trúc hệ thống & Máy trạng thái (System Architecture & State Machines)

### Sơ đồ khối hệ thống

```mermaid
graph TB
    subgraph "Khối Cảm Biến & Tương Tác (Sensors & Input)"
        MAX[Cảm biến MAX30102<br/>PPG Red + IR: BPM & SpO2]
        DHT[Cảm biến DHT22<br/>1-Wire: Nhiệt độ & Độ ẩm]
        BTN[Nút BOOT tích hợp GPIO0<br/>Snooze 120s / SOS khẩn cấp]
    end

    subgraph "Khối Xử Lý Trung Tâm (ESP32 CP2102 Dual-Core)"
        C1[Core 1: Real-time Loop<br/>Trimmed Mean BPM + Maxim SpO2 25Hz<br/>Sóng PPG + Debounce 2s + NVS Flash]
        C0[Core 0: Network Task<br/>WiFiManager Captive Portal<br/>MQTT Client 1Hz + LWT]
        C1 <-->|portMUX Snapshot| C0
    end

    subgraph "Khối Hiển Thị & Cảnh Báo Tại Chỗ"
        OLED[OLED SSD1306 0.96 inch<br/>BPM, SpO2, Đồ thị sóng PPG, W/M/A]
        ALARM[Active Buzzer & LED<br/>Báo động tại chỗ / Snooze]
    end

    subgraph "Tầng IoT Server & Ứng Dụng (Node-RED)"
        BROKER((MQTT Broker<br/>broker.hivemq.com))
        NR[Node-RED Server<br/>Lọc cảnh báo >= 15s + Heat Index NOAA<br/>Tổng kết phiên đo + Báo cáo ExcelJS]
        DASH[Node-RED Dashboard 2.0<br/>4 Gauge, 2 Chart, Xuất Excel .xlsx, SET_LIMIT]
        NOTIFY[Cảnh báo từ xa<br/>Email Gmail 23001637@hus.edu.vn]
    end

    MAX -->|I2C 100kHz| C1
    DHT -->|GPIO32| C1
    BTN -->|GPIO0| C1
    C1 -->|I2C 0x3C| OLED
    C1 -->|GPIO26/27| ALARM

    C0 <==>|"Wi-Fi / MQTT JSON (1Hz)"| BROKER
    BROKER <==>|"Pub / Sub + LWT"| NR
    NR -->|WebSocket + HTTP XLSX| DASH
    NR -->|"Alert >= 15s / SOS"| NOTIFY
```

### Máy trạng thái đo sinh tồn (ESP32) & Bộ lọc cảnh báo 15 giây (Node-RED)

```mermaid
stateDiagram-v2
    state "Tầng 1: Firmware ESP32 (Đo BPM, SpO2 & Sóng PPG)" as ESP {
        [*] --> IDLE
        IDLE --> SETTLING: IR > 30000 (Đặt ngón tay)
        SETTLING --> MEASURING: Đủ 1s ổn định & có nhịp đập
        MEASURING --> SETTLING: > 10s không có nhịp (Tín hiệu yếu)
        SETTLING --> IDLE: > 1s mất tín hiệu (Nhấc tay -> Chốt phiên đo)
        MEASURING --> IDLE: > 1s mất tín hiệu (Nhấc tay -> Chốt phiên đo)
    }

    state "Tầng 2: Node-RED (Lọc cảnh báo Email >= 15s)" as NR {
        [*] --> NORMAL
        NORMAL --> FILTERING_15S: BPM, SpO2 < 94% hoặc Môi trường vượt ngưỡng
        FILTERING_15S --> NORMAL: Trở lại an toàn < 15s (Lọc bỏ nhiễu)
        FILTERING_15S --> CONFIRMED_ALERT: Duy trì liên tục >= 15s -> Gửi Gmail & Lưu Excel
        NORMAL --> CONFIRMED_ALERT: Nhận SOS khẩn cấp -> Gửi tức thì
        CONFIRMED_ALERT --> NORMAL: Chỉ số về an toàn / Reset
    }
```

---

## 4. Danh sách phần cứng, Sơ đồ đấu dây & Hình ảnh Sản phẩm Thực tế

| Thành phần | Linh kiện cụ thể | Chân kết nối ESP32 CP2102 | Vai trò trong hệ thống |
| :--- | :--- | :--- | :--- |
| **Vi điều khiển** | ESP32 DevKit CP2102 (Dual-Core 240MHz, 4MB Flash) | — | Xử lý cảm biến (Core 1), `WiFiManager` & MQTT (Core 0), lưu Flash NVS |
| **Cảm biến sinh tồn** | Module GY-MAX30102 (Red + IR) | `GPIO 21` (SDA), `GPIO 22` (SCL), `3V3`, `GND` | Thu tín hiệu PPG 2 bước sóng (`0x57`), tính nhịp tim BPM, $\text{SpO}_2$ & vẽ sóng |
| **Cảm biến môi trường** | Module DHT22 | `GPIO 32` (DATA), `3V3`, `GND` | Đo nhiệt độ ($^\circ\text{C}$), độ ẩm ($\%$) mỗi 3 giây → tính Heat Index (NOAA) |
| **Màn hình hiển thị** | OLED SSD1306 0.96" (128×64) | `GPIO 21` (SDA), `GPIO 22` (SCL), `3V3`, `GND` | Dùng chung I2C `100 kHz` (`0x3C`), hiện BPM, $\text{SpO}_2$, đồ thị sóng PPG, `W/M/A` |
| **Cảnh báo âm thanh** | Active Buzzer | `GPIO 27`, `GND` | Hú còi ngắt quãng `300 ms` sau debounce `2 s` (tắt tạm bằng Snooze) |
| **Cảnh báo ánh sáng** | Đèn LED đỏ + trở `220 Ω` | `GPIO 26`, `GND` | Nháy cảnh báo trực quan ngay cả khi còi đang ở chế độ Snooze |
| **Nút nhấn đa năng** | Nút `BOOT` tích hợp trên mạch | `GPIO 0` (`INPUT_PULLUP`) | Nhấn ngắn: Snooze còi 120s; Nhấn giữ $\ge 2\text{ s}$: Gọi SOS khẩn cấp |
| **Mạch lắp & Cấp nguồn** | Bo mạch đục lỗ (Perfboard) hàn cố định + Header cắm + Cáp Micro-USB 5V | Cổng Micro-USB | Hoàn thiện mạch gọn nhẹ, chống lỏng dây I2C, cấp nguồn 5V & debug Serial |

### 4.1. Sơ đồ đấu dây chi tiết (Vector SVG)
![Wiring Diagram](assets/wiring_diagram.svg)

### 4.2. Hình ảnh mạch phần cứng hoàn thiện thực tế (Hàn trên Perfboard)

| Mặt trên tổng thể | Mặt sau đi dây hàn cố định |
| :---: | :---: |
| <img src="assets/hardware_top.jpg" width="380" alt="Mặt trên mạch hoàn thiện"/> | <img src="assets/hardware_back.jpg" width="380" alt="Mặt sau đi dây hàn"/> |
| **Góc cạnh OLED 0.96" & cảm biến MAX30102** | **Góc cạnh DHT22, Active Buzzer & LED cảnh báo** |
| <img src="assets/hardware_side_oled.jpg" width="380" alt="Góc cạnh OLED và MAX30102"/> | <img src="assets/hardware_side_env.jpg" width="380" alt="Góc cạnh DHT22, còi và LED"/> |

### 4.3. Hoạt động thực tế trên phần cứng (Đo sinh tồn & Cảnh báo tầng 1)

| Đo bình thường (`73 BPM`, `SpO2 99%`, `21.3°C`, `56%`, `WM`) | Cảnh báo tầng 1 (`67 BPM`, `ALARM: BPM_LOW`, `WM!`, LED đỏ & sóng PPG) |
| :---: | :---: |
| <img src="assets/oled_measuring.jpg" width="380" alt="OLED đo bình thường"/> | <img src="assets/oled_alarm.jpg" width="380" alt="OLED và LED cảnh báo tầng 1"/> |

<details>
<summary>Xem danh sách hình ảnh các linh kiện phần cứng rời trước khi lắp</summary>

<table>
  <tr>
    <td align="center"><img src="images/ESP32_CP2102.webp" width="150" height="150" style="object-fit: contain;"/><br/><b>ESP32 CP2102</b></td>
    <td align="center"><img src="images/MAX30102.jpg" width="150" height="150" style="object-fit: contain;"/><br/><b>GY-MAX30102</b></td>
    <td align="center"><img src="images/DHT22.webp" width="150" height="150" style="object-fit: contain;"/><br/><b>DHT22</b></td>
  </tr>
  <tr>
    <td align="center"><img src="images/OLED_0.96.jpg" width="150" height="150" style="object-fit: contain;"/><br/><b>OLED 0.96" SSD1306</b></td>
    <td align="center"><img src="images/BUZZ.jpg" width="150" height="150" style="object-fit: contain;"/><br/><b>Active Buzzer</b></td>
    <td align="center"><img src="images/LED.webp" width="150" height="150" style="object-fit: contain;"/><br/><b>LED cảnh báo</b></td>
  </tr>
</table>

</details>

---

## 5. Giao diện Giám sát, Báo cáo Excel, Email & Mô phỏng Wokwi

### 5.1. Luồng xử lý Node-RED & Giao diện Dashboard 2.0 (Giám sát thời gian thực & Điều khiển 2 chiều)

- **Kiến trúc luồng xử lý Node-RED (`nodered/flows.json`):** Kết nối MQTT (`connected`), tách dữ liệu 4 Gauge & 2 Chart, tính Heat Index (NOAA) + Tổng kết phiên đo, lọc cảnh báo liên tục `≥ 15s` gửi Gmail + lưu nhật ký, gửi lệnh `SET_LIMIT / SNOOZE / CLEAR_SOS` xuống ESP32 và luồng HTTP xuất file Excel `.xlsx` tối giản bằng `exceljs`:
<p align="center">
  <img src="assets/nodered_flow.png" width="880" alt="Luồng xử lý Node-RED Smart Healthcare Room"/>
</p>

- **Chế độ giám sát ổn định (`● ONLINE`):** Hiển thị đồng thời 4 đồng hồ kim (`79 BPM`, `97% SpO2`, `28.5°C`, `65%`), thẻ **Chỉ số Cảm giác nhiệt NOAA** (`30.9°C – Cẩn trọng`), thẻ **Tổng kết phiên đo** và 2 biểu đồ thời gian thực:
<p align="center">
  <img src="assets/dashboard_overview.png" width="880" alt="Node-RED Dashboard 2.0 - Tổng quan"/>
</p>

- **Chế độ cảnh báo khẩn cấp (`SOS – 100%`) & Khu vực cài đặt ngưỡng / Xuất Excel:**
<p align="center">
  <img src="assets/dashboard_sos.png" width="880" alt="Node-RED Dashboard 2.0 - Cảnh báo SOS"/>
</p>
<p align="center">
  <img src="assets/dashboard_controls.png" width="880" alt="Node-RED Dashboard 2.0 - Cài đặt ngưỡng, Nhật ký và Xuất Excel"/>
</p>

### 5.2. Báo cáo Nhật ký Excel (`.xlsx`) & Cảnh báo Email tự động (Gmail)
Dữ liệu đồng bộ tuyệt đối giữa Dashboard, file Excel `.xlsx` sinh tự động bằng `exceljs` và Email gửi tới `23001637@hus.edu.vn` — kiểm chứng đủ **3 loại cảnh báo**: **SOS khẩn cấp tức thì** (`12:42:08`), **Nhịp tim bất thường `BPM_15S`** (`18:30:04`) và **Môi trường phòng bệnh `ENV_15S`** (`18:41:06`, nóng `25.5°C` & ẩm `100%` kéo dài `16s`):

<p align="center">
  <img src="assets/excel_report.png" width="880" alt="Báo cáo Excel xuất từ Node-RED"/>
</p>

| Cảnh báo khẩn cấp (`SOS` – tức thì) | Cảnh báo nhịp tim (`BPM_15S`) | Cảnh báo môi trường (`ENV_15S`) |
| :---: | :---: | :---: |
| <img src="assets/gmail_alert.jpg" width="240" alt="Email cảnh báo SOS trên Gmail"/> | <img src="assets/gmail_alert_bpm.jpg" width="240" alt="Email cảnh báo nhịp tim BPM_15S trên Gmail"/> | <img src="assets/gmail_alert_env.jpg" width="240" alt="Email cảnh báo môi trường ENV_15S trên Gmail"/> |

### 5.3. Mô phỏng trực tuyến trên Wokwi
Chạy thử ngay trên trình duyệt không cần phần cứng tại: **[https://wokwi.com/projects/484394569874087937](https://wokwi.com/projects/484394569874087937)**

| Mô phỏng đo bình thường (`79 BPM`, `97% SpO2`, sóng PPG & MQTT) | Mô phỏng nhấn giữ nút `BOOT / SOS` (LED đỏ, còi kêu, OLED `!! SOS KHAN !!`) |
| :---: | :---: |
| <img src="assets/wokwi_simulation.png" width="420" alt="Wokwi đo bình thường"/> | <img src="assets/wokwi_sos.png" width="420" alt="Wokwi cảnh báo SOS"/> |

### 5.4. Cấu hình Wi-Fi động không cần nạp lại code (`WiFiManager Captive Portal`)
Khi mang mạch tới môi trường mới (hoặc chạy lệnh `WIFI_PORTAL`), Core 0 tự phát điểm truy cập **`SmartRoom_WiFi_Setup`** (`192.168.4.1`) trong khi Core 1 vẫn đo DHT22 & cập nhật OLED không bị treo:

| Mạch bật AP (`AP:SmartRoom`, `192.168.4.1`, `A-`) | Trang Captive Portal trên điện thoại | Quét & chọn Wi-Fi mới (`Configure WiFi`) |
| :---: | :---: | :---: |
| <img src="assets/wifimanager_oled.jpg" width="320" alt="OLED chế độ AP WiFiManager"/> | <img src="assets/wifimanager_portal.jpg" width="210" alt="Trang chủ WiFiManager trên điện thoại"/> | <img src="assets/wifimanager_scan.jpg" width="210" alt="Quét danh sách Wi-Fi trên điện thoại"/> |

---

## 6. Thiết kế Giao thức MQTT (MQTT Topic Architecture)

- **MQTT Broker:** `broker.hivemq.com`, Port `1883` (TCP).
- **Topic Publish (ESP32 gửi dữ liệu mỗi `1000 ms`):**
  - Topic: `phy3640/tuan23001637/smart_room/telemetry`
  ```json
  {
    "state": "MEASURING",
    "message": "Dang do BPM/SpO2...",
    "bpm": 76,
    "spo2": 98,
    "finger": 1,
    "temp": 28.5,
    "hum": 65.0,
    "bpm_abnormal": 0,
    "spo2_abnormal": 0,
    "env_abnormal": 0,
    "alarm": 0,
    "alarm_reason": "NONE",
    "sos": 0,
    "snoozed": 0,
    "max_ok": 1,
    "dht_ok": 1,
    "bpm_low": 50,
    "bpm_high": 100,
    "spo2_low": 94,
    "temp_low": 18.0,
    "temp_high": 32.0,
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
    "spo2_low": 94,
    "temp_low": 18.0,
    "temp_high": 32.0,
    "hum_high": 80.0
  }
  ```
  Các `action` khác (kèm `token`): `"SNOOZE"` (tắt còi 120s), `"CLEAR_SOS"` (tắt SOS).
- **Topic Trạng thái kết nối (Last Will & Testament, retained):**
  - Topic: `phy3640/tuan23001637/smart_room/status` (`online` / `offline`).

---

## 7. Cấu trúc Mã nguồn (Modular Architecture) & Hướng dẫn Chạy thử

```text
├── platformio.ini              # 2 môi trường: esp32dev (mạch thật + WiFiManager) & wokwi (SIMULATION_MODE=1)
├── include/
│   ├── config.h                # Cấu hình WiFiManager, MQTT, GPIO, MAX30102 (BPM+SpO2), ngưỡng
│   └── secrets.example.h       # Mẫu file thông tin Wi-Fi (sao chép thành include/secrets.h)
├── src/
│   ├── app_state.h/.cpp        # Kiểu dữ liệu, biến trạng thái dùng chung & đồng bộ Snapshot 2 core
│   ├── storage_nvs.h/.cpp      # Lưu và nạp 6 ngưỡng cảnh báo trong bộ nhớ Flash NVS
│   ├── sensors.h/.cpp          # Đọc MAX30102 (BPM + SpO2 25Hz + sóng PPG), DHT22 & giả lập Wokwi
│   ├── alarm_manager.h/.cpp    # Cảnh báo tầng 1 tại chỗ (debounce 2s, còi/LED) & nút BOOT (Snooze/SOS)
│   ├── oled_ui.h/.cpp          # Giao diện OLED SSD1306 & vẽ đồ thị sóng mạch PPG thời gian thực
│   ├── network_mqtt.h/.cpp     # WiFiManager, MQTT 1Hz + LWT & tác vụ mạng trên Core 0
│   ├── serial_cli.h/.cpp       # Lệnh Serial Debug, hiệu chuẩn LED IR & chỉnh ngưỡng nhanh
│   └── main.cpp                # Điểm khởi chạy hệ thống (setup & loop trên Core 1)
├── nodered/flows.json          # Node-RED Dashboard 2.0: 4 Gauge, 2 Chart, Heat Index, Phiên đo, Lọc 15s, Xuất Excel (.xlsx)
├── assets/                     # Sơ đồ đấu dây SVG, ảnh mạch thật, ảnh OLED, Wokwi, Dashboard, Excel & Gmail
├── images/                     # Hình ảnh linh kiện phần cứng rời
├── diagram.json & wokwi.toml   # Cấu hình mô phỏng Wokwi (bản chỉnh tọa độ gọn đẹp)
├── tools/make_wokwi_sketch.py  # Script gộp tự động các module trong include/ + src/ thành wokwi/sketch.ino
└── wokwi/                      # Gói chạy trực tiếp trên Wokwi Web
```

### 7.1. Nạp firmware cho ESP32 CP2102 & Cài Wi-Fi bằng điện thoại (`WiFiManager`)
1. Sao chép `include/secrets.example.h` → `include/secrets.h` (hoặc bỏ qua và cài Wi-Fi trực tiếp bằng điện thoại).
2. Build & Upload (hoặc bấm `Ctrl + Shift + B` trong VS Code với [.vscode/tasks.json](.vscode/tasks.json)):
   ```bash
   python -m platformio run -e esp32dev -t upload
   python -m platformio device monitor -b 115200
   ```
3. **Đổi Wi-Fi khi mang lên lớp bảo vệ (không cần nạp lại code):**
   - Nếu sau **12 giây** ESP32 không thấy Wi-Fi cũ (hoặc bạn gõ `WIFI_PORTAL` / `WIFI_RESET` trên Serial), màn hình OLED hiện **`AP:SmartRoom`** (`192.168.4.1`).
   - Dùng điện thoại kết nối Wi-Fi **`SmartRoom_WiFi_Setup`** (mật khẩu **`12345678`**), trang cấu hình tự hiện ra → chọn Wi-Fi trường / 4G Hotspot (2.4 GHz) → bấm **Save**.
4. Các lệnh Serial hữu ích: `+` / `-` (chỉnh LED IR/Red), `LIMIT <bL> <bH> <o2L> <tL> <tH> <hH>`, `RESET_LIMIT`, `WIFI_PORTAL`, `WIFI_RESET`, `SOS`, `SNOOZE`.

### 7.2. Chạy Node-RED Dashboard 2.0 & Xuất báo cáo Excel (`.xlsx`)
1. Cài các gói cần thiết trong thư mục `~/.node-red`:
   ```bash
   npm install @flowfuse/node-red-dashboard node-red-node-email exceljs
   ```
   *(Đảm bảo `functionExternalModules: true` được bật trong `~/.node-red/settings.js` — mặc định của Node-RED đã bật sẵn).*
2. Import [`nodered/flows.json`](nodered/flows.json) → bấm **Deploy** → mở **`http://localhost:1880/dashboard/smart-room`**.
   - Đầu ra thứ 4 của node lọc 15s gắn sẵn Debug `Email Alert` để kiểm tra nhanh nội dung email; để gửi Gmail thật chỉ cần nối node `e-mail` (`smtp.gmail.com:465`, SSL/TLS + App Password) vào đầu ra thứ 4.
3. **Xuất báo cáo Excel (`.xlsx`):** Bấm nút xanh **`📊 Xuất Excel (.xlsx)`** trên Dashboard (`GET /smart-room/export-xlsx`) để tải về file **`Bao_cao_Nhat_ky_Canh_bao.xlsx`**.

### 7.3. Mô phỏng trực tuyến trên Wokwi (không cần mạch thật)
- **Mở chạy thử ngay (1-click):** **[https://wokwi.com/projects/484394569874087937](https://wokwi.com/projects/484394569874087937)**
- Hoặc copy 3 file trong [`wokwi/`](wokwi/) (`sketch.ino`, `diagram.json`, `libraries.txt`) lên [wokwi.com/projects/new/esp32](https://wokwi.com/projects/new/esp32) rồi bấm **Play ▶**.
- *Lưu ý mô phỏng:* Vì Wokwi chưa có cảm biến quang học MAX30102, chế độ `SIMULATION_MODE = 1` dùng chiết áp trên `GPIO 34` để giả lập nhịp tim `0–160 BPM`, $\text{SpO}_2$ và sóng mạch PPG trên OLED (có thể xoay chiết áp hoặc gõ `SIM 135`, `SIM_SPO2 91` trên Serial để kiểm thử bộ lọc 15s với Node-RED).

---

## 8. Video Demo & Kết quả kiểm thử thực tế (Test Cases & Verification)

- **Video Demo sản phẩm thực tế (1080p – `04:06`):** **[Xem trực tuyến trên Google Drive](https://drive.google.com/file/d/1TrFM9FUIi_7HqNiR2KW92rF2nLAZ1C8B/view?usp=sharing)**
  - `00:00` Giới thiệu đề tài · `00:06` Phần cứng & MQTT · `00:20` Đo BPM/SpO2, sóng PPG & tổng kết phiên đo · `00:53` Cảnh báo `SPO2_15S` · `01:18` DHT22 `ENV_15S` & đổi ngưỡng từ xa · `01:57` Chống báo động giả (`< 12s`), `BPM_15S` & nút cứng `SOS` · `03:00` Excel `.xlsx`, Gmail, Wokwi & LWT `OFFLINE` · `04:00` `WiFiManager` & tổng kết.

| Mã TC | Kịch bản kiểm thử | Điều kiện / Thao tác | Kết quả thực tế quan sát được | Mốc video | Đánh giá |
| :---: | :--- | :--- | :--- | :---: | :---: |
| `TC-01` | Khởi động mạch & kết nối MQTT + LWT | Cấp nguồn Micro-USB 5V cho mạch hàn thực tế | OLED hiện **`WM`**, Node-RED Dashboard tự chuyển **`● ONLINE`**, nhận gói JSON 1 Hz ổn định | `00:06` | Đạt ✅ |
| `TC-02` | Đo sinh tồn BPM, SpO2 & sóng PPG trên OLED | Đặt ngón tay lên module GY-MAX30102 | OLED hiển thị **`73–86 BPM`**, **`SpO2 98–99%`**, sóng mạch PPG chạy mượt thời gian thực | `00:20` | Đạt ✅ |
| `TC-03` | Tổng kết phiên đo tự động (Session Summary) | Giữ ngón tay đo ≥ 5s rồi nhấc tay ra | Dashboard tự chốt thẻ kết quả (**`TB 85 BPM · Min–Max 69–99 · SpO2 99% · Ổn định`**) | `00:46` | Đạt ✅ |
| `TC-04` | Đo môi trường DHT22 & tính Heat Index (NOAA) | Hà hơi vào DHT22 (ẩm `100%`) & test Wokwi (`28.5°C / 65%`) | Heat Index tính chính xác **`26.5°C`** (mạch thật) & **`30.9°C – Cẩn trọng`** (Wokwi) | `01:18` / `03:35` | Đạt ✅ |
| `TC-05` | Cảnh báo tầng 1 tại chỗ trên ESP32 (Debounce 2s) | Chỉ số BPM, SpO2 hoặc độ ẩm vượt ngưỡng > 2s | OLED đổi **`ALARM: SPO2_LOW / HUM_HIGH / BPM_LOW`**, LED đỏ (`GPIO 26`) & còi (`GPIO 27`) kích hoạt | `00:53` / `01:22` | Đạt ✅ |
| `TC-06` | Lọc chống báo động giả (`< 12s` / `< 15s`) | Nhấc tay trở lại an toàn trước khi hết thời gian lọc | Hiện dòng xanh **`Đã lọc bỏ nhiễu BPM tức thời`**, **không gửi Gmail giả** | `01:57` | Đạt ✅ |
| `TC-07` | Xác nhận cảnh báo thật & gửi Gmail (3 loại) | Duy trì bất thường liên tục đủ thời gian lọc (`SPO2_15S`, `ENV_15S`, `BPM_15S`) | Thanh tiến độ đạt `100%`, bật popup đỏ, gửi Gmail tới `23001637@hus.edu.vn` & lưu nhật ký | `01:02` / `02:25` | Đạt ✅ |
| `TC-08` | Nút `BOOT` đa năng (SOS khẩn cấp & Snooze 120s) | Nhấn giữ nút `BOOT` ≥ 2s trên mạch; nhấn ngắn để Snooze | OLED hiện **`!! SOS KHAN !!`**, còi kêu, Dashboard đỏ `100%` & gửi Gmail tức thì (`16:39:11`) | `02:40` | Đạt ✅ |
| `TC-09` | Cài đặt ngưỡng từ xa (`SET_LIMIT`) & lưu Flash NVS | Nhập 6 ngưỡng mới + Token `tuan23001637` trên Dashboard | ESP32 cập nhật tức thì (`BPM 90–100 · SpO2 ≥ 91% · T 19–25°C · H ≤ 81% · Lọc ≥ 12s`) & lưu NVS | `01:38` | Đạt ✅ |
| `TC-10` | Xuất báo cáo Excel (`.xlsx`) bằng `exceljs` | Bấm nút **`📊 Xuất Excel (.xlsx)`** trên Dashboard | Tải `Bao_cao_Nhat_ky_Canh_bao.xlsx` đủ 12 cột sạch đẹp (`9 sự kiện` + dòng trung bình, không `####`) | `03:00` | Đạt ✅ |
| `TC-11` | Mô phỏng Wokwi, MQTT LWT & WiFiManager | Chạy Wokwi đồng bộ Dashboard → Stop test LWT; bật `AP:SmartRoom` | Wokwi đồng bộ `80 BPM / 97%`; ngắt thiết bị báo **`● OFFLINE`**; điện thoại đổi Wi-Fi qua `192.168.4.1` | `03:25` / `04:00` | Đạt ✅ |

---

## 9. Bảng Thông số Kỹ thuật Thực tế (Technical Specifications)

| Thông số | Giá trị thực tế đạt được | Ghi chú kỹ thuật |
| :--- | :--- | :--- |
| **Vi điều khiển & Xung nhịp** | ESP32 Dual-Core 240 MHz | Core 1: Cảm biến/OLED/Cảnh báo · Core 0: WiFiManager/MQTT |
| **Mức chiếm dụng RAM (`esp32dev`)** | `15.0%` (`49,048 B` / `327,680 B`) | Dư dả bộ nhớ cho FreeRTOS task mạng `10 KB` stack |
| **Mức chiếm dụng Flash (`esp32dev`)** | `73.3%` (`960,825 B` / `1,310,720 B`) | Gồm `WiFiManager`, `MAX30105 + Maxim SpO2`, `SSD1306`, `ArduinoJson` |
| **Bus I2C dùng chung (OLED + MAX30102)** | `100 kHz` (`GPIO 21 / 22`) | Ổn định trên mạch hàn, không xung đột địa chỉ (`0x3C` & `0x57`) |
| **Tần số lấy mẫu MAX30102** | `50 SPS` (200 Hz, avg 4) → `25 Hz` SpO2 | `ADC Range 4096`, `LED IR 0x24 (~7.2 mA)`, `LED Red 0x16 (~4.4 mA)` |
| **Tốc độ vẽ sóng PPG trên OLED** | `~3 FPS` (`350 ms` / khung, 128 điểm) | Mượt mắt mà không chiếm nghẽn FIFO của MAX30102 |
| **Chu kỳ cảm biến DHT22 & Telemetry** | DHT22 `3 s` · MQTT JSON `1 Hz` | Tách JSON payload 22 trường (`< 576 B`), kèm LWT `online`/`offline` |
| **Cơ chế chống báo động giả** | Edge `2 s` · Cloud `≥ 15 s` · Cooldown `300 s` | SOS khẩn cấp bỏ qua độ trễ `15 s`; Snooze còi `120 s` |
| **Nguồn điện hoạt động** | `5V DC` (Micro-USB) / `3.3V` mạch cảm biến | Tương thích nguồn máy tính, adapter 5V hoặc sạc dự phòng di động |

---

## 10. Khả năng Ứng dụng, Lộ trình Phát triển & Tài liệu Tham khảo

### 10.1. Khả năng ứng dụng thực tế
- **Theo dõi người cao tuổi / bệnh nhân tim mạch tại nhà:** Người thân đi làm vẫn nhận được cảnh báo Gmail kèm báo cáo Excel `.xlsx` tổng hợp các đợt bất thường để mang đi tái khám bác sĩ.
- **Giám sát phòng bệnh / phòng ngủ thông minh:** Cảnh báo sớm tình trạng phòng quá lạnh ($< 18^\circ\text{C}$) hoặc nóng ẩm gây sốc nhiệt theo chuẩn NOAA Heat Index.

### 10.2. Lộ trình phát triển tương lai
- [ ] **Nâng cấp bảo mật MQTT over TLS (Port 8883):** Chuyển sang Broker riêng (EMQX Cloud / HiveMQ Cloud) có xác thực tài khoản và chứng chỉ Root CA để mã hóa dữ liệu y tế đầu-cuối.
- [ ] **Bổ sung Cập nhật Firmware từ xa (HTTPS FOTA + SHA-256 Rollback)** và **Hardware Watchdog** cho triển khai dài hạn.
- [ ] **Chế độ Local Web Monitor:** Trang web cục bộ tích hợp ngay trên ESP32 giúp xem chỉ số trực tiếp qua Wi-Fi LAN khi mất Internet.
- [ ] **Hoàn thiện vỏ hộp in 3D & nguồn pin sạc Li-ion 18650** (có mạch bảo vệ sạc/xả) để đeo tay hoặc đặt cạnh giường bệnh độc lập hoàn toàn.

### 10.3. Tài liệu tham khảo (References)
1. Maxim Integrated (Analog Devices), *MAX30102 High-Sensitivity Pulse Oximeter and Heart-Rate Sensor Datasheet & MAXREFDES117# SpO2 Algorithm*.
2. NOAA National Weather Service, *The Heat Index Equation (Rothfusz Regression)*.
3. Aosong Electronics, *AM2302 / DHT22 Digital Relative Humidity & Temperature Sensor Datasheet*.
4. Solomon Systech, *SSD1306 128×64 Dot Matrix OLED/PLED Segment/Common Driver Datasheet*.
5. [PlatformIO Documentation – Espressif 32 Platform](https://docs.platformio.org/en/latest/platforms/espressif32.html).
6. [FlowFuse Node-RED Dashboard 2.0 Documentation](https://dashboard.flowfuse.com/).
