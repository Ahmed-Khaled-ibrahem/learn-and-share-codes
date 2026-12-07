// Smart Irrigation - Real components with I2C LCD
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // try 0x3F if blank

// ---- Pins ----
const int RGB_RED = 11;
const int RGB_GREEN = 9;
const int RGB_BLUE = 10;
const int BUTTON_PIN = 8;
const int PUMP_PIN = 6;  // to relay / MOSFET, NOT pump directly
const int SOIL_SENSOR = A0;
const int SOIL_POWER = 7;  // powers the sensor only when reading

// ---- Calibration (measure yours!) ----
const int DRY_VALUE = 1000;  // sensor in dry air
const int WET_VALUE = 350;   // sensor in water

// ---- Settings ----
const int PUMP_ON_BELOW = 40;             // %
const int PUMP_OFF_ABOVE = 60;            // % (hysteresis)
const unsigned long READ_EVERY = 1000;    // ms
const unsigned long MAX_PUMP_MS = 15000;  // safety: dry tank
const bool COMMON_ANODE = false;          // true if your RGB is common anode

int soilPct = 0;
bool autoPump = false;
bool pumpFault = false;
unsigned long lastRead = 0, pumpStart = 0;

void setColor(int r, int g, int b) {
  if (COMMON_ANODE) {
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }
  analogWrite(RGB_RED, r);
  analogWrite(RGB_GREEN, g);
  analogWrite(RGB_BLUE, b);
}

int readSoil() {
  digitalWrite(SOIL_POWER, HIGH);
  delay(10);  // let it settle
  long sum = 0;
  for (int i = 0; i < 10; i++) sum += analogRead(SOIL_SENSOR);  // average
  digitalWrite(SOIL_POWER, LOW);
  int raw = sum / 10;
  return constrain(map(raw, DRY_VALUE, WET_VALUE, 0, 100), 0, 100);
}

void showLCD(bool pumpOn) {
  lcd.setCursor(0, 0);
  lcd.print("Soil: ");
  lcd.print(soilPct);
  lcd.print("%     ");
  lcd.setCursor(0, 1);
  if (pumpFault) lcd.print("CHECK WATER TANK");
  else if (pumpOn) lcd.print("Pump: ON        ");
  else lcd.print("Pump: OFF       ");
}

void setup() {
  lcd.init();
  lcd.backlight();
  pinMode(RGB_RED, OUTPUT);
  pinMode(RGB_GREEN, OUTPUT);
  pinMode(RGB_BLUE, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(SOIL_POWER, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);

  lcd.print("Smart Irrigation");
  soilPct = readSoil();  // first reading right away
}

void loop() {
  unsigned long now = millis();

  // ---- Read sensor (non-blocking) ----
  if (now - lastRead >= READ_EVERY) {
    lastRead = now;
    soilPct = readSoil();

    // hysteresis
    if (!autoPump && !pumpFault && soilPct < PUMP_ON_BELOW) {
      autoPump = true;
      pumpStart = now;
    }
    if (autoPump && soilPct > PUMP_OFF_ABOVE) autoPump = false;
  }

  // ---- Safety timeout ----
  if (autoPump && now - pumpStart > MAX_PUMP_MS) {
    autoPump = false;
    pumpFault = true;  // reset by pressing the button
  }

  // ---- Manual button ----
  bool manual = (digitalRead(BUTTON_PIN) == LOW);
  if (manual) pumpFault = false;  // button also clears the fault

  // ---- Outputs ----
  bool pumpOn = manual || autoPump;
  digitalWrite(PUMP_PIN, pumpOn ? HIGH : LOW);

  if (pumpFault) setColor(255, 120, 0);     // orange = fault
  else if (manual) setColor(51, 204, 255);  // blue = manual
  else if (autoPump) setColor(255, 0, 0);   // red = dry, watering
  else setColor(51, 255, 51);               // green = OK

  showLCD(pumpOn);
}
