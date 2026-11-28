#include <unity.h>
#include "textwrap.h"

void setUp() {}
void tearDown() {}

void test_wraps_on_spaces() {
  char out[4][WRAP_MAX_COLS + 1];
  uint8_t n = wrapText("Apakah kamu merasa tegang sekarang?", 21, out, 4);
  TEST_ASSERT_EQUAL(2, n);
  TEST_ASSERT_EQUAL_STRING("Apakah kamu merasa", out[0]);
  TEST_ASSERT_EQUAL_STRING("tegang sekarang?", out[1]);
}

void test_long_word_is_split() {
  char out[4][WRAP_MAX_COLS + 1];
  uint8_t n = wrapText("abcdefghijklmnopqrstuvwxyz", 21, out, 4);
  TEST_ASSERT_EQUAL(2, n);
  TEST_ASSERT_EQUAL_STRING("abcdefghijklmnopqrstu", out[0]);
  TEST_ASSERT_EQUAL_STRING("vwxyz", out[1]);
}

void test_max_lines_respected() {
  char out[2][WRAP_MAX_COLS + 1];
  uint8_t n = wrapText("a b c d e f g h", 3, out, 2);
  TEST_ASSERT_EQUAL(2, n);
  TEST_ASSERT_EQUAL_STRING("a b", out[0]);
  TEST_ASSERT_EQUAL_STRING("c d", out[1]);
}

void test_empty_text() {
  char out[2][WRAP_MAX_COLS + 1];
  TEST_ASSERT_EQUAL(0, wrapText("", 21, out, 2));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_wraps_on_spaces);
  RUN_TEST(test_long_word_is_split);
  RUN_TEST(test_max_lines_respected);
  RUN_TEST(test_empty_text);
  return UNITY_END();
}
