#include "esp_camera.h"
#include "esp_http_server.h"
#include <Arduino.h>
#include <lwip/sockets.h>
#include <sys/select.h>

static const char *STREAM_CONTENT_TYPE =
    "multipart/x-mixed-replace;boundary=frame";

static const char *STREAM_BOUNDARY = "\r\n--frame\r\n";

static const char *STREAM_PART =
    "Content-Type: image/jpeg\r\n"
    "Content-Length: %u\r\n\r\n";

static esp_err_t index_handler(httpd_req_t *req) {
  const char html[] =
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>ESP32-CAM OV3660</title>"
    "<style>"
    "body{background:#111;color:#fff;text-align:center;"
    "font-family:Arial,sans-serif;margin:12px}"
    "img{width:100%;max-width:720px;border-radius:10px;background:#000}"
    "button{margin-top:10px;padding:10px 18px;border:none;border-radius:8px;"
    "background:#0096c7;color:#fff;font-weight:bold;font-size:14px}"
    "</style>"
    "</head>"
    "<body>"
    "<h3 style='margin:6px 0'>ESP32-CAM OV3660</h3>"
    "<img id='v' src='/stream'>"
    "<br><button onclick=\"document.getElementById('v').src='/stream?t='+Date.now()\">Segarkan Kamera</button>"
    "</body>"
    "</html>";

  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = nullptr;
  esp_err_t res = ESP_OK;

  int sock = httpd_req_to_sockfd(req);
  if (sock >= 0) {
    int nodelay = 1;
    setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));

    // Timeout 1,5 detik agar tidak mudah putus saat sinyal berfluktuasi
    struct timeval snd_tv;
    snd_tv.tv_sec = 1;
    snd_tv.tv_usec = 500000;
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &snd_tv, sizeof(snd_tv));
  }

  res = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);
  if (res != ESP_OK) {
    return res;
  }

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store, no-cache");

  while (true) {
    // Pastikan jalur kirim Wi-Fi siap sebelum mengambil frame baru (anti-delay)
    if (sock >= 0) {
      fd_set writefds;
      FD_ZERO(&writefds);
      FD_SET(sock, &writefds);

      struct timeval tv;
      tv.tv_sec = 0;
      tv.tv_usec = 25000; // Tunggu maksimal 25 ms

      int ready = select(sock + 1, nullptr, &writefds, nullptr, &tv);
      if (ready < 0) {
        break; // Koneksi ditutup browser
      }
      if (ready == 0) {
        // Paket sebelumnya masih dikirim, lewati cycle ini agar tidak menumpuk
        vTaskDelay(pdMS_TO_TICKS(10));
        continue;
      }
    }

    fb = esp_camera_fb_get();
    if (fb == nullptr) {
      res = ESP_FAIL;
      break;
    }

    if (fb->format != PIXFORMAT_JPEG) {
      esp_camera_fb_return(fb);
      fb = nullptr;
      res = ESP_FAIL;
      break;
    }

    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));

    if (res == ESP_OK) {
      char part_buf[64];
      size_t hlen = snprintf(part_buf, sizeof(part_buf), STREAM_PART, (unsigned int)fb->len);
      res = httpd_resp_send_chunk(req, part_buf, hlen);
    }

    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    }

    esp_camera_fb_return(fb);
    fb = nullptr;

    if (res != ESP_OK) {
      break;
    }

    // Beri ruang bagi task Wi-Fi ESP32 agar paket langsung dipancarkan
    vTaskDelay(pdMS_TO_TICKS(15));
  }

  if (fb != nullptr) {
    esp_camera_fb_return(fb);
  }

  return res;
}

void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  config.ctrl_port = 32768;
  config.max_uri_handlers = 4;

  httpd_handle_t server = nullptr;

  httpd_uri_t index_uri = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = index_handler,
    .user_ctx = nullptr
  };

  httpd_uri_t stream_uri = {
    .uri = "/stream",
    .method = HTTP_GET,
    .handler = stream_handler,
    .user_ctx = nullptr
  };

  if (httpd_start(&server, &config) == ESP_OK) {
    httpd_register_uri_handler(server, &index_uri);
    httpd_register_uri_handler(server, &stream_uri);
    Serial.println("Server streaming siap.");
  }
}