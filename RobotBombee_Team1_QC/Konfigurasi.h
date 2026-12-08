#ifndef KONFIGURASI_H
#define KONFIGURASI_H

#include <Arduino.h>
#include <ESP32Servo.h>
#include <Adafruit_MLX90614.h>
#include <RTClib.h>

// =======================
// PENGATURAN FIREBASE (SERVER TIM & SERVER PANITIA)
// =======================
// 1. URL Firebase Realtime Database Tim (untuk kontrol & telemetry dashboard)
const char* firebaseTimURL =
  "https://bombee-team01-default-rtdb.asia-southeast1.firebasedatabase.app/team01";

// 2. URL Resmi Panitia (khusus kirim {"hotspot":true} saat suhu >= 45 C)
const char* firebasePanitiaURL =
  "https://garudaoperationiot-default-rtdb.asia-southeast1.firebasedatabase.app/missions/team01.json";

// =======================
// PIN DRIVER MOTOR L298N
// =======================
#define PWM_MOTOR_KIRI 13
#define ARAH_KIRI_1    12
#define ARAH_KIRI_2    14

#define PWM_MOTOR_KANAN 4
#define ARAH_KANAN_1    27
#define ARAH_KANAN_2    26

const bool BALIK_MOTOR_KIRI  = false;
const bool BALIK_MOTOR_KANAN = true;

// =======================
// PIN SERVO MG995
// =======================
#define SERVO_ANGKAT_PIN 32
#define SERVO_CAPIT_PIN  33

// =======================
// PIN MICROSD, TOMBOL WIFI & BATAS SUHU
// =======================
#define SD_CS             5
#define TOMBOL_RESET_WIFI 0    // Tombol BOOT ESP32 (tahan 3 detik untuk reset WiFi)
#define BATAS_TITIK_PANAS 45.0 // Ambang batas deteksi titik panas (Celcius)

const char* namaFile = "/log_titik_panas.csv";

// =======================
// OBJEK PERANGKAT KERAS
// =======================
Servo servoAngkat;
Servo servoCapit;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();
RTC_DS3231 rtc;

// =======================
// PENGATURAN WAKTU & STATUS MODUL
// =======================
unsigned long waktuSebelumnya = 0;
const unsigned long intervalBaca    = 1000;
const unsigned long timeoutAutoStop = 1200;
unsigned long waktuTekanBoot        = 0;

bool sdSiap  = false;
bool mlxSiap = false;
bool rtcSiap = false;

double suhuLingkungan        = 0.0;
double suhuObjek             = 0.0;
bool titikPanasAktif         = false;
unsigned long jumlahLogPanas = 0;
String waktuTerakhirPanas    = "-";
String tanggalSekarang       = "0000-00-00";
String waktuSekarangStr      = "00:00:00";

// =======================
// VARIABEL BERSAMA ANTAR-CORE (CORE 0 <-> CORE 1)
// =======================
volatile char cmdArah                        = 'S';
volatile int cmdKecepatan                    = 180;
volatile int cmdPosCapit                     = 90;
volatile int cmdPosLengan                    = 90;
volatile unsigned long cmdSeq                = 0;
volatile unsigned long waktuPerintahTerakhir = 0;
volatile bool mintaKirimHotspot              = false;

unsigned long lastSeqDiterapkan = 0;
int posCapitSaatIni             = 90;
int posLenganSaatIni            = 90;
bool motorSedangJalan           = false;

#endif