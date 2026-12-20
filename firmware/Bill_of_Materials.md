# Bill of Materials (BOM) & Component Roles

| # | Component | Qty | Role in System |
| :-: | :--- | :-: | :--- |
| 1 | **ESP32 DevKit V1** | 1 | Main microcontroller, Wi-Fi connectivity, local fail-safe logic |
| 2 | **HC-SR04 Ultrasonic Sensor** | 1 | Non-contact water level measurement |
| 3 | **Analog Water Leak Sensor** | 1 | Early leak detection beneath/around the tank |
| 4 | **1-Channel 5V Relay Module** | 1 | Isolated switching for the water pump (Active-LOW) |
| 5 | **Mini DC Water Pump** | 1 | Tank refilling actuator |
| 6 | **16x2 LCD with I2C Backpack** | 1 | Local real-time status display (works offline) |
| 7 | **Active Buzzer Module** | 1 | Audible intermittent leak alarm |
| 8 | **Status LEDs (Green, Yellow, Red)** | 3 | Instant visual state indicators |
| 9 | **Resistors (`220Ω–330Ω`, `1kΩ`, `2kΩ`)** | 5 | LED current limiting & ultrasonic `ECHO` voltage divider |
| 10 | **Breadboard & Jumper Wires** | 1 set | Circuit assembly and signal distribution |
