#include <unity.h>
#include <cstring>
#include "questionnaire.h"

void setUp() {}
void tearDown() {}

static const char* REC_OK   = "Kamu baik-baik saja. Lanjutkan belajar!";
static const char* REC_MILD = "Stres ringan. Tarik napas 4-7-8 tiga kali.";
static const char* REC_HIGH = "Stres tinggi. Istirahat 10 menit, minum air.";

void test_flow_all_yes() {
  Questionnaire q;
  q.start(0);
  for (int i = 0; i < 5; i++) q.answer(true, 1000 * (i + 1));
  TEST_ASSERT_TRUE(q.state() == QState::Done);
  TEST_ASSERT_EQUAL(5, q.yesCount());
  TEST_ASSERT_EQUAL_STRING(REC_HIGH, q.recommendation());
}

void test_mixed() {
  Questionnaire q;
  q.start(0);
  bool a[5] = {true, false, true, false, false};
  for (int i = 0; i < 5; i++) q.answer(a[i], 1000 * (i + 1));
  TEST_ASSERT_TRUE(q.state() == QState::Done);
  TEST_ASSERT_EQUAL(2, q.yesCount());
  TEST_ASSERT_EQUAL_STRING(REC_MILD, q.recommendation());
}

void test_low_score_recommendation() {
  Questionnaire q;
  q.start(0);
  q.answer(true, 1);
  for (int i = 0; i < 4; i++) q.answer(false, 2 + i);
  TEST_ASSERT_EQUAL(1, q.yesCount());
  TEST_ASSERT_EQUAL_STRING(REC_OK, q.recommendation());
}

void test_question_order() {
  Questionnaire q;
  q.start(0);
  TEST_ASSERT_TRUE(q.state() == QState::Asking);
  TEST_ASSERT_EQUAL(5, q.total());
  TEST_ASSERT_EQUAL(0, q.index());
  TEST_ASSERT_EQUAL_STRING("Apakah kamu merasa tegang sekarang?", q.currentQuestion());
  q.answer(false, 10);
  TEST_ASSERT_EQUAL(1, q.index());
  TEST_ASSERT_EQUAL_STRING("Apakah kamu sulit fokus pada materi?", q.currentQuestion());
  q.answer(false, 20);
  TEST_ASSERT_EQUAL_STRING("Jantung berdebar atau napas cepat?", q.currentQuestion());
  q.answer(false, 30);
  TEST_ASSERT_EQUAL_STRING("Apakah kamu merasa khawatir berlebihan?", q.currentQuestion());
  q.answer(false, 40);
  TEST_ASSERT_EQUAL_STRING("Apakah kamu ingin istirahat sejenak?", q.currentQuestion());
}

void test_answer_after_done_ignored() {
  Questionnaire q;
  q.start(0);
  for (int i = 0; i < 5; i++) q.answer(false, i + 1);
  q.answer(true, 10);
  TEST_ASSERT_EQUAL(0, q.yesCount());
  TEST_ASSERT_TRUE(q.state() == QState::Done);
}

void test_timeout_aborts() {
  Questionnaire q;
  q.start(0);
  q.tick(59999);
  TEST_ASSERT_TRUE(q.state() == QState::Asking);
  q.tick(60000);
  TEST_ASSERT_TRUE(q.state() == QState::Aborted);

  Questionnaire r;
  r.start(0);
  r.answer(true, 30000);
  r.tick(89999);
  TEST_ASSERT_TRUE(r.state() == QState::Asking);
  r.tick(90000);
  TEST_ASSERT_TRUE(r.state() == QState::Aborted);
}

void test_restart_resets() {
  Questionnaire q;
  q.start(0);
  for (int i = 0; i < 5; i++) q.answer(true, i + 1);
  q.start(100);
  TEST_ASSERT_TRUE(q.state() == QState::Asking);
  TEST_ASSERT_EQUAL(0, q.index());
  TEST_ASSERT_EQUAL(0, q.yesCount());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_flow_all_yes);
  RUN_TEST(test_mixed);
  RUN_TEST(test_low_score_recommendation);
  RUN_TEST(test_question_order);
  RUN_TEST(test_answer_after_done_ignored);
  RUN_TEST(test_timeout_aborts);
  RUN_TEST(test_restart_resets);
  return UNITY_END();
}
