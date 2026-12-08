/*
  ===========================================================
   SMART WATER LEAK & LEVEL MONITORING  -  ESP32 + Blynk
  ===========================================================
   - Water level sensor (analog)  -> GPIO34 (ADC1, works with WiFi)
   - Water leak sensor (analog AO) -> GPIO35 (ADC1, lower = wetter)
   - V0 = water level (0-100 %)
   - V1 = water leak  (0 / 1)
   - V2 = wetness     (0-100 %)  (optional datastream)
   - Event "water_leak" sent once per new leak
*/

#define BLYNK_TEMPLATE_ID "TMPL6PVQCkJtw"
#define BLYNK_TEMPLATE_NAME "Smart Water Leak and Level Monitoring"
#define BLYNK_AUTH_TOKEN "Oika2Cfe9TQE5jHSs6GmbwGouqf4UHR9"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// ---------------- WiFi ----------------
char ssid[] = "Alesa";
char pass[] = "16916300";

// ---------------- Pins ----------------
#define WATER_PIN 34  // water level sensor S (analog)
#define LEAK_PIN 35   // leak sensor AO (analog, ADC1 - works with WiFi)

// ---------------- Calibration ----------------
const int DRY_VALUE = 1100;   // raw reading when empty
const int FULL_VALUE = 1260;  // raw reading when full

const int LEAK_DRY_VALUE = 4095;  // leak sensor raw when completely dry
const int LEAK_WET_VALUE = 1500;  // leak sensor raw when fully wet
const int LEAK_ON_LEVEL = 2800;   // below this = leak
const int LEAK_OFF_LEVEL = 3200;  // must rise above this to clear (hysteresis)

// ---------------- Settings ----------------
const int SAMPLES = 20;                     // readings to average
const int LEAK_CONFIRM = 2;                 // wet readings in a row = leak
const unsigned long READ_INTERVAL = 2000;   // ms
const unsigned long CONNECT_CHECK = 10000;  // ms

BlynkTimer timer;

int sensorValue = 0;
int waterLevel = 0;
int leakRaw = 0;
int wetness = 0;
int waterLeak = 0;
int previousLeak = 0;
int wetCount = 0;
bool leakEventPending = false;  // leak happened while offline

// ===========================================================
// Sensors
// ===========================================================
int readAverage(int pin) {
  long total = 0;
  for (int i = 0; i < SAMPLES; i++) {
    total += analogRead(pin);
    delay(5);
  }
  return total / SAMPLES;
}

int readLeak() {
  leakRaw = readAverage(LEAK_PIN);
  wetness = map(leakRaw, LEAK_DRY_VALUE, LEAK_WET_VALUE, 0, 100);
  wetness = constrain(wetness, 0, 100);

  // Hysteresis: wet below ON level, dry only above OFF level
  bool wetNow;
  if (previousLeak == 0) wetNow = (leakRaw < LEAK_ON_LEVEL);
  else wetNow = (leakRaw < LEAK_OFF_LEVEL);

  if (wetNow) {
    if (wetCount < LEAK_CONFIRM) wetCount++;
  } else {
    wetCount = 0;
  }
  return (wetCount >= LEAK_CONFIRM) ? 1 : 0;
}

// ===========================================================
// Main job (every 2 s)
// ===========================================================
void sendData() {
  sensorValue = readAverage(WATER_PIN);
  waterLevel = map(sensorValue, DRY_VALUE, FULL_VALUE, 0, 100);
  waterLevel = constrain(waterLevel, 0, 100);

  waterLeak = readLeak();

  // New leak -> mark event to be sent
  if (waterLeak == 1 && previousLeak == 0) {
    leakEventPending = true;
    Serial.println("[LEAK] Water leak detected!");
  }
  if (waterLeak == 0 && previousLeak == 1) {
    Serial.println("[LEAK] Leak cleared");
  }
  previousLeak = waterLeak;

  Serial.printf("Level raw: %d (%d%%)  |  Leak raw: %d  Wetness: %d%%  Leak: %d  |  WiFi: %s  |  Blynk: %s\n",
                sensorValue, waterLevel, leakRaw, wetness, waterLeak,
                WiFi.status() == WL_CONNECTED ? "OK" : "NO",
                Blynk.connected() ? "OK" : "NO");

  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, waterLevel);
    Blynk.virtualWrite(V1, waterLeak);
    Blynk.virtualWrite(V2, wetness);

    if (leakEventPending) {
      Blynk.logEvent("water_leak", "Water leak detected!");
      leakEventPending = false;
    }
  }
}

// ===========================================================
// Connection handling (non-blocking)
// ===========================================================
void checkConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Not connected -> retrying...");
    WiFi.disconnect();
    WiFi.begin(ssid, pass);
    return;
  }
  if (!Blynk.connected()) {
    Serial.println("[Blynk] Not connected -> retrying...");
    Blynk.connect(3000);  // wait max 3 s
  }
}

// Runs every time the device (re)connects to Blynk
BLYNK_CONNECTED() {
  Serial.println("[Blynk] Connected");
  Blynk.virtualWrite(V0, waterLevel);
  Blynk.virtualWrite(V1, waterLeak);
  Blynk.virtualWrite(V2, wetness);
}

// ===========================================================
// Setup & Loop
// ===========================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n===== WATER LEAK & LEVEL MONITOR =====");

  analogReadResolution(12);
  analogSetPinAttenuation(WATER_PIN, ADC_11db);  // full 0 - 3.3 V range
  analogSetPinAttenuation(LEAK_PIN, ADC_11db);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, pass);

  Blynk.config(BLYNK_AUTH_TOKEN);

  // Try to connect for up to 10 s, then continue anyway
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WiFi] Connected, IP: " + WiFi.localIP().toString());
    Blynk.connect(5000);
  } else {
    Serial.println("[WiFi] Failed -> working offline, will retry");
  }

  timer.setInterval(READ_INTERVAL, sendData);
  timer.setInterval(CONNECT_CHECK, checkConnection);
}

void loop() {
  if (Blynk.connected()) Blynk.run();
  timer.run();
}
