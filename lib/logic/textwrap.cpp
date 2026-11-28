#include "textwrap.h"
#include <string.h>

uint8_t wrapText(const char* text, uint8_t cols, char out[][WRAP_MAX_COLS + 1], uint8_t maxLines) {
  if (cols > WRAP_MAX_COLS) cols = WRAP_MAX_COLS;
  uint8_t line = 0;
  size_t len = 0;  // panjang baris berjalan
  const char* p = text;
  while (*p && line < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    size_t w = 0;
    while (p[w] && p[w] != ' ') w++;
    size_t need = len ? len + 1 + w : w;
    if (need <= cols) {
      if (len) out[line][len++] = ' ';
      memcpy(&out[line][len], p, w);
      len += w;
      out[line][len] = '\0';
      p += w;
    } else if (len) {
      line++;
      len = 0;
    } else {
      memcpy(out[line], p, cols);  // kata lebih panjang dari satu baris
      out[line][cols] = '\0';
      p += cols;
      line++;
    }
  }
  if (len && line < maxLines) line++;
  return line;
}
