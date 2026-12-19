// =====================================================================
//  HE THONG NHA KINH THONG MINH TRONG CA CHUA - ESP32 + BLYNK
//  - Cam bien: DHT22 (nhiet do, do am KK), do am dat
//  - Chap hanh: relay 4 kenh (den suoi, quat, bom, phun suong)
//  - Dieu khien theo 4 HE THONG: lam am / lam mat / tuoi / lam kho dat
//  - Hien thi: TFT 2.2" ILI9341 + app/web Blynk
//  - Che do: Thu cong (mac dinh) / Tu dong
//  - Giu nut Che do 3s luc cap nguon: xoa WiFi, mo lai trang cai dat WiFi
//  - Nhan ket qua AI (Raspberry Pi) qua HTTP: http://<ip-esp32>/ai?cls=2&conf=0.87
// =====================================================================
#include "config.h"
#include "web_ui.h"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <WiFiManager.h>        // tzapu/WiFiManager
#include <BlynkSimpleEsp32.h>   // Blynk
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Ticker.h>
#include <DHT.h>                // Adafruit DHT sensor library
#include <ESP32Servo.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <algorithm>

// ------------------------------------------------------------------ //
//  KHAI BAO
// ------------------------------------------------------------------ //
enum Mode { MODE_MANUAL = 0, MODE_AUTO = 1, MODE_SETUP = 2 };
enum Dev  { D_LAMP = 0, D_FAN, D_PUMP, D_MIST, D_WINDOW, N_DEV };

const char* DEV_SHORT[N_DEV] = { "DEN", "QUAT", "BOM", "PHUN", "CUA" };
const int   DEV_RELAY[N_DEV] = { PIN_RELAY_LAMP, PIN_RELAY_FAN, PIN_RELAY_PUMP, PIN_RELAY_MIST, -1 };

// He thong = nhom thiet bi (giong do an mau). Nguoi dung bat/tat HE THONG,
// thiet bi duoc suy ra tu he thong (xem applyDevices()).
//   S_MIST = tao am (Phun suong) khi do am KK thap
//   S_VENT = giam am / thong gio (Quat + Cua so) khi do am KK cao
enum Sys { S_HEAT = 0, S_COOL, S_WATER, S_DRY, S_MIST, S_VENT, N_SYS };
const char* SYS_NAME[N_SYS]  = { "hệ thống sưởi", "hệ thống làm mát", "hệ thống tưới", "hệ thống làm khô",
                                 "hệ thống phun sương (tạo ẩm)", "hệ thống thông gió (giảm ẩm)" };
const char* SYS_SHORT[N_SYS] = { "SUOI", "MAT", "TUOI", "KHO", "PHUN", "GIO" };
const char* SYS_KEY[N_SYS]   = { "sys_heat", "sys_cool", "sys_water", "sys_dry", "sys_mist", "sys_vent" };
const int   SYS_VPIN[N_SYS]  = { VP_SYS_HEAT, VP_SYS_COOL, VP_SYS_WATER, VP_SYS_DRY, VP_SYS_MIST, VP_SYS_VENT };
const int   SYS_BTN[N_SYS]   = { PIN_BTN_HEAT, PIN_BTN_COOL, PIN_BTN_WATER, PIN_BTN_DRY, -1, -1 };
const int   BTN_ALLOFF = N_SYS, BTN_MODE = N_SYS + 1, N_BTN = N_SYS + 2;

// Ten lop AI (trung voi ai/dataset_cachua/data.yaml):
// 0 la khoe (Healthy), 1 sau hai (Pest_Damage), 2 nhiem nam (Fungal_Infection), 3 heo la (Wilted)
const char* AI_NAME[]   = { "Lá khỏe", "Sâu hại", "Nhiễm nấm", "Héo lá" };
const char* AI_ADVICE[] = {
  "Cây khỏe mạnh.",
  "Kiểm tra mặt dưới lá, bắt sâu; phun chế phẩm sinh học Bt hoặc thuốc trừ sâu theo hướng dẫn trên nhãn.",
  "Ngắt bỏ lá bệnh, giảm độ ẩm, tăng thông gió; phun thuốc gốc đồng hoặc Mancozeb theo hướng dẫn trên nhãn.",
  "Kiểm tra độ ẩm đất và rễ. Đất đủ ẩm mà cây vẫn héo có thể do bệnh héo xanh/héo rũ: nhổ bỏ cây bệnh, xử lý đất bằng vôi hoặc Trichoderma."
};
const int AI_N = 4;

DHT dht(PIN_DHT, DHT_TYPE);
Servo windowServo;
Ticker ledTicker;
Adafruit_ILI9341 tft(TFT_CS_PIN, TFT_DC_PIN, TFT_RST_PIN);
WebServer server(80);
Preferences prefs;

// Trang thai
Mode mode = MODE_MANUAL;
bool dev[N_DEV] = { false };
bool sys[N_SYS] = { false };
float temp = NAN, hum = NAN;
int   soil = -1, co2 = -1;
int   soilRaw = 0, soilSpread = 0;
bool  soilOk = false;              // cam bien dat dang cho tin hieu hop le

// Nguong
float tLow = DEF_TEMP_LOW, tHigh = DEF_TEMP_HIGH;
int   sLow = DEF_SOIL_LOW, sHigh = DEF_SOIL_HIGH;
int   hLow = DEF_HUM_LOW, hHigh = DEF_HUM_HIGH, cHigh = DEF_CO2_HIGH;
int   setupPage = 0;

// Dieu kien (co do tre)
bool cHot = false, cCold = false, cSoilDry = false, cSoilWet = false, cHumLow = false, cHumHigh = false, cCO2 = false;

// AI
int   aiCls = -1;
float aiConf = 0;
unsigned long aiTime = 0;

// Canh bao
int alertCount = 0;
unsigned long lastAlert = 0;
// Xac nhan thao tac trai khuyen nghi (nhan lai trong CONFIRM_WINDOW_MS)
int  pendSys = -1; bool pendOn = false; unsigned long pendTime = 0;
uint8_t lastCondMask = 0xFF;
String msgText = "Dang khoi dong...";
uint16_t msgColor = ILI9341_WHITE;

bool netOnline = false, webStarted = false;
// Xoa WiFi tu xa: http://<ip-esp32>/wifireset?key=<OTA_PASSWORD>
bool wifiResetPending = false;
unsigned long wifiResetAt = 0;

// LED trang thai che do & canh bao:
//   Manual (Thu cong)   : LED do sang
//   Auto   (Tu dong)    : LED xanh sang
//   Canh bao nut nhan   : LED do nhay nhanh (ledWarnUntil)
//   Phat WiFi cai dat   : Do/xanh nhay luan phien
//   Xoa WiFi            : Ca 2 cung sang
enum LedState { LED_MANUAL = 0, LED_AUTO, LED_PORTAL, LED_RESET };
volatile uint8_t ledState = LED_MANUAL;
volatile unsigned long ledWarnUntil = 0;
void ledTick() {                                   // goi moi 250ms boi Ticker
  static uint8_t n = 0; n++;
  bool red = false, green = false;
  if (ledWarnUntil && (long)(millis() - ledWarnUntil) < 0) {
    red = (n % 2 == 0);                            // nhay nhanh LED do khi bam nut sai nguong
  } else {
    switch (ledState) {
      case LED_MANUAL: red = true; break;          // che do Manual: LED do sang
      case LED_AUTO:   green = true; break;        // che do Auto: LED xanh sang
      case LED_PORTAL: red = (n / 2) % 2; green = !red; break;
      case LED_RESET:  red = green = true; break;
    }
  }
  digitalWrite(PIN_LED_NO_NET, red); digitalWrite(PIN_LED_NET, green);
}
unsigned long tSensor = 0, tPush = 0, tBlynkTry = 0;
unsigned long modeChangedAt = 0;                   // de backend biet lan doi che do gan nhat
unsigned long thresholdsChangedAt = 0;
bool dirtyValues = true, dirtyDevices = true, dirtyHeader = true, dirtyMsg = true, dirtyAI = true;

// Prototype co tham so mac dinh (dinh nghia ben duoi KHONG ghi lai mac dinh)
void notify(const String& text, uint16_t color = ILI9341_YELLOW, const char* event = nullptr);
void setMode(Mode m, const String& reason = "");
int  readAvg(int pin, int n = 16);
void tftText(int x, int y, const String& s, uint16_t fg, uint8_t size = 2, int width = 0);
void drawStatic();
void refreshDisplay();
void runAuto();
void updateConditions();

// ------------------------------------------------------------------ //
//  TIEN ICH: bo dau tieng Viet de hien thi tren TFT (font GFX khong co dau)
// ------------------------------------------------------------------ //
static const char* VN_MAP[][2] = {
  {"a","àáảãạăằắẳẵặâầấẩẫậ"}, {"A","ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬ"},
  {"e","èéẻẽẹêềếểễệ"},       {"E","ÈÉẺẼẸÊỀẾỂỄỆ"},
  {"i","ìíỉĩị"}, {"I","ÌÍỈĨỊ"},
  {"o","òóỏõọôồốổỗộơờớởỡợ"}, {"O","ÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢ"},
  {"u","ùúủũụưừứửữự"},       {"U","ÙÚỦŨỤƯỪỨỬỮỰ"},
  {"y","ỳýỷỹỵ"}, {"Y","ỲÝỶỸỴ"}, {"d","đ"}, {"D","Đ"}
};

static uint32_t utf8Next(const char*& p) {
  uint8_t c = (uint8_t)*p++;
  if (c < 0x80) return c;
  int n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : 1;
  uint32_t cp = c & (0x3F >> n);
  while (n-- && *p) cp = (cp << 6) | ((uint8_t)*p++ & 0x3F);
  return cp;
}

String toAscii(const String& in) {
  String out; out.reserve(in.length());
  const char* p = in.c_str();
  while (*p) {
    uint32_t cp = utf8Next(p);
    if (cp < 0x80) { out += (char)cp; continue; }
    if (cp == 0xB0) { out += (char)247; continue; }           // dau do °
    if (cp == 0x2013 || cp == 0x2014) { out += '-'; continue; } // gach ngang
    char rep = '?';
    for (auto& m : VN_MAP) {
      const char* q = m[1];
      while (*q) if (utf8Next(q) == cp) { rep = m[0][0]; break; }
      if (rep != '?') break;
    }
    out += rep;
  }
  return out;
}

// Gioi han gui su kien Blynk (tranh vuot quota)
bool eventAllowed(const char* code) {
  static unsigned long last[3] = { 0, 0, 0 };
  int i = !strcmp(code, EVT_ALERT) ? 0 : !strcmp(code, EVT_WRONG) ? 1 : 2;
  if (last[i] && millis() - last[i] < EVENT_MIN_INTERVAL_MS) return false;
  last[i] = millis();
  return true;
}

// Coi chu dong TMB12A05
void buzzerBeep(int count = 1, int onMs = 120, int offMs = 100) {
#if USE_BUZZER
  for (int i = 0; i < count; i++) {
    digitalWrite(PIN_BUZZER, BUZZER_ON_LEVEL);
    delay(onMs);
    digitalWrite(PIN_BUZZER, !BUZZER_ON_LEVEL);
    if (i + 1 < count) delay(offMs);
  }
#endif
}

// Hien thong bao tren TFT + Blynk (+ su kien neu co ma)
// Luu y: thao tac sai tu Web/App (EVT_WRONG) KHONG keu loa; nut vat ly tu kich loa + LED rieng
void notify(const String& text, uint16_t color, const char* event) {
  msgText = text; msgColor = color; dirtyMsg = true;
  Serial.println("[MSG] " + text);
  if (event && strcmp(event, EVT_WRONG) != 0) buzzerBeep(2, 120, 80);
  if (Blynk.connected()) {
    Blynk.virtualWrite(VP_MSG, text);
    if (event && eventAllowed(event)) Blynk.logEvent(event, text.c_str());
  }
}

// ------------------------------------------------------------------ //
//  THIET BI
// ------------------------------------------------------------------ //
void applyOutput(int d) {
  if (d == D_WINDOW) {
    if (USE_SERVO) {
      int angle = dev[d] ? SERVO_OPEN : SERVO_CLOSED;
      windowServo.write(angle);
      Serial.printf("[SERVO] GPIO %d -> %d deg\n", PIN_SERVO, angle);
    }
  } else {
    digitalWrite(DEV_RELAY[d], dev[d] ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
  }
}

void setDevice(int d, bool on) {
  if (d == D_WINDOW && !USE_SERVO) on = false;    // khong lap servo -> cua so luon "dong"
  if (dev[d] == on) return;
  dev[d] = on;
  applyOutput(d);
  dirtyDevices = true;
  Serial.printf("[TB] %s %s\n", DEV_SHORT[d], on ? "BAT" : "TAT");
}

// Thiet bi suy ra tu he thong (theo bang dieu kien)
//   Den       = Suoi
//   Quat      = Lam mat | Lam kho dat | Thong gio
//   Bom       = Tuoi
//   Phun suong= Tao am | Lam mat (Bang 2.1: t > 30°C -> Quat + Phun suong)
//   Cua so    = Lam kho dat | Thong gio
void applyDevices() {
  setDevice(D_LAMP,   sys[S_HEAT]);
  setDevice(D_FAN,    sys[S_COOL] || sys[S_DRY] || sys[S_VENT]);
  setDevice(D_PUMP,   sys[S_WATER]);
  setDevice(D_MIST,   sys[S_MIST] || sys[S_COOL]);
  setDevice(D_WINDOW, sys[S_DRY] || sys[S_VENT]);
}

void setSystem(int s, bool on) {
  if (sys[s] != on) {
    sys[s] = on;
    dirtyDevices = true;
    Serial.printf("[HT] %s %s\n", SYS_SHORT[s], on ? "BAT" : "TAT");
  }
  if (Blynk.connected()) Blynk.virtualWrite(SYS_VPIN[s], on ? 1 : 0);
  applyDevices();
}

// ------------------------------------------------------------------ //
//  CAM BIEN
// ------------------------------------------------------------------ //
int readAvg(int pin, int n) {
  long s = 0;
  for (int i = 0; i < n; i++) { s += analogRead(pin); delayMicroseconds(200); }
  return s / n;
}

float readCO2ppm() {
  long mv = 0;
  for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(PIN_CO2);
  float v = (mv / 16.0f) / 1000.0f * CO2_DIVIDER;   // dien ap thuc te tai AO
  if (v < 0.05f || v >= MQ135_VCC) return -1;       // chua noi cam bien
  float rs = MQ135_RL * (MQ135_VCC - v) / v;
  float ppm = 116.6020682f * powf(rs / MQ135_R0, -2.769034857f);
  static unsigned long tHint = 0;
  if (millis() - tHint > 30000) {                   // goi y R0 khi dat o khong khi sach (~400ppm)
    tHint = millis();
    float r400 = powf(400.0f / 116.6020682f, -1.0f / 2.769034857f);
    Serial.printf("[CO2] V=%.2fV Rs=%.1fk  R0 goi y (khong khi sach)=%.1f\n", v, rs, rs / r400);
  }
  return constrain(ppm, 0, 5000);
}

// Doc cam bien do am dat chong nhieu + phat hien rut day / tiep xuc kem:
//  - 32 mau, lay TRUNG VI; do lech = khoang giua 1/8 va 7/8 so mau
//  - Khong hop le neu: kich tran/san ADC, lech qua lon, hoac nhay qua xa so voi lan truoc
//  - SOIL_CONFIRM lan lien tiep moi doi trang thai co <-> mat cam bien (khong nhay theo 1 lan doc)
//  - Gia tri hop le duoc lam min (EMA) nen % khong con nhay 0 <-> 100
void readSoil() {
  const int N = 32;
  int v[N];
  for (int i = 0; i < N; i++) { v[i] = analogRead(PIN_SOIL); delayMicroseconds(300); }
  std::sort(v, v + N);
  int med = v[N / 2];
  soilSpread = v[N * 7 / 8] - v[N / 8];
  static int lastMed = -1, good = 0, bad = 0;
  static float ema = -1;
  bool valid = med > SOIL_RAW_MIN_VALID && med < SOIL_RAW_MAX_VALID && soilSpread < SOIL_MAX_SPREAD &&
               (lastMed < 0 || abs(med - lastMed) < SOIL_MAX_JUMP);
  lastMed = med;
  soilRaw = med;
  if (valid) { good++; bad = 0; } else { bad++; good = 0; }

  if (!soilOk && good >= SOIL_CONFIRM) {
    soilOk = true; ema = -1;
    notify("Cảm biến độ ẩm đất đã có tín hiệu ổn định.", ILI9341_GREEN);
  } else if (soilOk && bad >= SOIL_CONFIRM) {
    soilOk = false;
    notify("Mất tín hiệu cảm biến độ ẩm đất (G34) – độ ẩm đất KHÔNG XÁC ĐỊNH, đã ngưng tưới/làm khô theo cảm biến. Kiểm tra dây cắm.",
           ILI9341_RED, EVT_ALERT);
  }
  if (!soilOk) { soil = -1; return; }
  if (!valid) return;                                // chua du xac nhan loi -> giu gia tri cu
  float pct = constrain(map(med, SOIL_RAW_DRY, SOIL_RAW_WET, 0, 1000), 0, 1000) / 10.0f;
  ema = (ema < 0) ? pct : ema * 0.6f + pct * 0.4f;
  soil = (int)lroundf(ema);
}

// Du lieu ao do am dat: buoc ngau nhien -2..+2%, bi anh huong boi he thong tuoi/lam kho,
// luon nam trong SOIL_SIM_MIN..SOIL_SIM_MAX (bat lai o 2 dau).
void simulateSoil() {
  static float v = -1;
  if (v < 0) v = random(SOIL_SIM_MIN + 5, SOIL_SIM_MAX - 4);
  float step = random(-20, 21) / 10.0f;
  if (sys[S_WATER]) step += 1.0f;
  if (sys[S_DRY])   step -= 1.0f;
  v += step;
  if (v > SOIL_SIM_MAX) v = SOIL_SIM_MAX - (v - SOIL_SIM_MAX);
  if (v < SOIL_SIM_MIN) v = SOIL_SIM_MIN + (SOIL_SIM_MIN - v);
  v = constrain(v, (float)SOIL_SIM_MIN, (float)SOIL_SIM_MAX);
  soil = (int)lroundf(v);
  soilRaw = map(soil, 0, 100, SOIL_RAW_DRY, SOIL_RAW_WET);   // gia tri tho tuong ung (tham khao)
  soilSpread = 0;
  soilOk = true;
}

void readSensors() {
  float t = dht.readTemperature(), h = dht.readHumidity();
  if (!isnan(t) && !isnan(h)) { temp = t; hum = h; }
  else Serial.println("[DHT22] Loi doc cam bien!");

#if SOIL_SIMULATION
  simulateSoil();
#elif USE_SOIL_SENSOR
  readSoil();
#else
  soil = -1;                       // chua cam cam bien dat -> bo qua
#endif

#if USE_CO2_SENSOR
  float c = readCO2ppm();
  co2 = (c < 0) ? -1 : (int)c;
#else
  co2 = -1;                        // chua cam cam bien CO2 -> bo qua
#endif

  Serial.printf("T=%.1f H=%.1f Soil=%d%% (raw %d, lech %d, %s) CO2=%d\n", temp, hum, soil, soilRaw, soilSpread,
                soilOk ? "OK" : "KHONG XAC DINH", co2);
  dirtyValues = true;
}

// Cap nhat dieu kien theo Bang 2.1 (Nhiet do 18..30°C, Do am dat 55..72%, Do am KK 65..75%)
void updateConditions() {
  if (!isnan(temp)) {
    cHot  = cHot  ? (temp > tHigh - HYS_TEMP) : (temp > tHigh);
    cCold = cCold ? (temp < tLow + HYS_TEMP)  : (temp < tLow);
  }
  if (soil >= 0) {
    cSoilDry = cSoilDry ? (soil < sLow + HYS_SOIL)  : (soil < sLow);
    cSoilWet = cSoilWet ? (soil > sHigh - HYS_SOIL) : (soil > sHigh);
  } else {
    cSoilDry = cSoilWet = false;   // khong xac dinh -> khong tuoi / lam kho theo du lieu cu
  }
  if (!isnan(hum)) {
    cHumHigh = cHumHigh ? (hum > hHigh - HYS_HUM) : (hum > hHigh);
    cHumLow  = cHumLow  ? (hum < hLow + HYS_HUM)  : (hum < hLow);
  }
  cCO2 = false;                    // CO2 chi hien thi
}

uint8_t condMask() {
  return cHot | cCold << 1 | cSoilDry << 2 | cSoilWet << 3 | cHumLow << 4 | cHumHigh << 5;
}

// He thong khuyen nghi theo Bang 2.1 (dung cho Tu dong + kiem tra Thu cong)
//   t > 30°C   -> Lam mat (Quat + Phun suong)   | t < 18°C   -> Suoi (Den)
//   soil > 72% -> Lam kho (Quat + Cua so)       | soil < 55% -> Tuoi (Bom)
//   h > 75%    -> Thong gio (Quat + Cua so)     | h < 65%    -> Phun suong
//   Trong khoang -> tat cac he thong tuong ung
void recommend(bool rec[N_SYS]) {
  rec[S_HEAT]  = cCold && !cHot;
  rec[S_COOL]  = cHot;
  rec[S_WATER] = cSoilDry && !cSoilWet;
  rec[S_DRY]   = cSoilWet && !cSoilDry;
  rec[S_MIST]  = cHumLow && !cHumHigh;
  rec[S_VENT]  = cHumHigh;
}

// Bat he thong s luc nay co gay hai khong
bool harmIfOn(int s) {
  return (s == S_HEAT && cHot) || (s == S_COOL && cCold) ||
         (s == S_WATER && cSoilWet) || (s == S_DRY && cSoilDry) ||
         (s == S_MIST && cHumHigh) || (s == S_VENT && cHumLow);
}

// He thong dang bat nhung gay hai
bool harmful(int s) { return sys[s] && harmIfOn(s); }

String conditionText(bool autoMode) {
  String s;
  auto add = [&](const String& x) { if (s.length()) s += "; "; s += x; };
  if (cHot)      add("Nhiệt độ cao (" + String(temp, 1) + "°C), " + (autoMode ? "đã bật hệ thống làm mát" : "cần bật hệ thống làm mát"));
  else if (cCold) add("Nhiệt độ thấp (" + String(temp, 1) + "°C), " + (autoMode ? "đã bật hệ thống sưởi" : "cần bật hệ thống sưởi"));
  else if (!autoMode && !isnan(temp) && (sys[S_COOL] || sys[S_HEAT]))
    add("Nhiệt độ ổn định (" + String(temp, 1) + "°C), cần tắt hệ thống làm mát và sưởi");

  if (cSoilWet)      add("Độ ẩm đất cao (" + String(soil) + "%), " + (autoMode ? "đã bật hệ thống làm khô" : "cần bật hệ thống làm khô"));
  else if (cSoilDry) add("Độ ẩm đất thấp (" + String(soil) + "%), " + (autoMode ? "đã bật hệ thống tưới" : "cần bật hệ thống tưới"));
  else if (!autoMode && soil >= 0 && (sys[S_WATER] || sys[S_DRY]))
    add("Độ ẩm đất ổn định (" + String(soil) + "%), cần tắt hệ thống tưới và làm khô");
  else if (soil < 0 && (sys[S_WATER] || sys[S_DRY]))
    add("Độ ẩm đất KHÔNG XÁC ĐỊNH (mất cảm biến), nên tắt hệ thống tưới và làm khô");

  if (cHumHigh)     add("Độ ẩm không khí cao (" + String(hum, 0) + "%) – " + (autoMode ? "đã bật thông gió (Quạt + Cửa sổ)" : "cần bật hệ thống giảm ẩm"));
  else if (cHumLow) add("Độ ẩm không khí thấp (" + String(hum, 0) + "%) – " + (autoMode ? "đã bật phun sương" : "cần bật hệ thống tạo ẩm"));
  else if (!autoMode && !isnan(hum) && (sys[S_MIST] || sys[S_VENT]))
    add("Độ ẩm không khí ổn định (" + String(hum, 0) + "%), cần tắt phun sương và thông gió");
  return s;
}

// Noi dung canh bao khi nguoi dung bat/tat trai khuyen nghi ("" = thao tac hop ly)
String wrongActionText(int s, bool on) {
  bool rec[N_SYS]; recommend(rec);
  bool willHarm = on && harmIfOn(s);
  if (rec[s] == on && !willHarm) return "";
  String n = SYS_NAME[s];
  String H = String(hum, 0);
  if (!on) {
    if (s == S_HEAT)  return "Nhiệt độ đang thấp (" + String(temp, 1) + "°C). Bạn có chắc muốn tắt " + n + "?";
    if (s == S_COOL)  return "Nhiệt độ đang cao (" + String(temp, 1) + "°C). Bạn có chắc muốn tắt " + n + "?";
    if (s == S_WATER) return "Độ ẩm đất đang thấp (" + String(soil) + "%). Bạn có chắc muốn tắt " + n + "?";
    if (s == S_DRY)   return "Độ ẩm đất đang cao (" + String(soil) + "%). Bạn có chắc muốn tắt " + n + "?";
    if (s == S_MIST)  return "Độ ẩm không khí đang thấp (" + H + "%) – cần bật hệ thống tạo ẩm. Bạn có chắc muốn tắt phun sương?";
    return "Độ ẩm không khí đang cao (" + H + "%) – cần bật hệ thống giảm ẩm. Bạn có chắc muốn tắt thông gió?";
  }
  if ((s == S_WATER || s == S_DRY) && soil < 0)
    return "Cảm biến độ ẩm đất đang KHÔNG XÁC ĐỊNH (mất tín hiệu). Bạn có chắc muốn bật " + n + "?";
  if (s == S_HEAT && cHot)      return "Nhiệt độ đang cao (" + String(temp, 1) + "°C). Bật sưởi sẽ nóng thêm, bạn có chắc?";
  if (s == S_COOL && cCold)     return "Nhiệt độ đang thấp (" + String(temp, 1) + "°C). Bật làm mát sẽ lạnh thêm, bạn có chắc?";
  if (s == S_WATER && cSoilWet) return "Độ ẩm đất đang cao (" + String(soil) + "%). Tưới thêm dễ thối rễ cà chua, bạn có chắc?";
  if (s == S_DRY && cSoilDry)   return "Độ ẩm đất đang thấp (" + String(soil) + "%). Làm khô sẽ khô thêm, bạn có chắc?";
  if (s == S_MIST && cHumHigh)  return "Độ ẩm không khí đang cao (" + H + "%) – cần bật hệ thống giảm ẩm. Bật phun sương sẽ ẩm thêm, dễ sinh nấm bệnh, bạn có chắc?";
  if (s == S_VENT && cHumLow)   return "Độ ẩm không khí đang thấp (" + H + "%) – cần bật hệ thống tạo ẩm. Thông gió sẽ khô thêm, bạn có chắc?";
  String v;
  if (s == S_HEAT || s == S_COOL)       v = "Nhiệt độ đang ổn định (" + String(temp, 1) + "°C)";
  else if (s == S_WATER || s == S_DRY)  v = "Độ ẩm đất đang ổn định (" + String(soil) + "%)";
  else                                  v = "Độ ẩm không khí đang ổn định (" + H + "%), không cần phun sương/thông gió";
  return v + ". Bạn có chắc muốn bật " + n + "?";
}

bool pendingActive() { return pendSys >= 0 && millis() - pendTime < CONFIRM_WINDOW_MS; }

// Yeu cau bat/tat he thong tu nut nhan (fromButton=true) hoac Web/App (fromButton=false)
//   - Nut vat ly sai nguong -> canh bao bang den LED do nhay + loa (coi)
//   - Web/App sai nguong    -> hien thi bang thong bao tren man hinh (khong keu loa)
void requestSystem(int s, bool on, bool fromButton = false) {
  String warn = wrongActionText(s, on);
  if (!warn.length()) {
    pendSys = -1;
    setSystem(s, on);
    notify(String(on ? "Đã bật " : "Đã tắt ") + SYS_NAME[s] + ".", ILI9341_CYAN);
    return;
  }
  if (fromButton) {
    ledWarnUntil = millis() + 3000UL;
    buzzerBeep(3, 150, 100);
  }
#if CONFIRM_WRONG_ACTION
  if (pendingActive() && pendSys == s && pendOn == on) {     // lan nhan thu 2 = dong y
    pendSys = -1;
    setSystem(s, on);
    notify(String("Đã ") + (on ? "bật " : "tắt ") + SYS_NAME[s] + " theo xác nhận của bạn.", ILI9341_ORANGE);
    return;
  }
  pendSys = s; pendOn = on; pendTime = millis(); dirtyDevices = true;
  if (Blynk.connected()) Blynk.virtualWrite(SYS_VPIN[s], sys[s] ? 1 : 0);   // tra switch ve trang thai that
  notify("CẢNH BÁO: " + warn + " Nhấn lại trong " + String(CONFIRM_WINDOW_MS / 1000) + " giây để xác nhận.",
         ILI9341_RED, EVT_WRONG);
#else
  setSystem(s, on);
  notify("CẢNH BÁO: " + warn, ILI9341_RED, EVT_WRONG);
#endif
}

void allSystemsOff() {
  pendSys = -1;
  for (int s = 0; s < N_SYS; s++) setSystem(s, false);
  notify("Đã tắt tất cả hệ thống.", ILI9341_CYAN);
}

// ------------------------------------------------------------------ //
//  CHE DO
// ------------------------------------------------------------------ //
// Gui nguong hien tai len cac slider tren app
void pushThresholds() {
  if (!Blynk.connected()) return;
  Blynk.virtualWrite(VP_T_HIGH, tHigh); Blynk.virtualWrite(VP_T_LOW, tLow);
  Blynk.virtualWrite(VP_S_LOW, sLow);   Blynk.virtualWrite(VP_S_HIGH, sHigh);
  Blynk.virtualWrite(VP_H_HIGH, hHigh); Blynk.virtualWrite(VP_C_HIGH, cHigh);
  Blynk.virtualWrite(VP_H_LOW, hLow);
}

// Gioi han + giu quan he thap < cao. keepLow=true: uu tien giu nguong thap vua chinh
void normalizeThresholds(bool keepLowT = false, bool keepLowS = false, bool keepLowH = false) {
  tLow = constrain(tLow, 5.0f, 25.0f);  tHigh = constrain(tHigh, 22.0f, 40.0f);
  if (tHigh < tLow + 3) { if (keepLowT) tHigh = tLow + 3; else tLow = tHigh - 3; }
  sLow = constrain(sLow, 30, 80);       sHigh = constrain(sHigh, 60, 100);
  if (sHigh < sLow + 10) { if (keepLowS) sHigh = min(100, sLow + 10); else sLow = max(30, sHigh - 10); }
  hLow = constrain(hLow, 30, 85);       hHigh = constrain(hHigh, 50, 98);
  if (hHigh < hLow + 5) { if (keepLowH) hHigh = min(98, hLow + 5); else hLow = max(30, hHigh - 5); }
  cHigh = constrain(cHigh, 400, 3000);
}

void saveThresholds() {
  prefs.putFloat("tLow", tLow);  prefs.putFloat("tHigh", tHigh);
  prefs.putInt("sLow", sLow);    prefs.putInt("sHigh", sHigh);
  prefs.putInt("hHigh", hHigh);  prefs.putInt("cHigh", cHigh);
  prefs.putInt("hLow", hLow);
}

void loadThresholds() {
  if (prefs.getInt("cfgVer", 0) != THRESHOLD_CFG_VER) {
    tLow  = DEF_TEMP_LOW;  tHigh = DEF_TEMP_HIGH;
    sLow  = DEF_SOIL_LOW;  sHigh = DEF_SOIL_HIGH;
    hLow  = DEF_HUM_LOW;   hHigh = DEF_HUM_HIGH;  cHigh = DEF_CO2_HIGH;
    saveThresholds();
    prefs.putInt("cfgVer", THRESHOLD_CFG_VER);
    return;
  }
  tLow  = prefs.getFloat("tLow", DEF_TEMP_LOW);  tHigh = prefs.getFloat("tHigh", DEF_TEMP_HIGH);
  sLow  = prefs.getInt("sLow", DEF_SOIL_LOW);    sHigh = prefs.getInt("sHigh", DEF_SOIL_HIGH);
  hHigh = prefs.getInt("hHigh", DEF_HUM_HIGH);   cHigh = prefs.getInt("cHigh", DEF_CO2_HIGH);
  hLow  = prefs.getInt("hLow", DEF_HUM_LOW);
  normalizeThresholds();
}

void setMode(Mode m, const String& reason) {
  if (m == mode) return;
  Mode old = mode;
  mode = m;
  ledState = (mode == MODE_AUTO) ? LED_AUTO : LED_MANUAL;
  alertCount = 0; lastCondMask = 0xFF; pendSys = -1; dirtyDevices = true;
  if (old == MODE_SETUP) { saveThresholds(); pushThresholds(); }
  if (Blynk.connected()) Blynk.virtualWrite(VP_MODE, mode == MODE_AUTO ? 1 : 0);
  drawStatic();
  if (m == MODE_AUTO)        notify("Chế độ TỰ ĐỘNG. " + reason, ILI9341_GREEN);
  else if (m == MODE_MANUAL) notify("Chế độ THỦ CÔNG. " + reason, ILI9341_CYAN);
  else                       notify("CÀI ĐẶT: vặn VR1/VR2, nhấn CỬA SỔ đổi trang, giữ CHẾ ĐỘ 2s để lưu", ILI9341_YELLOW);
  refreshDisplay();                                 // TFT doi che do ngay lap tuc
  modeChangedAt = millis();
  if (m == MODE_AUTO) { updateConditions(); runAuto(); }   // ap dung nguong ngay, khong cho chu ky cam bien
}

// Che do Tu dong: dieu khien theo cam bien
void runAuto() {
  bool rec[N_SYS]; recommend(rec);
  for (int s = 0; s < N_SYS; s++) if (sys[s] != rec[s]) setSystem(s, rec[s]);
  uint8_t m = condMask();
  if (m != lastCondMask) {
    lastCondMask = m;
    if (m) notify(conditionText(true), ILI9341_ORANGE, EVT_ALERT);
    else   notify("Nhiệt độ, độ ẩm đất và độ ẩm không khí ổn định – đã tắt các hệ thống.", ILI9341_GREEN);
  }
}

// Che do Thu cong: canh bao, sau 3 lan khong xu ly -> tu chuyen Tu dong
void runManualSupervisor() {
  bool rec[N_SYS]; recommend(rec);
  bool need = false;
  for (int s = 0; s < N_SYS; s++) if (sys[s] != rec[s]) need = true;
  if (!need) {
    if (alertCount) notify("Đã xử lý – các thông số trong ngưỡng ổn định.", ILI9341_GREEN);
    alertCount = 0; lastAlert = 0;
    return;
  }
  if (lastAlert && millis() - lastAlert < ALERT_INTERVAL_MS) return;
  if (pendingActive()) return;                     // dang cho nguoi dung xac nhan -> khong che thong bao
  lastAlert = millis();
  alertCount++;
  String txt = conditionText(false);
  if (!txt.length()) txt = "Có hệ thống đang bật không phù hợp với ngưỡng an toàn";
  notify(txt + " (Cảnh báo " + alertCount + "/" + ALERT_TO_AUTO_COUNT + ")", ILI9341_ORANGE, EVT_ALERT);
  if (alertCount >= ALERT_TO_AUTO_COUNT)
    setMode(MODE_AUTO, "Không có thao tác sau 3 cảnh báo nên tự chuyển sang Tự động.");
}

// Che do Cai dat: bien tro dieu chinh nguong
int potMap(int pin, int lo, int hi) { return map(readAvg(pin, 8), 0, 4095, lo, hi); }

void runSetup() {
  static int prev[2] = { -1, -1 };
  int a, b;
  if (setupPage == 0) {          // nhiet do
    tLow  = potMap(PIN_VR1, 50, 250) / 10.0;      // 5.0 .. 25.0 °C
    tHigh = potMap(PIN_VR2, 220, 400) / 10.0;     // 22.0 .. 40.0 °C
    if (tHigh < tLow + 3) tHigh = tLow + 3;
    a = tLow * 10; b = tHigh * 10;
  } else if (setupPage == 1) {   // do am dat
    sLow  = potMap(PIN_VR1, 30, 80);
    sHigh = potMap(PIN_VR2, 60, 100);
    if (sHigh < sLow + 10) sHigh = min(100, sLow + 10);
    a = sLow; b = sHigh;
  } else {                       // do am khong khi
    hLow  = potMap(PIN_VR1, 30, 85);
    hHigh = potMap(PIN_VR2, 50, 98);
    if (hHigh < hLow + 5) hHigh = min(98, hLow + 5);
    a = hLow; b = hHigh;
  }
  if (a != prev[0] || b != prev[1]) { prev[0] = a; prev[1] = b; dirtyValues = true; }
}

// ------------------------------------------------------------------ //
//  NUT NHAN
// ------------------------------------------------------------------ //
struct Button {
  int pin; bool down = false; bool longFired = false;
  unsigned long tChange = 0, tDown = 0;
};
Button btns[N_BTN];

void onSystemButton(int i) {
  if (mode == MODE_SETUP) {
    if (i == S_DRY) { setupPage = (setupPage + 1) % 3; drawStatic(); }
    return;
  }
  if (mode == MODE_AUTO) { notify("Đang ở chế độ TỰ ĐỘNG – nút nhấn bị vô hiệu hóa.", ILI9341_YELLOW); return; }
  if (i == BTN_ALLOFF) { allSystemsOff(); return; }
  requestSystem(i, !sys[i], true);
}

void pollButtons() {
  for (int i = 0; i < N_BTN; i++) {
    Button& b = btns[i];
    if (b.pin < 0) continue;
    bool pressed = digitalRead(b.pin) == LOW;
    unsigned long now = millis();
    if (pressed != b.down && now - b.tChange > 40) {
      b.down = pressed; b.tChange = now;
      if (pressed) { b.tDown = now; b.longFired = false; if (i != BTN_MODE) onSystemButton(i); }
      else if (i == BTN_MODE && !b.longFired && mode != MODE_SETUP)
        setMode(mode == MODE_AUTO ? MODE_MANUAL : MODE_AUTO, "(nút nhấn)");
    }
    if (i == BTN_MODE && b.down && !b.longFired && now - b.tDown > 2000) {   // giu 2s
      b.longFired = true;
#if USE_POTS
      setMode(mode == MODE_SETUP ? MODE_MANUAL : MODE_SETUP, "Đã lưu ngưỡng cài đặt.");
#else
      notify("Chưa có biến trở – chỉnh ngưỡng trên app Blynk (V12–V17).", ILI9341_YELLOW);
#endif
    }
  }
}

// ------------------------------------------------------------------ //
//  MAN HINH TFT 320x240
// ------------------------------------------------------------------ //
void tftText(int x, int y, const String& s, uint16_t fg, uint8_t size, int width) {
  tft.setTextSize(size);
  tft.setTextColor(fg, ILI9341_BLACK);
  tft.setCursor(x, y);
  String a = toAscii(s);
  int cw = 6 * size;
  if (width) { while ((int)a.length() * cw < width) a += ' '; a = a.substring(0, width / cw); }
  tft.print(a);
}

void drawStatic() {
  tft.fillScreen(ILI9341_BLACK);
  tft.fillRect(0, 0, 320, 24, ILI9341_DARKGREEN);
  tft.setTextColor(ILI9341_WHITE); tft.setTextSize(2); tft.setCursor(6, 4);
  tft.print("SMART FARM - CA CHUA");
  if (mode == MODE_SETUP) {
    const char* pages[] = { "Nhiet do", "Do am dat", "Do am KK" };
    tftText(4, 56, String("CAI DAT ") + (setupPage + 1) + "/3: " + pages[setupPage], ILI9341_YELLOW);
    tftText(4, 150, "Nut LAM KHO (Cua so): doi trang", ILI9341_LIGHTGREY, 1);
    tftText(4, 162, "Giu nut CHE DO 2s: luu & thoat", ILI9341_LIGHTGREY, 1);
  } else {
    const char* lbl[] = { "Nhiet do :", "Do am KK :", "Do am dat:", "CO2      :" };
    for (int i = 0; i < (USE_CO2_SENSOR ? 4 : 3); i++) tftText(4, 54 + i * 22, lbl[i], ILI9341_LIGHTGREY);
  }
  dirtyHeader = dirtyValues = dirtyDevices = dirtyMsg = dirtyAI = true;
}

void drawHeader() {
  const char* m = mode == MODE_AUTO ? "TU DONG" : mode == MODE_MANUAL ? "THU CONG" : "CAI DAT";
  uint16_t c = mode == MODE_AUTO ? ILI9341_GREEN : mode == MODE_MANUAL ? ILI9341_CYAN : ILI9341_YELLOW;
  tftText(4, 30, String("Che do: ") + m, c, 2, 200);
  tftText(232, 34, netOnline ? " ONLINE" : "OFFLINE", netOnline ? ILI9341_GREEN : ILI9341_RED, 2, 88);
}

void drawValues() {
  if (mode == MODE_SETUP) {
    String l1, l2;
    if (setupPage == 0)      { l1 = "VR1 Lanh <" + String(tLow, 1) + " C";  l2 = "VR2 Nong >" + String(tHigh, 1) + " C"; }
    else if (setupPage == 1) { l1 = "VR1 Tuoi <" + String(sLow) + " %";     l2 = "VR2 Uot  >" + String(sHigh) + " %"; }
    else                     { l1 = "VR1 Kho  <" + String(hLow) + " %";     l2 = "VR2 Am   >" + String(hHigh) + " %"; }
    tftText(4, 90, l1, ILI9341_WHITE, 2, 312);
    tftText(4, 116, l2, ILI9341_WHITE, 2, 312);
    return;
  }
  auto col = [](bool bad) { return bad ? ILI9341_RED : ILI9341_GREEN; };
  String v;
  v = "--"; if (!isnan(temp)) { v = String(temp, 1); v += " "; v += (char)247; v += "C"; }
  tftText(136, 54, v, col(cHot || cCold), 2, 180);
  v = "--"; if (!isnan(hum)) { v = String(hum, 0); v += " %"; }
  tftText(136, 76, v, col(cHumLow || cHumHigh), 2, 180);
  if (soil >= 0) { v = String(soil); v += " %"; tftText(136, 98, v, col(cSoilDry || cSoilWet), 2, 180); }
  else tftText(136, 98, "KHONG XD", ILI9341_RED, 2, 180);
#if USE_CO2_SENSOR
  v = "--"; if (co2 >= 0) { v = String(co2); v += " ppm"; }
  tftText(136, 120, v, col(cCO2), 2, 180);
#endif
}

// 4 o he thong: xanh = BAT, xam = TAT; vien vang = dang cho xac nhan
void drawDevices() {
  if (mode == MODE_SETUP) return;
  const int BW = 51;                                // 6 o x 53px
  for (int s = 0; s < N_SYS; s++) {
    int x = 2 + s * 53, y = 144;
    uint16_t bg = sys[s] ? ILI9341_DARKGREEN : ILI9341_DARKGREY;
    tft.fillRoundRect(x, y, BW, 30, 5, bg);
    if (pendSys == s) { tft.drawRoundRect(x, y, BW, 30, 5, ILI9341_YELLOW); tft.drawRoundRect(x + 1, y + 1, BW - 2, 28, 4, ILI9341_YELLOW); }
    tft.setTextSize(2); tft.setTextColor(ILI9341_WHITE);
    int w = strlen(SYS_SHORT[s]) * 12;
    tft.setCursor(x + (BW - w) / 2, y + 8);
    tft.print(SYS_SHORT[s]);
  }
}

void drawAI() {
  if (mode == MODE_SETUP) return;
  String s; uint16_t c = ILI9341_LIGHTGREY;
  if (aiTime == 0) s = "AI: chua co du lieu";
  else if (aiCls < 0 || aiCls >= AI_N) s = "AI: khong thay la";
  else {
    s = "AI: " + String(AI_NAME[aiCls]) + " " + String((int)(aiConf * 100)) + "%";
    c = aiCls == 0 ? ILI9341_GREEN : ILI9341_RED;
  }
  tftText(4, 180, s, c, 2, 312);
}

void drawMsg() {
  tft.fillRect(0, 202, 320, 38, ILI9341_BLACK);
  String a = toAscii(msgText);
  tft.setTextSize(1); tft.setTextColor(msgColor);
  for (int line = 0; line < 4 && a.length(); line++) {   // 53 ky tu / dong
    int cut = min((int)a.length(), 53);
    if (cut < (int)a.length()) { int sp = a.lastIndexOf(' ', cut); if (sp > 20) cut = sp; }
    tft.setCursor(2, 203 + line * 9);
    tft.print(a.substring(0, cut));
    a = a.substring(cut); a.trim();
  }
}

void refreshDisplay() {
  if (dirtyHeader)  { drawHeader();  dirtyHeader = false; }
  if (dirtyValues)  { drawValues();  dirtyValues = false; }
  if (dirtyDevices) { drawDevices(); dirtyDevices = false; }
  if (dirtyAI)      { drawAI();      dirtyAI = false; }
  if (dirtyMsg)     { drawMsg();     dirtyMsg = false; }
}

// ------------------------------------------------------------------ //
//  BLYNK
// ------------------------------------------------------------------ //
void pushSensors() {
  if (!Blynk.connected()) return;
  if (!isnan(temp)) Blynk.virtualWrite(VP_TEMP, temp);
  if (!isnan(hum))  Blynk.virtualWrite(VP_HUM, hum);
  if (soil >= 0)    Blynk.virtualWrite(VP_SOIL, soil);
  if (co2 >= 0)     Blynk.virtualWrite(VP_CO2, co2);
}

BLYNK_CONNECTED() {
  // ESP32 la nguon trang thai chinh -> day toan bo trang thai len app
  Blynk.virtualWrite(VP_MODE, mode == MODE_AUTO ? 1 : 0);
  for (int s = 0; s < N_SYS; s++) Blynk.virtualWrite(SYS_VPIN[s], sys[s] ? 1 : 0);
  Blynk.virtualWrite(VP_MSG, msgText);
  pushSensors();
  pushThresholds();
}

void remoteCommand(int s, int v) {
  if (mode != MODE_MANUAL) {
    Blynk.virtualWrite(SYS_VPIN[s], sys[s] ? 1 : 0);   // tra lai trang thai that
    notify(mode == MODE_AUTO ? "Đang ở chế độ TỰ ĐỘNG – điều khiển từ app bị vô hiệu hóa."
                             : "Đang CÀI ĐẶT ngưỡng tại tủ điều khiển.", ILI9341_YELLOW);
    return;
  }
  if ((v != 0) == sys[s]) return;                       // khong doi gi
  requestSystem(s, v != 0, false);
}

BLYNK_WRITE(VP_SYS_HEAT)  { remoteCommand(S_HEAT,  param.asInt()); }
BLYNK_WRITE(VP_SYS_COOL)  { remoteCommand(S_COOL,  param.asInt()); }
BLYNK_WRITE(VP_SYS_WATER) { remoteCommand(S_WATER, param.asInt()); }
BLYNK_WRITE(VP_SYS_DRY)   { remoteCommand(S_DRY,   param.asInt()); }
BLYNK_WRITE(VP_SYS_MIST)  { remoteCommand(S_MIST,  param.asInt()); }
BLYNK_WRITE(VP_SYS_VENT)  { remoteCommand(S_VENT,  param.asInt()); }
// Nguong tu app: kiem tra gioi han, giu quan he thap < cao, luu Flash
void remoteThreshold(int which, double v) {
  if (mode == MODE_SETUP) {                       // dang chinh bang bien tro tai tu
    pushThresholds();
    notify("Đang CÀI ĐẶT ngưỡng tại tủ điều khiển.", ILI9341_YELLOW);
    return;
  }
  String m;
  switch (which) {
    case 0: tHigh = v; normalizeThresholds(); m = "Ngưỡng nóng = " + String(tHigh, 1) + "°C"; break;
    case 1: tLow = v;  normalizeThresholds(true); m = "Ngưỡng lạnh = " + String(tLow, 1) + "°C"; break;
    case 2: sLow = (int)v; normalizeThresholds(false, true); m = "Ngưỡng tưới (đất khô) = " + String(sLow) + "%"; break;
    case 3: sHigh = (int)v; normalizeThresholds(); m = "Ngưỡng đất ướt = " + String(sHigh) + "%"; break;
    case 4: hHigh = (int)v; normalizeThresholds(); m = "Ngưỡng ẩm KK cao = " + String(hHigh) + "%"; break;
    case 6: hLow = (int)v;  normalizeThresholds(false, false, true); m = "Ngưỡng ẩm KK thấp = " + String(hLow) + "%"; break;
    default: cHigh = (int)v; normalizeThresholds(); m = "Ngưỡng CO2 = " + String(cHigh) + " ppm"; break;
  }
  thresholdsChangedAt = millis();
  saveThresholds();
  pushThresholds();                               // tra lai gia tri da gioi han / da chinh
  lastCondMask = 0xFF; alertCount = 0;            // danh gia lai dieu kien voi nguong moi
  notify("Đã đổi " + m + " (app Blynk).", ILI9341_CYAN);
}

BLYNK_WRITE(VP_T_HIGH) { remoteThreshold(0, param.asDouble()); }
BLYNK_WRITE(VP_T_LOW)  { remoteThreshold(1, param.asDouble()); }
BLYNK_WRITE(VP_S_LOW)  { remoteThreshold(2, param.asDouble()); }
BLYNK_WRITE(VP_S_HIGH) { remoteThreshold(3, param.asDouble()); }
BLYNK_WRITE(VP_H_HIGH) { remoteThreshold(4, param.asDouble()); }
BLYNK_WRITE(VP_C_HIGH) { remoteThreshold(5, param.asDouble()); }
BLYNK_WRITE(VP_H_LOW)  { remoteThreshold(6, param.asDouble()); }

BLYNK_WRITE(VP_MODE) {
  if (mode == MODE_SETUP) { Blynk.virtualWrite(VP_MODE, 0); return; }
  setMode(param.asInt() ? MODE_AUTO : MODE_MANUAL, "(app Blynk)");
}

// ------------------------------------------------------------------ //
//  HTTP cho Raspberry Pi gui ket qua AI
// ------------------------------------------------------------------ //
void handleAI() {
  if (!server.hasArg("cls")) { server.send(400, "text/plain", "thieu tham so cls"); return; }
  int cls = server.arg("cls").toInt();
  float conf = server.hasArg("conf") ? server.arg("conf").toFloat() : 0;
  bool changed = cls != aiCls;
  aiCls = cls; aiConf = conf; aiTime = millis(); dirtyAI = true;

  if (cls >= 0 && cls < AI_N) {
    String s = String(AI_NAME[cls]) + " (" + String((int)(conf * 100)) + "%)";
    if (Blynk.connected()) Blynk.virtualWrite(VP_AI, s);
    if (cls > 0 && changed)
      notify("AI phát hiện " + String(AI_NAME[cls]) + " " + String((int)(conf * 100)) + "%. " + AI_ADVICE[cls],
             ILI9341_RED, EVT_AI);
    else if (cls == 0 && changed)
      notify("AI: lá cà chua khỏe mạnh.", ILI9341_GREEN);
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

String jsonEscape(const String& s) {
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if (c != '\r') o += c;
  }
  return o;
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", WEB_HTML);
}

void handleCmd() {
  if (mode != MODE_MANUAL) {
    String m = mode == MODE_AUTO ? "Đang ở chế độ TỰ ĐỘNG – điều khiển từ Website bị vô hiệu hóa."
                                 : "Đang CÀI ĐẶT ngưỡng tại tủ điều khiển.";
    server.send(200, "application/json", "{\"ok\":false,\"confirm\":false,\"msg\":\"" + jsonEscape(m) + "\"}");
    return;
  }
  if (server.hasArg("alloff")) {
    allSystemsOff();
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }
  if (!server.hasArg("sys") || !server.hasArg("on")) {
    server.send(400, "application/json", "{\"ok\":false,\"msg\":\"Thiếu tham số\"}");
    return;
  }
  int s = server.arg("sys").toInt();
  bool on = server.arg("on").toInt() != 0;
  bool confirmed = server.hasArg("confirm") && server.arg("confirm").toInt() == 1;
  if (s < 0 || s >= N_SYS) { server.send(400, "application/json", "{\"ok\":false}"); return; }

  String warn = wrongActionText(s, on);
  if (warn.length() && !confirmed) {
    // Web sai nguong -> hien bang thong bao tren man hinh (khong keu loa/LED nut nhan)
    notify("CẢNH BÁO (Web): " + warn, ILI9341_RED, EVT_WRONG);
    server.send(200, "application/json", "{\"ok\":false,\"confirm\":true,\"msg\":\"" + jsonEscape(warn) + "\"}");
    return;
  }
  pendSys = -1;
  setSystem(s, on);
  notify(String("Đã ") + (on ? "bật " : "tắt ") + SYS_NAME[s] + (confirmed ? " theo xác nhận trên Website." : " (Website)."),
         confirmed ? ILI9341_ORANGE : ILI9341_CYAN);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleMode() {
  if (mode == MODE_SETUP) { server.send(200, "application/json", "{\"ok\":false,\"mode\":2}"); return; }
  bool toAuto = server.hasArg("auto") ? (server.arg("auto").toInt() != 0) : (mode != MODE_AUTO);
  String src = server.hasArg("src") ? server.arg("src") : String("Website");
  setMode(toAuto ? MODE_AUTO : MODE_MANUAL, "(" + src + ")");
  server.send(200, "application/json", "{\"ok\":true,\"mode\":" + String((int)mode) + "}");
}

// Nhan nguong tu Web/Mobile: /thresholds?tl=18&th=30&sl=55&sh=72&hl=65&hh=75
void handleThresholds() {
  if (mode == MODE_SETUP) { server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Dang cai dat tai tu\"}"); return; }
  if (server.hasArg("tl")) tLow  = server.arg("tl").toFloat();
  if (server.hasArg("th")) tHigh = server.arg("th").toFloat();
  if (server.hasArg("sl")) sLow  = server.arg("sl").toInt();
  if (server.hasArg("sh")) sHigh = server.arg("sh").toInt();
  if (server.hasArg("hl")) hLow  = server.arg("hl").toInt();
  if (server.hasArg("hh")) hHigh = server.arg("hh").toInt();
  normalizeThresholds(true, true, true);
  saveThresholds();
  pushThresholds();
  thresholdsChangedAt = millis();
  lastCondMask = 0xFF; alertCount = 0;
  updateConditions();
  dirtyValues = true;
  if (mode == MODE_AUTO) runAuto();
  notify("Đã cập nhật ngưỡng: " + String(tLow, 0) + "–" + String(tHigh, 0) + "°C, đất " + String(sLow) + "–" +
         String(sHigh) + "%, KK " + String(hLow) + "–" + String(hHigh) + "% (Website).", ILI9341_CYAN);
  String j = "{\"ok\":true,\"t_low\":" + String(tLow, 1) + ",\"t_high\":" + String(tHigh, 1) +
             ",\"s_low\":" + String(sLow) + ",\"s_high\":" + String(sHigh) +
             ",\"h_low\":" + String(hLow) + ",\"h_high\":" + String(hHigh) + "}";
  server.send(200, "application/json", j);
}

void handleStatus() {
  String j = "{";
  j += "\"temp\":" + String(isnan(temp) ? -1.0f : temp, 1);
  j += ",\"hum\":" + String(isnan(hum) ? -1.0f : hum, 0);
  j += ",\"soil\":" + String(soil) + ",\"soil_raw\":" + String(soilRaw) + ",\"soil_ok\":" + String(soilOk ? 1 : 0) + ",\"soil_sim\":" + String(SOIL_SIMULATION) + ",\"soil_spread\":" + String(soilSpread) + ",\"co2\":" + String(co2);
  j += ",\"mode\":" + String((int)mode);
  for (int d = 0; d < N_DEV; d++) j += ",\"" + String(DEV_SHORT[d]) + "\":" + String(dev[d] ? 1 : 0);
  for (int k = 0; k < N_SYS; k++) j += ",\"" + String(SYS_KEY[k]) + "\":" + String(sys[k] ? 1 : 0);
  // Nguong dang dung tren ESP32 -> Web/Mobile dong bo (Blynk / bien tro cung cap nhat duoc)
  j += ",\"t_low\":" + String(tLow, 1) + ",\"t_high\":" + String(tHigh, 1);
  j += ",\"s_low\":" + String(sLow) + ",\"s_high\":" + String(sHigh);
  j += ",\"h_low\":" + String(hLow) + ",\"h_high\":" + String(hHigh);
  j += ",\"mode_age\":" + String(modeChangedAt ? (millis() - modeChangedAt) / 1000 : 999999);
  j += ",\"thr_age\":" + String(thresholdsChangedAt ? (millis() - thresholdsChangedAt) / 1000 : 999999);
  j += ",\"pend\":" + String(pendingActive() ? pendSys : -1);
  j += ",\"fw\":\"" FW_VERSION "\"";
  j += ",\"ai\":" + String(aiCls);
  j += ",\"msg\":\"" + jsonEscape(msgText) + "\"}";
  server.send(200, "application/json", j);
}

// Xoa WiFi da luu tu xa -> khoi dong lai va phat WiFi cai dat AP_NAME trong 10 phut
void handleWifiReset() {
  if (!server.hasArg("key") || server.arg("key") != OTA_PASSWORD) {
    server.send(403, "text/plain; charset=utf-8", "Sai key");
    return;
  }
  server.send(200, "text/html; charset=utf-8",
              "<meta charset=utf-8><meta name=viewport content='width=device-width'>"
              "<h3>\xC4\x90\xC3\xA3 nh\xE1\xBA\xADn l\xE1\xBB\x87nh x\xC3\xB3" "a WiFi.</h3><p>ESP32 s\xE1\xBA\xBD kh\xE1\xBB\x9Fi \xC4\x91\xE1\xBB\x99ng l\xE1\xBA\xA1i v\xC3\xA0 ph\xC3\xA1t WiFi <b>" AP_NAME
              "</b> (m\xE1\xBA\xADt kh\xE1\xBA\xA9u <b>" AP_PASS "</b>) trong 10 ph\xC3\xBAt. M\xE1\xBB\x9F <b>192.168.4.1</b> \xC4\x91\xE1\xBB\x83 ch\xE1\xBB\x8Dn WiFi m\xE1\xBB\x9Bi.</p>");
  wifiResetPending = true;
  wifiResetAt = millis();
}

void doWifiReset() {
  for (int d = 0; d < N_DEV; d++) setDevice(d, false);
  notify("DA XOA WIFI (lenh tu xa) - dang khoi dong lai...", ILI9341_YELLOW);
  refreshDisplay();
  prefs.putBool("wmLong", true);
  WiFiManager wm;
  wm.resetSettings();
  Serial.println("[WiFi] Da xoa WiFi da luu (tu xa), khoi dong lai");
  delay(500);
  ESP.restart();
}

void startWebIfNeeded() {
  if (webStarted || WiFi.status() != WL_CONNECTED) return;
  if (MDNS.begin(MDNS_NAME)) MDNS.addService("http", "tcp", 80);
  server.on("/", handleRoot);
  server.on("/cmd", handleCmd);
  server.on("/mode", handleMode);
  server.on("/ai", handleAI);
  server.on("/status", handleStatus);
  server.on("/thresholds", handleThresholds);
  server.on("/wifireset", handleWifiReset);
  server.begin();
#if USE_OTA
  // Nap code qua WiFi: tat het thiet bi truoc khi ghi firmware moi
  ArduinoOTA.setHostname(MDNS_NAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.setMdnsEnabled(false);               // mDNS da bat o tren
  ArduinoOTA.onStart([]() {
    for (int d = 0; d < N_DEV; d++) setDevice(d, false);
    notify("Đang cập nhật firmware qua WiFi... không tắt nguồn!", ILI9341_YELLOW);
    refreshDisplay();
  });
  ArduinoOTA.onError([](ota_error_t e) { notify("Cập nhật firmware lỗi (mã " + String((int)e) + ")", ILI9341_RED); });
  ArduinoOTA.begin();
  MDNS.enableArduino(3232, true);                 // de Arduino IDE thay cong mang
#endif
  webStarted = true;
  Serial.print("[WEB] http://"); Serial.print(WiFi.localIP());
  Serial.println("/status  |  http://" MDNS_NAME ".local/status");
}

// ------------------------------------------------------------------ //
//  KET NOI MANG
// ------------------------------------------------------------------ //
void handleNetwork() {
  if (WiFi.status() == WL_CONNECTED) {
    startWebIfNeeded();
    if (Blynk.connected()) Blynk.run();
    else if (millis() - tBlynkTry > 15000) { tBlynkTry = millis(); Blynk.connect(2000); }
  }
  bool wifi = WiFi.status() == WL_CONNECTED;
  bool online = wifi && Blynk.connected();
  ledState = (mode == MODE_AUTO) ? LED_AUTO : LED_MANUAL;
  if (online != netOnline) {
    netOnline = online; dirtyHeader = true;
    notify(online ? "Đã kết nối Internet/Blynk." : "Mất kết nối Internet – hệ thống vẫn chạy offline.",
           online ? ILI9341_GREEN : ILI9341_RED);
  }
}

// ------------------------------------------------------------------ //
//  SETUP / LOOP
// ------------------------------------------------------------------ //
// Giu nut CHE DO trong luc cap nguon / bam reset: giu du 3 giay -> xoa WiFi
bool wifiResetRequested() {
  if (digitalRead(PIN_BTN_MODE) != LOW) return false;
  notify("Giữ nút CHẾ ĐỘ thêm 3 giây để xóa WiFi đã lưu...", ILI9341_YELLOW);
  refreshDisplay();
  unsigned long t0 = millis();
  while (digitalRead(PIN_BTN_MODE) == LOW) {
    if (millis() - t0 >= WIFI_RESET_HOLD_MS) {
      ledState = LED_RESET;                         // ca 2 LED sang (thay cho LED vang)
      notify("ĐÃ XÓA WIFI. Thả nút ra – đang mở trang cài đặt WiFi...", ILI9341_YELLOW);
      refreshDisplay();
      while (digitalRead(PIN_BTN_MODE) == LOW) delay(10);
      delay(1500);
      return true;
    }
    delay(10);
  }
  notify("Thả nút sớm – giữ nguyên WiFi cũ.", ILI9341_WHITE);
  refreshDisplay();
  return false;
}

void setup() {
  Serial.begin(115200);

  for (int d = 0; d < N_DEV; d++) if (DEV_RELAY[d] >= 0) { pinMode(DEV_RELAY[d], OUTPUT); applyOutput(d); }
#if USE_BUZZER
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, !BUZZER_ON_LEVEL);
  buzzerBeep(1, 100);
#endif
  pinMode(PIN_LED_NET, OUTPUT);    digitalWrite(PIN_LED_NET, LOW);
  pinMode(PIN_LED_NO_NET, OUTPUT); digitalWrite(PIN_LED_NO_NET, HIGH);
  ledTicker.attach_ms(250, ledTick);
  for (int i = 0; i < N_SYS; i++) btns[i].pin = SYS_BTN[i];
  btns[BTN_ALLOFF].pin = PIN_BTN_ALLOFF;
  btns[BTN_MODE].pin   = PIN_BTN_MODE;
  for (auto& b : btns) if (b.pin >= 0) pinMode(b.pin, INPUT_PULLUP);

#if USE_SERVO
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  windowServo.setPeriodHertz(50);
  int ch = windowServo.attach(PIN_SERVO, 500, 2400);
  Serial.printf("[SERVO] attach GPIO %d -> channel=%d\n", PIN_SERVO, ch);
  // Test nhanh luc khoi dong: mo 90 do roi dong ve 0 do
  windowServo.write(SERVO_OPEN);
  delay(500);
  windowServo.write(SERVO_CLOSED);
  delay(300);
  applyOutput(D_WINDOW);
#endif

  analogReadResolution(12);
  dht.begin();
  prefs.begin("smartfarm", false);
  loadThresholds();

  SPI.begin(18, 19, 23, TFT_CS_PIN);
  tft.begin(TFT_SPI_HZ);
  Serial.printf("[TFT] RDMODE=0x%02X MADCTL=0x%02X PIXFMT=0x%02X SELFDIAG=0x%02X\n",
                tft.readcommand8(ILI9341_RDMODE), tft.readcommand8(ILI9341_RDMADCTL),
                tft.readcommand8(ILI9341_RDPIXFMT), tft.readcommand8(ILI9341_RDSELFDIAG));
  tft.setRotation(1);
  tft.cp437(true);
  drawStatic();
  notify("Đang khởi động... Kết nối WiFi (nếu chưa cài: vào WiFi " AP_NAME ", mật khẩu " AP_PASS ")", ILI9341_WHITE);
  refreshDisplay();

#ifdef WIFI_FIXED_SSID
  // WiFi co dinh (vd mo phong Wokwi)
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_FIXED_SSID, WIFI_FIXED_PASS);
  for (int i = 0; i < 60 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  bool ok = WiFi.status() == WL_CONNECTED;
#else
  // WiFi: tu ket noi WiFi da luu, neu khong duoc thi phat AP de cau hinh (toi da 3 phut)
  WiFiManager wm;
  if (wifiResetRequested()) {
    wm.resetSettings();                            // xoa WiFi da luu -> autoConnect se mo trang cai dat
    Serial.println("[WiFi] Da xoa WiFi da luu");
  }
  wm.setAPCallback([](WiFiManager*) {              // dang phat WiFi cai dat
    ledState = LED_PORTAL;
    tft.fillRect(0, 50, 320, 150, ILI9341_BLACK);
    tftText(4, 60, "CAI DAT WIFI", ILI9341_YELLOW, 2, 312);
    tftText(4, 86, "WiFi: " AP_NAME, ILI9341_WHITE, 2, 312);
    tftText(4, 108, "Mat khau: " AP_PASS, ILI9341_WHITE, 2, 312);
    tftText(4, 130, "Vao: 192.168.4.1", ILI9341_WHITE, 2, 312);
    notify("Cài WiFi: dùng điện thoại vào WiFi " AP_NAME " (mật khẩu " AP_PASS "), mở 192.168.4.1", ILI9341_YELLOW);
    drawMsg();
  });
  bool longPortal = prefs.getBool("wmLong", false);
  if (longPortal) prefs.putBool("wmLong", false);
  wm.setConfigPortalTimeout(longPortal ? WIFI_PORTAL_TIMEOUT_REMOTE : WIFI_PORTAL_TIMEOUT);
  wm.setConnectTimeout(20);
  bool ok = wm.autoConnect(AP_NAME, AP_PASS);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (!ok) WiFi.begin();   // thu lai ngam voi WiFi da luu
#endif
  ledState = (mode == MODE_AUTO) ? LED_AUTO : LED_MANUAL;
  drawStatic();                                     // xoa man hinh cai dat WiFi (neu co)
  notify(ok ? "WiFi thành công – đang kết nối server Blynk..." : "WiFi thất bại – chạy chế độ offline.",
         ok ? ILI9341_GREEN : ILI9341_RED);
  refreshDisplay();

  Blynk.config(BLYNK_AUTH_TOKEN);
  if (ok) { Blynk.connect(5000); tBlynkTry = millis(); }

  readSensors();
  updateConditions();
  notify("Hệ thống sẵn sàng – chế độ THỦ CÔNG.", ILI9341_CYAN);
}

void loop() {
  handleNetwork();
  if (webStarted) {
    server.handleClient();
#if USE_OTA
    ArduinoOTA.handle();
#endif
  }
  if (wifiResetPending && millis() - wifiResetAt > 1500) doWifiReset();
  pollButtons();

  // Debug log moi 1 giay: kiem tra nut nhan & chan tin hieu Relay den suoi
  static unsigned long tLampLog = 0;
  if (millis() - tLampLog >= 1000) {
    tLampLog = millis();
    int btnVal = (PIN_BTN_LAMP >= 0) ? digitalRead(PIN_BTN_LAMP) : -1;
    int relayVal = digitalRead(PIN_RELAY_LAMP);
    Serial.printf("[DEBUG SUOI] Nut(G%d)=%s | Relay(G%d)=%s | sys_heat=%d | DEN=%d | mode=%s\n",
                  PIN_BTN_LAMP, (btnVal == LOW ? "LOW(NHAN)" : (btnVal == HIGH ? "HIGH(THA)" : "TAT")),
                  PIN_RELAY_LAMP, (relayVal == HIGH ? "HIGH" : "LOW"),
                  sys[S_HEAT] ? 1 : 0, dev[D_LAMP] ? 1 : 0,
                  (mode == MODE_AUTO ? "AUTO" : "MANUAL"));
  }

  if (millis() - tSensor >= SENSOR_INTERVAL_MS) {
    tSensor = millis();
    readSensors();
    updateConditions();
    applyDevices();                                 // cap nhat phun suong theo do am KK (Tu dong)
    if (mode == MODE_AUTO) runAuto();
    else if (mode == MODE_MANUAL) runManualSupervisor();
  }
  if (mode == MODE_SETUP) runSetup();

  if (millis() - tPush >= BLYNK_PUSH_MS) { tPush = millis(); pushSensors(); }

  // Ket qua AI qua 30 phut khong cap nhat -> coi nhu cu (Pi tat / mat ket noi)
  if (aiTime && millis() - aiTime > 30UL * 60UL * 1000UL) { aiCls = -1; aiTime = 0; dirtyAI = true; }

  // Het thoi gian xac nhan -> bo vien vang tren TFT
  if (pendSys >= 0 && !pendingActive()) { pendSys = -1; dirtyDevices = true; }

  refreshDisplay();
}
