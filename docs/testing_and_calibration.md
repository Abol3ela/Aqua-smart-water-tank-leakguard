# Sensor Calibration & Signal Filtering

## 1. Ultrasonic Tank Calibration
Because the physical prototype tank has a compact height, exact empty and full sensor distances were measured experimentally:

| Parameter | Constant Name | Calibrated Value |
| :--- | :--- | :--- |
| Empty Tank Distance (0%) | TANK_EMPTY_DIST_CM | 12.2 cm |
| Full Tank Distance (100%) | TANK_FULL_DIST_CM | 7.0 cm |
| Auto Pump Start Threshold | PUMP_ON_PERCENT | ≤ 20% |
| Auto Pump Stop Threshold | PUMP_OFF_PERCENT | 100% |

### Percentage Formula
water_level (%) = constrain(round(((12.2 - dist_cm) / (12.2 - 7.0)) * 100), 0, 100)

### Ripple Noise Rejection
- Each cycle reads 5 ultrasonic samples (15 ms apart), discards out-of-range values (less than 2 cm or greater than 400 cm), sorts valid readings, and picks the median.
- This prevents sudden false spikes caused by water surface ripples during pumping.

## 2. Leak Sensor Calibration & Hysteresis
The ESP32 uses 12-bit ADC resolution (0–4095) on GPIO 34, averaging 10 samples per cycle:

- **Trigger Threshold (LEAK_THRESHOLD):** ADC ≥ 500 → activates Leak Alert immediately.
- **Clear Threshold (LEAK_THRESHOLD - LEAK_HYSTERESIS):** ADC ≤ 350 → clears alert only after moisture drops cleanly, preventing rapid ON/OFF alarm flickering.
