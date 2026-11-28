// Tes daya + diagnosis OLED ESP32-CAM, bisa dibaca TANPA serial.
//
// Saat boot: LED flash putih (IO4) berkedip cepat 3x.
//   Bila 3 kedipan ini MUNCUL BERULANG, board terus reset -> daya tidak kuat.
// Selama hidup: LED merah kecil di board (IO33) berkedip tiap 0,5 s.
//
// Hasil cek OLED diulang tiap 10 s lewat BUZZER (IO2) dan LED flash, jumlah bunyi:
//   1 bunyi panjang  -> OLED ditemukan, kabel benar. Layar menulis "DAYA OK".
//   2 bunyi          -> OLED hanya jalan bila SDA/SCL DITUKAR: kabelnya terbalik.
//                       Layar tetap dinyalakan dan menulis "SDA/SCL TERTUKAR".
//   4 bunyi cepat    -> Tidak ada perangkat I2C sama sekali: cek VCC OLED (ukur!),
//                       GND bersama, dan kabel SDA->IO13, SCL->IO12.
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <Wire.h>
#include "pins.h"

namespace {
constexpr uint8_t PIN_LED_RED = 33;   // LED merah onboard, aktif LOW
constexpr uint8_t PIN_LED_FLASH = 4;  // LED flash putih, aktif HIGH

enum class OledResult { Ok, Swapped, NotFound };

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
OledResult oledResult = OledResult::NotFound;
uint8_t oledAddr = 0;
uint32_t loadTests = 0;
int lastNetworks = -1;

// Cari OLED di alamat 0x3C/0x3D pada pasangan pin (sda, scl).
uint8_t probe(uint8_t sda, uint8_t scl) {
  Wire.end();
  Wire.begin(sda, scl);
  for (uint8_t addr : {0x3C, 0x3D}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) return addr;
  }
  return 0;
}

void detectOled() {
  oledAddr = probe(PIN_OLED_SDA, PIN_OLED_SCL);
  if (oledAddr) {
    oledResult = OledResult::Ok;
  } else {
    oledAddr = probe(PIN_OLED_SCL, PIN_OLED_SDA);  // coba kabel terbalik
    oledResult = oledAddr ? OledResult::Swapped : OledResult::NotFound;
  }
  if (oledResult != OledResult::NotFound) oled.begin(SSD1306_SWITCHCAPVCC, oledAddr);
  Serial.printf("OLED: %s addr=0x%02X\n",
                oledResult == OledResult::Ok ? "OK" : oledResult == OledResult::Swapped ? "SDA/SCL TERTUKAR" : "TIDAK DITEMUKAN",
                oledAddr);
}

void beep(uint32_t onMs, uint32_t offMs) {
  digitalWrite(PIN_BUZZER, HIGH);
  digitalWrite(PIN_LED_FLASH, HIGH);
  delay(onMs);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_FLASH, LOW);
  delay(offMs);
}

void signalResult() {
  switch (oledResult) {
    case OledResult::Ok:       beep(800, 200); break;
    case OledResult::Swapped:  beep(250, 250); beep(250, 250); break;
    case OledResult::NotFound: for (int i = 0; i < 4; i++) beep(80, 120); break;
  }
}

void showOled(uint32_t uptimeS) {
  if (oledResult == OledResult::NotFound) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.println("DAYA OK");
  oled.setTextSize(1);
  oled.setCursor(0, 20);
  if (oledResult == OledResult::Swapped) oled.println("SDA/SCL TERTUKAR!");
  oled.printf("Alamat OLED: 0x%02X\n", oledAddr);
  oled.printf("Hidup: %lus\n", (unsigned long)uptimeS);
  oled.printf("Tes beban: %lu lulus\n", (unsigned long)loadTests);
  if (lastNetworks >= 0) oled.printf("WiFi terlihat: %d\n", lastNetworks);
  oled.display();
}
}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_FLASH, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Tanda boot: 3 kedipan cepat LED flash (tanpa bunyi).
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_LED_FLASH, HIGH);
    delay(60);
    digitalWrite(PIN_LED_FLASH, LOW);
    delay(140);
  }
  Serial.printf("POWERTEST boot, reset reason=%d\n", (int)esp_reset_reason());

  delay(300);  // beri waktu OLED menyala sebelum dicek
  detectOled();
  delay(700);
  signalResult();
  WiFi.mode(WIFI_STA);
  showOled(0);
}

void loop() {
  static uint32_t lastBlink = 0, lastLoad = 0, lastSignal = 0;
  static bool ledOn = false;
  uint32_t now = millis();

  if (now - lastBlink >= 500) {
    lastBlink = now;
    ledOn = !ledOn;
    digitalWrite(PIN_LED_RED, ledOn ? LOW : HIGH);
    showOled(now / 1000);
  }

  if (now - lastSignal >= 10000) {
    lastSignal = now;
    signalResult();
  }

  if (now - lastLoad >= 15000) {
    lastLoad = now;
    Serial.println("Tes beban: scan WiFi...");
    lastNetworks = WiFi.scanNetworks();  // arus puncak tinggi
    loadTests++;
    Serial.printf("Tes beban %lu lulus, %d jaringan\n", (unsigned long)loadTests, lastNetworks);
    WiFi.scanDelete();
  }
}
