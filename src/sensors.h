#pragma once
#include "fusion.h"

void sensorsBegin();
// Mengisi tempC, humidity (NaN bila gagal; DHT dibaca paling cepat tiap 2 s) dan isDark.
void readEnvironment(SensorSnapshot& s, uint32_t nowMs);
