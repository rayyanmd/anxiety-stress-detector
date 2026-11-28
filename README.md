# Pendeteksi Anxiety & Stres Saat Belajar (ESP32-CAM)

ESP32-CAM memotret pelajar; skrip Python di laptop menganalisis wajah (laju kedip,
kerutan alis, gerakan kepala) dan mengirim skor stres ke ESP32. ESP32 menggabungkan
skor itu dengan suhu/kelembapan (DHT11) dan cahaya (LDR). Bila stres bertahan 10 detik,
buzzer berbunyi dan OLED menampilkan kuesioner: **Kuning = Ya**, **Biru = Tidak**.

## Pin

| Pin | Komponen |
|---|---|
| IO0 | Tombol Kuning (ke GND) = Ya |
| IO16 | Tombol Biru (ke GND) = Tidak |
| IO12 | OLED SCL |
| IO13 | OLED SDA |
| IO14 | LDR (dibaca digital) |
| IO15 | DHT11 data |
| IO2 | Buzzer aktif |

## Catatan hardware penting

1. **IO0 juga XCLK kamera.** Tombol Kuning hanya dibaca saat kuesioner; kamera dimatikan
   selama itu. Menahan tombol Kuning saat reset = mode download (normal).
2. **IO16 juga CS PSRAM.** PSRAM dimatikan, kamera memakai QVGA 320x240.
3. **IO12 menentukan tegangan flash saat boot.** Pull-up di modul OLED bisa membuat
   boot loop (`flash read err`). Solusi permanen (tidak bisa dibatalkan), jalankan sendiri:
   `espefuse.py --port /dev/cu.usbserial-XXX set_flash_voltage 3.3V`.
4. **IO14 adalah ADC2**, tidak bisa `analogRead` saat WiFi aktif. Pakai pin DO modul LDR
   (atur ambang di potensiometer). Bila terang/gelap terbalik, ubah `LDR_DARK_LEVEL`
   di `include/pins.h`.
5. DHT11 mengukur suhu **ruangan**, bukan suhu tubuh.

## Firmware

```bash
cp include/secrets.example.h include/secrets.h   # isi WiFi
pio run -e esp32cam -t upload && pio device monitor
pio test -e native                               # tes logika di laptop
```

Bila adaptor tidak punya auto-reset: sambungkan IO0 ke GND (tahan Kuning), tekan RESET, upload.

## Computer vision (laptop)

```bash
cd cv
uv venv --python 3.12 .venv && uv pip install -r requirements.txt
.venv/bin/python run.py --esp http://<IP-ESP32> --show
```

60 detik pertama adalah kalibrasi: duduk santai menghadap kamera.
