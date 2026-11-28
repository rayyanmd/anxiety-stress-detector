#include <unity.h>
#include <cmath>
#include "fusion.h"

void setUp() {}
void tearDown() {}

static SensorSnapshot snap(float cv, bool fresh, float t, float h, bool dark) {
  SensorSnapshot s;
  s.cvScore = cv; s.cvFresh = fresh; s.tempC = t; s.humidity = h; s.isDark = dark;
  return s;
}

void test_env_score() {
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 1.0f, environmentScore(snap(0, true, 32, 85, true)));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.0f, environmentScore(snap(0, true, 25, 50, false)));
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.5f, environmentScore(snap(0, true, 31, 50, false)));
}

void test_nan_dht_ignored() {
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.3f, environmentScore(snap(0, true, NAN, NAN, true)));
}

void test_fuse_values() {
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.66f, fuseStress(snap(0.7f, true, 31, 50, false)));
}

void test_stale_cv_never_triggers() {
  SensorSnapshot s = snap(0.9f, false, 35, 90, true);
  TEST_ASSERT_FLOAT_WITHIN(1e-4, -1.0f, fuseStress(s));
  StressDetector d;
  for (uint32_t t = 0; t <= 60000; t += 250) TEST_ASSERT_FALSE(d.update(fuseStress(s), t));
}

void test_sustain_required() {
  StressDetector d;
  for (uint32_t t = 0; t < 9999; t += 250) TEST_ASSERT_FALSE(d.update(0.7f, t));
  TEST_ASSERT_FALSE(d.update(0.7f, 9999));
  TEST_ASSERT_TRUE(d.update(0.7f, 10000));
}

void test_dip_resets_sustain() {
  StressDetector d;
  for (uint32_t t = 0; t <= 5000; t += 250) TEST_ASSERT_FALSE(d.update(0.7f, t));
  TEST_ASSERT_FALSE(d.update(0.5f, 5001));
  TEST_ASSERT_FALSE(d.update(0.7f, 5002));
  TEST_ASSERT_FALSE(d.update(0.7f, 15001));
  TEST_ASSERT_TRUE(d.update(0.7f, 15002));
}

void test_stale_resets_sustain() {
  StressDetector d;
  TEST_ASSERT_FALSE(d.update(0.9f, 0));
  TEST_ASSERT_FALSE(d.update(-1.0f, 5000));
  TEST_ASSERT_FALSE(d.update(0.9f, 6000));
  TEST_ASSERT_FALSE(d.update(0.9f, 15000));
  TEST_ASSERT_TRUE(d.update(0.9f, 16000));
}

void test_cooldown() {
  StressDetector d;
  d.update(0.9f, 0);
  TEST_ASSERT_TRUE(d.update(0.9f, 10000));
  d.markHandled(20000);
  bool fired = false;
  uint32_t firedAt = 0;
  for (uint32_t t = 20000; t <= 340000; t += 250) {
    if (d.update(0.9f, t)) { fired = true; firedAt = t; break; }
  }
  TEST_ASSERT_TRUE(fired);
  TEST_ASSERT_TRUE(firedAt >= 320000);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_env_score);
  RUN_TEST(test_nan_dht_ignored);
  RUN_TEST(test_fuse_values);
  RUN_TEST(test_stale_cv_never_triggers);
  RUN_TEST(test_sustain_required);
  RUN_TEST(test_dip_resets_sustain);
  RUN_TEST(test_stale_resets_sustain);
  RUN_TEST(test_cooldown);
  return UNITY_END();
}
