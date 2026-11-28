#include "questionnaire.h"
#include "config.h"

namespace {
const char* const QUESTIONS[] = {
    "Apakah kamu merasa tegang sekarang?",
    "Apakah kamu sulit fokus pada materi?",
    "Jantung berdebar atau napas cepat?",
    "Apakah kamu merasa khawatir berlebihan?",
    "Apakah kamu ingin istirahat sejenak?",
};
constexpr uint8_t COUNT = sizeof(QUESTIONS) / sizeof(QUESTIONS[0]);
}  // namespace

uint8_t Questionnaire::total() const { return COUNT; }

void Questionnaire::start(uint32_t nowMs) {
  state_ = QState::Asking;
  index_ = 0;
  yes_ = 0;
  lastActivity_ = nowMs;
}

void Questionnaire::answer(bool yes, uint32_t nowMs) {
  if (state_ != QState::Asking) return;
  if (yes) yes_++;
  lastActivity_ = nowMs;
  if (++index_ >= COUNT) state_ = QState::Done;
}

void Questionnaire::tick(uint32_t nowMs) {
  if (state_ == QState::Asking && nowMs - lastActivity_ >= QUESTION_TIMEOUT_MS)
    state_ = QState::Aborted;
}

const char* Questionnaire::currentQuestion() const {
  return index_ < COUNT ? QUESTIONS[index_] : "";
}

const char* Questionnaire::recommendation() const {
  if (yes_ <= 1) return "Kamu baik-baik saja. Lanjutkan belajar!";
  if (yes_ <= 3) return "Stres ringan. Tarik napas 4-7-8 tiga kali.";
  return "Stres tinggi. Istirahat 10 menit, minum air.";
}
