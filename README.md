# Pendeteksi Anxiety & Stres Saat Belajar (ESP32-CAM)

ESP32-CAM memotret pelajar; skrip Python di laptop menganalisis wajah (laju kedip,
kerutan alis, gerakan kepala) dan mengirim skor stres ke ESP32. ESP32 menggabungkan
skor itu dengan suhu/kelembapan (DHT11) dan cahaya (LDR). Bila stres bertahan 10 detik,
buzzer berbunyi dan OLED menampilkan kuesioner: **Kuning = Ya**, **Biru = Tidak**.

## Pin

| Pin | Komponen |
|---|---|
| IO12 | Tombol Kuning (ke GND) = Ya |
| IO16 | Tombol Biru (ke GND) = Tidak |
| IO13 | OLED SDA |
| IO14 | OLED SCL |
| U0R (IO3) | LDR, pin DO |
| IO15 | DHT11 data |
| IO2 | Buzzer aktif (+) |
| IO0, IO4 | **Kosongkan** (IO4 menyalakan LED flash) |

Semua VCC komponen ke **3.3V/VCC**, semua GND ke **GND** (GND harus satu jalur).

## Catatan hardware penting

1. **IO0 adalah XCLK kamera.** Apa pun yang disambung ke IO0 (kabel, tombol, OLED)
   membuat kamera gagal init (`/capture` → `camera off`). Biarkan kosong.
2. **IO16 juga CS PSRAM.** PSRAM dimatikan, kamera memakai QVGA 320x240.
3. **IO12 menentukan tegangan flash saat boot** dan harus LOW saat menyala. Tombol Kuning
   cukup ke GND (tanpa resistor pull-up ke 3V3); pull-up internal dinyalakan firmware.
4. **U0R (IO3) adalah RX serial.** Lepas board dari breadboard saat upload di MB.
   IO4 tidak bisa dipakai untuk LDR: transistor LED flash menarik tegangannya turun
   (selalu terbaca LOW) dan LED ikut menyala. Atur ambang di potensiometer modul LDR;
   bila terang/gelap terbalik, ubah `LDR_DARK_LEVEL` di `include/pins.h`.
5. DHT11 mengukur suhu **ruangan**, bukan suhu tubuh.

## Firmware

```bash
cp include/secrets.example.h include/secrets.h   # isi WiFi
pio run -e esp32cam -t upload && pio device monitor
pio test -e native                               # tes logika di laptop
```

Bila adaptor tidak punya auto-reset: sambungkan IO0 ke GND sementara, tekan RESET, upload, lalu lepas lagi.

## Computer vision (laptop)

```bash
cd cv
uv venv --python 3.12 .venv && uv pip install -r requirements.txt
.venv/bin/python run.py --esp http://<IP-ESP32> --show
```

60 detik pertama adalah kalibrasi: duduk santai menghadap kamera.

Live cam: buka `http://<IP-ESP32>:81/stream` di browser (stream MJPEG). `run.py` juga
membaca stream ini; `--capture` kembali ke `/capture` per foto (lambat).
