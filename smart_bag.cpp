#define ENABLE_USER_AUTH      // database login (email / password)
#define ENABLE_SERVICE_AUTH   // FCM sending (service account)
#define ENABLE_DATABASE
#define ENABLE_MESSAGING

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <HX711.h>
#include <TinyGPSPlus.h>
#include <time.h>
#include <sys/time.h>

// ===========================================================
//  1) SETTINGS  (edit here)
// ===========================================================

// ---- WiFi ----
const char* WIFI_SSID = "qreeb_4G";
const char* WIFI_PASS = "0548823508";

// ---- Firebase project ----
#define API_KEY "AIzaSyDPvCK9Re0nduJQckTT7UxilklbRdKPX-Q"                          // Project settings -> General
#define DATABASE_URL "https://general-database-36dbf-default-rtdb.firebaseio.com"  // Realtime Database page
#define PROJECT_ID "general-database-36dbf"

// ---- Bag login (Firebase Auth -> Email/Password user) ----
#define USER_EMAIL "espkid@gmail.com"
#define USER_PASSWORD "12345678"

// ---- FCM service account (role: "Firebase Cloud Messaging API Admin" ONLY) ----
#define FCM_CLIENT_EMAIL "test-74@general-database-36dbf.iam.gserviceaccount.com"
const char FCM_PRIVATE_KEY[] PROGMEM = "-----BEGIN PRIVATE KEY-----\nMIIEvQIBADANBgkqhkiG9w0BAQEFAASCBKcwggSjAgEAAoIBAQCyg70GzDb1A15c\nqyMGmFN/hKQcS+9Bxpbvbp0pqVWEsdFcsI6o6WTc2TMNc0KNYv91Ujts7eRzXlR6\n7oFi0FVt3EbnyaHoMVsDbYv79yBXPqpCGoJ30KYWt5ovcWd2he+loATWgwk1Hmpj\nPOoEzSTLvAfj7Tz0F+L5DfL1Uo9W0meI1o6/9iC4mHqStJ729pSTRBcWKc7GTrwl\nLChPxRdeCSlQgvlu99PmduaCYwwtuYeT8Z0029tZAjybooIqSFR6oLFhbos1gARb\nVP3OBaBjHTtUZnYAei2R9mzGGPtJz1Ew9Ou2T1M3pAqtV5gpAUhwnkBJKv9GHQpU\nwiVWnGQ9AgMBAAECggEABCM3i2PKVk14r28sBagcL1V0tE8yQXUH5I7Mx71sBQJW\nFu7kr5eRRekm3MXyIfLMdvyr8e9lnyLtlFfY2eB4Sm6TmiW7QfV65Y5xcyqcLkl+\nir+wjHRilR42Tak0O7QJBO67jflFilylHJ250tiqZKp8CFVkV0gCc8FWA0ehmOKH\nqOSbUdvfy+1Lhx1zgGt/9Gg1SvtyOEVCjc3XBTLCpWNZcWk9+a1Ax0Fx54dnpuFO\nQ0IUQWriXGQhbfFwgU0ybetvlSyFmL2H0G1XxWQqSnlvbDJr9IfI7ijz6x/yroj/\n3dxLgydmwiuDzQISPO+H/G/gPi/nA0pXOrHbhidDZQKBgQDV/BaxW9XwPge7+SxR\n9ua6NsLuc1S3KdsExFxvZdbK/KG0pwzX3z9woPWtzhcrBOL2lpZVvJmIP3xCCHWx\nZwyz38Cqtkt0I5s1hTVNHYbYcJoaiq+T7FAhtxlSdUj5bRagQpECoE/5yKicfQFD\nmcvHk6m6vqh8XoUEvo3axnHhKwKBgQDVkL/UNkCbBkNPzh4wtWbrvF8qdTRHWnmk\n/1Vl0jRvErNS09DnmaAK4ALLqyS/6SPmANaO1/Yvfjj9bXIs0yAIkcwN+ywPnDyw\nK7Yn4uWjmuv46GnWoG02gLgDNrZsSv67koNc9dKI3PzImjJkO1GpUO2qcFzlIFRa\nWjE4h0UMNwKBgGqPSs2vqe4lNbzJ7OQ0S9nXg2MzU7CSy1qoXk+rKzeSbwSDW8X0\niqcPwMh4pNjragraGqs/bEWJN9u6UsGxS4YXmt5oQVLomFYiq9RnK8uE53joL18+\ngvkHMTj65wgu5uGPxJ7GLo14+15Scdq0L+KHCjLQ1x54A03Fhua3g+ZZAoGAaZx4\nUKA3mLIjLV73rQy4BdGUmjF1leeXClI+T+kAhwEPbuFSiIV/EIGwwDk1JjZLy10U\nvXTsyJW55xFtid8qEzLOXwebxWh01oX3QYhCGYLuOJvuYvXYrEBBP02aLrlzeRy+\nG4VxBL+LvkQKsWhoPLvJnCSOu7weGsRJXPP/4EcCgYEAoVyskCHK8L9gWJKaDxm1\ndrxSbCIJJX/qLjDw+T11bqDX+kh/ez9sqIDTQadOOKDZACHaEg1zfJKCZUHK22zz\n5EvLb4LHQm+P1flHReXySll5hdRLJ9IdaPbt4Z1FmpnglakxbxGZEQ39OPN7QHfZ\n8trOkrbAUYDWjYPSersgTIY=\n-----END PRIVATE KEY-----\n";
#define FCM_TOPIC "bag_alerts"
#define FCM_CHANNEL "high_importance_channel"

// ---- Calibration: true = only run load cell calibration in Serial Monitor ----
#define CALIBRATE_MODE false

// ===========================================================
//  2) PINS
// ===========================================================
const int PIN_I2C_SDA   = 21;   // OLED + MPU6050
const int PIN_I2C_SCL   = 22;
const int PIN_GPS_RX    = 16;   // ESP32 RX2  <-  GPS TX
const int PIN_GPS_TX    = 17;   // ESP32 TX2  ->  GPS RX
const int PIN_HX_DT     = 32;   // HX711 DT
const int PIN_HX_SCK    = 33;   // HX711 SCK
const int PIN_SOS_TOUCH = 4;    // touch pin (T0) - wire = SOS button

// ===========================================================
//  3) TUNING
// ===========================================================

// ---- Load cell (paste calibration results here) ----
const long  LOAD_OFFSET      = -195734;     // raw value of the EMPTY bag
const float LOAD_SCALE       = -568703.38;  // raw units per 1 kg (negative = cell wired reversed, OK)
const float CAL_REFERENCE_KG = 1.0;   // default reference weight for calibration
const int   CAL_SAMPLES      = 20;    // readings averaged during calibration

// ---- Weight behaviour ----
const float DEFAULT_MAX_BAG_KG         = 2.3;   // used until the app sends a value
const float NEAR_LIMIT_RATIO           = 0.85;  // weight / max >= this = near limit (same as app)
const float OVERWEIGHT_RESET_KG        = 0.1;   // must drop below MAX - this to re-arm
const unsigned long OVERWEIGHT_HOLD_MS = 3000;  // must stay over for this long
const float WEIGHT_SMOOTHING           = 0.3;   // 0..1 (lower = smoother)
const float WEIGHT_ZERO_BAND_KG        = 0.03;  // below this shows 0.00
const int   WEIGHT_DECIMALS            = 2;

// ---- GPS ----
const long GPS_BAUD = 9600;
const unsigned long GPS_SAVE_MS = 3000;          // save last location every 3 s

// ---- Motion detection (MPU6050, values in g) ----
const float KNOCK_G                   = 3.0;     // spike above this = knock
const float CRASH_G                   = 6.0;     // spike above this = crash
const float FALL_FREEFALL_G           = 0.35;    // below this = free fall
const unsigned long FALL_FREEFALL_MS  = 200;     // free fall must last this long
const float FALL_IMPACT_G             = 3.5;     // impact after free fall
const unsigned long FALL_WINDOW_MS    = 1000;    // impact must come within this
const unsigned long SPIKE_WINDOW_MS   = 60;      // peak measured over this window
const unsigned long MOTION_LOCKOUT_MS = 300;     // ignore bounce after an event
const unsigned long MPU_SAMPLE_MS     = 10;      // 100 samples / second
const float MOVE_G                    = 0.15;    // |g - 1| above this = movement
const unsigned long MOVING_HOLD_MS    = 10000;   // "moving" stays true 10 s after last movement

// ---- SOS touch ----
const int SOS_TOUCH_THRESHOLD    = 30;    // ESP32: touched = value BELOW this
const unsigned long SOS_HOLD_MS  = 300;   // hold this long to trigger

// ---- bag_info update rates ----
const float WEIGHT_SEND_DELTA_KG      = 0.05;   // send when weight changes more than this
const unsigned long WEIGHT_SEND_MIN_MS = 2000;  // ...but at most every 2 s
const unsigned long SEND_MOVING_MS    = 10000;  // full update every 10 s while moving
const unsigned long SEND_STILL_MS     = 30000;  // full update (heartbeat) every 30 s while still

// ---- Alerts / timing ----
const unsigned long ALERT_COOLDOWN_MS = 10000;  // same alert type max once / 10 s
const unsigned long STATE_HOLD_MS     = 5000;   // alert text stays on screen
const unsigned long SCREEN_MS         = 300;    // OLED refresh
const unsigned long WIFI_RETRY_MS     = 15000;  // reconnect attempt interval
const unsigned long STATUS_LOG_MS     = 2000;   // serial status line

// ===========================================================
//  4) GLOBALS
// ===========================================================

enum AlertType {
  ALERT_NONE = -1,
  ALERT_KNOCK,
  ALERT_CRASH,
  ALERT_FALL,
  ALERT_SOS,
  ALERT_OVERWEIGHT,
  ALERT_COUNT
};

enum WeightState { WS_OK, WS_NEAR, WS_OVER };

// ---- Devices ----
Adafruit_SSD1306 display(128, 64, &Wire, -1);
HX711 scale;
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
Preferences prefs;

const uint8_t OLED_ADDR = 0x3C;
const uint8_t MPU_ADDR  = 0x68;   // 0x69 if AD0 is HIGH

// ---- Firebase ----
using AsyncClient = AsyncClientClass;
WiFiClientSecure dbSsl, streamSsl, fcmSsl;
AsyncClient dbClient(dbSsl), streamClient(streamSsl), fcmClient(fcmSsl);
UserAuth    userAuth(API_KEY, USER_EMAIL, USER_PASSWORD, 3000);
ServiceAuth fcmAuth(FCM_CLIENT_EMAIL, PROJECT_ID, FCM_PRIVATE_KEY, 3000);
FirebaseApp dbApp, fcmApp;
RealtimeDatabase Database;
Messaging messaging;
bool firebaseStarted = false;
bool timeSet = false;                  // FCM login needs the real time
unsigned long lastTimeTryMs = 0;

// ---- Device status ----
bool oledOk = false, mpuOk = false, loadCellOk = false;

// ---- Weight ----
float weightKg = 0;
long  lastRaw = 0;
bool  weightReady = false;
bool  overweightLatched = false;
unsigned long overSinceMs = 0;
float maxBagKg = DEFAULT_MAX_BAG_KG;   // from /kid_info (saved in flash)
float newMaxKg = -1;                   // set by the stream callback

// ---- GPS (last saved location) ----
double lastLat = 0, lastLng = 0;
bool   hasLocation = false;
unsigned long lastGpsSaveMs = 0;

// ---- Motion ----
float lastG = 1.0, lastPeakG = 0;
unsigned long lastMpuMs = 0, lastMotionMs = 0;
unsigned long freeFallStartMs = 0, fallArmedUntilMs = 0;
unsigned long spikeStartMs = 0, lockoutUntilMs = 0;
float spikePeakG = 0;

// ---- bag_info sending ----
bool  sentMoving = false;
float sentWeight = -1;                 // -1 forces the first update
unsigned long lastBagSendMs = 0;

// ---- Alerts ----
unsigned long lastAlertMs[ALERT_COUNT];
int    pendingAlert = ALERT_NONE;      // alert saved while offline
String pendingLog = "";

// ---- Screen + timers ----
const char* stateText = "";            // temporary alert text ("" = show weight state)
unsigned long stateUntilMs = 0;
unsigned long lastScreenMs = 0, lastWifiTryMs = 0, lastStatusMs = 0;

// ===========================================================
//  5) SMALL HELPERS
// ===========================================================

// true once every "ms" (use with its own timer variable)
bool every(unsigned long& last, unsigned long ms) {
  if (millis() - last >= ms) { last = millis(); return true; }
  return false;
}

String jsonEscape(const String& s) {
  String out = "";
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\\') out += "\\\\";
    else if (c == '"') out += "\\\"";
    else if (c == '\n') out += "\\n";
    else if (c != '\r') out += c;
  }
  return out;
}

String jsonBool(bool v) { return v ? "true" : "false"; }

const char* alertNameEn(int type) {
  switch (type) {
    case ALERT_KNOCK:      return "KNOCK";
    case ALERT_CRASH:      return "CRASH";
    case ALERT_FALL:       return "FALL";
    case ALERT_SOS:        return "SOS";
    case ALERT_OVERWEIGHT: return "OVERWEIGHT";
  }
  return "?";
}

// Notification title (Arabic)
const char* alertTitleAr(int type) {
  switch (type) {
    case ALERT_KNOCK:      return "⚠️ تنبيه: الحقيبة تعرضت لطرق";
    case ALERT_CRASH:      return "🚨 تنبيه: الحقيبة تعرضت لاصطدام قوي";
    case ALERT_FALL:       return "🚨 تنبيه: الحقيبة سقطت";
    case ALERT_SOS:        return "🆘 استغاثة: الطفل يطلب المساعدة!";
    case ALERT_OVERWEIGHT: return "⚖️ تنبيه: الحقيبة ثقيلة جدًا";
  }
  return "تنبيه";
}

// Notification body (Arabic)
String alertBodyAr(int type) {
  switch (type) {
    case ALERT_OVERWEIGHT:
      return "الوزن " + String(getWeightKg(), 2) + " كجم من أصل " + String(maxBagKg, 2) + " كجم — أخرج بعض الأغراض.";
    case ALERT_SOS:   return "الطفل ضغط زر الاستغاثة — اضغط لعرض موقعه.";
    case ALERT_FALL:  return "الحقيبة سقطت — اضغط لعرض موقع الطفل.";
    case ALERT_CRASH: return "الحقيبة تعرضت لاصطدام قوي — اضغط لعرض الموقع.";
  }
  return "";
}

// Which alerts send FCM (KNOCK is logged only)
bool alertIsPushed(int type) {
  return type == ALERT_SOS || type == ALERT_FALL || type == ALERT_CRASH || type == ALERT_OVERWEIGHT;
}

// Screen the app opens when the notification is tapped
const char* alertRoute(int type) {
  return type == ALERT_OVERWEIGHT ? "/home/bag" : "/home/bag/map";
}

// ===========================================================
//  6) LOAD CELL + WEIGHT STATE
// ===========================================================

void initLoadCell() {
  scale.begin(PIN_HX_DT, PIN_HX_SCK);
  loadCellOk = scale.wait_ready_timeout(1000);
  Serial.println(loadCellOk ? "[HX711] OK" : "[HX711] NOT FOUND");
}

// Non-blocking: reads only when the HX711 has a new sample
void updateWeight() {
  if (!loadCellOk || !scale.is_ready()) return;
  lastRaw = scale.read();
  float kg = (float)(lastRaw - LOAD_OFFSET) / LOAD_SCALE;
  if (!weightReady) { weightKg = kg; weightReady = true; }
  else weightKg += WEIGHT_SMOOTHING * (kg - weightKg);
}

// Clean value for screen + database
float getWeightKg() {
  if (weightKg < WEIGHT_ZERO_BAND_KG) return 0;
  return weightKg;
}

WeightState weightState() {
  float kg = getWeightKg();
  if (kg > maxBagKg) return WS_OVER;
  if (kg / maxBagKg >= NEAR_LIMIT_RATIO) return WS_NEAR;
  return WS_OK;
}

const char* weightStateKey(WeightState s) {
  return s == WS_OVER ? "over" : (s == WS_NEAR ? "near" : "ok");
}

const char* weightStateText(WeightState s) {
  return s == WS_OVER ? "TOO HEAVY" : (s == WS_NEAR ? "Near limit" : "Normal");
}

// ---- Calibration (only when CALIBRATE_MODE = true) ----
String readSerialLine() {
  while (Serial.available()) Serial.read();
  String s = "";
  while (true) {
    if (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') { s.trim(); return s; }
      s += c;
    }
    delay(5);
  }
}

void calibrateLoadCell() {
  Serial.println(F("\n===== LOAD CELL CALIBRATION ====="));
  if (!loadCellOk) { Serial.println(F("HX711 not found - check wiring.")); return; }

  Serial.printf("Type the reference weight in kg and press Enter (empty = %.3f): ", CAL_REFERENCE_KG);
  String in = readSerialLine();
  float ref = in.length() ? in.toFloat() : CAL_REFERENCE_KG;
  if (ref <= 0) ref = CAL_REFERENCE_KG;
  Serial.printf("\nReference = %.3f kg\n", ref);

  Serial.println(F("Step 1: put the EMPTY bag (nothing inside), then press Enter..."));
  readSerialLine();
  long offset = (long)scale.read_average(CAL_SAMPLES);
  Serial.printf("Empty raw value = %ld\n", offset);

  Serial.printf("Step 2: put the %.3f kg weight inside, then press Enter...\n", ref);
  readSerialLine();
  long loaded = (long)scale.read_average(CAL_SAMPLES);
  Serial.printf("Loaded raw value = %ld\n", loaded);

  float factor = (float)(loaded - offset) / ref;
  if (factor == 0) { Serial.println(F("No change detected - check wiring / weight.")); return; }

  Serial.println(F("\n===== COPY THESE TWO LINES TO THE TOP OF THE CODE ====="));
  Serial.printf("const long  LOAD_OFFSET = %ld;\n", offset);
  Serial.printf("const float LOAD_SCALE  = %.2f;\n", factor);
  Serial.println(F("========================================================"));
}

// ===========================================================
//  7) GPS
// ===========================================================

void initGps() {
  gpsSerial.setRxBufferSize(1024);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  Serial.println(F("[GPS] started"));
}

// Call as often as possible
void feedGps() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
}

// Saves the location to lastLat/lastLng every GPS_SAVE_MS
void saveGpsLocation() {
  if (hasLocation && millis() - lastGpsSaveMs < GPS_SAVE_MS) return;
  if (gps.location.isValid() && gps.location.age() < 3000) {
    lastLat = gps.location.lat();
    lastLng = gps.location.lng();
    hasLocation = true;
    lastGpsSaveMs = millis();
  }
}

bool gpsFixNow() { return gps.location.isValid() && gps.location.age() < 10000; }

// ===========================================================
//  8) MPU6050  (knock / crash / fall + moving)
// ===========================================================

void mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

void initMpu() {
  Wire.beginTransmission(MPU_ADDR);
  mpuOk = (Wire.endTransmission() == 0);
  if (mpuOk) {
    mpuWrite(0x6B, 0x00);   // wake up
    mpuWrite(0x1C, 0x18);   // range +-16 g
  }
  Serial.println(mpuOk ? "[MPU6050] OK" : "[MPU6050] NOT FOUND");
}

int16_t readWord() {
  int16_t hi = Wire.read();
  int16_t lo = Wire.read();
  return (hi << 8) | lo;
}

// Total acceleration in g (orientation does not matter). ~1.0 when still.
bool readAccelG(float& g) {
  if (!mpuOk) return false;
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDR, (uint8_t)6) != 6) return false;
  float x = readWord() / 2048.0;   // 2048 LSB per g at +-16 g
  float y = readWord() / 2048.0;
  float z = readWord() / 2048.0;
  g = sqrt(x * x + y * y + z * z);
  return true;
}

// true while the bag moved within the last MOVING_HOLD_MS
bool isMoving() {
  return lastMotionMs != 0 && millis() - lastMotionMs < MOVING_HOLD_MS;
}

// Returns ALERT_KNOCK / ALERT_CRASH / ALERT_FALL or ALERT_NONE.
int detectMotion() {
  unsigned long now = millis();
  if (now - lastMpuMs < MPU_SAMPLE_MS) return ALERT_NONE;
  lastMpuMs = now;

  float g;
  if (!readAccelG(g)) return ALERT_NONE;
  lastG = g;
  if (fabs(g - 1.0) > MOVE_G) lastMotionMs = now;   // for "moving"

  // 1) free-fall tracking
  if (g < FALL_FREEFALL_G) {
    if (freeFallStartMs == 0) freeFallStartMs = now;
  } else {
    if (freeFallStartMs != 0 && now - freeFallStartMs >= FALL_FREEFALL_MS)
      fallArmedUntilMs = now + FALL_WINDOW_MS;     // long free fall -> wait for impact
    freeFallStartMs = 0;
  }
  bool fallArmed = (fallArmedUntilMs != 0 && now < fallArmedUntilMs);
  if (!fallArmed) fallArmedUntilMs = 0;

  // 2) spike window
  if (now < lockoutUntilMs) return ALERT_NONE;
  if (spikeStartMs == 0) {
    if (g > KNOCK_G) { spikeStartMs = now; spikePeakG = g; }
    return ALERT_NONE;
  }
  if (g > spikePeakG) spikePeakG = g;
  if (now - spikeStartMs < SPIKE_WINDOW_MS) return ALERT_NONE;

  // 3) window finished -> classify by peak
  float peak = spikePeakG;
  spikeStartMs = 0;
  spikePeakG = 0;
  lockoutUntilMs = now + MOTION_LOCKOUT_MS;
  lastPeakG = peak;

  if (fallArmed && peak >= FALL_IMPACT_G) { fallArmedUntilMs = 0; return ALERT_FALL; }
  if (peak >= CRASH_G) return ALERT_CRASH;
  return ALERT_KNOCK;
}

// ===========================================================
//  9) SOS TOUCH
// ===========================================================

// true ONCE per touch (after being held SOS_HOLD_MS)
bool sosTriggered() {
  static unsigned long touchStartMs = 0;
  static bool latched = false;

  if (touchRead(PIN_SOS_TOUCH) < SOS_TOUCH_THRESHOLD) {
    if (touchStartMs == 0) touchStartMs = millis();
    if (!latched && millis() - touchStartMs >= SOS_HOLD_MS) { latched = true; return true; }
  } else {
    touchStartMs = 0;
    latched = false;
  }
  return false;
}

// ===========================================================
//  10) OLED
// ===========================================================

void initOled() {
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  Serial.println(oledOk ? "[OLED] OK" : "[OLED] NOT FOUND");
}

void setState(const char* s, unsigned long holdMs) {
  stateText = s;
  stateUntilMs = millis() + holdMs;
}

void updateState() {
  if (stateText[0] && millis() > stateUntilMs) stateText = "";
}

// Top: WiFi + GPS | Middle: weight | Then: max | Bottom: state
void drawScreen() {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(WiFi.status() == WL_CONNECTED ? "WiFi:OK" : "WiFi:--");
  display.setCursor(64, 0);
  display.print(hasLocation ? "GPS:OK" : "GPS:--");

  display.setTextSize(3);
  display.setCursor(0, 14);
  display.print(getWeightKg(), WEIGHT_DECIMALS);
  display.setTextSize(2);
  display.setCursor(display.getCursorX() + 4, 22);
  display.print("kg");

  display.setTextSize(1);
  display.setCursor(0, 44);
  display.print("Max: ");
  display.print(maxBagKg, 2);
  display.print(" kg");

  display.setCursor(0, 55);
  display.print(stateText[0] ? stateText : weightStateText(weightState()));

  display.display();
}

// ===========================================================
//  11) WIFI
// ===========================================================

bool wifiConnected() { return WiFi.status() == WL_CONNECTED; }

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

// Auto re-connect every WIFI_RETRY_MS while disconnected
void keepWifiAlive() {
  if (wifiConnected()) return;
  if (!every(lastWifiTryMs, WIFI_RETRY_MS)) return;
  Serial.println(F("[WiFi] reconnecting..."));
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

// ===========================================================
//  12) FIREBASE  (login, stream, bag_info, alerts log, FCM)
// ===========================================================

// One callback for every Firebase task (keep it short)
void onFirebase(AsyncResult& r) {
  if (!r.isResult()) return;

  if (r.isEvent())
    Serial.printf("[Firebase] %s: %s\n", r.uid().c_str(), r.eventLog().message().c_str());
  if (r.isError())
    Serial.printf("[Firebase] %s ERROR: %s (%d)\n", r.uid().c_str(), r.error().message().c_str(), r.error().code());
  if (!r.available()) return;

  // Stream: /kid_info/max_bag_weight_kg changed
  if (r.uid() == "maxStream") {
    RealtimeDatabaseResult& s = r.to<RealtimeDatabaseResult>();
    if (s.isStream() && (s.event() == "put" || s.event() == "patch")) {
      float v = s.to<String>().toFloat();
      if (v > 0) newMaxKg = v;                     // applied in applyNewMax()
    }
    return;
  }
  if (r.uid() == "alertLog") Serial.printf("[DB] alert logged: %s\n", r.c_str());
  if (r.uid() == "fcmSend")  Serial.println("[FCM] notification sent");
}

// ---------- Real time (needed to sign the FCM token) ----------

// Days since 1970-01-01 for a calendar date (UTC)
long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  long era = y / 400;
  long yoe = y - era * 400;
  long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + doe - 719468L;
}

// GPS date/time -> UNIX seconds (0 if GPS has no valid time yet)
uint32_t gpsEpoch() {
  if (!gps.date.isValid() || !gps.time.isValid() || gps.date.year() < 2024) return 0;
  if (gps.time.age() > 2000) return 0;
  long days = daysFromCivil(gps.date.year(), gps.date.month(), gps.date.day());
  return days * 86400UL + gps.time.hour() * 3600UL + gps.time.minute() * 60UL + gps.time.second();
}

// Every 2 s until done: use NTP time, or GPS time if NTP is blocked
void syncTime() {
  if (timeSet || !firebaseStarted || !every(lastTimeTryMs, 2000)) return;

  uint32_t now = time(nullptr);
  const char* source = "NTP";
  if (now < 1700000000) { now = gpsEpoch(); source = "GPS"; }
  if (now < 1700000000) return;                        // no time yet, try again

  if (source[0] == 'G') {                              // set the ESP32 clock from GPS
    struct timeval tv = { (time_t)now, 0 };
    settimeofday(&tv, nullptr);
  }
  fcmApp.setTime(now);
  timeSet = true;
  Serial.printf("[Time] OK via %s (%lu) -> FCM can log in\n", source, (unsigned long)now);
}

// Starts once, the first time WiFi connects
void initFirebase() {
  Serial.println(F("[Firebase] starting..."));
  dbSsl.setInsecure();
  streamSsl.setInsecure();
  fcmSsl.setInsecure();

  // Start NTP in the background (syncTime() also falls back to GPS time)
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.windows.com");

  // Database: email / password login
  initializeApp(dbClient, dbApp, getAuth(userAuth), onFirebase, "dbAuth");
  dbApp.getApp<RealtimeDatabase>(Database);
  Database.url(DATABASE_URL);

  // FCM: service account
  initializeApp(fcmClient, fcmApp, getAuth(fcmAuth), onFirebase, "fcmAuth");
  fcmApp.getApp<Messaging>(messaging);

  // Listen to max bag weight (gets the current value first, then every change)
  streamClient.setSSEFilters("get,put,patch,keep-alive,cancel,auth_revoked");
  Database.get(streamClient, "/kid_info/max_bag_weight_kg", onFirebase, true, "maxStream");

  firebaseStarted = true;
}

bool dbReady()  { return firebaseStarted && wifiConnected() && dbApp.ready(); }
bool fcmReady() { return firebaseStarted && wifiConnected() && fcmApp.ready(); }

// New max from the app -> use it and save it in flash (works offline after reboot)
void applyNewMax() {
  if (newMaxKg <= 0 || fabs(newMaxKg - maxBagKg) < 0.001) return;
  maxBagKg = newMaxKg;
  prefs.putFloat("max", maxBagKg);
  overweightLatched = false;
  Serial.printf("[MAX] new max bag weight: %.2f kg (saved)\n", maxBagKg);
}

// ---------- /bag_info ----------
String bagInfoJson() {
  String j = "{";
  j += "\"moving\":" + jsonBool(isMoving());
  j += ",\"lat\":" + String(hasLocation ? lastLat : 0.0, 6);   // 0,0 = waiting for GPS
  j += ",\"lng\":" + String(hasLocation ? lastLng : 0.0, 6);
  j += ",\"weight_kg\":" + String(getWeightKg(), 2);
  j += ",\"updated_at\":{\".sv\":\"timestamp\"}}";
  return j;
}

// Sends all fields in one PATCH when something changed or a timer is due
void checkBagInfo() {
  if (!dbReady()) return;   // offline: nothing queued, latest values go on reconnect

  unsigned long now = millis();
  bool  moving = isMoving();
  float kg = getWeightKg();

  bool movingChanged = (moving != sentMoving);
  bool weightChanged = fabs(kg - sentWeight) > WEIGHT_SEND_DELTA_KG && now - lastBagSendMs >= WEIGHT_SEND_MIN_MS;
  bool timerDue      = now - lastBagSendMs >= (moving ? SEND_MOVING_MS : SEND_STILL_MS);
  if (!movingChanged && !weightChanged && !timerDue && sentWeight >= 0) return;

  String json = bagInfoJson();
  Database.update(dbClient, "/bag_info", object_t(json), onFirebase, "bagInfo");
  Serial.println("[DB] bag_info -> " + json);

  sentMoving = moving;
  sentWeight = kg;
  lastBagSendMs = now;
}

// ---------- /alerts log (full bag info at that moment) ----------
String alertJson(int type, bool delayed) {
  long gpsAge = hasLocation ? (long)((millis() - lastGpsSaveMs) / 1000) : -1;
  String j = "{";
  j += "\"type\":\"" + String(alertNameEn(type)) + "\"";
  j += ",\"title\":\"" + jsonEscape(alertTitleAr(type)) + "\"";
  j += ",\"push\":" + jsonBool(alertIsPushed(type));
  j += ",\"delayed\":" + jsonBool(delayed);
  j += ",\"weight_kg\":" + String(getWeightKg(), 2);
  j += ",\"max_bag_weight_kg\":" + String(maxBagKg, 2);
  j += ",\"weight_state\":\"" + String(weightStateKey(weightState())) + "\"";
  j += ",\"moving\":" + jsonBool(isMoving());
  j += ",\"lat\":" + String(hasLocation ? lastLat : 0.0, 6);
  j += ",\"lng\":" + String(hasLocation ? lastLng : 0.0, 6);
  j += ",\"gps_fix\":" + jsonBool(gpsFixNow());
  j += ",\"gps_age_s\":" + String(gpsAge);
  j += ",\"satellites\":" + String(gps.satellites.isValid() ? (int)gps.satellites.value() : 0);
  j += ",\"peak_g\":" + String(lastPeakG, 2);
  j += ",\"wifi_rssi\":" + String(wifiConnected() ? WiFi.RSSI() : 0);
  j += ",\"uptime_s\":" + String(millis() / 1000);
  j += ",\"time\":{\".sv\":\"timestamp\"}}";
  return j;
}

// ---------- FCM to topic ----------
void sendFcm(int type) {
  if (!fcmReady()) { Serial.println("[FCM] not ready - check service account / time"); return; }

  Messages::Message msg;
  msg.topic(FCM_TOPIC);

  Messages::Notification n;
  n.title(alertTitleAr(type)).body(alertBodyAr(type));
  msg.notification(n);

  String data = String("{\"route\":\"") + alertRoute(type) + "\",\"type\":\"" + alertNameEn(type) + "\"}";
  msg.data(object_t(data));

  Messages::AndroidNotification an;
  an.channel_id(FCM_CHANNEL);
  Messages::AndroidConfig ac;
  ac.priority(Messages::AndroidMessagePriority::_HIGH);
  ac.notification(an);
  msg.android(ac);

  messaging.send(fcmClient, Messages::Parent(PROJECT_ID), msg, onFirebase, "fcmSend");
  Serial.printf("[FCM] sending %s to topic %s\n", alertNameEn(type), FCM_TOPIC);
}

// Log + push
void sendAlert(int type, const String& logJson) {
  Database.push<object_t>(dbClient, "/alerts", object_t(logJson), onFirebase, "alertLog");
  if (alertIsPushed(type)) sendFcm(type);
}

// ===========================================================
//  13) ALERT LOGIC
// ===========================================================

// Returns true if the alert was accepted (sent now or saved for later)
bool triggerAlert(int type) {
  if (millis() - lastAlertMs[type] < ALERT_COOLDOWN_MS) return false;   // cooldown
  lastAlertMs[type] = millis();
  Serial.printf("[ALERT] %s  (push: %s)\n", alertNameEn(type), alertIsPushed(type) ? "yes" : "no");

  if (dbReady()) {
    sendAlert(type, alertJson(type, false));
    setState("Alert sent", STATE_HOLD_MS);
  } else {
    // Offline: keep one alert (pushed alerts replace a saved knock)
    if (pendingAlert == ALERT_NONE || alertIsPushed(type)) {
      pendingAlert = type;
      pendingLog = alertJson(type, true);
    }
    Serial.println(F("[ALERT] offline -> saved, will send on reconnect"));
    setState("Alert saved", STATE_HOLD_MS);
  }
  return true;
}

void sendPendingAlert() {
  if (pendingAlert == ALERT_NONE || !dbReady()) return;
  Serial.printf("[ALERT] sending saved alert: %s\n", alertNameEn(pendingAlert));
  sendAlert(pendingAlert, pendingLog);
  pendingAlert = ALERT_NONE;
  pendingLog = "";
}

void checkOverweight() {
  if (!weightReady) return;
  float kg = getWeightKg();

  if (kg > maxBagKg) {
    if (overSinceMs == 0) overSinceMs = millis();
    if (!overweightLatched && millis() - overSinceMs >= OVERWEIGHT_HOLD_MS) {
      if (triggerAlert(ALERT_OVERWEIGHT)) overweightLatched = true;
    }
  } else {
    overSinceMs = 0;
    if (kg < maxBagKg - OVERWEIGHT_RESET_KG) overweightLatched = false;
  }
}

// ===========================================================
//  14) SERIAL STATUS LOG
// ===========================================================

void printStatus() {
  Serial.printf("[STATUS] WiFi:%s Time:%s DB:%s FCM:%s | W:%.2f/%.2f kg (%s) raw:%ld | moving:%s | GPS:%s %.6f,%.6f | g:%.2f\n",
                wifiConnected() ? "OK" : "--",
                timeSet ? "OK" : "--",
                dbReady() ? "OK" : "--",
                fcmReady() ? "OK" : "--",
                getWeightKg(), maxBagKg, weightStateKey(weightState()), lastRaw,
                isMoving() ? "yes" : "no",
                hasLocation ? "OK" : "--", lastLat, lastLng,
                lastG);
  if (millis() > 5000 && gps.charsProcessed() < 10)
    Serial.println(F("[GPS] no data - check TX/RX wiring and baud"));
}

// ===========================================================
//  15) SETUP + LOOP
// ===========================================================

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n===== SMART KIDS BAG STARTING ====="));

  for (int i = 0; i < ALERT_COUNT; i++) lastAlertMs[i] = 0 - ALERT_COOLDOWN_MS;

  prefs.begin("bag", false);
  maxBagKg = prefs.getFloat("max", DEFAULT_MAX_BAG_KG);
  Serial.printf("[MAX] start value: %.2f kg\n", maxBagKg);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  initOled();
  initMpu();
  initGps();
  initLoadCell();

  if (CALIBRATE_MODE) {
    calibrateLoadCell();
    Serial.println(F("Calibration finished. Set CALIBRATE_MODE to false and upload again."));
    while (true) delay(1000);
  }

  connectWifi();
  Serial.println(F("Running"));
}

void loop() {
  feedGps();
  keepWifiAlive();

  if (!firebaseStarted && wifiConnected()) initFirebase();
  syncTime();
  if (firebaseStarted) { dbApp.loop(); fcmApp.loop(); }

  saveGpsLocation();
  updateWeight();
  applyNewMax();

  int motion = detectMotion();
  if (motion != ALERT_NONE) triggerAlert(motion);
  if (sosTriggered()) triggerAlert(ALERT_SOS);
  checkOverweight();
  sendPendingAlert();

  checkBagInfo();

  updateState();
  if (every(lastScreenMs, SCREEN_MS)) drawScreen();
  if (every(lastStatusMs, STATUS_LOG_MS)) printStatus();
}
