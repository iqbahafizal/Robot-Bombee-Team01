#include <WiFi.h>
#include <esp_wifi.h>
#include "esp_camera.h"
#include "camera_pins.h"
#include "app_config.h"

void startCameraServer();

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("====================================");
  Serial.println(" ESP32-CAM OV3660 LOW-LATENCY FPV");
  Serial.println("====================================");

  if (!psramFound()) {
    Serial.println("ERROR: PSRAM tidak terdeteksi!");
    return;
  }

  camera_config_t config = {};

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk  = XCLK_GPIO_NUM;
  config.pin_pclk  = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href  = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn  = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = XCLK_FREQ_HZ;
  config.pixel_format = PIXFORMAT_JPEG;

  // QVGA (320x240) dengan kualitas 24: gambar tetap jernih namun ringan
  config.frame_size   = FRAMESIZE_QVGA;
  config.jpeg_quality = 24;

  // 2 buffer PSRAM + CAMERA_GRAB_LATEST: selalu buang frame lama & cegah overflow
  config.fb_count    = 2;
  config.grab_mode   = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera gagal: 0x%x\n", err);
    return;
  }

  sensor_t *sensor = esp_camera_sensor_get();
  if (sensor != nullptr) {
    Serial.printf("ID sensor: 0x%04X\n", sensor->id.PID);
  }

  // Matikan total fitur hemat daya Wi-Fi agar tidak ada jeda bangun modem
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Menghubungkan ke Wi-Fi");
  int percobaan = 0;
  while (WiFi.status() != WL_CONNECTED && percobaan < 40) {
    delay(500);
    Serial.print(".");
    percobaan++;
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi gagal terhubung, restart...");
    delay(1000);
    ESP.restart();
  }

  Serial.print("Terhubung! Alamat IP: ");
  Serial.println(WiFi.localIP());

  startCameraServer();
}

void loop() {
  delay(1000);
}