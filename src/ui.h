#pragma once
#include <stdint.h>
#include "fusion.h"

bool uiBegin();
void uiShowMonitoring(const SensorSnapshot& s, float fused, const char* ipText);
void uiShowAlert();
void uiShowQuestion(uint8_t index, uint8_t total, const char* text);
void uiShowResult(uint8_t yesCount, uint8_t total, const char* recommendation);
void uiShowMessage(const char* line1, const char* line2);
