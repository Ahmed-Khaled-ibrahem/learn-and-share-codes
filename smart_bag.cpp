#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// I2C LCD (address 0x27 is common; use 0x3F if 0x27 doesn't work)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin definitions
const int RGB_RED = 11;
const int RGB_GREEN = 9;
const int RGB_BLUE = 10;
const int BUTTON_PIN = 8;
const int PUMP_PIN = 6;
const int SOIL_SENSOR = A0;

// Variables
int soil_raw = 0;
int soil_percentage = 0;
int counter;

void setup() {
  lcd.init();          // Initialize the LCD
  lcd.backlight();     // Turn on backlight

  pinMode(RGB_RED, OUTPUT);
  pinMode(RGB_GREEN, OUTPUT);
  pinMode(RGB_BLUE, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(SOIL_SENSOR, INPUT);

  analogWrite(RGB_RED, 51);
  analogWrite(RGB_GREEN, 255);
  analogWrite(RGB_BLUE, 51);
}

void loop() {
  for (counter = 0; counter < 10; ++counter) {
    // Check if button clicked
    if (digitalRead(BUTTON_PIN) == LOW) {
      while (digitalRead(BUTTON_PIN) == LOW) {
        // Turning the pump on
        digitalWrite(PUMP_PIN, HIGH);
        analogWrite(RGB_RED, 51);
        analogWrite(RGB_GREEN, 204);
        analogWrite(RGB_BLUE, 255);
        delay(50);
      }
    }
    digitalWrite(PUMP_PIN, LOW);
    delay(200);
  }

  // Read sensor
  soil_raw = analogRead(SOIL_SENSOR);
  soil_percentage = map(soil_raw, 0, 1023, 0, 100);

  // Print to LCD
  lcd.setCursor(0, 0);
  lcd.print("Soil Moisture   ");
  lcd.setCursor(0, 1);
  lcd.print(soil_percentage);
  lcd.print("%       ");

  // Take action
  if (soil_percentage <= 40) {
    analogWrite(RGB_RED, 255);
    analogWrite(RGB_GREEN, 0);
    analogWrite(RGB_BLUE, 0);
    digitalWrite(PUMP_PIN, HIGH);
    delay(300);
    digitalWrite(PUMP_PIN, LOW);
  } else {
    analogWrite(RGB_RED, 51);
    analogWrite(RGB_GREEN, 255);
    analogWrite(RGB_BLUE, 51);
  }
}
