/*
  ============================================================
   RAIN GUARD - Automated Smart Laundry Protection System
  ============================================================
   Board     : Arduino Nano (ATmega328P)
   Libraries : Servo              (built-in)
               LiquidCrystal I2C  (by Frank de Brabander)

   HOW IT WORKS
   - AUTO mode   (D12 = LOW) : rain >= threshold -> rack CLOSED (covered)
                               dry for 10 s      -> rack OPEN   (outside)
   - MANUAL mode (D12 = HIGH): password correct -> every button click
                               toggles the rack. Rain only shows on LCD/LED.
   - Button clicked while NOT authorised -> fail sound.
   - Every servo move -> success sound.

   WIRING
   A0  <- Rain sensor AO        D9  -> Servo signal
   A4  <- LCD SDA               D10 -> Green LED (ON = MANUAL)
   A5  <- LCD SCL               D11 -> Blue LED  (ON = raining)
   D2  -> Buzzer                D12 <- Admin AUTH (AND gate output)
   D3  <- Button to GND (internal pull-up)

   SERIAL MONITOR: 9600 baud
  ============================================================
*/

#include <Wire.h>
#include <Servo.h>
#include <LiquidCrystal_I2C.h>

// ===================== PINS =====================
#define RAIN_PIN A0
#define BUZZER_PIN 2
#define BUTTON_PIN 3
#define SERVO_PIN 9
#define MODE_LED_PIN 10  // green
#define RAIN_LED_PIN 11  // blue
#define AUTH_PIN 12

// ===================== SETTINGS (edit here) =====================
#define SERVO_OPEN_ANGLE 0     // rack outside
#define SERVO_CLOSED_ANGLE 90  // rack covered

#define RAIN_THRESHOLD 30   // %  (rain >= this = WET)
#define DRY_DELAY_MS 10000  // dry time before opening again (AUTO)
#define RAIN_RAW_DRY 1023   // A0 reading when sensor is dry  (calibrate)
#define RAIN_RAW_WET 0      // A0 reading when sensor is soaked (calibrate)

#define BUTTON_LOCK_MS 400  // ignore button for this time after a change

#define BUZZER_IS_ACTIVE true  // true = active buzzer, false = passive buzzer
#define BUZZER_ON_LEVEL HIGH   // active buzzer only: use LOW for low-trigger modules

#define LCD_ADDRESS 0x27  // try 0x3F if the LCD shows nothing
#define LCD_UPDATE_MS 250

#define SERIAL_BAUD 9600
#define STATUS_PRINT_MS 1000  // periodic status line, 0 = off

// ===================== OBJECTS =====================
Servo rackServo;
LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

// ===================== STATE =====================
bool manualMode = false;
bool rackClosed = false;
bool raining = false;
int rainRaw = 0;
int rainPercent = 0;

bool lastButtonPressed = false;
unsigned long lastButtonChange = 0;
unsigned long lastWetTime = 0;
unsigned long lastLcdTime = 0;
unsigned long lastStatusTime = 0;

// ============================================================
//                         BUZZER
// ============================================================
void buzzerOn(int freq) {
  if (BUZZER_IS_ACTIVE) digitalWrite(BUZZER_PIN, BUZZER_ON_LEVEL);
  else tone(BUZZER_PIN, freq);
}

void buzzerOff() {
  if (BUZZER_IS_ACTIVE) digitalWrite(BUZZER_PIN, !BUZZER_ON_LEVEL);
  else noTone(BUZZER_PIN);
}

void beep(int freq, int onMs, int offMs) {
  buzzerOn(freq);
  delay(onMs);
  buzzerOff();
  delay(offMs);
}

void successSound() {
  beep(2000, 80, 80);
  beep(2600, 80, 0);
}  // 2 short beeps
void failSound() {
  beep(300, 600, 0);
}  // 1 long beep

// ============================================================
//                         SERVO
// ============================================================
void moveRack(bool close, const char* reason) {
  rackServo.write(close ? SERVO_CLOSED_ANGLE : SERVO_OPEN_ANGLE);
  rackClosed = close;

  Serial.print(F("[SERVO]  -> "));
  Serial.print(close ? F("CLOSED (") : F("OPEN ("));
  Serial.print(close ? SERVO_CLOSED_ANGLE : SERVO_OPEN_ANGLE);
  Serial.print(F(" deg) | reason: "));
  Serial.println(reason);

  successSound();
}

// ============================================================
//                       RAIN SENSOR
// ============================================================
void readRain() {
  long sum = 0;
  for (int i = 0; i < 5; i++) sum += analogRead(RAIN_PIN);  // small average
  rainRaw = sum / 5;

  rainPercent = map(rainRaw, RAIN_RAW_DRY, RAIN_RAW_WET, 0, 100);
  rainPercent = constrain(rainPercent, 0, 100);

  bool nowRaining = (rainPercent >= RAIN_THRESHOLD);
  if (nowRaining != raining) {
    raining = nowRaining;
    Serial.print(F("[RAIN]   "));
    Serial.print(raining ? F("WET") : F("DRY"));
    Serial.print(F(" | raw="));
    Serial.print(rainRaw);
    Serial.print(F(" pct="));
    Serial.print(rainPercent);
    Serial.print(F("% threshold="));
    Serial.print(RAIN_THRESHOLD);
    Serial.println(F("%"));
    if (!raining && !manualMode && rackClosed) {
      Serial.print(F("[AUTO]   dry now, rack opens after "));
      Serial.print(DRY_DELAY_MS / 1000);
      Serial.println(F(" s if it stays dry"));
    }
  }
  if (raining) lastWetTime = millis();
}

// ============================================================
//                          MODE
// ============================================================
void readMode() {
  bool nowManual = (digitalRead(AUTH_PIN) == HIGH);
  if (nowManual != manualMode) {
    manualMode = nowManual;
    Serial.print(F("[MODE]   -> "));
    Serial.print(manualMode ? F("MANUAL") : F("AUTO"));
    Serial.println(manualMode ? F(" (D12 HIGH, password correct)")
                              : F(" (D12 LOW, password wrong/changed)"));
  }
}

// ============================================================
//                         BUTTON
// ============================================================
void readButton() {
  bool pressed = (digitalRead(BUTTON_PIN) == LOW);  // pull-up: LOW = pressed
  if (pressed == lastButtonPressed) return;         // no change

  unsigned long now = millis();
  bool locked = (now - lastButtonChange < BUTTON_LOCK_MS);
  lastButtonChange = now;
  lastButtonPressed = pressed;

  if (!pressed || locked) return;  // only fresh clicks

  if (manualMode) {
    Serial.println(F("[BUTTON] click -> toggle rack"));
    moveRack(!rackClosed, "manual button");
  } else {
    Serial.println(F("[BUTTON] click REJECTED -> not authorised (D12 LOW)"));
    failSound();
  }
}

// ============================================================
//                       AUTO LOGIC
// ============================================================
void runAuto() {
  if (raining && !rackClosed) {
    moveRack(true, "auto - rain detected");
  } else if (!raining && rackClosed && millis() - lastWetTime >= DRY_DELAY_MS) {
    moveRack(false, "auto - dry for delay time");
  }
}

// ============================================================
//                      LEDS + LCD
// ============================================================
void updateLeds() {
  digitalWrite(RAIN_LED_PIN, raining ? HIGH : LOW);
  digitalWrite(MODE_LED_PIN, manualMode ? HIGH : LOW);
}

void updateLcd() {
  if (millis() - lastLcdTime < LCD_UPDATE_MS) return;
  lastLcdTime = millis();

  char line[17];
  // Line 1:  "AUTO        OPEN"  /  "MANUAL    CLOSED"
  snprintf(line, sizeof(line), "%-6s%10s", manualMode ? "MANUAL" : "AUTO",
           rackClosed ? "CLOSED" : "OPEN");
  lcd.setCursor(0, 0);
  lcd.print(line);

  // Line 2:  "RAIN: 45%    WET"
  snprintf(line, sizeof(line), "RAIN:%3d%%%7s", rainPercent, raining ? "WET" : "DRY");
  lcd.setCursor(0, 1);
  lcd.print(line);
}

// ============================================================
//                     DEBUG HELPERS
// ============================================================
void printStatus() {
  if (STATUS_PRINT_MS == 0 || millis() - lastStatusTime < STATUS_PRINT_MS) return;
  lastStatusTime = millis();

  Serial.print(F("[STATUS] mode="));
  Serial.print(manualMode ? F("MANUAL") : F("AUTO"));
  Serial.print(F(" rack="));
  Serial.print(rackClosed ? F("CLOSED") : F("OPEN"));
  Serial.print(F(" rain="));
  Serial.print(rainPercent);
  Serial.print(F("% raw="));
  Serial.print(rainRaw);
  Serial.print(F(" D12="));
  Serial.print(digitalRead(AUTH_PIN));
  Serial.print(F(" D3="));
  Serial.println(digitalRead(BUTTON_PIN));
}

void checkLcd() {
  Wire.beginTransmission(LCD_ADDRESS);
  if (Wire.endTransmission() == 0) {
    Serial.print(F("[LCD]    found at 0x"));
    Serial.println(LCD_ADDRESS, HEX);
    return;
  }
  Serial.print(F("[LCD]    NOT found at 0x"));
  Serial.print(LCD_ADDRESS, HEX);
  Serial.println(F(" -> scanning I2C bus..."));
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("[LCD]    device found at 0x"));
      Serial.print(addr, HEX);
      Serial.println(F(" -> put this in LCD_ADDRESS"));
    }
  }
}

// ============================================================
//                          SETUP
// ============================================================
void setup() {
  Serial.begin(SERIAL_BAUD);
  Serial.println(F("\n===== RAIN GUARD START ====="));

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(AUTH_PIN, INPUT);
  pinMode(MODE_LED_PIN, OUTPUT);
  pinMode(RAIN_LED_PIN, OUTPUT);
  buzzerOff();

  Wire.begin();
  checkLcd();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(F("  RAIN  GUARD   "));
  lcd.setCursor(0, 1);
  lcd.print(F("  starting...   "));

  rackServo.attach(SERVO_PIN);
  rackServo.write(SERVO_OPEN_ANGLE);
  rackClosed = false;

  Serial.print(F("[SETUP]  threshold="));
  Serial.print(RAIN_THRESHOLD);
  Serial.print(F("% dryDelay="));
  Serial.print(DRY_DELAY_MS / 1000);
  Serial.print(F("s open="));
  Serial.print(SERVO_OPEN_ANGLE);
  Serial.print(F(" closed="));
  Serial.print(SERVO_CLOSED_ANGLE);
  Serial.print(F(" buzzer="));
  Serial.println(BUZZER_IS_ACTIVE ? F("ACTIVE") : F("PASSIVE"));

  manualMode = (digitalRead(AUTH_PIN) == HIGH);
  Serial.print(F("[MODE]   start in "));
  Serial.println(manualMode ? F("MANUAL") : F("AUTO"));

  delay(1000);
  lcd.clear();
  Serial.println(F("[SETUP]  ready\n"));
}

// ============================================================
//                          LOOP
// ============================================================
void loop() {
  readMode();
  readRain();
  readButton();

  if (!manualMode) runAuto();

  updateLeds();
  updateLcd();
  printStatus();
}
