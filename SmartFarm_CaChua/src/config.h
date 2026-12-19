// =====================================================================
//  config.h - Cau hinh he thong nha kinh thong minh trong CA CHUA
//  Sua cac thong so trong file nay truoc khi nap code.
// =====================================================================
#pragma once

#include "secrets.h"

// ---------------- BLYNK (lay tu Blynk Console > Device Info) ----------
// 3 dong nay PHAI dung truoc #include <BlynkSimpleEsp32.h>

#define BLYNK_TEMPLATE_NAME "SmartFarm Ca Chua"


// ---------------- WiFi ------------------------------------------------
// Lan dau chua co WiFi: ESP32 phat WiFi ten AP_NAME, dung dien thoai vao
// (trang cau hinh tu mo, hoac vao 192.168.4.1) de chon WiFi nha kinh.
#define AP_NAME            "SmartFarm_CaChua"

#define WIFI_PORTAL_TIMEOUT_REMOTE 600    // giay - sau khi xoa WiFi tu xa (/wifireset)
#define WIFI_PORTAL_TIMEOUT 180           // giay (3 phut nhu do an mau)
#define MDNS_NAME          "smartfarm-cachua"   // -> http://smartfarm-cachua.local
#define FW_VERSION         "SF-2.1-hum"         // Bang 2.1: nhiet do + do am dat + do am KK
// Nap code qua WiFi (OTA): Arduino IDE > Tools > Port > "smartfarm-cachua at <IP>"
#define USE_OTA            1

// Tuy chon: bo comment 2 dong duoi de ket noi thang 1 WiFi co dinh (khong dung
// trang cau hinh WiFiManager). Mo phong tren Wokwi: SSID "Wokwi-GUEST", mat khau "".
// #define WIFI_FIXED_SSID "Wokwi-GUEST"
// #define WIFI_FIXED_PASS ""

// ---------------- CAM BIEN DANG DUNG ---------------------------------
// Dat 0 cho cam bien CHUA cam: chan analog tha noi se doc ra gia tri rac va
// che do Tu dong co the bat bom/quat sai. Cam xong thi doi lai 1.
#define USE_SOIL_SENSOR  1
#define USE_CO2_SENSOR   0   // mach that KHONG lap cam bien CO2
// Da han 2 bien tro VR1, VR2 chua? 0 = khoa che do Cai dat (chan tha noi se luu nguong rac);
// khi do chinh nguong tren app Blynk (V12..V17) hoac sua DEF_... ben duoi.
#define USE_SERVO        1   // Bat servo cua so SG90 tren GPIO 4
#define USE_POTS         0   // mach that KHONG lap VR1, VR2 -> chinh nguong tren app Blynk (V12..V16)
#define USE_BUZZER       0   // Tat coi de nhuong GPIO33 cho Nut 1 (Lam kho dat)

// ---------------- CHAN ESP32 (theo schematic) ------------------------
// Cam bien
#define PIN_DHT         0   // DHT22 OUT (G0)
#define DHT_TYPE    DHT22   // Loai cam bien nhiet do/do am: DHT11 (xanh duong) hoac DHT22 (trang)
#define PIN_SOIL       34   // Cam bien do am dat AOUT (ADC1 - doc on dinh khi bat WiFi)
#define PIN_CO2        39   // Cam bien CO2 SIG (SN/VN). KIEM TRA lai tren mach!
#define PIN_VR1        36   // Bien tro VR1 (SP/VP) - dung trong che do Cai dat
#define PIN_VR2        35   // Bien tro VR2           - dung trong che do Cai dat

// Relay 4 kenh 12V (IN1..IN4) - cung chan voi LED bao Bat/Tat
#define PIN_RELAY_LAMP 17   // Den (suoi)      LED1/LED2
#define PIN_RELAY_FAN  16   // Quat            LED3/LED4
#define PIN_RELAY_PUMP 15   // May bom nuoc    LED5/LED6
#define PIN_RELAY_MIST 21   // May phun suong  LED7/LED8

// Muc kich relay. Trong schematic LED "Bat" (xanh) sang khi chan = HIGH
// -> relay phai la loai kich muc CAO (gat jumper relay sang H).
// Neu relay cua ban kich muc THAP thi doi thanh LOW.
#define RELAY_ON_LEVEL HIGH

#define PIN_SERVO       4   // Servo cua so SG90 (SIG -> GPIO 4)
#define SERVO_CLOSED    0   // goc dong cua
#define SERVO_OPEN     90   // goc mo cua

// Coi chu dong TMB12A05 tai cong A (theo Bang 3.4):
//   Chan (+) dai  -> GPIO33
//   Chan (-) ngan -> GND
#define PIN_BUZZER      33
#define BUZZER_ON_LEVEL HIGH

// LED trang thai che do & mang:
//   Che do Thu cong (Manual): LED do sang
//   Che do Tu dong  (Auto)  : LED xanh sang
//   Canh bao bam nut sai    : LED do nhay nhanh + coi keu
//   Dang phat WiFi cai dat  : Do/xanh nhay luan phien (192.168.4.1)
//   Dang xoa WiFi           : Ca 2 cung sang
#define PIN_LED_NO_NET 25   // LED9 do  (Manual / Canh bao)
#define PIN_LED_NET    26   // LED10 xanh (Auto)

// Nut nhan (noi GND khi nhan, dung dien tro keo len noi)
#define PIN_BTN_WINDOW 33   // Nut 1 - Lam kho dat (G33)
#define PIN_BTN_FAN    27   // Nut 2 - Lam mat (Quat + Phun suong)
#define PIN_BTN_LAMP   14   // Nut 3 - Lam am / Den suoi (noi vao G14 + GND)
#define PIN_BTN_PUMP   13   // Nut 4 - May bom
#define PIN_BTN_MIST   22   // Nut 5 - May phun suong
#define PIN_BTN_MODE   32   // Nut 6 - Che do: nhan nhanh = Thu cong/Tu dong
                            //   GIU 3 GIAY LUC CAP NGUON = xoa WiFi da luu, mo lai trang cai WiFi

// ---------------- NUT NHAN THEO HE THONG (giong do an mau) -----------
// Moi nut bat/tat 1 HE THONG (nhieu thiet bi), khong phai 1 thiet bi:
//   He thong lam am     = den suoi
//   He thong lam mat    = quat + phun suong
//   He thong tuoi       = may bom
//   He thong lam kho dat = quat (+ mo cua so neu co servo)
// Gan nut tren mach (nhan in tren mach van la ten thiet bi cu):
#define PIN_BTN_HEAT   PIN_BTN_LAMP    // nut "Den"        -> He thong lam am
#define PIN_BTN_COOL   PIN_BTN_FAN     // nut "Quat"       -> He thong lam mat
#define PIN_BTN_WATER  PIN_BTN_PUMP    // nut "May bom"    -> He thong tuoi
#define PIN_BTN_DRY    PIN_BTN_WINDOW  // nut "Cua so"     -> He thong lam kho dat
#define PIN_BTN_ALLOFF PIN_BTN_MIST    // nut "Phun suong" -> TAT tat ca he thong
#define WIFI_RESET_HOLD_MS  3000       // giu nut Che do bao lau luc cap nguon de xoa WiFi

// Thao tac trai khuyen nghi (vd bat lam kho khi dat dang on dinh):
// 1 = lan nhan dau chi canh bao "ban co chac...?", nhan lai trong CONFIRM_WINDOW_MS moi bat/tat
// 0 = bat/tat ngay va chi canh bao
#define CONFIRM_WRONG_ACTION 1
#define CONFIRM_WINDOW_MS    10000UL

// TFT 2.2" ILI9341 320x240 (LED=3V3, MISO=G19, SCK=G18, MOSI=G23, DC=G2, RST=G12, CS=G5, GND, VCC=3V3)
#define TFT_CS_PIN      5
#define TFT_DC_PIN      2
#define TFT_RST_PIN    12
#define TFT_SPI_HZ     10000000UL   // Ha SPI tu 40MHz xuong 10MHz cho on dinh day cam (neu van trang thu 4000000UL)

// ---------------- BLYNK VIRTUAL PIN ----------------------------------
// V0..V9 la bat buoc (goi Free toi thieu 10 datastream).
#define VP_TEMP    V0   // Nhiet do (°C)          - Double 0..60
#define VP_HUM     V1   // Do am khong khi (%)    - Double 0..100
#define VP_SOIL    V2   // Do am dat (%)          - Integer 0..100
#define VP_CO2     V3   // CO2 (ppm)              - Integer 0..5000
#define VP_MODE    V4   // Che do 0=Thu cong 1=Tu dong - Integer 0..1
#define VP_SYS_HEAT  V5   // He thong lam am (den)          - Integer 0..1
#define VP_SYS_COOL  V6   // He thong lam mat (quat+phun)   - Integer 0..1
#define VP_SYS_WATER V7   // He thong tuoi (bom)            - Integer 0..1
#define VP_SYS_DRY   V8   // He thong lam kho dat (quat+cua)- Integer 0..1
#define VP_WINDOW    V9   // (khong dung - khong lap servo)
// Tuy chon (neu tai khoan cho phep > 10 datastream):
#define VP_MSG     V10  // Thong bao              - String
#define VP_AI      V11  // Ket qua AI             - String
// Nguong chinh tu app (Slider). Gioi han khop voi che do Cai dat bang bien tro.
#define VP_T_HIGH  V12  // Nguong nong (°C)       - Double 22..40
#define VP_T_LOW   V13  // Nguong lanh (°C)       - Double 5..25
#define VP_S_LOW   V14  // Nguong dat kho (%)     - Integer 30..80
#define VP_S_HIGH  V15  // Nguong dat uot (%)     - Integer 60..100
#define VP_H_HIGH  V16  // Nguong am KK cao (%)   - Integer 60..98
#define VP_C_HIGH  V17  // Nguong CO2 cao (ppm)   - Integer 400..3000
#define VP_H_LOW     V18  // Nguong am KK thap (%) - Integer 30..85
#define VP_SYS_MIST  V19  // He thong phun suong (tao am)   - Integer 0..1
#define VP_SYS_VENT  V20  // He thong thong gio (quat+cua)  - Integer 0..1

// Ma su kien (Blynk Console > Template > Events) - dung de gui thong bao
#define EVT_ALERT  "canh_bao"     // cam bien vuot nguong
#define EVT_WRONG  "thao_tac_sai" // bat/tat thiet bi trai khuyen nghi
#define EVT_AI     "benh_la"      // AI phat hien benh tren la ca chua
#define EVENT_MIN_INTERVAL_MS (5UL * 60UL * 1000UL) // moi loai toi da 1 lan / 5 phut

// ---------------- NGUONG MAC DINH CHO CA CHUA ------------------------
// (Co the chinh lai bang bien tro trong che do Cai dat, luu vao Flash)
// Bang dieu kien hoat dong cho cay ca chua:
//   Nhiet do:  t > 30°C -> bat lam mat (Quat + Phun suong)
//              18°C <= t <= 30°C -> tat lam mat va suoi
//              t < 18°C -> bat suoi (Den suoi)
//   Do am dat: soil > 72% -> bat lam kho (Quat + Cua so thong gio)
//              55% <= soil <= 72% -> tat tuoi va lam kho
//              soil < 55% -> bat tuoi (May bom)
#define THRESHOLD_CFG_VER  3
#define DEF_TEMP_HIGH  30.0   // t > 30°C: bat he thong lam mat (Quat + Phun suong)
#define DEF_TEMP_LOW   18.0   // t < 18°C: bat he thong suoi (Den suoi)
#define DEF_SOIL_LOW   55     // soil < 55%: bat he thong tuoi (May bom)
#define DEF_SOIL_HIGH  72     // soil > 72%: bat he thong lam kho (Quat + Cua so thong gio)
// Do am khong khi (Bang 2.1): h > 75% -> thong gio (Quat + Cua so);
//                            65% <= h <= 75% -> tat phun suong + thong gio; h < 65% -> phun suong
#define DEF_HUM_LOW    65
#define DEF_HUM_HIGH   75
#define DEF_CO2_HIGH   1000

// Do tre (hysteresis) = 0 de bam sat dung nguong 18..30°C va 55..72%
#define HYS_TEMP  0.0
#define HYS_SOIL  0
#define HYS_HUM   1      // chong rung relay do sai so DHT22 (+-2%)
#define HYS_CO2   100

// ---------------- HIEU CHUAN CAM BIEN -------------------------------
// Cam bien do am dat: doc gia tri ADC khi de ngoai khong khi (kho) va
// khi cam vao coc nuoc (uot) tren Serial Monitor roi dien vao day.
#define SOIL_RAW_DRY  3200
#define SOIL_RAW_WET  1300
// Phat hien MAT / LOI cam bien dat. G34 khong co dien tro keo nen khi rut day chan bi "tha noi"
// va doc ra so ngau nhien hoac 4095 -> coi la KHONG XAC DINH thay vi doi ra 0%/100%.
#define SOIL_RAW_MIN_VALID  150   // <= : chap mass / dut day tin hieu
#define SOIL_RAW_MAX_VALID  3900  // >= : kich tran ADC (cam bien dien dung khong bao gio len toi day)
#define SOIL_MAX_SPREAD     450   // do lech giua cac mau trong 1 lan doc (tiep xuc chap chon)
#define SOIL_MAX_JUMP       700   // nhay qua ~35% giua 2 lan doc lien tiep (2.5s) -> nghi loi tiep xuc
#define SOIL_CONFIRM        3     // so lan lien tiep de ket luan mat / co lai cam bien (~7.5s)
// DU LIEU AO do am dat (khi cam bien that bi loi). 1 = dung du lieu ao, 0 = doc cam bien that G34.
// Gia tri dao dong ngau nhien, muot trong khoang SOIL_SIM_MIN..SOIL_SIM_MAX (%),
// tang nhe khi dang tuoi va giam nhe khi dang lam kho.
#define SOIL_SIMULATION     1
#define SOIL_SIM_MIN        55
#define SOIL_SIM_MAX        80

// Cam bien CO2 dang MQ-135 (analog). Neu cap 5V cho cam bien thi AO co the
// len 5V -> PHAI qua cau chia ap (vd 10k + 20k) truoc khi vao ESP32.
#define CO2_DIVIDER   1.5     // He so cau chia ap (Vin/Vout). Khong chia ap -> 1.0
#define MQ135_RL      10.0    // kOhm, dien tro tai tren module
#define MQ135_R0      76.63   // kOhm - hieu chuan: xem gia tri "R0 goi y" tren Serial
#define MQ135_VCC     5.0     // Dien ap cap cho cam bien

// ---------------- THOI GIAN ------------------------------------------
#define SENSOR_INTERVAL_MS   2500UL               // doc cam bien
#define BLYNK_PUSH_MS        5000UL               // gui du lieu len Blynk (5s/lan)
#define ALERT_INTERVAL_MS    (5UL * 60UL * 1000UL) // 5 phut/canh bao (test nhanh: doi thanh 5000UL)
#define ALERT_TO_AUTO_COUNT     3                 // 3 lan canh bao lien tiep khong xu ly -> tu sang Auto
