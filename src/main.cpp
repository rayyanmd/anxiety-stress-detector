// Pendeteksi anxiety & stres saat belajar — mesin status utama.
#include <Arduino.h>
#include <cmath>
#include "buzzer.h"
#include "camera_server.h"
#include "config.h"
#include "debouncer.h"
#include "fusion.h"
#include "pins.h"
#include "questionnaire.h"
#include "sensors.h"
#include "stream_server.h"
#include "ui.h"

enum class AppState { Monitoring, Questions, Result, Recovering };

namespace {
AppState state = AppState::Monitoring;
StressDetector detector;
Questionnaire quiz;
Debouncer debYellow(DEBOUNCE_MS);
Debouncer debBlue(DEBOUNCE_MS);
SensorSnapshot snap;
float fused = -1.0f;
uint32_t lastTick = 0, lastUi = 0, stateSince = 0, lastCamTry = 0;
uint8_t lastYes = 0, lastTotal = 0;
bool haveResult = false;

const char* stateName() {
  switch (state) {
    case AppState::Monitoring: return "MONITORING";
    case AppState::Questions:  return "QUESTIONS";
    case AppState::Result:     return "RESULT";
    case AppState::Recovering: return "RECOVERING";
  }
  return "?";
}

void setState(AppState s, uint32_t now) {
  state = s;
  stateSince = now;
  Serial.printf("[%lu] state -> %s\n", (unsigned long)now, stateName());
}

String jsonNum(float v, int digits) { return std::isnan(v) ? String("null") : String(v, digits); }

void publishStatus() {
  String j = "{\"state\":\"" + String(stateName()) + "\"";
  j += ",\"fused\":" + String(fused, 2);
  j += ",\"cv\":" + String(snap.cvScore, 2);
  j += ",\"rssi\":" + String(wifiRssi());
  j += ",\"cvFresh\":" + String(snap.cvFresh ? "true" : "false");
  j += ",\"temp\":" + jsonNum(snap.tempC, 1);
  j += ",\"hum\":" + jsonNum(snap.humidity, 0);
  j += ",\"dark\":" + String(snap.isDark ? "true" : "false");
  j += ",\"lastYes\":" + (haveResult ? String(lastYes) : String("null"));
  j += ",\"lastTotal\":" + (haveResult ? String(lastTotal) : String("null"));
  j += "}";
  serverSetStatusJson(j);
}

// Kembali memantau. Kamera tetap hidup selama kuesioner; bila belum jalan
// (init gagal), coba ulang tiap 2 s.
void resumeMonitoring(uint32_t now) {
  detector.markHandled(now);
  if (cameraStart()) {
    setState(AppState::Monitoring, now);
  } else {
    uiShowMessage("Kamera error", "Mencoba ulang...");
    lastCamTry = now;
    setState(AppState::Recovering, now);
  }
}

void enterAlert(uint32_t now) {
  Serial.printf("[%lu] ALERT fused=%.2f\n", (unsigned long)now, fused);
  uiShowAlert();
  buzzerAlert();
  now = millis();
  debYellow.reset(digitalRead(PIN_BTN_YELLOW) == LOW);
  debBlue.reset(digitalRead(PIN_BTN_BLUE) == LOW);
  quiz.start(now);
  uiShowQuestion(quiz.index(), quiz.total(), quiz.currentQuestion());
  setState(AppState::Questions, now);
}

void handleSerial() {
  // Perintah uji: "cv 0.9" menyuntik skor CV tanpa laptop.
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.startsWith("cv ")) {
    cvInject(line.substring(3).toFloat());
    Serial.printf("cv inject %.2f\n", cvLatestScore());
  }
}

void updateSnapshot(uint32_t now) {
  readEnvironment(snap, now);
  uint32_t at = cvLastUpdateMs();
  snap.cvScore = cvLatestScore();
  snap.cvFresh = at != 0 && now - at < CV_FRESH_MS;
  fused = fuseStress(snap);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(20);
  pinMode(PIN_BTN_YELLOW, INPUT_PULLUP);
  pinMode(PIN_BTN_BLUE, INPUT_PULLUP);
  buzzerBegin();
  sensorsBegin();
  Serial.printf("OLED %s\n", uiBegin() ? "OK" : "TIDAK DITEMUKAN");
  if (!cameraStart()) {
    uiShowMessage("Kamera error", "Cek kabel kamera");
    delay(2000);
  }
  uiShowMessage("Menyambung WiFi...", "");
  wifiBegin(15000);
  serverBegin();
  streamBegin();
  if (cameraRunning()) {
    setState(AppState::Monitoring, millis());
  } else {
    lastCamTry = millis();
    setState(AppState::Recovering, millis());
  }
}

void loop() {
  uint32_t now = millis();
  serverHandle();
  handleSerial();

  switch (state) {
    case AppState::Monitoring:
      if (now - lastTick >= 250) {
        lastTick = now;
        updateSnapshot(now);
        publishStatus();
        if (now - lastUi >= 1000) {
          lastUi = now;
          uiShowMonitoring(snap, fused, wifiIpText().c_str());
        }
        if (detector.update(fused, now)) enterAlert(now);
      }
      break;

    case AppState::Questions: {
      uint8_t before = quiz.index();
      if (debYellow.update(digitalRead(PIN_BTN_YELLOW) == LOW, now)) quiz.answer(true, now);
      else if (debBlue.update(digitalRead(PIN_BTN_BLUE) == LOW, now)) quiz.answer(false, now);
      quiz.tick(now);
      if (quiz.state() == QState::Done) {
        lastYes = quiz.yesCount();
        lastTotal = quiz.total();
        haveResult = true;
        Serial.printf("[%lu] hasil %u/%u Ya\n", (unsigned long)now, lastYes, lastTotal);
        uiShowResult(lastYes, lastTotal, quiz.recommendation());
        setState(AppState::Result, now);
      } else if (quiz.state() == QState::Aborted) {
        uiShowMessage("Tidak ada jawaban", "Kembali memantau");
        delay(3000);
        resumeMonitoring(millis());
      } else if (quiz.index() != before) {
        uiShowQuestion(quiz.index(), quiz.total(), quiz.currentQuestion());
      }
      if (now - lastTick >= 1000) { lastTick = now; publishStatus(); }
      break;
    }

    case AppState::Result:
      if (now - stateSince >= RESULT_SHOW_MS) resumeMonitoring(now);
      break;

    case AppState::Recovering:
      if (now - lastCamTry >= 2000) {
        lastCamTry = now;
        if (cameraStart()) setState(AppState::Monitoring, now);
      }
      break;
  }
}
