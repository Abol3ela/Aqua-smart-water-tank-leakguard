# ESP32 Firmware Setup & Libraries

## 1. Arduino IDE Board Setup
1. Open **File → Preferences** and add the Espressif board URL:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Open **Boards Manager**, search for **`esp32`** by **Espressif Systems**, and install it.
   *(Built-in libraries included automatically: `WiFi.h`, `Wire.h`)*

## 2. Required External Libraries (Library Manager)
| Library Name | Author | Purpose |
| :--- | :--- | :--- |
| **PubSubClient** | Nick O'Leary | MQTT client communication over TCP (`1883`) |
| **LiquidCrystal I2C** | Frank de Brabander | Driving the 16x2 I2C LCD (`0x27`) |

## 3. Configuration Before Uploading
Update the following constants at the top of `tank_leakguard.ino`:
- `WIFI_SSID` / `WIFI_PASS`: Must be a **2.4 GHz** network (ESP32 does not support 5 GHz).
- `MQTT_BROKER`: IPv4 address of the laptop hosting Mosquitto (check using `ipconfig`).

## 4. Key Firmware Timing Intervals
- **Sensor & Control Loop:** `400 ms`
- **Buzzer Alert Toggle:** `350 ms`
- **Periodic Telemetry Publish:** `1000 ms` (plus immediate publish on state change)
- **Serial Monitor Baud Rate:** `115200`
