#pragma once
#include <Arduino.h>

bool cameraStart();   // false bila esp_camera_init gagal
bool cameraRunning();

bool wifiBegin(uint32_t timeoutMs);  // true bila tersambung
String wifiIpText();
int wifiRssi();  // dBm; 0 bila tidak tersambung
void serverBegin();
void serverHandle();

float cvLatestScore();
uint32_t cvLastUpdateMs();  // 0 = belum pernah menerima skor
void serverSetStatusJson(const String& json);
// Menyetel skor CV seolah datang dari /cv (dipakai perintah serial "cv 0.9" untuk uji).
void cvInject(float score);
