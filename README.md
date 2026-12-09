# 🐝 Robot Bombee — Team 01

**IoT Rescue Bot for the GARUDA Operation: IoT Rescue Bot Challenge**
Course: Internet of Things (Final Exam – Engineering Project Dossier)

A cloud-controlled rescue robot built on ESP32. It is driven remotely from a web dashboard through Firebase Realtime Database, detects hotspots (≥ 45 °C) with an infrared thermometer, logs them to a MicroSD card with a real-time clock timestamp, reports them to the official mission server, and streams live FPV video from an ESP32-CAM.

---

## 📌 Table of Contents
1. [Project Overview](#-project-overview)
2. [Key Features](#-key-features)
3. [System Architecture](#-system-architecture)
4. [Hardware List](#-hardware-list)
5. [Pin Mapping](#-pin-mapping)
6. [Repository Structure](#-repository-structure)
7. [Software Requirements](#-software-requirements)
8. [Installation & How to Run](#-installation--how-to-run)
9. [Firebase Data Structure](#-firebase-data-structure)
10. [Dashboard Usage](#-dashboard-usage)
11. [Demo & Documentation](#-demo--documentation)
12. [Team](#-team)

---

## 📖 Project Overview

| Item | Description |
|------|-------------|
| **Project Title** | Robot Bombee – Cloud-Controlled IoT Rescue Bot |
| **Objective** | Build a remotely operated rescue robot that can move, pick up objects, detect heat sources, record evidence, and report mission status to the committee server in real time. |
| **Platform** | ESP32 (main controller), ESP32-CAM (FPV), Firebase Realtime Database, HTML/JS web dashboard |

The system is split into three parts:

1. **Main controller (ESP32)** – receives drive/arm commands from Firebase, controls motors and servos, reads the temperature sensor and RTC, logs to SD, and uploads telemetry.
2. **Camera module (ESP32-CAM)** – serves a low-latency MJPEG video stream over Wi-Fi.
3. **Web dashboard (`DasboardTeam01.html`)** – a mobile-friendly control panel for driving the robot and monitoring telemetry.

## ✨ Key Features

- **Cloud remote control** – D-pad (forward / backward / left / right / stop) with adjustable PWM speed (110–255).
- **Real-time command delivery** – ESP32 listens to Firebase via an SSE (Server-Sent Events) stream, so commands are pushed instead of polled.
- **Dual-core design** – Core 0 handles networking (Firebase stream + telemetry); Core 1 handles sensors and actuators.
- **Safety auto-stop** – the motors stop automatically if no new command arrives within 1.2 s.
- **Robotic arm & gripper** – two MG995 servos (lift arm and gripper), 0–180°.
- **Hotspot detection** – MLX90614 non-contact IR sensor; threshold **45 °C**.
- **Evidence logging** – every hotspot reading is stored on MicroSD (`/log_titik_panas.csv`) with date and time from a DS3231 RTC.
- **Mission reporting** – sends `{"hotspot": true}` to the official committee server when a hotspot is detected.
- **Live telemetry** – object temperature, ambient temperature, RTC time, SD status and log counter shown on the dashboard; CSV log downloadable from the dashboard.
- **FPV camera** – ESP32-CAM streaming QVGA MJPEG with Wi-Fi power-save disabled for low latency.
- **No-reflash Wi-Fi setup** – WiFiManager captive portal; hold the BOOT button for 3 seconds to reset saved Wi-Fi.

## 🏗 System Architecture

```
                     ┌──────────────────────────┐
                     │   Web Dashboard (HTML)   │
                     │  phone / laptop browser  │
                     └──────┬───────────▲───────┘
              PATCH /control│           │GET /telemetry
                            ▼           │
                ┌─────────────────────────────────┐        ┌──────────────────────────┐
                │ Firebase RTDB – Team 01         │        │ Committee Firebase       │
                │ /team01/control  /team01/telemetry│        │ /missions/team01         │
                └──────┬───────────────▲──────────┘        └────────────▲─────────────┘
          SSE stream   │               │ telemetry (2 s)                │ {"hotspot":true}
                       ▼               │                                │
        ┌──────────────────────────────┴────────────────────────────────┴───┐
        │                      ESP32 (Main Controller)                       │
        │  Core 0: Firebase stream + telemetry + mission report             │
        │  Core 1: motor/servo control, MLX90614, DS3231, MicroSD logging    │
        └───┬──────────────┬───────────────┬───────────────┬─────────────────┘
            ▼              ▼               ▼               ▼
        L298N + 2 DC    2× MG995      MLX90614 + DS3231   MicroSD
          motors       (arm, gripper)    (I²C)           (SPI, CSV log)

        ┌────────────────────────────┐
        │ ESP32-CAM (OV3660)         │──► http://<cam-ip>/stream  (FPV video)
        └────────────────────────────┘
```

**Workflow:** dashboard button → Firebase `control` node → ESP32 SSE stream → motor/servo action → MLX90614 reads temperature every 1 s → if ≥ 45 °C: log to SD + report to committee server → telemetry pushed to Firebase → dashboard updates.

## 🔧 Hardware List

| Component | Function |
|-----------|----------|
| ESP32 DevKit | Main controller, Wi-Fi, dual-core processing |
| ESP32-CAM (AI Thinker, OV3660) | FPV video streaming |
| L298N motor driver | Drives left/right DC motors |
| 2× DC gear motors + chassis | Locomotion |
| 2× MG995 servo | Lift arm and gripper |
| MLX90614 | Non-contact object and ambient temperature |
| DS3231 RTC | Accurate date/time stamps |
| MicroSD module | Hotspot CSV log storage |
| Battery pack / power supply | Power for motors, servos, and controllers |

## 📍 Pin Mapping

**Main ESP32**

| Function | GPIO |
|----------|------|
| Left motor PWM / IN1 / IN2 | 13 / 12 / 14 |
| Right motor PWM / IN1 / IN2 | 4 / 27 / 26 |
| Servo – lift arm | 32 |
| Servo – gripper | 33 |
| I²C SDA / SCL (MLX90614, DS3231) | 21 / 22 |
| MicroSD CS (SPI default) | 5 |
| Wi-Fi reset (BOOT button) | 0 |

**ESP32-CAM** uses the standard AI Thinker pinout (see `camera_pins.h`).

## 📁 Repository Structure

```
.
├── README.md
├── DasboardTeam01/
│   └── DasboardTeam01.html          # Web control dashboard
├── RobotBombee_Team1_QC/            # Main ESP32 firmware (Arduino)
│   ├── RobotBombee_Team1_QC.ino     # setup() / loop()
│   ├── Konfigurasi.h                # Pins, Firebase URLs, global variables
│   ├── Aktuator.ino                 # Motor, servo, auto-stop logic
│   ├── Sensor_SD.ino                # MLX90614, DS3231, MicroSD logging
│   └── Komunikasi_Firebase.ino      # WiFiManager, SSE stream, telemetry, mission report
└── ESP32CAMBOMBE1/                  # ESP32-CAM firmware (Arduino)
    ├── ESP32CAMBOMBE1.ino           # Camera init + Wi-Fi
    ├── app_httpd.cpp                # HTTP server (/ and /stream)
    ├── camera_pins.h                # AI Thinker pin definitions
    └── app_config.h                 # Wi-Fi credentials (edit before upload)
```

## 💻 Software Requirements

- Arduino IDE 2.x with **ESP32 board package** (Espressif, Arduino-ESP32 core 3.x — uses `ledcAttach`)
- Libraries (Library Manager):
  - `WiFiManager` (tzapu)
  - `ESP32Servo`
  - `Adafruit MLX90614 Library`
  - `RTClib` (Adafruit)
- Built-in: `WiFi`, `WiFiClientSecure`, `HTTPClient`, `SPI`, `SD`, `Wire`, `esp_camera`
- A Firebase Realtime Database (rules must allow read/write on the `team01` node)
- Any modern browser for the dashboard

## 🚀 Installation & How to Run

### 1. Firebase
1. Create a Realtime Database (region `asia-southeast1` was used).
2. Set the rules so `/team01` is readable/writable by the robot and dashboard.
3. Put your database URL in:
   - `RobotBombee_Team1_QC/Konfigurasi.h` → `firebaseTimURL`
   - `DasboardTeam01/DasboardTeam01.html` → `TIM_URL`
4. Confirm the committee URL (`firebasePanitiaURL` / `PANITIA_URL`) is the official one for your team.

### 2. Main ESP32 firmware
1. Open `RobotBombee_Team1_QC/RobotBombee_Team1_QC.ino` in Arduino IDE (all `.ino`/`.h` files in the same folder).
2. Select board **ESP32 Dev Module** and the correct COM port.
3. Upload.
4. On first boot, connect your phone to the Wi-Fi AP **`Bombee_Team01_Setup`** and choose the hotspot to join (portal times out after 180 s).
5. To change Wi-Fi later: hold the **BOOT** button for 3 seconds.

### 3. ESP32-CAM firmware
1. Open `ESP32CAMBOMBE1/ESP32CAMBOMBE1.ino`.
2. Edit `app_config.h` with your own Wi-Fi name and password.
3. Select board **AI Thinker ESP32-CAM** with **PSRAM enabled**, then upload (GPIO0 → GND while flashing).
4. Open the Serial Monitor (115200) to read the camera's IP address, then browse to `http://<camera-ip>/` or `http://<camera-ip>/stream`.

### 4. Dashboard
Open `DasboardTeam01/DasboardTeam01.html` in a browser (phone or laptop with internet). No build step or server is needed.

## 🗄 Firebase Data Structure

```json
{
  "team01": {
    "control": { "go": "F", "speed": 180, "capit": 90, "lengan": 90, "seq": 1234567890 },
    "telemetry": {
      "date": "2026-12-01", "time": "10:15:30",
      "amb": 29.4, "obj": 46.2,
      "hotspot": true, "sd_ok": true,
      "count": 3, "last_hot": "10:15:30 (46.2C)"
    }
  }
}
```

`go` values: `F` forward, `B` backward, `L` left, `R` right, `S` stop.
Committee flag: `missions/team01` → `{"hotspot": true}`.

**CSV log format** (`/log_titik_panas.csv` on SD):
```
Tanggal,Waktu,Suhu_Lingkungan_C,Suhu_Objek_C,Status
2026-12-01,10:15:30,29.40,46.20,TITIK PANAS (>=45C)
```

## 🎮 Dashboard Usage

- **Hold** a direction button to move; release to stop (a stop signal is sent automatically; the robot also auto-stops after 1.2 s without commands).
- **Speed slider** sets motor PWM (110–255).
- **Gripper / Arm** buttons change servo angle in 10° steps.
- **Telemetry cards** turn red when object temperature ≥ 45 °C.
- **Unduh Log CSV** downloads the hotspot history captured in the browser.

## 🎥 Demo & Documentation

| Resource | Link / QR |
|----------|-----------|
| GitHub Repository | https://github.com/iqbahafizal/Robot-Bombee-Team01 |
| YouTube Demo Video | https://youtu.be/-O1iX9PANDI |
| Engineering Project Dossier | Submitted in hard copy (handwritten, English) |

## 👥 Team

**Team 01 – Robot Bombee**

| Name | Student ID | Role |
|------|-----------|------|
| Samuel Rocky | 2401010074 | Team Leader |
| Dimas Pratama Salim | 2401010008 | Robot Operator |
| Iqba Hafizal | 2401010004 | Drone Operator |

---

> ⚠️ **Security note:** Do not commit real Wi-Fi passwords. Replace the values in `ESP32CAMBOMBE1/app_config.h` with placeholders before pushing, and restrict Firebase rules after the competition.
