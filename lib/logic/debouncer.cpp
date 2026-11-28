#include "debouncer.h"

Debouncer::Debouncer(uint32_t debounceMs) : debounceMs_(debounceMs) {}

bool Debouncer::update(bool rawPressed, uint32_t nowMs) {
  if (rawPressed != lastRaw_) {
    lastRaw_ = rawPressed;
    changedAt_ = nowMs;
    reported_ = false;
  }
  if (nowMs - changedAt_ < debounceMs_) return false;
  if (!rawPressed) {
    needRelease_ = false;
    return false;
  }
  if (reported_ || needRelease_) return false;
  reported_ = true;
  return true;
}

void Debouncer::reset() {
  needRelease_ = true;
  reported_ = false;
}
