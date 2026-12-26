"""Tạo gói chạy Wokwi Web (wokwi/) từ mã nguồn PlatformIO đã tách module.

Chạy:  python tools/make_wokwi_sketch.py

- wokwi/sketch.ino    = include/config.h + các module trong src/ (tự bật SIMULATION_MODE=1)
- wokwi/diagram.json  = bản sao diagram.json ở thư mục gốc
- wokwi/libraries.txt = danh sách thư viện theo tên trong Arduino Library Manager

Chỉ sửa mã nguồn trong src/ và include/, sau đó chạy lại script này; không sửa tay wokwi/sketch.ino.
"""
from pathlib import Path
import re
import shutil

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "wokwi"

LIBRARIES = [
    "ArduinoJson",
    "PubSubClient",
    "Adafruit GFX Library",
    "Adafruit SSD1306",
    "DHT sensor library",
    "Adafruit Unified Sensor",
]

LOCAL_HEADERS = [
    "config.h",
    "app_state.h",
    "storage_nvs.h",
    "sensors.h",
    "alarm_manager.h",
    "oled_ui.h",
    "network_mqtt.h",
    "serial_cli.h",
]

MODULE_FILES = [
    "include/config.h",
    "src/app_state.h",
    "src/storage_nvs.h",
    "src/sensors.h",
    "src/alarm_manager.h",
    "src/oled_ui.h",
    "src/network_mqtt.h",
    "src/serial_cli.h",
    "src/app_state.cpp",
    "src/storage_nvs.cpp",
    "src/sensors.cpp",
    "src/alarm_manager.cpp",
    "src/oled_ui.cpp",
    "src/network_mqtt.cpp",
    "src/serial_cli.cpp",
    "src/main.cpp",
]

LOCAL_INC_RE = re.compile(
    r'^\s*#include\s+"(?:' + "|".join(re.escape(h) for h in LOCAL_HEADERS) + r')"\s*$'
)


def strip_local_directives(text: str) -> str:
    lines = []
    for line in text.splitlines():
        if line.strip() == "#pragma once":
            continue
        if LOCAL_INC_RE.match(line):
            continue
        lines.append(line)
    return "\n".join(lines).strip()


def main() -> None:
    OUT.mkdir(exist_ok=True)

    parts = [
        "// =====================================================================",
        "// FILE TỰ ĐỘNG SINH bởi tools/make_wokwi_sketch.py - KHÔNG SỬA TAY.",
        "// Nguồn: include/config.h + các module trong src/",
        "// =====================================================================",
        "#define SIMULATION_MODE 1",
    ]

    for rel in MODULE_FILES:
        src = (ROOT / rel).read_text(encoding="utf-8")
        cleaned = strip_local_directives(src)
        parts.append(f"\n// ---------------- {rel} ----------------\n{cleaned}")

    sketch = "\n".join(parts) + "\n"
    (OUT / "sketch.ino").write_text(sketch, encoding="utf-8", newline="\n")
    shutil.copyfile(ROOT / "diagram.json", OUT / "diagram.json")
    (OUT / "libraries.txt").write_text(
        "# Wokwi Library Manager\n" + "\n".join(LIBRARIES) + "\n", encoding="utf-8", newline="\n"
    )
    print("Da tao wokwi/sketch.ino, wokwi/diagram.json, wokwi/libraries.txt")


if __name__ == "__main__":
    main()
