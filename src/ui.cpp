#include "ui.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <cmath>
#include "pins.h"
#include "textwrap.h"

namespace {
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool ok = false;
constexpr uint8_t LINE_H = 8;

void begin() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
}

// Menulis teks ter-wrap mulai baris `row`, maksimal `maxLines`.
void printWrapped(const char* text, uint8_t row, uint8_t maxLines) {
  char lines[8][WRAP_MAX_COLS + 1];
  uint8_t n = wrapText(text, WRAP_MAX_COLS, lines, maxLines > 8 ? 8 : maxLines);
  for (uint8_t i = 0; i < n; i++) {
    oled.setCursor(0, (row + i) * LINE_H);
    oled.print(lines[i]);
  }
}
}  // namespace

bool uiBegin() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  ok = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (ok) uiShowMessage("Memulai...", "");
  return ok;
}

void uiShowMonitoring(const SensorSnapshot& s, float fused, const char* ipText) {
  if (!ok) return;
  begin();
  oled.println(ipText);
  char buf[24];
  if (std::isnan(s.tempC)) oled.print("Suhu --  ");
  else { snprintf(buf, sizeof buf, "Suhu %.1fC  ", s.tempC); oled.print(buf); }
  if (std::isnan(s.humidity)) oled.println("RH --");
  else { snprintf(buf, sizeof buf, "RH %.0f%%", s.humidity); oled.println(buf); }
  oled.println(s.isDark ? "Cahaya: Gelap" : "Cahaya: Terang");
  oled.println();
  if (fused < 0) {
    oled.println("Wajah/CV: offline");
  } else {
    oled.setTextSize(2);
    snprintf(buf, sizeof buf, "Stres %d%%", (int)lroundf(fused * 100));
    oled.println(buf);
    oled.setTextSize(1);
  }
  oled.display();
}

void uiShowAlert() {
  if (!ok) return;
  begin();
  oled.setTextSize(2);
  oled.println("STRES");
  oled.println("TERDETEKSI");
  oled.setTextSize(1);
  oled.setCursor(0, 48);
  oled.println("Jawab pertanyaan");
  oled.display();
}

void uiShowQuestion(uint8_t index, uint8_t total, const char* text) {
  if (!ok) return;
  begin();
  oled.printf("Q%u/%u", index + 1, total);
  printWrapped(text, 2, 4);
  oled.setCursor(0, 56);
  oled.print("[Kuning]Ya [Biru]Tdk");
  oled.display();
}

void uiShowResult(uint8_t yesCount, uint8_t total, const char* recommendation) {
  if (!ok) return;
  begin();
  oled.printf("Hasil: %u/%u Ya", yesCount, total);
  printWrapped(recommendation, 2, 6);
  oled.display();
}

void uiShowMessage(const char* line1, const char* line2) {
  if (!ok) return;
  begin();
  printWrapped(line1, 2, 3);
  printWrapped(line2, 5, 3);
  oled.display();
}
