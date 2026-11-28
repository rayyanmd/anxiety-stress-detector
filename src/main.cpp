// Mode uji Task 5: sensor + OLED + buzzer.
#include <Arduino.h>
#include "buzzer.h"
#include "debouncer.h"
#include "pins.h"
#include "sensors.h"
#include "ui.h"

Debouncer blue(30);
uint32_t lastPrint = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_BLUE, INPUT_PULLUP);
  buzzerBegin();
  sensorsBegin();
  Serial.printf("OLED %s\n", uiBegin() ? "OK" : "TIDAK DITEMUKAN");
}

void loop() {
  uint32_t now = millis();
  if (blue.update(digitalRead(PIN_BTN_BLUE) == LOW, now)) {
    Serial.println("BIRU ditekan");
    buzzerAlert();
  }
  if (now - lastPrint >= 2000) {
    lastPrint = now;
    SensorSnapshot s;
    readEnvironment(s, now);
    Serial.printf("T=%.1f H=%.0f dark=%d ldrRaw=%d\n", s.tempC, s.humidity, s.isDark,
                  digitalRead(PIN_LDR));
    uiShowMonitoring(s, -1.0f, "Mode uji sensor");
  }
}
