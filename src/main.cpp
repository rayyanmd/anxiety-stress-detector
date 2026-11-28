// Mode uji Task 6: kamera + server, siklus stop/start otomatis.
#include <Arduino.h>
#include "camera_server.h"
#include "esp_camera.h"
#include "pins.h"

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("heap=%u\n", ESP.getFreeHeap());
  for (int i = 0; i < 5; i++) {
    bool ok = cameraStart();
    camera_fb_t* fb = ok ? esp_camera_fb_get() : nullptr;
    Serial.printf("siklus %d: start=%d frame=%u B %ux%u\n", i, ok, fb ? fb->len : 0,
                  fb ? fb->width : 0, fb ? fb->height : 0);
    if (fb) esp_camera_fb_return(fb);
    cameraStop();
    Serial.printf("  stop: IO0=%d heap=%u\n", digitalRead(PIN_BTN_YELLOW), ESP.getFreeHeap());
  }
  cameraStart();
  wifiBegin(15000);
  serverBegin();
}

void loop() { serverHandle(); }
