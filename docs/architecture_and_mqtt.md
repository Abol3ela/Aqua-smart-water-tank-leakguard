# System Architecture & MQTT Safety Protocol

## 1. High-Level Architecture
The system follows an **Offline-First Local IoT Architecture** built around three decoupled layers:

1. **Edge Layer (ESP32):** Reads ultrasonic and analog leak sensors, drives the active-LOW pump relay, buzzer, status LEDs, and 16x2 I2C LCD locally with zero cloud dependency.
2. **Messaging Layer (Local Eclipse Mosquitto Broker):** Hosted on a local laptop over LAN/Hotspot, bridging embedded TCP MQTT (`port 1883`) and browser WebSockets (`port 9001`).
3. **Presentation Layer (Web Dashboard):** Real-time HTML/JS client subscribing to telemetry JSON payloads and publishing control commands.

## 2. MQTT Topics & JSON Payloads

| Direction | Topic | Transport | Purpose |
| :--- | :--- | :--- | :--- |
| **ESP32 → Dashboard** | `aqua_team/tank/data` | TCP `1883` → WS `9001` | Telemetry every `1s` + instant event publish |
| **Dashboard → ESP32** | `aqua_team/tank/control` | WS `9001` → TCP `1883` | Remote `AUTO / ON / OFF` & Valve commands |

### Telemetry Schema (`aqua_team/tank/data`)
```json
{
  "water_level": 45,
  "distance_cm": 9.9,
  "leak_detected": false,
  "leak_raw": 12,
  "pump": "ON",
  "valve": "OPEN",
  "mode": "AUTO",
  "alert": "NORMAL"
}
```

### Control Commands (`aqua_team/tank/control`)
- **Pump Auto Mode:** `{"pump":"AUTO"}`
- **Manual Pump ON:** `{"pump":"ON"}`
- **Manual Pump OFF:** `{"pump":"OFF"}`
- **Valve Control:** `{"valve":"OPEN"}` / `{"valve":"CLOSE"}`

## 3. Fail-Safe Priority Rules (LeakGuard)
Safety logic is enforced strictly at the **firmware level** so dashboard glitches or network drops can never damage hardware:

1. **Priority 1 — Leak Override:** If `leak_detected == true`, the pump is forced `OFF`, the simulated main valve switches to `CLOSED`, the buzzer beeps intermittently, and all remote `{"pump":"ON"}` commands are rejected.
2. **Priority 2 — Sensor Fault Protection:** Three consecutive invalid ultrasonic readings trigger `SENSOR ERROR` and halt the pump immediately.
3. **Priority 3 — Overflow Guard:** Even in `MANUAL` mode, reaching `100%` water level forces the pump `OFF`.
4. **Priority 4 — Non-Blocking Reconnect:** Wi-Fi retries every `10s` and MQTT every `5s` in the background without blocking sensor polling or leak alarms.
