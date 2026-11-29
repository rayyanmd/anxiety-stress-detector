#include "stream_server.h"
#include <Arduino.h>
#include "camera_server.h"
#include "esp_camera.h"
#include "esp_http_server.h"

namespace {
httpd_handle_t httpd = nullptr;
constexpr const char* CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";

esp_err_t handleStream(httpd_req_t* req) {
  if (!cameraRunning()) {
    httpd_resp_set_status(req, "503 Service Unavailable");
    return httpd_resp_sendstr(req, "camera off");
  }
  httpd_resp_set_type(req, CONTENT_TYPE);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  char part[96];
  esp_err_t r = ESP_OK;
  while (r == ESP_OK && cameraRunning()) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    int n = snprintf(part, sizeof part,
                     "\r\n--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                     static_cast<unsigned>(fb->len));
    r = httpd_resp_send_chunk(req, part, n);
    if (r == ESP_OK) r = httpd_resp_send_chunk(req, reinterpret_cast<const char*>(fb->buf), fb->len);
    esp_camera_fb_return(fb);
  }
  return r;  // klien menutup koneksi -> keluar dari loop
}
}  // namespace

bool streamBegin() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.server_port = 81;
  cfg.ctrl_port = 32769;
  if (httpd_start(&httpd, &cfg) != ESP_OK) {
    Serial.println("stream server gagal start");
    return false;
  }
  httpd_uri_t uri = {};
  uri.uri = "/stream";
  uri.method = HTTP_GET;
  uri.handler = handleStream;
  httpd_register_uri_handler(httpd, &uri);
  return true;
}
