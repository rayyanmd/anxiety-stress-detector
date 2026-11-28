#pragma once
#include <stdint.h>

// Mendeteksi tepi tekan tombol yang stabil. update() mengembalikan true sekali per tekanan.
class Debouncer {
 public:
  explicit Debouncer(uint32_t debounceMs = 30);
  bool update(bool rawPressed, uint32_t nowMs);
  // Lupakan status; tombol yang sedang ditahan harus dilepas dulu sebelum terbaca lagi.
  void reset();

 private:
  uint32_t debounceMs_;
  bool lastRaw_ = false;
  uint32_t changedAt_ = 0;
  bool reported_ = false;
  bool needRelease_ = false;
};
