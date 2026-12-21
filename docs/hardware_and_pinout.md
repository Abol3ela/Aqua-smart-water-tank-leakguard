# Hardware Wiring & ESP32 Pinout

## 1. Complete Pin Mapping

| Component | Module Pin | ESP32 GPIO | Power Rail | Remarks |
| :--- | :--- | :--- | :--- | :--- |
| **16x2 I2C LCD** | `SDA` | `GPIO 21` | `5V` | Default I2C Address: `0x27` |
| **16x2 I2C LCD** | `SCL` | `GPIO 22` | `5V` | Shared I2C Bus |
| **HC-SR04 Ultrasonic** | `TRIG` | `GPIO 26` | `5V` | Output pulse (`10 µs`) |
| **HC-SR04 Ultrasonic** | `ECHO` | `GPIO 25` | `5V → 3.3V` | **Voltage divider required** |
| **Analog Leak Sensor** | `S (Signal)` | `GPIO 34` | `3.3V` | **ADC1 pin** (safe while Wi-Fi is active) |
| **5V Relay Module** | `IN` | `GPIO 27` | `5V` | **Active-LOW** (`LOW` = Pump ON) |
| **Active Buzzer** | `I/O` | `GPIO 33` | `3.3V` | **Active-HIGH** intermittent alert |
| **Green LED** | Anode (`+`) | `GPIO 18` | `3.3V` | Safe / Standby (via `220Ω–330Ω`) |
| **Yellow LED** | Anode (`+`) | `GPIO 23` | `3.3V` | Pump Filling (via `220Ω–330Ω`) |
| **Red LED** | Anode (`+`) | `GPIO 19` | `3.3V` | Leak or Sensor Error (via `220Ω–330Ω`) |

## 2. Critical Circuit Notes
- **ECHO Pin Protection:** HC-SR04 outputs `5V` on `ECHO`, while ESP32 GPIOs are `3.3V`-tolerant only. A `1kΩ` / `2kΩ` resistor voltage divider steps `ECHO` down safely to `~3.3V`.
- **ADC1 Selection:** `GPIO 34` belongs to `ADC1`. `ADC2` pins cannot be used reliably alongside ESP32 Wi-Fi.
- **Relay Isolation:** The water pump power circuit is wired strictly through the isolated `COM` and `NO` (Normally Open) terminals of the relay so the pump stays OFF if the controller loses power.
- **Common Ground:** All `GND` lines (ESP32, sensors, LCD, relay logic side) must share a common ground rail.
