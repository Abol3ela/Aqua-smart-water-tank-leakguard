#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===================== 1. إعدادات الشبكة والـ MQTT =====================
const char* WIFI_SSID   = "";
const char* WIFI_PASS   = "";

// Local Mosquitto
const char* MQTT_BROKER = "";
// const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;

const char* DATA_TOPIC    = "aqua_team/tank/data";
const char* CONTROL_TOPIC = "aqua_team/tank/control";

// ===================== 2. توزيع الأرجل (Pinout) =====================
#define TRIG_PIN        26
#define ECHO_PIN        25
#define LEAK_PIN        34   // ADC1 (آمن مع الـ Wi-Fi)
#define RELAY_PIN       27
#define BUZZER_PIN      33
#define GREEN_LED_PIN   18
#define YELLOW_LED_PIN  23
#define RED_LED_PIN     19

// ===================== 3. ثوابت المعايرة المعتمدة =====================
const float TANK_EMPTY_DIST_CM = 12.2;
const float TANK_FULL_DIST_CM  = 7.0;

const int PUMP_ON_PERCENT  = 20;
const int PUMP_OFF_PERCENT = 100;

const int LEAK_THRESHOLD  = 500;
const int LEAK_HYSTERESIS = 150;

const bool RELAY_ACTIVE_LOW  = true;
const bool BUZZER_ACTIVE_LOW = false;

// ===================== 4. المتغيرات والأجهزة =====================
LiquidCrystal_I2C lcd(0x27, 16, 2);
WiFiClient   espClient;
PubSubClient mqtt(espClient);

bool  pumpState      = false;
bool  valveOpen      = true;  // حالة افتراضية للمحبس (بيقفل أوتوماتيك وقت التسريب)
bool  leakDetected   = false;
bool  sensorError    = false;
bool  manualMode     = false;
bool  manualPumpReq  = false;
bool  forcePublish   = false;

int   waterPercent   = 0;
int   lastLeakVal    = 0;
float lastDistCm     = -1.0;
int   errorCount     = 0;

unsigned long lastUpdateMs  = 0;
unsigned long lastBeepMs    = 0;
unsigned long lastPublishMs = 0;
unsigned long lastMqttTryMs = 0;
unsigned long lastWifiTryMs = 0;
bool buzzerToggle           = false;

const unsigned long UPDATE_INTERVAL_MS  = 400;
const unsigned long BEEP_INTERVAL_MS    = 350;
const unsigned long PUBLISH_INTERVAL_MS = 1000;

// ===================== 5. دوال التحكم في المخارج =====================
void setPump(bool state) {
  pumpState = state;
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, state ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, state ? HIGH : LOW);
  }
}

void setBuzzer(bool state) {
  if (BUZZER_ACTIVE_LOW) {
    if (state) {
      pinMode(BUZZER_PIN, OUTPUT);
      digitalWrite(BUZZER_PIN, LOW);
    } else {
      pinMode(BUZZER_PIN, INPUT);
    }
  } else {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, state ? HIGH : LOW);
  }
}

void setLEDs(bool green, bool yellow, bool red) {
  digitalWrite(GREEN_LED_PIN,  green  ? HIGH : LOW);
  digitalWrite(YELLOW_LED_PIN, yellow ? HIGH : LOW);
  digitalWrite(RED_LED_PIN,    red    ? HIGH : LOW);
}

// ===================== 6. دوال قراءة الحساسات =====================
float readSingleDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 25000);
  if (duration == 0) return -1.0;
  return (duration * 0.0343) / 2.0;
}

float readFilteredDistanceCm() {
  float samples[5];
  int validCount = 0;

  for (int i = 0; i < 5; i++) {
    float d = readSingleDistanceCm();
    if (d >= 2.0 && d <= 400.0) {
      samples[validCount++] = d;
    }
    delay(15);
  }

  if (validCount == 0) return -1.0;

  for (int i = 0; i < validCount - 1; i++) {
    for (int j = i + 1; j < validCount; j++) {
      if (samples[j] < samples[i]) {
        float tmp  = samples[i];
        samples[i] = samples[j];
        samples[j] = tmp;
      }
    }
  }
  return samples[validCount / 2];
}

int readLeakAverage() {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(LEAK_PIN);
    delay(2);
  }
  return sum / 10;
}

int distanceToPercent(float distCm) {
  float pct = ((TANK_EMPTY_DIST_CM - distCm) / (TANK_EMPTY_DIST_CM - TANK_FULL_DIST_CM)) * 100.0;
  return constrain((int)round(pct), 0, 100);
}

// ===================== 7. استقبال أوامر JSON من الـ Dashboard =====================
void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  char msgBuf[128];
  unsigned int copyLen = (length < sizeof(msgBuf) - 1) ? length : (sizeof(msgBuf) - 1);
  memcpy(msgBuf, payload, copyLen);
  msgBuf[copyLen] = '\0';

  String cmd = String(msgBuf);
  cmd.trim();
  Serial.println("[MQTT CMD] " + cmd);
  cmd.toUpperCase();

  // أوامر الطلمبة: {"pump":"ON"} | {"pump":"OFF"} | {"pump":"AUTO"}
  if (cmd.indexOf("PUMP") >= 0) {
    if (cmd.indexOf("AUTO") >= 0) {
      manualMode = false;
    } else if (cmd.indexOf("ON") >= 0) {
      manualMode = true;
      // حماية قصوى: منع التشغيل وقت التسريب أو امتلاء الخزان
      if (!leakDetected && !sensorError && waterPercent < PUMP_OFF_PERCENT) {
        manualPumpReq = true;
      } else {
        manualPumpReq = false;
      }
    } else if (cmd.indexOf("OFF") >= 0) {
      manualMode    = true;
      manualPumpReq = false;
    }
  }

  // أوامر المحبس: {"valve":"OPEN"} | {"valve":"CLOSE"}
  if (cmd.indexOf("VALVE") >= 0) {
    if (cmd.indexOf("OPEN") >= 0 && !leakDetected) {
      valveOpen = true;
    } else if (cmd.indexOf("CLOSE") >= 0) {
      valveOpen = false;
    }
  }

  forcePublish = true;
}

void publishTelemetry() {
  if (!mqtt.connected()) return;

  const char* alertMsg = "NORMAL";
  if (leakDetected) {
    alertMsg = "LEAK DETECTED! PUMP STOPPED";
  } else if (sensorError) {
    alertMsg = "SENSOR ERROR! PUMP STOPPED";
  }

  char json[256];
  snprintf(json, sizeof(json),
    "{\"water_level\":%d,\"distance_cm\":%.1f,\"leak_detected\":%s,\"leak_raw\":%d,\"pump\":\"%s\",\"valve\":\"%s\",\"mode\":\"%s\",\"alert\":\"%s\"}",
    waterPercent,
    lastDistCm,
    leakDetected ? "true" : "false",
    lastLeakVal,
    pumpState ? "ON" : "OFF",
    valveOpen ? "OPEN" : "CLOSED",
    manualMode ? "MANUAL" : "AUTO",
    alertMsg
  );

  mqtt.publish(DATA_TOPIC, json);
}

void maintainConnections(unsigned long now) {
  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastWifiTryMs >= 10000) {
      lastWifiTryMs = now;
      Serial.println("[WiFi] Reconnecting...");
      WiFi.reconnect();
    }
    return;
  }

  if (!mqtt.connected()) {
    if (now - lastMqttTryMs >= 5000) {
      lastMqttTryMs = now;
      String clientId = "ESP32_AquaTank_" + String((uint32_t)ESP.getEfuseMac(), HEX);
      Serial.print("[MQTT] Connecting to broker... ");
      if (mqtt.connect(clientId.c_str())) {
        Serial.println("CONNECTED!");
        mqtt.subscribe(CONTROL_TOPIC);
        forcePublish = true;
      } else {
        Serial.print("FAILED, rc=");
        Serial.println(mqtt.state());
      }
    }
  } else {
    mqtt.loop();
  }
}

// ===================== 8. تحديث شاشة الـ LCD =====================
void updateLCD() {
  char line1[17];
  char line2[17];

  if (leakDetected) {
    snprintf(line1, sizeof(line1), "!! LEAK ALERT !!");
    if (sensorError) {
      snprintf(line2, sizeof(line2), "Lvl:ERR  Pmp:OFF");
    } else {
      snprintf(line2, sizeof(line2), "Lvl:%3d%% Pmp:OFF", waterPercent);
    }
  } else if (sensorError) {
    snprintf(line1, sizeof(line1), "SENSOR ERROR!   ");
    snprintf(line2, sizeof(line2), "Pump Stopped    ");
  } else {
    snprintf(line1, sizeof(line1), "Lvl:%3d%% Pmp:%-3s", waterPercent, pumpState ? "ON" : "OFF");
    snprintf(line2, sizeof(line2), "%c %-3s %-10s",
      mqtt.connected() ? 'W' : '-',
      manualMode ? "MAN" : "AUT",
      pumpState ? "FILLING" : "SAFE"
    );
  }

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// ===================== 9. الإعداد والتشغيل =====================
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  setPump(false);
  setBuzzer(false);
  setLEDs(false, false, false);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Tank & LeakGuard");
  lcd.setCursor(0, 1);
  lcd.print("Connecting WiFi ");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 6000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WiFi] Connected! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("[WiFi] OFFLINE mode (will retry in background)");
  }

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setCallback(onMqttMessage);

  lcd.clear();
}

void loop() {
  unsigned long now = millis();

  maintainConnections(now);

  if (leakDetected) {
    if (now - lastBeepMs >= BEEP_INTERVAL_MS) {
      lastBeepMs = now;
      buzzerToggle = !buzzerToggle;
      setBuzzer(buzzerToggle);
    }
  } else {
    buzzerToggle = false;
    setBuzzer(false);
  }

  if (now - lastUpdateMs >= UPDATE_INTERVAL_MS) {
    lastUpdateMs = now;

    lastLeakVal = readLeakAverage();
    if (!leakDetected && lastLeakVal >= LEAK_THRESHOLD) {
      leakDetected = true;
      valveOpen    = false; // غلق المحبس أوتوماتيك وقت التسريب
      forcePublish = true;
    } else if (leakDetected && lastLeakVal <= (LEAK_THRESHOLD - LEAK_HYSTERESIS)) {
      leakDetected = false;
      valveOpen    = true;
      forcePublish = true;
    }

    float d = readFilteredDistanceCm();
    if (d < 0) {
      errorCount++;
      if (errorCount >= 3) sensorError = true;
    } else {
      errorCount   = 0;
      sensorError  = false;
      lastDistCm   = d;
      waterPercent = distanceToPercent(d);
    }

    bool prevPump = pumpState;

    if (leakDetected || sensorError) {
      setPump(false);
      manualPumpReq = false;
      setLEDs(false, false, true);
    } else if (manualMode) {
      if (waterPercent >= PUMP_OFF_PERCENT) {
        manualPumpReq = false;
      }
      setPump(manualPumpReq);
      setLEDs(!pumpState, pumpState, false);
    } else {
      if (!pumpState && waterPercent <= PUMP_ON_PERCENT) {
        setPump(true);
      } else if (pumpState && waterPercent >= PUMP_OFF_PERCENT) {
        setPump(false);
      } else {
        setPump(pumpState);
      }
      setLEDs(!pumpState, pumpState, false);
    }

    if (pumpState != prevPump) {
      forcePublish = true;
    }

    updateLCD();

    Serial.print("Dist: ");     Serial.print(lastDistCm, 1);
    Serial.print("cm | Lvl: "); Serial.print(waterPercent);
    Serial.print("% | Leak: "); Serial.print(lastLeakVal);
    Serial.print(" | Mode: ");  Serial.print(manualMode ? "MAN" : "AUT");
    Serial.print(" | Pump: ");  Serial.print(pumpState ? "ON" : "OFF");
    Serial.print(" | MQTT: ");  Serial.println(mqtt.connected() ? "OK" : "OFFLINE");
  }

  if (forcePublish || (now - lastPublishMs >= PUBLISH_INTERVAL_MS)) {
    lastPublishMs = now;
    forcePublish  = false;
    publishTelemetry();
  }
}
