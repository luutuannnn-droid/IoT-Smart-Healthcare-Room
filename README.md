# Hệ thống IoT giám sát chỉ số sinh tồn và môi trường phòng bệnh thời gian thực

[![Phần cứng: ESP32 Dual-Core](https://img.shields.io/badge/ESP32-CP2102%20Dual--Core-red.svg)](https://www.espressif.com/)
[![Framework: PlatformIO](https://img.shields.io/badge/Framework-PlatformIO%20%2F%20FreeRTOS-orange.svg)](https://platformio.org/)
[![Dashboard: Node-RED 2.0](https://img.shields.io/badge/Dashboard-Node--RED%202.0-0284c7.svg)](https://dashboard.flowfuse.com/)
[![Mô phỏng: Wokwi](https://img.shields.io/badge/M%C3%B4%20ph%E1%BB%8Fng-Wokwi-6366f1.svg)](https://wokwi.com/projects/484394569874087937)
[![Video Demo: Full HD](https://img.shields.io/badge/Video%20Demo-Full%20HD%20(04%3A06)-dc2626.svg)](https://drive.google.com/file/d/1TrFM9FUIi_7HqNiR2KW92rF2nLAZ1C8B/view?usp=sharing)

**Học phần:** PHY3640 - IoT Apps Dev (Phát triển ứng dụng IoT)  
**Đơn vị:** Khoa Vật lý – Trường Đại học Khoa học Tự nhiên - ĐHQGHN  
**Giảng viên hướng dẫn:** TS. Nguyễn Anh Tuấn  
**Sinh viên thực hiện:** Lưu Minh Tuân (MSV: 23001637)  
**Mã nguồn:** [github.com/luutuannnn-droid/IoT-Smart-Healthcare-Room](https://github.com/luutuannnn-droid/IoT-Smart-Healthcare-Room)  
**Mô phỏng trực tuyến (Wokwi):** [wokwi.com/projects/484394569874087937](https://wokwi.com/projects/484394569874087937)  
**Video thực nghiệm (1080p, 04:06):** [Xem trực tuyến trên Google Drive](https://drive.google.com/file/d/1TrFM9FUIi_7HqNiR2KW92rF2nLAZ1C8B/view?usp=sharing)

---

## Tóm tắt

Báo cáo này trình bày việc thiết kế, chế tạo và đánh giá một hệ thống IoT giám sát đồng thời các chỉ số sinh tồn (nhịp tim BPM, độ bão hòa oxy trong máu $\text{SpO}_2$) và điều kiện vi khí hậu phòng bệnh (nhiệt độ, độ ẩm tương đối, chỉ số cảm giác nhiệt Heat Index) theo thời gian thực. Khối thu thập biên được xây dựng trên vi điều khiển lõi kép ESP32 CP2102 chạy FreeRTOS, tích hợp cảm biến quang thể tích hai bước sóng MAX30102, cảm biến nhiệt ẩm DHT22, màn hình OLED SSD1306 hiển thị trực tiếp dạng sóng mạch PPG và cơ chế cấu hình mạng không dây động qua `WiFiManager`. Để hạn chế cảnh báo giả do nhiễu cử động ngón tay (*motion artifact*), hệ thống áp dụng kiến trúc lọc hai tầng: trễ xác nhận $2\text{ s}$ tại vi điều khiển biên và bộ lọc duy trì liên tục tối thiểu $15\text{ s}$ trên máy chủ Node-RED trước khi gửi thông báo qua Gmail và lưu nhật ký xuất báo cáo định dạng Excel (`.xlsx`). Kết quả thử nghiệm trên mạch hàn hoàn thiện và mô phỏng Wokwi cho thấy thiết bị vận hành ổn định (chiếm dụng `15.0%` RAM và `73.3%` Flash), đồng bộ dữ liệu chu kỳ $1\text{ Hz}$, lọc được các nhiễu thoáng qua dưới ngưỡng thời gian và kích hoạt tức thì tín hiệu cấp cứu `SOS` khi có thao tác vật lý từ nút `BOOT`.

---

## 1. Đặt vấn đề và cơ sở vật lý – y sinh

### 1.1. Bối cảnh và yêu cầu kỹ thuật
Trong chăm sóc người cao tuổi và bệnh nhân mắc bệnh lý tim mạch hoặc hô hấp tại nhà, việc theo dõi thường gặp hai hạn chế phổ biến. Thứ nhất, các thiết bị đo nhịp tim, $\text{SpO}_2$ và nhiệt ẩm kế thường tách rời, không có cơ chế cảnh báo từ xa cũng như không đánh giá tác động đồng thời của nhiệt độ và độ ẩm lên tải tim mạch. Thực tế, môi trường quá lạnh ($< 18^\circ\text{C}$) làm tăng nguy cơ co mạch ngoại vi và tăng huyết áp, trong khi môi trường nóng ẩm làm giảm khả năng tỏa nhiệt qua bay hơi mồ hôi (ví dụ tại $31^\circ\text{C}$ và độ ẩm $85\%$, nhiệt độ cảm nhận tương đương lên tới khoảng $42.7^\circ\text{C}$). Thứ hai, cảm biến quang thể tích (PPG) rất nhạy với sự dịch chuyển nhỏ của ngón tay; nếu kích hoạt cảnh báo ngay khi xuất hiện đột biến trong $1\text{–}3\text{ s}$, hệ thống sẽ liên tục phát sinh cảnh báo giả.

### 1.2. Nguyên lý vật lý và thuật toán xử lý tín hiệu

**Đo quang thể tích hai bước sóng (MAX30102):**  
Cảm biến sử dụng hai đi-ốt phát quang ở bước sóng đỏ ($\lambda_{\text{Red}} = 660\text{ nm}$) và hồng ngoại gần ($\lambda_{\text{IR}} = 880\text{ nm}$). Theo định luật Beer–Lambert, độ hấp thụ ánh sáng qua mô mao mạch gồm thành phần nền tĩnh ($\text{DC}$, do mô, xương và máu tĩnh mạch) và thành phần biến thiên theo nhịp đập động mạch ($\text{AC}$). Do Oxyhemoglobin ($\text{HbO}_2$) hấp thụ mạnh hơn ở vùng hồng ngoại còn Deoxyhemoglobin ($\text{Hb}$) hấp thụ mạnh hơn ở vùng ánh sáng đỏ, độ bão hòa oxy $\text{SpO}_2$ được ước lượng từ tỷ số hấp thụ chuẩn hóa:

$$R = \frac{\text{AC}_{\text{Red}} / \text{DC}_{\text{Red}}}{\text{AC}_{\text{IR}} / \text{DC}_{\text{IR}}}$$

Trong firmware, MAX30102 được cấu hình lấy mẫu nội ở $200\text{ Hz}$ với trung bình phần cứng $4$ mẫu, cho tốc độ đầu ra thực $50\text{ SPS}$ (`ADC Range = 4096`, dòng LED IR `0x24` $\approx 7.2\text{ mA}$, dòng LED đỏ `0x16` $\approx 4.4\text{ mA}$):
- **Ước lượng nhịp tim (BPM):** Đọc liên tục bộ đệm FIFO có bù độ trễ mẫu theo chu kỳ `SAMPLE_PERIOD_MS = 20 ms`, phát hiện đỉnh mạch bằng `checkForBeat()` và áp dụng trung bình cắt ngoại lai (*Trimmed Mean*) trên cửa sổ 5 nhịp. Khi xuất hiện rung tay nhẹ làm gián đoạn phát hiện đỉnh tức thời, hệ thống sử dụng giá trị nhịp tim từ thuật toán Maxim (`calcHr`) làm nguồn dự phòng.
- **Ước lượng $\text{SpO}_2$ (%):** Luồng dữ liệu $50\text{ Hz}$ được giảm mẫu hệ số $2$ về đúng $25\text{ Hz}$ (`FreqS = 25`), đưa vào cửa sổ trượt `BUFFER_SIZE = 100` mẫu (dịch chuyển 25 mẫu mỗi giây) theo thuật toán `spo2_algorithm.h` của Maxim Integrated, kết hợp làm mượt EMA theo thời gian.
- **Tái tạo dạng sóng PPG trên OLED:** Thành phần nền DC được tách bằng bộ lọc thông cao trung bình động hàm mũ ($\alpha = 0.08$):

  $$\text{DC}[n] = 0.92 \cdot \text{DC}[n-1] + 0.08 \cdot x[n], \qquad \text{AC}[n] = x[n] - \text{DC}[n]$$

  Chuỗi 128 mẫu $\text{AC}$ gần nhất (~5.1 giây) được tự động co giãn biên độ (*auto-scale*) và vẽ trực tiếp ở nửa dưới màn hình OLED SSD1306 với tốc độ làm tươi khoảng $3\text{ FPS}$ (`350 ms`/khung) nhằm tránh chiếm dụng băng thông bus I2C $100\text{ kHz}$.

**Chỉ số cảm giác nhiệt (Heat Index – phương trình hồi quy Rothfusz của NOAA):**  
Dữ liệu nhiệt độ $T$ ($^\circ\text{C}$) và độ ẩm tương đối $RH$ ($\%$) từ DHT22 được chuyển đổi sang độ Fahrenheit ($T_F$) trên Node-RED. Khi nhiệt độ cảm nhận ước tính ban đầu vượt $80^\circ\text{F}$, hệ thống áp dụng phương trình hồi quy đầy đủ của Cục Khí quyển và Đại dương Hoa Kỳ (NOAA) kèm hiệu chỉnh biên độ ẩm thấp ($RH < 13\%$) và ẩm cao ($RH > 85\%$), sau đó quy đổi ngược về $^\circ\text{C}$ để phân loại mức nguy cơ nhiệt.

**Cơ chế lọc cảnh báo hai tầng:**
- *Tầng 1 (Biên – ESP32):* Trạng thái vượt ngưỡng phải duy trì liên tục ít nhất $2\text{ s}$ mới kích hoạt còi và LED tại chỗ, đồng thời tách biến trạng thái cảnh báo `alarm` khỏi xung nháy `300 ms` để gói tin MQTT gửi lên máy chủ không bị dao động.
- *Tầng 2 (Máy chủ – Node-RED):* Bất thường về BPM, $\text{SpO}_2$ hoặc môi trường phải kéo dài liên tục tối thiểu $15\text{ s}$ (có thể điều chỉnh từ $5\text{–}120\text{ s}$) mới xác nhận cảnh báo, gửi email qua Gmail và ghi một dòng vào tệp nhật ký; thời gian nghỉ giữa hai lần gửi cùng loại là $300\text{ s}$. Riêng tín hiệu khẩn cấp `SOS` từ nút nhấn vật lý bỏ qua độ trễ $15\text{ s}$ để phát cảnh báo ngay lập tức.

---

## 2. Ngưỡng tham chiếu sinh lý và hướng dẫn sử dụng thực tế

Phần này cung cấp các khoảng giá trị sinh lý – môi trường chuẩn để người dùng khi tải mã nguồn về có thể cài đặt ngưỡng phù hợp với từng đối tượng theo dõi và thao tác đo đúng kỹ thuật.

### 2.1. Khoảng giá trị sinh lý tham chiếu (theo AHA, WHO và NOAA)

| Chỉ số | Đối tượng / Phân loại | Khoảng tham chiếu | Ngưỡng mặc định trong hệ thống | Khuyến nghị điều chỉnh khi sử dụng |
| :--- | :--- | :--- | :--- | :--- |
| **Nhịp tim lúc nghỉ (BPM)** | Người trưởng thành khỏe mạnh | `60 – 100 BPM` (trung bình phổ biến `65 – 85 BPM`) | `50 – 100 BPM` | Giữ mặc định cho người lớn bình thường để tránh báo giả lúc nghỉ sâu hoặc vừa vận động nhẹ. |
| | Người tập thể thao thường xuyên | `40 – 60 BPM` (nhịp chậm sinh lý) | Hạ ngưỡng dưới về `40 – 45 BPM` | Tránh cảnh báo `BPM_LOW` không cần thiết ở người có nhịp tim nghỉ thấp. |
| | Người cao tuổi / bệnh nhân tim mạch | Thường duy trì `55 – 95 BPM` | Có thể siết ngưỡng theo chỉ định bác sĩ | Bất thường kéo dài (`< 50 BPM` kèm chóng mặt hoặc `> 100 BPM` khi nghỉ yên) cần được kiểm tra y tế. |
| **Oxy bão hòa ($\text{SpO}_2$)** | Người khỏe mạnh bình thường | `95% – 100%` | Tối thiểu `≥ 94%` | Ngưỡng `< 94%` là mức cảnh báo sớm tình trạng giảm thông khí/thiếu oxy nhẹ. |
| | Giảm oxy máu rõ rệt (*Hypoxemia*) | `< 90%` | Cảnh báo `SPO2_LOW` / `SPO2_15S` | Với bệnh nhân phổi tắc nghẽn mạn tính (COPD), ngưỡng mục tiêu thường là `88% – 92%` (chỉnh trực tiếp trên Dashboard). |
| **Nhiệt độ phòng ($^\circ\text{C}$)** | Phòng ngủ / phòng bệnh tiêu chuẩn (WHO) | `18°C – 26°C` | `18.0°C – 32.0°C` | `< 18°C` tăng nguy cơ co mạch ở người lớn tuổi; có thể hạ ngưỡng trên xuống `28 – 30°C` cho phòng dùng điều hòa. |
| **Độ ẩm tương đối ($\%$)** | Mức dễ chịu cho hô hấp | `40% – 65%` | Tối đa `≤ 80%` | Độ ẩm `> 80%` dễ gây bí khí, nấm mốc và làm tăng mạnh chỉ số Heat Index. |
| **Chỉ số Heat Index (NOAA)** | Thoải mái / Cẩn trọng / Cảnh báo cao / Nguy hiểm | `< 27°C` / `27–32°C` / `32–39°C` / `≥ 39°C` | Tự động tính trên Node-RED | Khi Heat Index `≥ 32°C`, nên tăng thông gió hoặc bật làm mát dù nhiệt độ không khí đo được chưa quá cao. |

### 2.2. Thao tác đo đúng kỹ thuật để hạn chế nhiễu PPG
1. Đặt phần đệm thịt đầu ngón trỏ (hoặc ngón giữa) nhẹ nhàng che kín cửa sổ quang học của cảm biến MAX30102. Không ấn quá mạnh vì lực ép làm xẹp mao mạch đầu ngón tay, khiến thành phần xung $\text{AC}$ bị triệt tiêu và cảm biến báo tín hiệu yếu.
2. Giữ yên bàn tay trên mặt phẳng tối thiểu $10\text{–}15\text{ s}$ để hệ thống đi qua giai đoạn ổn định (`SETTLING` $\to$ `MEASURING`) và hoàn tất cửa sổ tính $\text{SpO}_2$ (`100` mẫu ở $25\text{ Hz}$).
3. Tránh để ánh sáng đèn công suất lớn hoặc ánh nắng chiếu trực tiếp vào khe hở giữa ngón tay và cảm biến. Nếu tay quá lạnh (tưới máu ngoại vi kém), có thể xoa ấm nhẹ bàn tay trước khi đo.
4. Khi đo xong và nhấc ngón tay ra, hệ thống tự động kết thúc phiên đo sau $1\text{ s}$ và tổng hợp kết quả (`TB BPM`, `Min–Max`, `TB SpO2`) trên Dashboard.

> **Lưu ý khoa học:** Thiết bị được xây dựng phục vụ nghiên cứu học thuật và hỗ trợ theo dõi tham khảo tại nhà; kết quả đo không thay thế thiết bị chẩn đoán y khoa chuyên dụng đã được kiểm định lâm sàng.

---

## 3. Kiến trúc hệ thống và thiết kế phần cứng

### 3.1. Sơ đồ khối tổng thể và máy trạng thái

```mermaid
graph TB
    subgraph "Khối cảm biến và tương tác"
        MAX[Cảm biến MAX30102<br/>PPG Red + IR: BPM & SpO2]
        DHT[Cảm biến DHT22<br/>1-Wire: Nhiệt độ & Độ ẩm]
        BTN[Nút BOOT GPIO0<br/>Snooze 120s / SOS khẩn cấp]
    end

    subgraph "Khối xử lý biên (ESP32 CP2102 Dual-Core)"
        C1[Core 1: Vòng lặp thời gian thực<br/>Trimmed Mean BPM + Maxim SpO2 25Hz<br/>Sóng PPG + Debounce 2s + NVS Flash]
        C0[Core 0: Tác vụ mạng<br/>WiFiManager Captive Portal<br/>MQTT 1Hz + LWT]
        C1 <-->|portMUX Snapshot| C0
    end

    subgraph "Khối hiển thị và cảnh báo tại chỗ"
        OLED[OLED SSD1306 0.96 inch<br/>BPM, SpO2, Sóng PPG, W/M/A]
        ALARM[Active Buzzer & LED đỏ<br/>Cảnh báo tầng 1 / Snooze]
    end

    subgraph "Tầng máy chủ IoT và ứng dụng (Node-RED)"
        BROKER((MQTT Broker<br/>broker.hivemq.com))
        NR[Node-RED Server<br/>Lọc >= 15s + Heat Index NOAA<br/>Tổng kết phiên đo + ExcelJS]
        DASH[Node-RED Dashboard 2.0<br/>4 Gauge, 2 Chart, Xuất .xlsx, SET_LIMIT]
        NOTIFY[Cảnh báo từ xa<br/>Email Gmail]
    end

    MAX -->|I2C 100kHz| C1
    DHT -->|GPIO32| C1
    BTN -->|GPIO0| C1
    C1 -->|I2C 0x3C| OLED
    C1 -->|GPIO26 / GPIO27| ALARM

    C0 <==>|"Wi-Fi / MQTT JSON (1Hz)"| BROKER
    BROKER <==>|"Pub / Sub + LWT"| NR
    NR -->|WebSocket + HTTP XLSX| DASH
    NR -->|"Alert >= 15s / SOS"| NOTIFY
```

```mermaid
stateDiagram-v2
    state "Tầng 1: Firmware ESP32 (Đo BPM, SpO2 & sóng PPG)" as ESP {
        [*] --> IDLE
        IDLE --> SETTLING: IR > 30000 (Đặt ngón tay)
        SETTLING --> MEASURING: Sau 1s ổn định & phát hiện nhịp
        MEASURING --> SETTLING: > 10s không có nhịp (Tín hiệu yếu)
        SETTLING --> IDLE: > 1s mất tín hiệu (Nhấc tay)
        MEASURING --> IDLE: > 1s mất tín hiệu (Nhấc tay -> Chốt phiên đo)
    }

    state "Tầng 2: Node-RED (Lọc cảnh báo >= 15s)" as NR {
        [*] --> NORMAL
        NORMAL --> FILTERING_15S: BPM, SpO2 hoặc môi trường vượt ngưỡng
        FILTERING_15S --> NORMAL: Về vùng an toàn < 15s (Loại bỏ nhiễu)
        FILTERING_15S --> CONFIRMED_ALERT: Duy trì liên tục >= 15s -> Gửi Gmail & Lưu nhật ký
        NORMAL --> CONFIRMED_ALERT: Nhận SOS khẩn cấp -> Cảnh báo tức thì
        CONFIRMED_ALERT --> NORMAL: Trở về an toàn / Reset
    }
```

### 3.2. Danh mục linh kiện và sơ đồ phân bổ chân GPIO

| Thành phần | Linh kiện sử dụng | Chân kết nối ESP32 CP2102 | Chức năng |
| :--- | :--- | :--- | :--- |
| Vi điều khiển | ESP32 DevKit CP2102 (Dual-Core 240 MHz, 4 MB Flash) | — | Điều khiển trung tâm: Core 1 xử lý cảm biến, Core 0 xử lý Wi-Fi/MQTT |
| Cảm biến sinh tồn | Module GY-MAX30102 (Red + IR) | `GPIO 21` (SDA), `GPIO 22` (SCL), `3V3`, `GND` | Thu tín hiệu PPG 2 bước sóng (địa chỉ I2C `0x57`) |
| Cảm biến môi trường | Module DHT22 | `GPIO 32` (DATA), `3V3`, `GND` | Đo nhiệt độ ($^\circ\text{C}$) và độ ẩm ($\%$) chu kỳ $3\text{ s}$ |
| Màn hình hiển thị | OLED SSD1306 0.96 inch (128×64) | `GPIO 21` (SDA), `GPIO 22` (SCL), `3V3`, `GND` | Dùng chung bus I2C $100\text{ kHz}$ (`0x3C`), hiển thị thông số và sóng PPG |
| Cảnh báo âm thanh | Active Buzzer | `GPIO 27`, `GND` | Phát còi ngắt quãng `300 ms` khi cảnh báo tầng 1 kích hoạt |
| Cảnh báo ánh sáng | LED đỏ + điện trở `220 Ω` | `GPIO 26`, `GND` | Nháy cảnh báo trực quan kể cả khi còi đang ở chế độ Snooze |
| Nút nhấn vật lý | Nút `BOOT` tích hợp trên mạch | `GPIO 0` (`INPUT_PULLUP`) | Nhấn ngắn: Snooze còi $120\text{ s}$; nhấn giữ $\ge 2\text{ s}$: kích hoạt `SOS` |
| Gia công & cấp nguồn | Bo mạch đục lỗ (Perfboard), thanh cắm Header, cáp Micro-USB 5V | Cổng Micro-USB | Hàn cố định chống lỏng dây bus I2C, cấp nguồn 5V và giao tiếp Serial |

### 3.3. Sơ đồ đấu dây và phần cứng hoàn thiện thực tế

![Sơ đồ đấu dây hệ thống](assets/wiring_diagram.svg)

| Mặt trên tổng thể (Perfboard hàn cố định) | Mặt sau đi dây hàn |
| :---: | :---: |
| <img src="assets/hardware_top.jpg" width="380" alt="Mặt trên mạch hoàn thiện"/> | <img src="assets/hardware_back.jpg" width="380" alt="Mặt sau đi dây hàn"/> |
| **Góc nhìn màn hình OLED 0.96 inch và MAX30102** | **Góc nhìn cảm biến DHT22, Buzzer và LED cảnh báo** |
| <img src="assets/hardware_side_oled.jpg" width="380" alt="Góc cạnh OLED và MAX30102"/> | <img src="assets/hardware_side_env.jpg" width="380" alt="Góc cạnh DHT22, còi và LED"/> |

### 3.4. Hiển thị vận hành thực tế trên phần cứng

| Chế độ chờ (`IDLE`: `Dat ngon tay...`, `21.7°C`, `60%`, `WM`) | Chế độ đo (`MEASURING`: `73 BPM`, `SpO2 99%`, sóng PPG) | Cảnh báo tầng 1 (`ALARM: BPM_LOW`, `WM!`, LED đỏ bật) |
| :---: | :---: | :---: |
| <img src="assets/oled_idle.jpg" width="270" alt="OLED chế độ chờ IDLE"/> | <img src="assets/oled_measuring.jpg" width="270" alt="OLED đo bình thường"/> | <img src="assets/oled_alarm.jpg" width="270" alt="OLED và LED cảnh báo tầng 1"/> |

<details>
<summary>Danh mục hình ảnh các linh kiện rời trước khi lắp ráp</summary>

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

## 4. Thiết kế phần mềm, giao thức truyền thông và giao diện giám sát

### 4.1. Tổ chức mã nguồn theo mô-đun
Mã nguồn firmware trên PlatformIO được tách thành 8 thành phần độc lập theo trách nhiệm nhằm dễ kiểm thử và bảo trì. Dữ liệu chia sẻ giữa Core 1 và Core 0 được bảo vệ bằng vùng găng `portMUX_TYPE` (bản sao `Snapshot`) và `SemaphoreHandle_t` cho thao tác đọc/ghi Flash NVS.

```text
├── platformio.ini              # Cấu hình 2 môi trường biên dịch: esp32dev (mạch thật) & wokwi (mô phỏng)
├── include/
│   ├── config.h                # Hằng số cấu hình WiFiManager, MQTT, GPIO, MAX30102 và ngưỡng mặc định
│   └── secrets.example.h       # Mẫu khai báo Wi-Fi cục bộ (sao chép thành include/secrets.h)
├── src/
│   ├── app_state.h/.cpp        # Kiểu dữ liệu, biến trạng thái dùng chung và đồng bộ Snapshot 2 core
│   ├── storage_nvs.h/.cpp      # Lưu trữ và khôi phục 6 ngưỡng cảnh báo trong bộ nhớ Flash NVS
│   ├── sensors.h/.cpp          # Đọc MAX30102 (BPM + SpO2 25Hz + sóng PPG), DHT22 và nhánh mô phỏng
│   ├── alarm_manager.h/.cpp    # Xử lý cảnh báo tầng 1 (debounce 2s, còi/LED) và nút BOOT (Snooze/SOS)
│   ├── oled_ui.h/.cpp          # Giao diện OLED SSD1306 và vẽ đồ thị sóng mạch PPG
│   ├── network_mqtt.h/.cpp     # WiFiManager, kết nối MQTT 1Hz + LWT và tác vụ mạng trên Core 0
│   ├── serial_cli.h/.cpp       # Lệnh Serial phục vụ hiệu chuẩn LED IR và kiểm thử nhanh
│   └── main.cpp                # Điểm khởi tạo hệ thống (setup và vòng lặp chính trên Core 1)
├── nodered/flows.json          # Luồng xử lý Node-RED và giao diện Dashboard 2.0
├── assets/                     # Sơ đồ mạch SVG và tư liệu ảnh thực nghiệm
├── diagram.json & wokwi.toml   # Cấu hình mô phỏng mạch trên Wokwi
├── tools/make_wokwi_sketch.py  # Tập lệnh hợp nhất các mô-đun thành tệp đơn wokwi/sketch.ino
└── wokwi/                      # Gói mã nguồn chạy trực tiếp trên Wokwi Web
```

### 4.2. Giao thức MQTT
Hệ thống sử dụng MQTT Broker `broker.hivemq.com` (cổng `1883`) với ba chủ đề tách biệt theo định danh đề tài:
- **Dữ liệu đo đạc (`phy3640/tuan23001637/smart_room/telemetry`, chu kỳ $1\text{ s}$):**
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
- **Lệnh cấu hình và điều khiển từ xa (`phy3640/tuan23001637/smart_room/command`):** Hỗ trợ các lệnh `SET_LIMIT`, `SNOOZE` và `CLEAR_SOS`. Mọi gói lệnh đều yêu cầu trường xác thực `"token": "tuan23001637"` để ngăn thay đổi ngoài ý muốn trên broker công cộng.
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
- **Trạng thái kết nối (`phy3640/tuan23001637/smart_room/status`, retained + LWT):** Tự động công bố `online` khi kết nối thành công và chuyển về `offline` qua cơ chế *Last Will and Testament* khi thiết bị mất nguồn hoặc rớt mạng.

### 4.3. Luồng Node-RED, giao diện Dashboard 2.0 và xuất báo cáo

Luồng xử lý trong [`nodered/flows.json`](nodered/flows.json) đảm nhận việc tách dữ liệu cho 4 đồng hồ đo và 2 biểu đồ đường cong, tính toán chỉ số Heat Index (NOAA), tổng hợp kết quả từng phiên đo khi bệnh nhân nhấc ngón tay, vận hành bộ lọc cảnh báo $\ge 15\text{ s}$, gửi email qua Gmail và xuất tệp Excel (`.xlsx`) thông qua thư viện `exceljs`.

<p align="center">
  <img src="assets/nodered_flow.png" width="880" alt="Luồng xử lý Node-RED Smart Healthcare Room"/>
</p>

<p align="center">
  <img src="assets/dashboard_overview.png" width="880" alt="Giao diện Node-RED Dashboard 2.0 ở trạng thái ổn định"/>
</p>

<p align="center">
  <img src="assets/dashboard_sos.png" width="880" alt="Trạng thái cảnh báo khẩn cấp SOS trên Dashboard"/>
</p>

<p align="center">
  <img src="assets/dashboard_controls.png" width="880" alt="Khu vực cài đặt ngưỡng, nhật ký cảnh báo và nút xuất Excel"/>
</p>

Mỗi sự kiện cảnh báo đã xác nhận qua bộ lọc $\ge 15\text{ s}$ hoặc `SOS` được ghi đúng một bản ghi vào tệp nhật ký để xuất ra bảng Excel 12 cột (`STT`, `Ngày`, `Giờ`, `Mã cảnh báo`, `Loại cảnh báo`, `Chi tiết`, `BPM`, `SpO2 (%)`, `Nhiệt độ (°C)`, `Độ ẩm (%)`, `Heat Index (°C)`, `Đánh giá môi trường`) kèm dòng trung bình ở cuối bảng, đồng thời gửi thư điện tử chi tiết tới địa chỉ `23001637@hus.edu.vn`.

<p align="center">
  <img src="assets/excel_report.png" width="880" alt="Tệp báo cáo Excel (.xlsx) xuất từ Node-RED"/>
</p>

| Cảnh báo khẩn cấp (`SOS`) | Cảnh báo nhịp tim (`BPM_15S`) | Cảnh báo môi trường (`ENV_15S`) |
| :---: | :---: | :---: |
| <img src="assets/gmail_alert.jpg" width="240" alt="Email cảnh báo SOS trên Gmail"/> | <img src="assets/gmail_alert_bpm.jpg" width="240" alt="Email cảnh báo nhịp tim BPM_15S trên Gmail"/> | <img src="assets/gmail_alert_env.jpg" width="240" alt="Email cảnh báo môi trường ENV_15S trên Gmail"/> |

### 4.4. Mô phỏng Wokwi và cấu hình Wi-Fi động (`WiFiManager`)

Phiên bản mô phỏng trực tuyến chạy tại [wokwi.com/projects/484394569874087937](https://wokwi.com/projects/484394569874087937). Do Wokwi chưa tích hợp linh kiện MAX30102, chế độ `SIMULATION_MODE = 1` sử dụng chiết áp nối tại `GPIO 34` để mô phỏng dải nhịp tim $0\text{–}160\text{ BPM}$, $\text{SpO}_2$ và dạng sóng mạch PPG.

| Mô phỏng chế độ đo bình thường (`79 BPM`, `97% SpO2`, sóng PPG) | Mô phỏng nút `BOOT / SOS` (LED đỏ, còi và OLED `!! SOS KHAN !!`) |
| :---: | :---: |
| <img src="assets/wokwi_simulation.png" width="420" alt="Wokwi chế độ đo bình thường"/> | <img src="assets/wokwi_sos.png" width="420" alt="Wokwi chế độ cảnh báo SOS"/> |

Khi thiết bị di chuyển sang môi trường mạng mới (sau $12\text{ s}$ không kết nối được Wi-Fi đã lưu, hoặc khi nhận lệnh `WIFI_PORTAL`), Core 0 tự động mở điểm truy cập `SmartRoom_WiFi_Setup` (`192.168.4.1`) để người dùng chọn mạng Wi-Fi mới trên điện thoại mà không làm gián đoạn vòng lặp cảm biến trên Core 1.

| Màn hình OLED ở chế độ AP (`AP:SmartRoom`) | Giao diện cấu hình tại `192.168.4.1` | Quét và lưu mạng Wi-Fi mới |
| :---: | :---: | :---: |
| <img src="assets/wifimanager_oled.jpg" width="320" alt="OLED chế độ AP WiFiManager"/> | <img src="assets/wifimanager_portal.jpg" width="210" alt="Trang chủ WiFiManager trên điện thoại"/> | <img src="assets/wifimanager_scan.jpg" width="210" alt="Quét danh sách Wi-Fi trên điện thoại"/> |

---

## 5. Hướng dẫn cài đặt và triển khai

### 5.1. Nạp firmware cho mạch ESP32
1. Sao chép `include/secrets.example.h` thành `include/secrets.h` và điền thông tin Wi-Fi (hoặc bỏ qua bước này và cấu hình trực tiếp bằng điện thoại qua `WiFiManager`).
2. Biên dịch và nạp firmware bằng PlatformIO (hoặc sử dụng tác vụ định nghĩa sẵn trong [`.vscode/tasks.json`](.vscode/tasks.json)):
   ```bash
   python -m platformio run -e esp32dev -t upload
   python -m platformio device monitor -b 115200
   ```
3. Để đổi mạng Wi-Fi khi không có máy tính: chờ $12\text{ s}$ khi mất mạng cũ (hoặc gõ `WIFI_PORTAL` trên Serial) để OLED hiện `AP:SmartRoom`, dùng điện thoại kết nối vào mạng **`SmartRoom_WiFi_Setup`** (mật khẩu **`12345678`**), mở `192.168.4.1`, chọn mạng Wi-Fi 2.4 GHz mới và lưu lại.
4. Các lệnh hỗ trợ qua Serial (`115200` baud): `+` / `-` (chỉnh dòng LED IR), `LIMIT <bL> <bH> <o2L> <tL> <tH> <hH>`, `RESET_LIMIT`, `WIFI_PORTAL`, `WIFI_RESET`, `SOS`, `SNOOZE`.

### 5.2. Triển khai Node-RED Dashboard 2.0 và báo cáo Excel
1. Cài đặt các gói phụ thuộc trong thư mục `~/.node-red`:
   ```bash
   npm install @flowfuse/node-red-dashboard node-red-node-email exceljs
   ```
   *(Yêu cầu `functionExternalModules: true` trong `~/.node-red/settings.js`, mặc định đã bật trên Node-RED).*
2. Nhập tệp [`nodered/flows.json`](nodered/flows.json), nhấn **Deploy** và truy cập `http://localhost:1880/dashboard/smart-room`.
   - Đầu ra thứ 4 của node lọc $\ge 15\text{ s}$ được gắn sẵn node Debug `Email Alert`; để kích hoạt gửi Gmail thực tế, nối thêm node `e-mail` (`smtp.gmail.com:465`, SSL/TLS cùng App Password) vào đầu ra này.
3. Nhấn nút `Xuất Excel (.xlsx)` trên Dashboard (`GET /smart-room/export-xlsx`) để tải về tệp `Bao_cao_Nhat_ky_Canh_bao.xlsx`.

### 5.3. Chạy thử mô phỏng trực tuyến trên Wokwi
Truy cập trực tiếp [wokwi.com/projects/484394569874087937](https://wokwi.com/projects/484394569874087937) và nhấn **Play**, hoặc sao chép ba tệp trong thư mục [`wokwi/`](wokwi/) (`sketch.ino`, `diagram.json`, `libraries.txt`) vào dự án ESP32 mới trên Wokwi. Có thể xoay chiết áp hoặc nhập lệnh `SIM <40..160>`, `SIM_SPO2 <70..100>` trên Serial Monitor để kiểm thử các kịch bản vượt ngưỡng.

---

## 6. Kết quả thực nghiệm và đánh giá hệ thống

### 6.1. Kịch bản kiểm thử thực tế
Video ghi hình quá trình kiểm thử toàn trình (1080p, thời lượng `04:06`): [Xem trên Google Drive](https://drive.google.com/file/d/1TrFM9FUIi_7HqNiR2KW92rF2nLAZ1C8B/view?usp=sharing).

- *Mục lục video:* `00:00` Giới thiệu · `00:06` Phần cứng và MQTT · `00:20` Đo BPM/SpO2, sóng PPG và phiên đo · `00:53` Cảnh báo `SPO2_15S` · `01:18` DHT22 `ENV_15S` và đổi ngưỡng từ xa · `01:57` Lọc báo động giả, `BPM_15S` và nút `SOS` · `03:00` Excel `.xlsx`, Gmail, Wokwi và LWT `OFFLINE` · `04:00` `WiFiManager` và tổng kết.

| Mã TC | Kịch bản kiểm thử | Điều kiện / Thao tác | Kết quả quan sát được | Mốc video | Kết luận |
| :---: | :--- | :--- | :--- | :---: | :---: |
| `TC-01` | Khởi động và kết nối MQTT | Cấp nguồn Micro-USB 5V cho mạch hàn | OLED hiện `WM`, Dashboard tự chuyển trạng thái `ONLINE`, nhận gói JSON chu kỳ $1\text{ Hz}$ | `00:06` | Đạt |
| `TC-02` | Đo sinh tồn và vẽ sóng PPG | Đặt ngón tay lên module GY-MAX30102 | OLED hiển thị `73–86 BPM`, `SpO2 98–99%` và đường sóng mạch PPG ổn định | `00:20` | Đạt |
| `TC-03` | Tổng kết phiên đo tự động | Giữ ngón tay đo $\ge 5\text{ s}$ rồi nhấc ra | Dashboard tự chốt thẻ `TB 85 BPM`, `Min–Max 69–99`, `TB SpO2 99%`, đánh giá *Ổn định* | `00:46` | Đạt |
| `TC-04` | Đo nhiệt ẩm và tính Heat Index | Hà hơi vào DHT22 (ẩm $100\%$) và chạy Wokwi (`28.5°C / 65%`) | Heat Index tính ra `26.5°C` (mạch thật) và `30.9°C – Cẩn trọng` (Wokwi) | `01:18` / `03:35` | Đạt |
| `TC-05` | Cảnh báo tầng 1 tại biên ($> 2\text{ s}$) | Chỉ số BPM, $\text{SpO}_2$ hoặc độ ẩm vượt ngưỡng quá $2\text{ s}$ | OLED hiển thị `ALARM: SPO2_LOW / HUM_HIGH / BPM_LOW`, LED đỏ và còi kích hoạt | `00:53` / `01:22` | Đạt |
| `TC-06` | Lọc chống báo động giả | Nhấc ngón tay về trạng thái an toàn trước khi hết thời gian lọc | Giao diện hiện thông báo lọc bỏ nhiễu tức thời, không gửi email cảnh báo giả | `01:57` | Đạt |
| `TC-07` | Xác nhận cảnh báo thật và gửi Gmail | Duy trì bất thường liên tục đủ thời gian lọc (`SPO2_15S`, `ENV_15S`, `BPM_15S`) | Thanh tiến độ đạt $100\%$, hiển thị cảnh báo, gửi email tới `23001637@hus.edu.vn` và ghi nhật ký | `01:02` / `02:25` | Đạt |
| `TC-08` | Nút `BOOT` vật lý (`SOS` và `Snooze`) | Nhấn giữ nút `BOOT` $\ge 2\text{ s}$ trên mạch | OLED đổi `!! SOS KHAN !!`, còi kêu, Dashboard lên $100\%$ và gửi Gmail ngay lập tức (`16:39:11`) | `02:40` | Đạt |
| `TC-09` | Cài đặt ngưỡng từ xa và lưu NVS | Gửi lệnh `SET_LIMIT` kèm `Token` từ Dashboard | ESP32 cập nhật tức thì (`BPM 90–100`, `SpO2 ≥ 91%`, `T 19–25°C`, `H ≤ 81%`, `Lọc 12s`) và lưu NVS | `01:38` | Đạt |
| `TC-10` | Xuất báo cáo Excel (`.xlsx`) | Nhấn nút `Xuất Excel (.xlsx)` trên Dashboard | Tải tệp `Bao_cao_Nhat_ky_Canh_bao.xlsx` gồm 12 cột, 9 sự kiện và dòng trung bình, không lỗi định dạng | `03:00` | Đạt |
| `TC-11` | Wokwi, LWT `OFFLINE` và `WiFiManager` | Chạy Wokwi đồng bộ Dashboard $\to$ ngắt thiết bị; bật `AP:SmartRoom` | Wokwi đồng bộ `80 BPM / 97%`; ngắt mạch báo `OFFLINE`; điện thoại cấu hình qua `192.168.4.1` | `03:25` / `04:00` | Đạt |

### 6.2. Thông số kỹ thuật đo đạc thực tế

| Thông số | Giá trị đo đạc | Ghi chú |
| :--- | :--- | :--- |
| Vi điều khiển và xung nhịp | ESP32 Dual-Core, $240\text{ MHz}$ | Core 1 xử lý cảm biến/OLED; Core 0 xử lý Wi-Fi/MQTT |
| Mức chiếm dụng RAM (`esp32dev`) | `15.0%` (`49,048` / `327,680` byte) | Đủ bộ nhớ cho tác vụ mạng FreeRTOS (`10 KB` stack) |
| Mức chiếm dụng Flash (`esp32dev`) | `73.3%` (`960,825` / `1,310,720` byte) | Bao gồm `WiFiManager`, `MAX30105`, `SSD1306`, `ArduinoJson` |
| Tốc độ bus I2C dùng chung | $100\text{ kHz}$ (`GPIO 21 / 22`) | Ổn định cho cả OLED (`0x3C`) và MAX30102 (`0x57`) |
| Tần số lấy mẫu MAX30102 | $50\text{ SPS}$ (200 Hz, avg 4) $\to$ $25\text{ Hz}$ $\text{SpO}_2$ | `ADC Range = 4096`, LED IR `0x24`, LED Red `0x16` |
| Tần số làm tươi đồ thị PPG trên OLED | $\approx 3\text{ FPS}$ (`350 ms`/khung, 128 điểm) | Cân bằng giữa độ mượt hiển thị và độ rỗi của bus I2C |
| Chu kỳ đọc DHT22 và truyền MQTT | DHT22: $3\text{ s}$ · Telemetry: $1\text{ Hz}$ | Gói JSON 22 trường ($< 576$ byte) kèm cơ chế LWT |
| Tham số chống báo động giả | Biên: $2\text{ s}$ · Máy chủ: $\ge 15\text{ s}$ · Nghỉ gửi: $300\text{ s}$ | `SOS` bỏ qua độ trễ $15\text{ s}$; `Snooze` tắt còi $120\text{ s}$ |
| Nguồn điện hoạt động | $5\text{ V DC}$ (Micro-USB) / $3.3\text{ V}$ mạch cảm biến | Hoạt động với cổng USB máy tính, adapter 5V hoặc pin dự phòng |

---

## 7. Thảo luận, hạn chế và hướng phát triển

Các thử nghiệm xác nhận kiến trúc tách lõi FreeRTOS kết hợp lọc hai tầng giải quyết hiệu quả bài toán rớt mẫu I2C và giảm đáng kể cảnh báo giả do rung tay trong điều kiện đo tại nhà. Tuy nhiên, nguyên mẫu hiện tại vẫn còn một số giới hạn kỹ thuật cần khắc phục ở phiên bản tiếp theo:
- **Bảo mật tầng truyền tải:** Hệ thống đang sử dụng MQTT broker công cộng qua cổng `1883` chưa mã hóa TLS và chỉ bảo vệ lệnh điều khiển bằng chuỗi `CMD_TOKEN`. Cần chuyển sang Broker riêng (EMQX Cloud hoặc HiveMQ Cloud) sử dụng MQTT over TLS (cổng `8883`) kèm chứng chỉ Root CA để mã hóa toàn bộ dữ liệu sinh tồn.
- **Độ nhạy cảm biến quang học với nhiễu cử động mạnh:** Dù đã có bộ lọc Trimmed Mean và ngưỡng thời gian $15\text{ s}$, tín hiệu PPG vẫn có thể sai lệch khi người đo cử động mạnh hoặc tưới máu đầu ngón tay kém. Có thể kết hợp thêm cảm biến gia tốc (như MPU6050) để khử nhiễu thích nghi theo chuyển động.
- **Khả năng vận hành dài hạn và độc lập:** Hướng phát triển tiếp theo bao gồm tích hợp cơ chế cập nhật firmware qua mạng có kiểm tra toàn vẹn (HTTPS FOTA + SHA-256), bổ sung Hardware Watchdog chống treo vi điều khiển, tích hợp trang web giám sát cục bộ khi mất Internet và thiết kế vỏ hộp in 3D kèm nguồn pin sạc Li-ion có mạch bảo vệ.

---

## 8. Tài liệu tham khảo

1. American Heart Association (AHA), *All About Heart Rate (Pulse)*, https://www.heart.org/en/health-topics/high-blood-pressure/the-facts-about-high-blood-pressure/all-about-heart-rate-pulse.
2. World Health Organization (WHO), *Pulse Oximetry Training Manual* & *WHO Housing and Health Guidelines* (khuyến nghị nhiệt độ phòng tối thiểu $18^\circ\text{C}$ cho nhóm dễ tổn thương).
3. Maxim Integrated (Analog Devices), *MAX30102 High-Sensitivity Pulse Oximeter and Heart-Rate Sensor Datasheet & MAXREFDES117# SpO2 Algorithm*.
4. NOAA National Weather Service, *The Heat Index Equation (Rothfusz Regression)*, https://www.wpc.ncep.noaa.gov/html/heatindex_equation.shtml.
5. Aosong Electronics, *AM2302 / DHT22 Digital Relative Humidity & Temperature Sensor Datasheet*.
6. Solomon Systech, *SSD1306 128×64 Dot Matrix OLED/PLED Segment/Common Driver Datasheet*.
7. PlatformIO Documentation – *Espressif 32 Platform*, https://docs.platformio.org/en/latest/platforms/espressif32.html.
8. FlowFuse – *Node-RED Dashboard 2.0 Documentation*, https://dashboard.flowfuse.com/.
