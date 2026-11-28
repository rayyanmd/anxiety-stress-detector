#pragma once
#include <Arduino.h>

bool cameraStart();   // false bila esp_camera_init gagal
void cameraStop();    // deinit kamera lalu IO0 -> INPUT_PULLUP (tombol Kuning)
bool cameraRunning();

bool wifiBegin(uint32_t timeoutMs);  // true bila tersambung
String wifiIpText();
void serverBegin();
void serverHandle();

float cvLatestScore();
uint32_t cvLastUpdateMs();  // 0 = belum pernah menerima skor
void serverSetStatusJson(const String& json);
