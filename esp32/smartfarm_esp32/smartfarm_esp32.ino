/*
 * SmartFarm Cà Chua - ESP32 Firmware (Arduino IDE / PlatformIO)
 * Kết nối trực tiếp với Backend Spring Boot (Web Thymeleaf + App Flutter)
 *
 * Thư viện cần cài trong Arduino Library Manager:
 *   1. DHT sensor library (by Adafruit) + Adafruit Unified Sensor
 *   2. ArduinoJson (by Benoit Blanchon, v7.x)
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// ===================== 1. CẤU HÌNH WIFI & SERVER =====================
const char* WIFI_SSID     = "CHANGE_ME";
const char* WIFI_PASSWORD = "CHANGE_ME";

// Địa chỉ IPv4 máy tính đang chạy Spring Boot
const char* SERVER_BASE   = "http://192.168.100.202:8080/api/v1";
const char* DEVICE_HOST   = "smartfarm-cachua.local";
const char* FW_VERSION    = "v2.1-esp32";

// ===================== 2. CẤU HÌNH CHÂN GPIO =====================
#define DHT_PIN           4       // Chân DATA của cảm biến DHT22 / DHT11
#define DHT_TYPE          DHT22   // Đổi thành DHT11 nếu bạn dùng DHT11
#define SOIL_ADC_PIN      34      // Chân Analog (ADC1) cảm biến độ ẩm đất

#define PIN_RELAY_LAMP    17      // Đèn sưởi (Relay 1 - G17)
#define PIN_RELAY_FAN     27      // Quạt thông gió / làm mát
#define PIN_RELAY_PUMP    26      // Bơm tưới nước (đã chuyển từ 14 sang 26 để không trùng SOIL_ADC_PIN)
#define PIN_RELAY_MIST    12      // Phun sương

// Đa số module relay 4 kênh kích mức THẤP (LOW = BẬT). Đổi thành false nếu relay kích mức CAO.
const bool RELAY_ACTIVE_LOW = true;

// Hiệu chuẩn cảm biến độ ẩm đất (giá trị ADC 0..4095)
const int SOIL_RAW_DRY = 3300;    // Giá trị khi cảm biến khô ngoài không khí
const int SOIL_RAW_WET = 1350;    // Giá trị khi nhúng trong nước / đất ẩm 100%

// Chu kỳ gửi dữ liệu & nhận lệnh điều khiển
const unsigned long TELEMETRY_INTERVAL_MS = 5000; // 5 giây gửi cảm biến 1 lần
const unsigned long COMMAND_INTERVAL_MS   = 1500; // 1.5 giây kiểm tra lệnh bật/tắt 1 lần

// ===================== BIẾN TOÀN CỤC =====================
DHT dht(DHT_PIN, DHT_TYPE);
unsigned long lastTelemetryMs = 0;
unsigned long lastCommandMs   = 0;

void setRelay(uint8_t pin, bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(pin, on ? LOW : HIGH);
  } else {
    digitalWrite(pin, on ? HIGH : LOW);
  }
}

void applyActuators(JsonObject actuators) {
  if (actuators.isNull()) return;
  bool lamp = actuators["lampOn"] | false;
  bool fan  = actuators["fanOn"]  | false;
  bool pump = actuators["pumpOn"] | false;
  bool mist = actuators["mistOn"] | false;

  setRelay(PIN_RELAY_LAMP, lamp);
  setRelay(PIN_RELAY_FAN,  fan);
  setRelay(PIN_RELAY_PUMP, pump);
  setRelay(PIN_RELAY_MIST, mist);

  Serial.printf("[RELAY] Den:%d | Quat:%d | Bom:%d | PhunSuong:%d\n", lamp, fan, pump, mist);
}

float readSoilMoisturePercent() {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(SOIL_ADC_PIN);
    delay(5);
  }
  int raw = sum / 10;
  float pct = (float)(SOIL_RAW_DRY - raw) * 100.0f / (float)(SOIL_RAW_DRY - SOIL_RAW_WET);
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

void ensureWifiConnected() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("[WiFi] Đang kết nối %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("smartfarm-cachua");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 30) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Đã kết nối! IP: %s | RSSI: %d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.println("\n[WiFi] Kết nối thất bại, sẽ thử lại...");
  }
}

void sendTelemetry() {
  if (WiFi.status() != WL_CONNECTED) return;

  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  float soil = readSoilMoisturePercent();

  if (isnan(temp) || isnan(hum)) {
    Serial.println("[SENSOR] Chưa đọc được DHT (GPIO 4) -> gửi giá trị tạm để giữ kết nối server!");
    temp = 28.0;
    hum  = 70.0;
  }

  JsonDocument reqDoc;
  reqDoc["temperature"]     = round(temp * 10.0) / 10.0;
  reqDoc["airHumidity"]     = round(hum * 10.0) / 10.0;
  reqDoc["soilMoisture"]    = round(soil * 10.0) / 10.0;
  reqDoc["wifiRssi"]        = WiFi.RSSI();
  reqDoc["uptimeSeconds"]   = millis() / 1000UL;
  reqDoc["ipAddress"]       = WiFi.localIP().toString();
  reqDoc["hostname"]        = DEVICE_HOST;
  reqDoc["firmwareVersion"] = FW_VERSION;

  String body;
  serializeJson(reqDoc, body);

  HTTPClient http;
  String url = String(SERVER_BASE) + "/esp32/telemetry";
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(3500);

  int code = http.POST(body);
  if (code == 200) {
    String resp = http.getString();
    JsonDocument resDoc;
    if (!deserializeJson(resDoc, resp)) {
      applyActuators(resDoc["actuators"].as<JsonObject>());
    }
    Serial.printf("[TELEMETRY] OK | T=%.1f°C H=%.1f%% Soil=%.1f%%\n", temp, hum, soil);
  } else {
    Serial.printf("[TELEMETRY] Lỗi HTTP %d -> %s\n", code, url.c_str());
  }
  http.end();
}

void pollCommands() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = String(SERVER_BASE) + "/esp32/commands";
  http.begin(url);
  http.setTimeout(2500);

  int code = http.GET();
  if (code == 200) {
    String resp = http.getString();
    JsonDocument resDoc;
    if (!deserializeJson(resDoc, resp)) {
      applyActuators(resDoc["actuators"].as<JsonObject>());
    }
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(PIN_RELAY_LAMP, OUTPUT);
  pinMode(PIN_RELAY_FAN,  OUTPUT);
  pinMode(PIN_RELAY_PUMP, OUTPUT);
  pinMode(PIN_RELAY_MIST, OUTPUT);

  // Tắt toàn bộ relay khi mới khởi động
  setRelay(PIN_RELAY_LAMP, false);
  setRelay(PIN_RELAY_FAN,  false);
  setRelay(PIN_RELAY_PUMP, false);
  setRelay(PIN_RELAY_MIST, false);

  analogReadResolution(12); // ESP32 ADC 12-bit (0..4095)
  dht.begin();
  ensureWifiConnected();
}

void loop() {
  ensureWifiConnected();

  unsigned long now = millis();
  if (now - lastTelemetryMs >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryMs = now;
    sendTelemetry();
  }
  if (now - lastCommandMs >= COMMAND_INTERVAL_MS) {
    lastCommandMs = now;
    pollCommands();
  }
}
