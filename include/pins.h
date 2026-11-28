#pragma once
#include <Arduino.h>

// Pin map sesuai wiring pengguna (AI-Thinker ESP32-CAM).
constexpr uint8_t PIN_BTN_YELLOW = 0;   // Ya    (juga XCLK kamera!)
constexpr uint8_t PIN_BTN_BLUE   = 16;  // Tidak (juga CS PSRAM, PSRAM dimatikan)
constexpr uint8_t PIN_OLED_SCL   = 12;
constexpr uint8_t PIN_OLED_SDA   = 13;
constexpr uint8_t PIN_LDR        = 14;  // dibaca digital (ADC2 tidak jalan saat WiFi aktif)
constexpr uint8_t PIN_DHT        = 15;
constexpr uint8_t PIN_BUZZER     = 2;   // buzzer aktif, HIGH = bunyi

// Level digitalRead(PIN_LDR) yang berarti "gelap". Balik ke LOW bila terbalik.
constexpr int LDR_DARK_LEVEL = HIGH;
