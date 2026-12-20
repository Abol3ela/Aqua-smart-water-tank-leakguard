# 💧 Smart Water Tank & LeakGuard (IoT)

![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![Protocol](https://img.shields.io/badge/Protocol-MQTT%20%2F%20WebSockets-orange)
![Broker](https://img.shields.io/badge/Broker-Eclipse%20Mosquitto-green)
![Status](https://img.shields.io/badge/Status-Completed%20%26%20Tested-brightgreen)

An **offline-first IoT water tank monitoring and fail-safe leak protection system** powered by **ESP32**, a **Local Mosquitto MQTT Broker**, and a **real-time Web Dashboard**. The system runs autonomously even if Wi-Fi or the MQTT broker disconnects, while providing live telemetry and safe manual override when connected.

---

## ✨ Key Features

- **Autonomous Water Level Control (Hysteresis):** Automatically turns the pump **ON** at `≤ 20%` and stops at `100%` to prevent rapid relay chattering.
- **Hardware-First LeakGuard Override:** Continuously monitors an analog leak sensor (`ADC1`). When a leak is detected (`ADC ≥ 500`), it immediately cuts off the pump, triggers an intermittent buzzer + red alert LED, and **blocks remote `PUMP:ON` commands** until the leak clears.
- **Non-Blocking Fail-Safe Operation:** If Wi-Fi or MQTT drops, local sensing, relay protection, LCD updates, and leak detection continue uninterrupted while reconnecting in the background.
- **Real-Time Web Dashboard:** Live tank level visualization, leak alert banner, remote `AUTO / ON / OFF` pump control, simulated main valve cut-off, and live MQTT debug console over WebSockets (`port 9001`).
- **Median-Filtered Ultrasonic Sensing:** Uses a 5-sample median filter to eliminate water-ripple noise, with disconnect safety (`3` consecutive invalid readings halt the pump).

---

## 🏗️ System Architecture

```text
┌─────────────────────────────┐         MQTT (TCP :1883)        ┌──────────────────────────┐
│           ESP32             │ ──────────────────────────────► │   Local Mosquitto Broker │
│  • HC-SR04 (Water Level)    │ ◄────────────────────────────── │  (Laptop / LAN Server)   │
│  • Analog Leak Sensor       │      aqua_team/tank/control     └────────────┬─────────────┘
│  • 5V Relay (Active-LOW)    │                                              │
│  • Buzzer + 3 Status LEDs   │                                  WebSockets (WS :9001)
│  • 16x2 I2C LCD (0x27)      │                                              ▼
└─────────────────────────────┘                                 ┌──────────────────────────┐
                                                                │   Web Dashboard (HTML)   │
                                                                │  • Live Level & Alerts   │
                                                                │  • AUTO / MANUAL Control │
                                                                └──────────────────────────┘
```

---

## 🔌 Hardware Pinout Summary

| Component | Signal / Pin | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **16x2 I2C LCD** | `SDA` / `SCL` | `21` / `22` | `5V`, I2C Address `0x27` |
| **HC-SR04 Ultrasonic** | `TRIG` / `ECHO` | `26` / `25` | `ECHO` stepped down (`5V → 3.3V`) |
| **Water Leak Sensor** | `Signal (S)` | `34` | `3.3V`, `ADC1` (Wi-Fi safe) |
| **Relay Module (5V)** | `IN` | `27` | **Active-LOW**; Pump isolated on `COM` / `NO` |
| **Active Buzzer** | `I/O` | `33` | `3.3V`, **Active-HIGH** |
| **Status LEDs** | Green / Yellow / Red | `18` / `23` / `19` | Via `220Ω–330Ω` resistors |

> Full wiring details and circuit notes are available in [`docs/hardware_and_pinout.md`](docs/hardware_and_pinout.md).

---

## 📡 MQTT Protocol

- **Telemetry Topic (`ESP32 → Dashboard`):** `aqua_team/tank/data`
  ```json
  {
    "water_level": 64,
    "distance_cm": 8.9,
    "leak_detected": false,
    "leak_raw": 0,
    "pump": "OFF",
    "valve": "OPEN",
    "mode": "AUTO",
    "alert": "NORMAL"
  }
  ```
- **Control Topic (`Dashboard → ESP32`):** `aqua_team/tank/control`
  - Pump: `{"pump":"AUTO"}`, `{"pump":"ON"}`, `{"pump":"OFF"}`
  - Valve: `{"valve":"OPEN"}`, `{"valve":"CLOSE"}`

---

## 🚀 Quick Start

1. **Local Mosquitto Broker:** Add the listeners from `broker/mosquitto.conf` (`1883` TCP & `9001` WebSockets), restart Mosquitto, and run `broker/setup_firewall.bat` as Administrator.
2. **ESP32 Firmware:** Open `firmware/tank_leakguard.ino` in Arduino IDE, install **`PubSubClient`** (Nick O'Leary) and **`LiquidCrystal I2C`** (Frank de Brabander), fill in your Wi-Fi credentials and Laptop IPv4 address, then upload.
3. **Web Dashboard:** Open `dashboard/dashboard.html` in Chrome or Edge to monitor telemetry and control the system live.

---

## 👥 Team & Contributors

| Member | Role |
| :--- | :--- |
| **Abo-El-Ela Magdy** | Project Lead, ESP32 Firmware & Hardware Integration |
| **Ahmed Ezzat** | Hardware Assembly, Embedded Firmware & Calibration |
| **Amira** | System Architecture, MQTT Broker Setup & Safety Protocol |
| **Raghd** | Real-Time Web Dashboard Development |
| **Rania & Sara** | Hardware Wiring & Circuit Documentation |
| **Habiba & Aya** | Sensor Calibration & Validation Testing |
| **Rawan** | Offline Deployment & Demo Guide |
