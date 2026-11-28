#include <unity.h>
#include "debouncer.h"

void setUp() {}
void tearDown() {}

static int countPresses(Debouncer& d, bool raw, uint32_t from, uint32_t to, uint32_t step,
                        uint32_t* firstAt = nullptr) {
  int n = 0;
  for (uint32_t t = from; t <= to; t += step) {
    if (d.update(raw, t)) {
      if (n == 0 && firstAt) *firstAt = t;
      n++;
    }
  }
  return n;
}

void test_single_clean_press() {
  Debouncer d(30);
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(1, countPresses(d, true, 0, 100, 5, &at));
  TEST_ASSERT_TRUE(at >= 30);
}

void test_bounce_ignored() {
  Debouncer d(30);
  int n = 0;
  for (uint32_t t = 0; t <= 25; t += 5) n += d.update((t / 5) % 2 == 0, t) ? 1 : 0;
  n += countPresses(d, false, 30, 200, 5);
  TEST_ASSERT_EQUAL(0, n);
}

void test_hold_gives_single_press() {
  Debouncer d(30);
  TEST_ASSERT_EQUAL(1, countPresses(d, true, 0, 2000, 5));
}

void test_two_presses() {
  Debouncer d(30);
  int n = countPresses(d, true, 0, 100, 5);
  n += countPresses(d, false, 105, 200, 5);
  n += countPresses(d, true, 205, 300, 5);
  TEST_ASSERT_EQUAL(2, n);
}

void test_reset_clears_held() {
  Debouncer d(30);
  TEST_ASSERT_EQUAL(1, countPresses(d, true, 0, 100, 5));
  d.reset();
  TEST_ASSERT_EQUAL(0, countPresses(d, true, 105, 1000, 5));
  countPresses(d, false, 1005, 1100, 5);
  TEST_ASSERT_EQUAL(1, countPresses(d, true, 1105, 1200, 5));
}

void test_reset_while_held_from_start() {
  // Tombol sudah ditahan sebelum reset (mis. dari fase sebelumnya) -> tidak terbaca.
  Debouncer d(30);
  d.reset();
  TEST_ASSERT_EQUAL(0, countPresses(d, true, 0, 500, 5));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_single_clean_press);
  RUN_TEST(test_bounce_ignored);
  RUN_TEST(test_hold_gives_single_press);
  RUN_TEST(test_two_presses);
  RUN_TEST(test_reset_clears_held);
  RUN_TEST(test_reset_while_held_from_start);
  return UNITY_END();
}
