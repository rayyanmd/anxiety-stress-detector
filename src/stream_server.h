#pragma once

// Stream MJPEG di http://<ip>:81/stream. Berjalan di task esp_http_server sendiri,
// jadi loop utama (sensor, tombol, OLED) tidak tertahan selama stream terbuka.
bool streamBegin();
