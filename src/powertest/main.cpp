// Tes daya ESP32-CAM: menandakan board mendapat listrik dan dayanya kuat.
//
// Tanda yang terlihat:
//  - Saat boot: LED flash putih (IO4) berkedip cepat 3x.
//      Bila 3 kedipan cepat ini MUNCUL BERULANG, board terus reset -> daya tidak kuat.
//  - Selama hidup: LED merah kecil di board (IO33) berkedip tiap 0,5 s.
//  - OLED (bila tersambung): "DAYA OK", lama hidup, dan hasil tes beban.
//  - Tiap 10 s: scan WiFi (menyedot arus besar) sebagai tes beban.
//      Bila board reset saat scan, baterai/regulator tidak sanggup untuk WiFi + kamera.
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <Wire.h>
#include "pins.h"

namespace {
constexpr uint8_t PIN_LED_RED = 33;   // LED merah onboard, aktif LOW
constexpr uint8_t PIN_LED_FLASH = 4;  // LED flash putih, aktif HIGH

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool oledOk = false;
uint32_t loadTests = 0;
int lastNetworks = -1;

void showOled(uint32_t uptimeS) {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.println("DAYA OK");
  oled.setTextSize(1);
  oled.setCursor(0, 24);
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

  // Tanda boot: 3 kedipan cepat LED flash.
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_LED_FLASH, HIGH);
    delay(60);
    digitalWrite(PIN_LED_FLASH, LOW);
    delay(140);
  }
  Serial.printf("POWERTEST boot, reset reason=%d\n", (int)esp_reset_reason());

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Serial.printf("OLED %s\n", oledOk ? "OK" : "TIDAK DITEMUKAN");
  WiFi.mode(WIFI_STA);
  showOled(0);
}

void loop() {
  static uint32_t lastBlink = 0, lastLoad = 0;
  static bool ledOn = false;
  uint32_t now = millis();

  if (now - lastBlink >= 500) {
    lastBlink = now;
    ledOn = !ledOn;
    digitalWrite(PIN_LED_RED, ledOn ? LOW : HIGH);
    showOled(now / 1000);
  }

  if (now - lastLoad >= 10000) {
    lastLoad = now;
    Serial.println("Tes beban: scan WiFi...");
    lastNetworks = WiFi.scanNetworks();  // arus puncak tinggi
    loadTests++;
    Serial.printf("Tes beban %lu lulus, %d jaringan\n", (unsigned long)loadTests, lastNetworks);
    WiFi.scanDelete();
  }
}
