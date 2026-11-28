#include <Arduino.h>
#include "pins.h"

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_BUZZER, OUTPUT);
  Serial.println("BOOT OK");
  Serial.printf("psramFound=%d\n", psramFound() ? 1 : 0);
  digitalWrite(PIN_BUZZER, HIGH);
  delay(100);
  digitalWrite(PIN_BUZZER, LOW);
}

void loop() {}
