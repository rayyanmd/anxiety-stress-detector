#pragma once
#include <stdint.h>

// Mendeteksi tepi tekan tombol yang stabil. update() mengembalikan true sekali per tekanan.
class Debouncer {
 public:
  explicit Debouncer(uint32_t debounceMs = 30);
  bool update(bool rawPressed, uint32_t nowMs);
  // Sinkronkan dengan kondisi pin saat ini. Bila sedang tertekan, harus dilepas dulu
  // sebelum terbaca sebagai tekanan baru.
  void reset(bool rawPressedNow);

 private:
  uint32_t debounceMs_;
  bool lastRaw_ = false;     // nilai mentah terakhir
  uint32_t changedAt_ = 0;   // kapan nilai mentah terakhir berubah
  bool stable_ = false;      // status setelah debounce
  bool needRelease_ = false; // setelah reset(): abaikan sampai stabil dilepas
};
