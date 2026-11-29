#include "camera_server.h"
#include <atomic>
#include <WebServer.h>
#include <WiFi.h>
#include "esp_camera.h"
#include "pins.h"
#include "secrets.h"

namespace {
WebServer server(80);
std::atomic<bool> running{false};  // dibaca juga oleh task stream
float cvScore = 0.0f;
uint32_t cvAt = 0;
String statusJson = "{}";

camera_config_t makeConfig() {
  camera_config_t c = {};
  c.pin_pwdn = 32;
  c.pin_reset = -1;
  c.pin_xclk = 0;
  c.pin_sccb_sda = 26;
  c.pin_sccb_scl = 27;
  c.sccb_i2c_port = 1;  // Wire (OLED) memakai port 0
  c.pin_d7 = 35; c.pin_d6 = 34; c.pin_d5 = 39; c.pin_d4 = 36;
  c.pin_d3 = 21; c.pin_d2 = 19; c.pin_d1 = 18; c.pin_d0 = 5;
  c.pin_vsync = 25;
  c.pin_href = 23;
  c.pin_pclk = 22;
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_QVGA;
  c.jpeg_quality = 12;
  c.fb_count = 1;
  c.fb_location = CAMERA_FB_IN_DRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  return c;
}

void handleCapture() {
  if (!running) {
    server.send(503, "text/plain", "camera off");
    return;
  }
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "capture failed");
    return;
  }
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");
  server.sendContent(reinterpret_cast<const char*>(fb->buf), fb->len);
  esp_camera_fb_return(fb);
}

void handleCv() {
  if (!server.hasArg("score")) {
    server.send(400, "text/plain", "missing score");
    return;
  }
  String arg = server.arg("score");
  char* end = nullptr;
  float v = strtof(arg.c_str(), &end);
  if (arg.length() == 0 || end == nullptr || *end != '\0' || isnan(v)) {
    server.send(400, "text/plain", "bad score");
    return;
  }
  cvInject(v);
  server.send(200, "text/plain", "ok");
}

void handleStatus() { server.send(200, "application/json", statusJson); }
}  // namespace

bool cameraStart() {
  if (running) return true;
  camera_config_t c = makeConfig();
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    Serial.printf("esp_camera_init gagal: 0x%x\n", err);
    return false;
  }
  running = true;
  return true;
}

bool cameraRunning() { return running; }

bool wifiBegin(uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) delay(200);
  bool ok = WiFi.status() == WL_CONNECTED;
  Serial.printf("WiFi %s %s RSSI %d dBm\n", ok ? "OK" : "GAGAL",
                ok ? WiFi.localIP().toString().c_str() : "", ok ? WiFi.RSSI() : 0);
  if (!ok) {
    // Diagnosis: apakah SSID terlihat? (ESP32 hanya 2.4 GHz.) Status 4 = password salah,
    // 1 = SSID tidak ditemukan.
    Serial.printf("WiFi status=%d, scan:\n", (int)WiFi.status());
    int n = WiFi.scanNetworks();
    bool seen = false;
    for (int i = 0; i < n; i++) {
      bool match = WiFi.SSID(i) == WIFI_SSID;
      seen |= match;
      Serial.printf("  %s%s ch%d %d dBm\n", match ? "* " : "  ", WiFi.SSID(i).c_str(),
                    WiFi.channel(i), WiFi.RSSI(i));
    }
    Serial.printf("SSID '%s' %s\n", WIFI_SSID, seen ? "TERLIHAT" : "TIDAK TERLIHAT (5 GHz/jauh?)");
    WiFi.scanDelete();
    WiFi.begin(WIFI_SSID, WIFI_PASS);  // terus coba di latar
  }
  return ok;
}

int wifiRssi() { return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0; }

String wifiIpText() {
  return WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("WiFi: tidak terhubung");
}

void serverBegin() {
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/cv", HTTP_GET, handleCv);
  server.on("/status", HTTP_GET, handleStatus);
  server.begin();
}

void serverHandle() { server.handleClient(); }
float cvLatestScore() { return cvScore; }
uint32_t cvLastUpdateMs() { return cvAt; }
void serverSetStatusJson(const String& json) { statusJson = json; }

void cvInject(float score) {
  cvScore = score < 0 ? 0 : (score > 1 ? 1 : score);
  uint32_t now = millis();
  cvAt = now ? now : 1;
}
