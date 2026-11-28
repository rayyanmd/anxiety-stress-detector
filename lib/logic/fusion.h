#pragma once
#include <stdint.h>

struct SensorSnapshot {
  float cvScore = 0.0f;   // 0..1 dari laptop
  bool cvFresh = false;   // skor diterima < CV_FRESH_MS yang lalu
  float tempC = 0.0f;     // NaN bila DHT gagal
  float humidity = 0.0f;  // NaN bila DHT gagal
  bool isDark = false;
};

// 0..1: faktor kenyamanan lingkungan (panas, lembap, gelap).
float environmentScore(const SensorSnapshot& s);
// -1 bila skor CV basi/tidak ada; selain itu 0.8*cv + 0.2*env.
float fuseStress(const SensorSnapshot& s);

class StressDetector {
 public:
  // true bila fused >= STRESS_THRESHOLD bertahan >= SUSTAIN_MS dan tidak dalam cooldown.
  bool update(float fused, uint32_t nowMs);
  void markHandled(uint32_t nowMs);

 private:
  bool above_ = false;
  uint32_t aboveSince_ = 0;
  bool handled_ = false;
  uint32_t handledAt_ = 0;
};
