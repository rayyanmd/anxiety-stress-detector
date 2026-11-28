# Pendeteksi Anxiety & Stres Saat Belajar — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** ESP32-CAM memantau pelajar lewat kamera (dianalisis computer vision di laptop) dibantu suhu/kelembapan (DHT11) dan cahaya (LDR); bila stres terdeteksi, buzzer berbunyi lalu OLED menampilkan kuesioner Ya/Tidak yang dijawab dengan dua tombol.

**Architecture:** ESP32-CAM tidak sanggup menjalankan model wajah/ekspresi secara andal, jadi tugas dibagi dua. **Firmware** (PlatformIO, Arduino) melayani foto JPEG lewat HTTP `/capture`, menerima skor CV lewat `/cv`, membaca sensor, menggabungkan skor (fusion), dan menjalankan mesin status MONITORING → ALERT → KUESIONER → HASIL. **Skrip Python** di laptop mengambil foto, menghitung indikator stres dengan MediaPipe Face Mesh (laju kedip, kerutan alis, gerakan kepala) dibandingkan baseline pribadi, lalu mengirim skor 0..1 ke ESP32. Logika murni (debounce, fusion, detektor, kuesioner) ada di `lib/logic/` agar bisa dites di laptop (`pio test -e native`).

**Tech Stack:** PlatformIO + Arduino-ESP32, `esp32-camera`, `WebServer`, Adafruit SSD1306 + GFX, Adafruit DHT sensor library, Unity (tes native); Python 3.12, opencv-python, mediapipe, numpy, requests, pytest.

**Spec:** Pesan pengguna tanggal 2026-11-28 (pin map + deskripsi fitur), dirangkum di bagian "Kebutuhan & Keputusan Hardware" di bawah. Belum ada dokumen spec terpisah.

## Kebutuhan & Keputusan Hardware

Pin map dari pengguna (tidak diubah):

| Pin | Komponen |
|---|---|
| IO0 | Push button Kuning (ke GND) = **Ya** |
| IO16 | Push button Biru (ke GND) = **Tidak** |
| IO12 | OLED SCK/SCL |
| IO13 | OLED SDA |
| IO14 | Sensor LDR |
| IO15 | DHT11 data |
| IO2 | Buzzer (aktif, HIGH = bunyi) |

Asumsi: board **AI-Thinker ESP32-CAM** (kamera OV2640), OLED **SSD1306 128x64 I2C alamat 0x3C**, buzzer **aktif**, tombol menghubungkan pin ke GND (pakai pull-up internal).

Konflik pin yang harus ditangani (bukan opsional — tanpa ini sistem tidak jalan):

1. **IO0 = XCLK kamera** di AI-Thinker. Tombol Kuning tidak bisa dibaca selama kamera aktif. **Keputusan:** kamera dimatikan (`esp_camera_deinit()`) saat masuk ALERT, IO0 dijadikan `INPUT_PULLUP` selama kuesioner, lalu kamera dinyalakan lagi. Menahan tombol Kuning saat reset = masuk mode download (normal, bukan bug).
2. **IO16 = CS PSRAM** di ESP32-CAM. **Keputusan:** PSRAM dimatikan (`build_unflags = -DBOARD_HAS_PSRAM`), frame buffer di DRAM, resolusi QVGA 320x240 JPEG, 1 frame buffer.
3. **IO12 = strapping pin tegangan flash.** Pull-up di modul OLED membuat IO12 HIGH saat boot → flash 1.8 V → boot loop. **Keputusan:** cek dulu di Task 1; bila boot loop, pengguna sendiri menjalankan `espefuse.py set_flash_voltage 3.3V` (permanen, tidak bisa dibatalkan).
4. **IO14 = ADC2.** ADC2 tidak bisa dipakai saat WiFi aktif. **Keputusan:** LDR dibaca **digital** (`digitalRead`): pakai pin DO modul LDR (atur ambang dengan potensiometer) atau pembagi tegangan LDR+resistor. `LOW`/`HIGH` mana yang berarti gelap ditentukan konstanta `LDR_DARK_LEVEL`.
5. DHT11 mengukur **suhu ruangan**, bukan suhu tubuh — dipakai sebagai faktor kenyamanan lingkungan, bobotnya kecil.

## Global Constraints

- PSRAM mati: `build_unflags = -DBOARD_HAS_PSRAM -mfix-esp32-psram-cache-issue`; kamera `FRAMESIZE_QVGA`, `PIXFORMAT_JPEG`, `fb_count = 1`, `fb_location = CAMERA_FB_IN_DRAM`, `jpeg_quality = 12`, `xclk_freq_hz = 20000000`.
- Pin kamera AI-Thinker: PWDN 32, RESET -1, XCLK 0, SIOD 26, SIOC 27, Y9 35, Y8 34, Y7 39, Y6 36, Y5 21, Y4 19, Y3 18, Y2 5, VSYNC 25, HREF 23, PCLK 22.
- I2C OLED: `Wire.begin(13 /*SDA*/, 12 /*SCL*/)`.
- Semua teks layar dalam Bahasa Indonesia, ukuran teks 1 (maks 21 karakter per baris, 8 baris), word-wrap dikerjakan `ui`.
- Kredensial WiFi hanya di `include/secrets.h` (masuk `.gitignore`); repo menyimpan `include/secrets.example.h`.
- Python pakai venv Python **3.12** (mediapipe belum mendukung 3.15 yang terpasang di sistem).
- Ambang & waktu (dipakai di beberapa task, nilainya persis ini):
  - `STRESS_THRESHOLD = 0.6`, `SUSTAIN_MS = 10000`, `COOLDOWN_MS = 300000`, `CV_FRESH_MS = 5000`
  - `QUESTION_TIMEOUT_MS = 60000`, `RESULT_SHOW_MS = 8000`, `DEBOUNCE_MS = 30`
  - Baseline CV: 60 detik pertama; ambang EAR kedip `0.21`, minimal 2 frame berturut-turut.

## Review Focus

1. **Wajah tidak terlihat** (pengguna pergi/menunduk): Python tidak mengirim skor → setelah 5 s skor dianggap basi → tidak pernah memicu alarm; OLED menulis "Wajah/CV: offline". Dites di Task 3 (`test_stale_cv_never_triggers`) dan Task 8 (`test_process_frame_no_face_returns_none`).
2. **Laptop/WiFi putus**: sama dengan di atas — tidak boleh alarm palsu, tidak boleh crash. Dites di Task 3 dan Task 10 (`test_post_score_swallows_connection_error`).
3. **Kuesioner tidak dijawab**: setelah 60 s tanpa jawaban kembali ke MONITORING dan kamera hidup lagi. Dites di Task 4 (`test_timeout_aborts`).
4. **Tombol ditahan / memantul**: satu tekan = satu jawaban; menahan 2 s tidak menjawab beberapa pertanyaan. Dites di Task 2 (`test_hold_gives_single_press`).
5. **DHT11 gagal baca (NaN)**: komponen suhu/kelembapan diabaikan, tidak crash, layar menulis "--". Dites di Task 3 (`test_nan_dht_ignored`).

---

### Task 1: Scaffold proyek & boot smoke test

**Files:**
- Create: `platformio.ini`, `include/pins.h`, `include/secrets.example.h`, `.gitignore`, `src/main.cpp`, `README.md`

**Interfaces:**
- Produces: konstanta di `include/pins.h`: `PIN_BTN_YELLOW=0`, `PIN_BTN_BLUE=16`, `PIN_OLED_SCL=12`, `PIN_OLED_SDA=13`, `PIN_LDR=14`, `PIN_DHT=15`, `PIN_BUZZER=2`, `LDR_DARK_LEVEL=HIGH`. `secrets.h` mendefinisikan `WIFI_SSID`, `WIFI_PASS`.

- [ ] **Step 1: Pasang tool & init git**

```bash
brew install platformio uv
cd /Users/rayyan/Projects/anxiety-stress-detector && git init
```

- [ ] **Step 2: Tulis `platformio.ini`** dengan dua env:
  - `[env:esp32cam]`: `platform = espressif32`, `board = esp32cam`, `framework = arduino`, `monitor_speed = 115200`, `build_unflags` sesuai Global Constraints, `lib_deps = adafruit/Adafruit SSD1306, adafruit/Adafruit GFX Library, adafruit/DHT sensor library, adafruit/Adafruit Unified Sensor`.
  - `[env:native]`: `platform = native`, `test_build_src = no`, `build_flags = -std=c++17`.
  - `.gitignore`: `.pio/`, `include/secrets.h`, `.venv/`, `__pycache__/`, `logs/`.

- [ ] **Step 3: `src/main.cpp` sementara** — `setup()` mencetak `"BOOT OK"` dan `psramFound()` ke Serial, membunyikan buzzer 100 ms; `loop()` kosong.

- [ ] **Step 4: Upload dengan OLED TERPASANG dan cek boot**

Run: `pio run -e esp32cam -t upload && pio device monitor`
Expected: `BOOT OK` dan `psramFound=0`, buzzer bunyi sekali.
Jika yang muncul boot loop / `flash read err, 1000`: konflik IO12 (lihat Keputusan 3). Berhenti dan minta pengguna memutuskan menjalankan `espefuse.py --port <port> set_flash_voltage 3.3V` sendiri (permanen). Jangan dijalankan oleh agent.

- [ ] **Step 5: README** berisi tabel pin, 5 keputusan hardware di atas, dan cara upload (tahan IO0 ke GND saat reset bila pakai adaptor tanpa auto-reset).

- [ ] **Step 6: Commit**

```bash
git add -A && git commit -m "chore: scaffold PlatformIO project for ESP32-CAM"
```

---

### Task 2: Debouncer tombol (native TDD)

**Files:**
- Create: `lib/logic/debouncer.h`, `lib/logic/debouncer.cpp`
- Test: `test/test_debouncer/test_main.cpp`

**Interfaces:**
- Produces: `class Debouncer { public: explicit Debouncer(uint32_t debounceMs = 30); bool update(bool rawPressed, uint32_t nowMs); void reset(); };` — `update` mengembalikan `true` **sekali** pada tepi tekan yang sudah stabil ≥ `debounceMs`. `reset()` menghapus status (dipakai saat masuk kuesioner agar tekanan lama tidak terbaca).

- [ ] **Step 1: Tulis tes gagal**
  - `test_single_clean_press`: raw true di t=0..100 (langkah 5 ms) → tepat 1 `true`, muncul di t≥30.
  - `test_bounce_ignored`: raw berganti true/false tiap 5 ms selama 25 ms lalu false → 0 `true`.
  - `test_hold_gives_single_press`: raw true t=0..2000 → tepat 1 `true`.
  - `test_two_presses`: tekan 0–100, lepas 100–200, tekan 200–300 → 2 `true`.
  - `test_reset_clears_held`: tahan, `reset()`, tetap tahan → tidak ada `true` baru sampai dilepas lalu ditekan lagi.

- [ ] **Step 2: Jalankan** `pio test -e native -f test_debouncer` → FAIL (header belum ada).
- [ ] **Step 3: Implementasi** `Debouncer` (simpan state terakhir, waktu perubahan, flag sudah-dilaporkan; setelah `reset()` butuh lepas dulu).
- [ ] **Step 4: Jalankan** `pio test -e native -f test_debouncer` → 5 PASS.
- [ ] **Step 5: Commit** `git commit -am "feat(logic): button debouncer"` (sertakan file baru dengan `git add lib test`).

---

### Task 3: Fusion skor & detektor stres (native TDD)

**Files:**
- Create: `lib/logic/fusion.h`, `lib/logic/fusion.cpp`, `lib/logic/config.h`
- Test: `test/test_fusion/test_main.cpp`

**Interfaces:**
- Produces:
  - `config.h`: semua konstanta ambang/waktu dari Global Constraints sebagai `constexpr`.
  - `struct SensorSnapshot { float cvScore; bool cvFresh; float tempC; float humidity; bool isDark; };`
  - `float environmentScore(const SensorSnapshot& s);` — 0..1: `+0.5` bila `tempC > 30`, `+0.2` bila `humidity > 80`, `+0.3` bila `isDark`; NaN diabaikan; di-clamp ke 1.
  - `float fuseStress(const SensorSnapshot& s);` — `-1.0f` bila `!cvFresh`; selain itu `0.8f*cvScore + 0.2f*environmentScore(s)`.
  - `class StressDetector { public: bool update(float fused, uint32_t nowMs); void markHandled(uint32_t nowMs); };` — `true` bila `fused >= 0.6` terus-menerus selama ≥ `SUSTAIN_MS` dan sudah ≥ `COOLDOWN_MS` sejak `markHandled` terakhir (pemicu pertama tidak butuh cooldown). Nilai di bawah ambang atau `-1` mereset hitungan sustain.

- [ ] **Step 1: Tulis tes gagal**
  - `test_env_score`: `{_,_,32,85,true}` → `1.0` (0.5+0.2+0.3); `{_,_,25,50,false}` → `0.0`; `{_,_,31,50,false}` → `0.5`.
  - `test_nan_dht_ignored`: `tempC=NAN, humidity=NAN, isDark=true` → `environmentScore == 0.3`.
  - `test_fuse_values`: cv 0.7, env 0.5 → `0.66` (toleransi 1e-4).
  - `test_stale_cv_never_triggers`: `cvFresh=false` → `fuseStress == -1`; detektor diberi -1 selama 60 s → tak pernah `true`.
  - `test_sustain_required`: 0.7 dari t=0; `update` di t=9999 → false, t=10000 → true.
  - `test_dip_resets_sustain`: 0.7 t=0..5000, 0.5 di t=5001, 0.7 lagi → baru `true` di t=15001.
  - `test_cooldown`: setelah trigger + `markHandled(20000)`, 0.9 terus → false sampai t<320000, true pada sustain pertama yang selesai ≥ 320000.

- [ ] **Step 2: Jalankan** `pio test -e native -f test_fusion` → FAIL.
- [ ] **Step 3: Implementasi** sesuai Interfaces.
- [ ] **Step 4: Jalankan** `pio test -e native` → semua PASS (termasuk Task 2).
- [ ] **Step 5: Commit** `feat(logic): sensor fusion and sustained stress detector`.

---

### Task 4: Kuesioner (native TDD)

**Files:**
- Create: `lib/logic/questionnaire.h`, `lib/logic/questionnaire.cpp`
- Test: `test/test_questionnaire/test_main.cpp`

**Interfaces:**
- Produces:
  - `enum class QState { Idle, Asking, Done, Aborted };`
  - `class Questionnaire { public: void start(uint32_t nowMs); void answer(bool yes, uint32_t nowMs); void tick(uint32_t nowMs); QState state() const; uint8_t index() const; uint8_t total() const; const char* currentQuestion() const; uint8_t yesCount() const; const char* recommendation() const; };`
  - `tick` membuat state `Aborted` bila tidak ada jawaban selama `QUESTION_TIMEOUT_MS` sejak `start` atau jawaban terakhir.
- Teks pertanyaan (persis, urutan ini):
  1. "Apakah kamu merasa tegang sekarang?"
  2. "Apakah kamu sulit fokus pada materi?"
  3. "Jantung berdebar atau napas cepat?"
  4. "Apakah kamu merasa khawatir berlebihan?"
  5. "Apakah kamu ingin istirahat sejenak?"
- Rekomendasi berdasarkan `yesCount`: 0–1 → "Kamu baik-baik saja. Lanjutkan belajar!"; 2–3 → "Stres ringan. Tarik napas 4-7-8 tiga kali."; 4–5 → "Stres tinggi. Istirahat 10 menit, minum air."

- [ ] **Step 1: Tulis tes gagal**
  - `test_flow_all_yes`: start, 5× `answer(true)` → `Done`, `yesCount==5`, rekomendasi stres tinggi.
  - `test_mixed`: Y,T,Y,T,T → `yesCount==2`, rekomendasi stres ringan.
  - `test_question_order`: `currentQuestion()` setelah start == pertanyaan 1; setelah satu jawaban == pertanyaan 2; `index()` 0 lalu 1, `total()==5`.
  - `test_answer_after_done_ignored`: jawaban ke-6 tidak mengubah `yesCount`.
  - `test_timeout_aborts`: start t=0, `tick(59999)` → `Asking`, `tick(60000)` → `Aborted`; jawaban di t=30000 menggeser batas ke 90000.
- [ ] **Step 2: Jalankan** `pio test -e native -f test_questionnaire` → FAIL.
- [ ] **Step 3: Implementasi.**
- [ ] **Step 4: Jalankan** `pio test -e native` → semua PASS.
- [ ] **Step 5: Commit** `feat(logic): yes/no stress questionnaire`.

---

### Task 5: Driver sensor, OLED, buzzer (verifikasi di hardware)

**Files:**
- Create: `src/sensors.h/.cpp`, `src/ui.h/.cpp`, `src/buzzer.h/.cpp`
- Modify: `src/main.cpp` (mode uji sementara)

**Interfaces:**
- Consumes: `SensorSnapshot` (Task 3), `pins.h` (Task 1).
- Produces:
  - `void sensorsBegin(); void readEnvironment(SensorSnapshot& s, uint32_t nowMs);` — mengisi `tempC`, `humidity` (DHT11 dibaca paling cepat tiap 2000 ms, nilai terakhir di-cache, NaN bila gagal) dan `isDark = digitalRead(PIN_LDR) == LDR_DARK_LEVEL`. Tidak menyentuh `cvScore`/`cvFresh`.
  - `bool uiBegin(); void uiShowMonitoring(const SensorSnapshot& s, float fused, const char* ipText); void uiShowAlert(); void uiShowQuestion(uint8_t index, uint8_t total, const char* text); void uiShowResult(uint8_t yesCount, uint8_t total, const char* recommendation); void uiShowMessage(const char* line1, const char* line2);`
  - Layout monitoring: baris 1 IP, baris 2 `Suhu 27.0C  RH 60%` (atau `--`), baris 3 `Cahaya: Terang/Gelap`, baris 4 `Stres: 42%` atau `Wajah/CV: offline` bila `fused < 0`. Layar pertanyaan: `Q2/5` di atas, teks ter-wrap, baris bawah `[Kuning]Ya  [Biru]Tidak`.
  - `void buzzerBegin(); void buzzerAlert();` — 3 bunyi 200 ms on / 200 ms off (blocking ±1,2 s, boleh karena kamera sedang mati).

- [ ] **Step 1: Implementasi ketiga modul.**
- [ ] **Step 2: `main.cpp` mode uji**: tiap 2 s cetak snapshot ke Serial dan tampilkan `uiShowMonitoring` dengan `fused=-1`; tombol Biru (IO16) → `buzzerAlert()`.
- [ ] **Step 3: Verifikasi**

Run: `pio run -e esp32cam -t upload && pio device monitor`
Expected: OLED menampilkan suhu/RH masuk akal (bukan `--`), menutup LDR mengubah "Terang" → "Gelap" (jika terbalik, ubah `LDR_DARK_LEVEL`), tekan Biru → 3 bunyi, layar menulis `Wajah/CV: offline`.

- [ ] **Step 4: Commit** `feat: sensor, OLED and buzzer drivers`.

---

### Task 6: Kamera + HTTP server

**Files:**
- Create: `src/camera_server.h/.cpp`

**Interfaces:**
- Produces:
  - `bool cameraStart();` (konfigurasi persis Global Constraints; kembalikan `false` bila `esp_camera_init` gagal) dan `void cameraStop();` (`esp_camera_deinit()`, lalu `pinMode(PIN_BTN_YELLOW, INPUT_PULLUP)`).
  - `bool cameraRunning();`
  - `void serverBegin(); void serverHandle();`
  - `float cvLatestScore(); uint32_t cvLastUpdateMs();` — diisi oleh `/cv`.
  - `void serverSetStatusJson(const String& json);` — `main` menyetel isi `/status`.
- Endpoint:
  - `GET /capture` → `image/jpeg` dari `esp_camera_fb_get()`; `503` teks `camera off` bila kamera mati (saat kuesioner).
  - `GET /cv?score=0.72` → simpan skor (di-clamp 0..1) + `millis()`, balas `200 ok`; `400` bila parameter hilang/bukan angka.
  - `GET /status` → JSON terakhir dari `main`.

- [ ] **Step 1: Implementasi**; WiFi `WIFI_STA` dengan `secrets.h`, cetak IP ke Serial.
- [ ] **Step 2: `main.cpp` uji**: `cameraStart()`, `serverBegin()`; tombol Biru men-toggle `cameraStop()`/`cameraStart()`.
- [ ] **Step 3: Verifikasi dari laptop**

```bash
curl -s -o /tmp/frame.jpg -w "%{http_code} %{size_download}\n" http://<IP>/capture
```
Expected: `200` dan ukuran 5–20 KB; `open /tmp/frame.jpg` memperlihatkan gambar. `curl "http://<IP>/cv?score=abc"` → `400`; `?score=0.5` → `200`. Setelah tekan Biru, `/capture` → `503`; tekan lagi → `200` (kamera hidup ulang tanpa reboot, ulangi 5×).

- [ ] **Step 4: Commit** `feat: camera capture server and cv score endpoint`.

---

### Task 7: Mesin status utama firmware

**Files:**
- Modify: `src/main.cpp` (ganti seluruh mode uji)

**Interfaces:**
- Consumes: semua yang di-Produce Task 2–6.
- State: `MONITORING → ALERT → QUESTIONS → RESULT → MONITORING`.
  - MONITORING (loop tiap 250 ms): `cvFresh = millis() - cvLastUpdateMs() < CV_FRESH_MS` (dan pernah ada update), `fused = fuseStress()`, `uiShowMonitoring` tiap 1 s, `detector.update()` → true ⇒ ALERT.
  - ALERT: `cameraStop()`, `uiShowAlert()` ("Stres terdeteksi! Jawab pertanyaan"), `buzzerAlert()`, `debYellow.reset()`, `debBlue.reset()`, `q.start()` ⇒ QUESTIONS.
  - QUESTIONS: Kuning → `answer(true)`, Biru → `answer(false)`, `q.tick()`; `Done` ⇒ RESULT; `Aborted` ⇒ `uiShowMessage("Tidak ada jawaban","Kembali memantau")` 3 s, `detector.markHandled()`, `cameraStart()` ⇒ MONITORING.
  - RESULT: `uiShowResult` selama `RESULT_SHOW_MS`, `detector.markHandled()`, `cameraStart()` ⇒ MONITORING.
  - `/status` JSON: `{"state":"MONITORING","fused":0.42,"cv":0.5,"cvFresh":true,"temp":27.0,"hum":60,"dark":false,"lastYes":2,"lastTotal":5}` (`temp`/`hum` = `null` bila NaN).
  - Bila `cameraStart()` gagal saat kembali: coba ulang tiap 2 s dan tampilkan `uiShowMessage("Kamera error","Mencoba ulang...")`.

- [ ] **Step 1: Implementasi.**
- [ ] **Step 2: Verifikasi tanpa Python** — simulasi skor dari laptop:

```bash
for i in $(seq 1 15); do curl -s "http://<IP>/cv?score=0.9"; sleep 1; done
```
Expected: sekitar detik ke-10 buzzer bunyi 3×, OLED menampilkan `Q1/5`; jawab 5 pertanyaan → layar hasil 8 s → kembali monitoring, `/capture` kembali `200`. Ulangi loop curl → tidak ada alarm (cooldown 5 menit). Reset board, picu lagi, jangan jawab → setelah 60 s kembali memantau. Hentikan curl → layar `Wajah/CV: offline` dalam 5 s.

- [ ] **Step 3: Commit** `feat: main detection and questionnaire state machine`.

---

### Task 8: Fitur computer vision Python (pytest)

**Files:**
- Create: `cv/requirements.txt`, `cv/stress_cv/__init__.py`, `cv/stress_cv/features.py`
- Test: `cv/tests/test_features.py`

**Interfaces:**
- Produces (di `stress_cv.features`):
  - `LEFT_EYE = [33, 160, 158, 133, 153, 144]`, `RIGHT_EYE = [362, 385, 387, 263, 373, 380]`, `BROW_INNER = (55, 285)`, `EYE_OUTER = (33, 263)`, `NOSE_TIP = 1`.
  - `def eye_aspect_ratio(pts: np.ndarray, idx: list[int]) -> float` — `(|p2-p6| + |p3-p5|) / (2|p1-p4|)`, `pts` berbentuk `(N, 2)`.
  - `def brow_ratio(pts: np.ndarray) -> float` — jarak alis-dalam ÷ jarak sudut mata luar (mengecil saat mengerutkan alis).
  - `class BlinkCounter: update(ear: float, t: float) -> None; rate_per_min(now: float) -> float` — kedip dihitung saat EAR < 0.21 selama ≥ 2 frame lalu naik lagi; jendela 60 s.
  - `class HeadMotion: update(nose_xy: tuple[float, float], interocular: float, t: float) -> None; motion(now: float) -> float` — rata-rata perpindahan hidung antar-frame ÷ jarak antar-mata, jendela 10 s.
  - `@dataclass FrameFeatures: ear: float; brow: float; nose: tuple[float, float]; interocular: float`
  - `def process_frame(jpeg: bytes, mesh) -> FrameFeatures | None` — decode dengan `cv2.imdecode`, jalankan `mesh.process` (MediaPipe FaceMesh, `max_num_faces=1`), `None` bila decode gagal atau tidak ada wajah.

- [ ] **Step 1: Siapkan venv**

```bash
cd /Users/rayyan/Projects/anxiety-stress-detector/cv && uv venv --python 3.12 .venv && uv pip install -r requirements.txt
```
`requirements.txt`: `opencv-python`, `mediapipe`, `numpy`, `requests`, `pytest`.

- [ ] **Step 2: Tulis tes gagal**
  - `test_ear_known_value`: titik p1=(0,0), p4=(4,0), p2=(1,1), p6=(1,-1), p3=(3,1), p5=(3,-1) → EAR `0.5`.
  - `test_brow_ratio`: alis dalam berjarak 2, mata luar berjarak 8 → `0.25`.
  - `test_blink_counted_once`: EAR 0.3,0.15,0.15,0.3 → `rate_per_min` = 1.
  - `test_single_low_frame_not_blink`: 0.3,0.15,0.3 → 0.
  - `test_blink_window_expires`: kedip di t=0, `rate_per_min(61)` → 0.
  - `test_head_motion`: hidung bergeser 1 px per frame, interocular 10 → `motion ≈ 0.1`.
  - `test_process_frame_no_face_returns_none`: JPEG hitam polos 320x240 → `None`; bytes rusak `b"xx"` → `None`.
- [ ] **Step 3: Jalankan** `.venv/bin/pytest tests/test_features.py -v` → FAIL.
- [ ] **Step 4: Implementasi.**
- [ ] **Step 5: Jalankan** → semua PASS.
- [ ] **Step 6: Commit** `feat(cv): facial stress features`.

---

### Task 9: Baseline & skor stres CV (pytest)

**Files:**
- Create: `cv/stress_cv/scoring.py`
- Test: `cv/tests/test_scoring.py`

**Interfaces:**
- Consumes: `BlinkCounter`, `HeadMotion`, `FrameFeatures` (Task 8).
- Produces:
  - `@dataclass Baseline: blink_rate: float; brow: float; motion: float`
  - `class Calibrator: __init__(self, duration_s: float = 60.0); add(blink_rate: float, brow: float, motion: float, t: float) -> None; ready(now: float) -> bool; baseline() -> Baseline` — median tiap fitur; `ready` setelah `duration_s` sejak sampel pertama.
  - `def cv_stress_score(blink_rate: float, brow: float, motion: float, base: Baseline) -> float`:
    - `b = clamp((blink_rate - base.blink_rate) / max(base.blink_rate, 5), 0, 1)`
    - `f = clamp((base.brow - brow) / (0.15 * base.brow), 0, 1)`
    - `m = clamp((motion - base.motion) / (2 * max(base.motion, 0.01)), 0, 1)`
    - hasil `0.4*b + 0.35*f + 0.25*m`

- [ ] **Step 1: Tulis tes gagal**
  - `test_score_at_baseline_is_zero`: semua sama dengan baseline (15, 0.30, 0.02) → `0.0`.
  - `test_score_max`: blink 30, brow 0.255, motion 0.06 dengan baseline di atas → `1.0`.
  - `test_score_partial`: blink 22.5 (b=0.5), brow/motion = baseline → `0.2`.
  - `test_low_baseline_floor`: baseline blink 2, blink 7 → b dihitung dengan pembagi 5 → skor `0.4`.
  - `test_calibrator_median_and_ready`: sampel t=0..59 → `ready(59)` False, `ready(60)` True, median benar.
- [ ] **Step 2: Jalankan** `.venv/bin/pytest tests/test_scoring.py -v` → FAIL.
- [ ] **Step 3: Implementasi.**
- [ ] **Step 4: Jalankan** `.venv/bin/pytest -v` → semua PASS.
- [ ] **Step 5: Commit** `feat(cv): personal baseline and stress score`.

---

### Task 10: Client Python & uji end-to-end

**Files:**
- Create: `cv/stress_cv/client.py`, `cv/run.py`
- Test: `cv/tests/test_client.py`

**Interfaces:**
- Consumes: Task 8–9, endpoint Task 6–7.
- Produces:
  - `class EspClient: __init__(self, base_url: str, timeout: float = 2.0); fetch_frame() -> bytes | None; post_score(score: float) -> bool; status() -> dict | None` — semua `requests` exception dan status non-200 ditangkap → `None`/`False` (tidak crash; `503` saat kuesioner adalah normal).
  - `cv/run.py --esp http://<IP> [--fps 5] [--show]`: loop: ambil frame → `process_frame` → perbarui `BlinkCounter`/`HeadMotion` → selama kalibrasi cetak `"Kalibrasi... duduk santai (Ns)"` dan **tidak** mengirim skor → setelah siap kirim `cv_stress_score` tiap frame berwajah. Tanpa wajah: tidak kirim apa pun. Tiap 10 s tulis baris CSV ke `logs/session-<tanggal>.csv` dari `status()` (kolom: waktu, state, fused, cv, temp, hum, dark, lastYes). `--show` menampilkan jendela OpenCV dengan skor.

- [ ] **Step 1: Tulis tes gagal** (pakai `monkeypatch` pada `requests.get`):
  - `test_fetch_frame_ok`: 200 + bytes → bytes.
  - `test_fetch_frame_503_returns_none`.
  - `test_post_score_formats_url`: `post_score(0.723)` memanggil `.../cv` dengan `params={"score": "0.723"}`.
  - `test_post_score_swallows_connection_error`: `requests.ConnectionError` → `False`.
- [ ] **Step 2: Jalankan** `.venv/bin/pytest tests/test_client.py -v` → FAIL.
- [ ] **Step 3: Implementasi** `client.py` dan `run.py`.
- [ ] **Step 4: Jalankan** `.venv/bin/pytest -v` → semua PASS.
- [ ] **Step 5: Uji end-to-end**

Run: `.venv/bin/python run.py --esp http://<IP> --show`
Expected: 60 s kalibrasi, lalu skor muncul di OLED. Kedip cepat + mengerutkan alis + menggerakkan kepala selama >10 s → buzzer + kuesioner; selama kuesioner skrip mencetak "kamera off" tanpa crash, lalu lanjut sendiri. Menutup wajah → OLED `Wajah/CV: offline` dalam 5 s. File CSV terisi.

- [ ] **Step 6: Commit** `feat(cv): ESP client, runner and session logging`.
