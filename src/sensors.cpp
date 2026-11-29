#include "sensors.h"
#include <Arduino.h>
#include <DHT.h>
#include "driver/gpio.h"
#include "pins.h"

namespace {
DHT dht(PIN_DHT, DHT11);
constexpr uint32_t DHT_PERIOD_MS = 2000;
bool haveRead = false;
uint32_t lastReadMs = 0;
float cachedT = NAN;
float cachedH = NAN;
}  // namespace

void sensorsBegin() {
  // IO3 adalah RX Serial: jangan pinMode (itu melepas UART). Pad RX sudah input,
  // jadi cukup dibaca langsung lewat gpio_get_level.
  if (PIN_LDR != 3) pinMode(PIN_LDR, INPUT);
  dht.begin();
}

void readEnvironment(SensorSnapshot& s, uint32_t nowMs) {
  if (!haveRead || nowMs - lastReadMs >= DHT_PERIOD_MS) {
    haveRead = true;
    lastReadMs = nowMs;
    cachedT = dht.readTemperature();
    cachedH = dht.readHumidity();
  }
  s.tempC = cachedT;
  s.humidity = cachedH;
  s.isDark = gpio_get_level(static_cast<gpio_num_t>(PIN_LDR)) == LDR_DARK_LEVEL;
}
