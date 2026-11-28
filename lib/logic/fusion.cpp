#include "fusion.h"
#include <cmath>
#include "config.h"

float environmentScore(const SensorSnapshot& s) {
  float e = 0.0f;
  if (!std::isnan(s.tempC) && s.tempC > 30.0f) e += 0.5f;
  if (!std::isnan(s.humidity) && s.humidity > 80.0f) e += 0.2f;
  if (s.isDark) e += 0.3f;
  return e > 1.0f ? 1.0f : e;
}

float fuseStress(const SensorSnapshot& s) {
  if (!s.cvFresh) return -1.0f;
  return 0.8f * s.cvScore + 0.2f * environmentScore(s);
}

bool StressDetector::update(float fused, uint32_t nowMs) {
  if (fused < STRESS_THRESHOLD) {
    above_ = false;
    return false;
  }
  if (!above_) {
    above_ = true;
    aboveSince_ = nowMs;
  }
  if (nowMs - aboveSince_ < SUSTAIN_MS) return false;
  if (handled_ && nowMs - handledAt_ < COOLDOWN_MS) return false;
  return true;
}

void StressDetector::markHandled(uint32_t nowMs) {
  handled_ = true;
  handledAt_ = nowMs;
  above_ = false;
}
