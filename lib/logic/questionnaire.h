#pragma once
#include <stdint.h>

enum class QState { Idle, Asking, Done, Aborted };

class Questionnaire {
 public:
  void start(uint32_t nowMs);
  void answer(bool yes, uint32_t nowMs);
  void tick(uint32_t nowMs);  // Aborted bila tidak ada jawaban selama QUESTION_TIMEOUT_MS
  QState state() const { return state_; }
  uint8_t index() const { return index_; }
  uint8_t total() const;
  const char* currentQuestion() const;
  uint8_t yesCount() const { return yes_; }
  const char* recommendation() const;

 private:
  QState state_ = QState::Idle;
  uint8_t index_ = 0;
  uint8_t yes_ = 0;
  uint32_t lastActivity_ = 0;
};
