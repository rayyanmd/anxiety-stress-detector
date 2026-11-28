#include "debouncer.h"

Debouncer::Debouncer(uint32_t debounceMs) : debounceMs_(debounceMs) {}

bool Debouncer::update(bool rawPressed, uint32_t nowMs) {
  if (rawPressed != lastRaw_) {
    lastRaw_ = rawPressed;
    changedAt_ = nowMs;
  }
  if (nowMs - changedAt_ < debounceMs_ || rawPressed == stable_) return false;
  // Nilai mentah stabil >= debounceMs dan berbeda dari status stabil: status berganti.
  stable_ = rawPressed;
  if (!stable_) {
    needRelease_ = false;
    return false;
  }
  return !needRelease_;
}

void Debouncer::reset(bool rawPressedNow) {
  lastRaw_ = rawPressedNow;
  stable_ = rawPressedNow;
  needRelease_ = rawPressedNow;
}
