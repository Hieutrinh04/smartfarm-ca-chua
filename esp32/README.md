# Hướng dẫn kết nối ESP32 thật với Website & App SmartFarm Cà Chua

## 1. Sơ đồ đấu dây GPIO ESP32

| Linh kiện | Chân linh kiện | Chân ESP32 | Ghi chú |
|---|---|---|---|
| **DHT22 / DHT11** | VCC / GND / DATA | 3.3V / GND / **GPIO 4** | Đổi `#define DHT_TYPE` trong code nếu dùng DHT11 |
| **Cảm biến độ ẩm đất** | VCC / GND / AO | 3.3V / GND / **GPIO 34** | Dùng ADC1 (không bị xung đột với WiFi) |
| **Relay 1 — Đèn sưởi** | IN1 | **GPIO 17** | Mặc định kích mức thấp (`RELAY_ACTIVE_LOW = true`) |
| **Relay 2 — Quạt** | IN2 | **GPIO 27** | Bật khi Làm mát hoặc Làm khô đất |
| **Relay 3 — Bơm nước** | IN3 | **GPIO 26** | Bật khi Tưới (đã chuyển từ 14 sang 26 để tránh trùng) |
| **Relay 4 — Phun sương** | IN4 | **GPIO 12** | Bật khi Làm mát |

## 2. Cấu hình & Nạp code bằng Arduino IDE
1. Cài **ESP32 Board Package** trong *Boards Manager*.
2. Cài 2 thư viện trong *Library Manager*:
   - `DHT sensor library` (Adafruit) + `Adafruit Unified Sensor`
   - `ArduinoJson` (Benoit Blanchon, bản 7.x)
3. Mở file `esp32/smartfarm_esp32/smartfarm_esp32.ino` và sửa 3 dòng đầu:
   ```cpp
   const char* WIFI_SSID     = "TEN_WIFI_CUA_BAN";
   const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";
   const char* SERVER_BASE   = "http://<IP_MAY_TINH>:8080/api/v1";
   ```
   *(Lấy `<IP_MAY_TINH>` bằng lệnh `ipconfig` trong PowerShell — tìm dòng **IPv4 Address** của Wi-Fi, ví dụ `192.168.1.105`).*
4. Nạp code xuống ESP32 và mở **Serial Monitor (115200 baud)**.

## 3. Mở tường lửa Windows cho cổng 8080 (chỉ cần làm 1 lần)
Để ESP32 cùng mạng WiFi gọi được vào máy tính chạy Spring Boot, mở PowerShell **Run as Administrator** và chạy:
```powershell
New-NetFirewallRule -DisplayName "SmartFarm SpringBoot 8080" -Direction Inbound -Protocol TCP -LocalPort 8080 -Action Allow
```

## 4. Chuyển sang chế độ ESP32 thật trên Web / App
- Khi ESP32 bắt đầu gửi dữ liệu tới `POST /api/v1/esp32/telemetry`, Backend sẽ **tự động tạm dừng bộ giả lập** và hiển thị dữ liệu thật lên cả Website Thymeleaf lẫn App Flutter.
- Bạn cũng có thể tắt hẳn chế độ giả lập bằng công tắc **"Giả lập dữ liệu"** trong mục **Cài đặt** (`#cai-dat` trên Web hoặc tab **Cài đặt** trên Flutter).

## 5. Test nhanh API ESP32 từ PowerShell (trước khi nạp mạch)
```powershell
Invoke-RestMethod -Uri "http://localhost:8080/api/v1/esp32/telemetry" -Method Post -ContentType "application/json" -Body '{"temperature":31.5,"airHumidity":72.0,"soilMoisture":55.0,"wifiRssi":-52,"uptimeSeconds":120,"ipAddress":"192.168.1.88","hostname":"smartfarm-esp32.local","firmwareVersion":"v2.1-esp32"}'
```
Ngay sau lệnh này, Website và App Flutter sẽ lập tức hiển thị **31,5°C · 72% · 55%**, IP `192.168.1.88`, và trạng thái **ESP32 thật đã kết nối**!
