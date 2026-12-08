#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_MLX90614.h>
#include <RTClib.h>

#include "Konfigurasi.h"

void setup() {
  Serial.begin(115200);

  // 1. Inisialisasi Servo MG995 & Driver Motor L298N
  inisialisasiAktuator();

  // 2. Inisialisasi Sensor MLX90614, RTC DS3231 & MicroSD
  inisialisasiSensorDanSD();

  // 3. Inisialisasi WiFiManager & Task Server Firebase (Core 0)
  inisialisasiWiFiDanFirebase();
}

void loop() {
  // Cek tombol BOOT (tahan 3 detik untuk ganti hotspot tanpa edit kode)
  cekTombolResetWiFi();

  // Jalankan perintah motor & servo dari server Firebase + pengaman Auto-Stop
  jalankanKontrolAktuator();

  // Baca sensor suhu & catat log ke MicroSD setiap 1 detik
  unsigned long waktuSekarang = millis();
  if (waktuSekarang - waktuSebelumnya >= intervalBaca) {
    waktuSebelumnya = waktuSekarang;
    prosesSensorDanSD();
  }
}