#pragma once
#include <stdint.h>

constexpr uint8_t WRAP_MAX_COLS = 21;  // OLED 128px, font 6px

// Memotong teks per kata ke baris selebar `cols` (<= WRAP_MAX_COLS). Kata yang terlalu
// panjang dipotong paksa. Mengembalikan jumlah baris terisi (<= maxLines).
uint8_t wrapText(const char* text, uint8_t cols, char out[][WRAP_MAX_COLS + 1], uint8_t maxLines);
