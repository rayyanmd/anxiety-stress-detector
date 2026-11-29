#pragma once
#include <Arduino.h>

// Pin map AI-Thinker ESP32-CAM, tanpa bentrok dengan kamera.
// Kamera memakai IO0 (XCLK), 5, 18, 19, 21, 22, 23, 25, 26, 27, 32, 34, 35, 36, 39:
// JANGAN sambungkan apa pun ke IO0. LED flash (IO4) tidak dipakai; IO4 jadi input LDR.
constexpr uint8_t PIN_BTN_YELLOW = 12; // Ya: tombol ke GND saja (tanpa resistor ke 3V3,
                                       // IO12 harus LOW saat boot)
constexpr uint8_t PIN_BTN_BLUE = 16;   // Tidak: tombol ke GND (CS PSRAM, PSRAM dimatikan)
constexpr uint8_t PIN_OLED_SDA = 13;
constexpr uint8_t PIN_OLED_SCL = 14;
constexpr uint8_t PIN_LDR = 4;         // pin DO modul LDR, dibaca digital (IO4 juga
                                       // basis transistor LED flash: LED bisa ikut redup menyala)
constexpr uint8_t PIN_DHT = 15;
constexpr uint8_t PIN_BUZZER = 2;      // buzzer aktif, HIGH = bunyi

// Level PIN_LDR yang berarti "gelap". Balik ke LOW bila terbalik.
constexpr int LDR_DARK_LEVEL = HIGH;
