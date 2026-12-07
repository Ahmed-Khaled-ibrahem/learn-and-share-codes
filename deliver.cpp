#include <Servo.h>
#include <SPI.h>
#include "Ucglib.h"

// ================== PINS ==================
#define TRIG_PIN 6
#define ECHO_PIN 5
#define SERVO_PIN 3
#define BUZZER_PIN 4 
// Screen: CD=9, CS=10, RST=8, SDA/MOSI=11, SCK=13

// ================== BUZZER CONFIG ==================
#define BUZZER_ACTIVE 0
#define BUZZER_PASSIVE 1
#define BUZZER_TYPE BUZZER_ACTIVE  // <-- BUZZER_ACTIVE or BUZZER_PASSIVE
#define BUZZER_ACTIVE_LOW false     // true if your ACTIVE module beeps on LOW

#define BEEP_ON_MS 40       // length of one beep
#define BEEP_FAST_MS 100    // beep period when object is close
#define BEEP_SLOW_MS 700    // beep period when object is far
#define CONTINUOUS_CM 10    // closer than this -> continuous tone
#define FREQ_NEAR 2500      // passive pitch when close (Hz)
#define FREQ_FAR 1000       // passive pitch when far (Hz)
#define TARGET_HOLD_MS 300  // keep alarm a bit after the beam leaves the object

// ================== RADAR CONFIG ==================
#define MAX_CM 100            // detection range (red dots + alarm)
#define MIN_VALID_CM 2        // HC-SR04 minimum, below = invalid
#define ECHO_TIMEOUT 25000UL  // us (~4 m). Stops pulseIn() freezing for 1 s
#define PING_GAP_MS 60        // min time between pings (no ghost echoes)
#define ANGLE_MIN 0
#define ANGLE_MAX 180
#define ANGLE_STEP 2
#define DEBUG_SERIAL true

// ================== SCREEN GEOMETRY ==================
#define XMAX 160
#define YMAX 128
#define XCENT (XMAX / 2)
#define BASE 118       // radar baseline (y)
#define SCAN_LEN 105   // scan line length (px)
#define SCALE 1.15     // px per cm -> 100 cm = 115 px
#define RING_R 115     // outer ring radius = MAX_CM * SCALE
#define EDGE_R 116     // yellow "nothing" dots radius
#define TICK_IN_S 105  // big tick inner radius
#define TICK_IN 110    // small tick inner radius
#define TICK_OUT 113

Servo baseServo;
Ucglib_ST7735_18x128x160_HWSPI ucg(/*cd=*/9, /*cs=*/10, /*reset=*/8);

// ================== STATE ==================
int targetCm = 0;  // 0 = no object
unsigned long lastDetect = 0;
unsigned long lastPing = 0;
unsigned long beepStart = 0;
bool buzOn = false;
bool alertShown = false;

// =========================================================
//                        BUZZER
// =========================================================
void buzzerOn() {
#if BUZZER_TYPE == BUZZER_PASSIVE
  int cm = constrain(targetCm, MIN_VALID_CM, MAX_CM);
  tone(BUZZER_PIN, map(cm, MIN_VALID_CM, MAX_CM, FREQ_NEAR, FREQ_FAR));
#else
  digitalWrite(BUZZER_PIN, BUZZER_ACTIVE_LOW ? LOW : HIGH);
#endif
  buzOn = true;
}

void buzzerOff() {
#if BUZZER_TYPE == BUZZER_PASSIVE
  noTone(BUZZER_PIN);
#else
  digitalWrite(BUZZER_PIN, BUZZER_ACTIVE_LOW ? HIGH : LOW);
#endif
  buzOn = false;
}

// Non-blocking: call it often
void updateBuzzer() {
  unsigned long now = millis();

  if (targetCm == 0) {  // nothing -> silent
    if (buzOn) buzzerOff();
    return;
  }
  if (targetCm <= CONTINUOUS_CM) {  // very close -> continuous
    if (!buzOn) buzzerOn();
    return;
  }

  unsigned long period = map(targetCm, CONTINUOUS_CM, MAX_CM, BEEP_FAST_MS, BEEP_SLOW_MS);
  if (buzOn) {
    if (now - beepStart >= BEEP_ON_MS) buzzerOff();
  } else if (now - beepStart >= period) {
    buzzerOn();
    beepStart = now;
  }
}

void beepTest() {
  targetCm = MIN_VALID_CM;
  buzzerOn();
  delay(120);
  buzzerOff();
  targetCm = 0;
}

// =========================================================
//                       ULTRASONIC
// =========================================================
// Returns distance in cm, or 0 if no echo
int readDistance() {
  // wait for the ping gap, but keep the buzzer running
  while (millis() - lastPing < PING_GAP_MS) updateBuzzer();

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT);
  lastPing = millis();

  if (duration == 0) return 0;  // timeout = no object
  return (int)(duration * 0.0343 / 2);
}

// =========================================================
//                        DRAWING
// =========================================================
void cls() {
  ucg.setColor(0, 0, 0);
  ucg.drawBox(0, 0, XMAX, YMAX);  // one call instead of 160 boxes
}

void drawRay(int angle) {
  angle = constrain(angle, ANGLE_MIN, ANGLE_MAX);
  float r = radians(angle);
  ucg.drawLine(XCENT, BASE,
               XCENT + SCAN_LEN * cos(r),
               BASE - SCAN_LEN * sin(r));
}

void drawLabels() {
  ucg.setColor(0, 180, 0);
  ucg.setPrintPos(70, 15);
  ucg.print("100cm");
  ucg.setPrintPos(70, 32);
  ucg.print("75cm");
  ucg.setPrintPos(70, 60);
  ucg.print("50cm");
  ucg.setPrintPos(70, 89);
  ucg.print("25cm");
}

void drawAlert(bool on, bool force) {
  if (on == alertShown && !force) return;  // redraw only on change
  alertShown = on;
  if (on) ucg.setColor(255, 0, 0);
  else ucg.setColor(0, 255, 0);
  ucg.drawTetragon(72, 123, 68, 127, 88, 127, 92, 123);
}

void drawBackground() {
  // rings: 100 / 75 / 50 / 25 cm
  ucg.setColor(0, 40, 0);
  ucg.drawDisc(XCENT, BASE + 1, 3, UCG_DRAW_ALL);
  for (int k = 4; k >= 1; k--) {
    int r = RING_R * k / 4;
    ucg.drawCircle(XCENT, BASE + 1, r, UCG_DRAW_UPPER_LEFT);
    ucg.drawCircle(XCENT, BASE + 1, r, UCG_DRAW_UPPER_RIGHT);
  }
  ucg.drawLine(0, BASE + 1, XMAX, BASE + 1);

  // scale ticks over the full scan range (screen clips the edges)
  ucg.setColor(0, 120, 0);
  for (int i = ANGLE_MIN; i <= ANGLE_MAX; i += 2) {
    float r = radians(i), c = cos(r), s = sin(r);
    int rin = (i % 10 == 0) ? TICK_IN_S : TICK_IN;
    ucg.drawLine(XCENT + rin * c, BASE - rin * s,
                 XCENT + TICK_OUT * c, BASE - TICK_OUT * s);
  }

  // decoration (top-left bars)
  ucg.setColor(0, 200, 0);
  ucg.drawLine(0, 0, 0, 18);
  for (int i = 0; i < 5; i++) {
    ucg.setColor(random(255), random(255), random(255));
    ucg.drawBox(2, i * 4, random(14) + 2, 3);
  }

  // decoration (top-right box)
  ucg.setColor(0, 0, 180);
  ucg.drawFrame(146, 0, 14, 14);
  ucg.setColor(0, 0, 60);
  ucg.drawHLine(148, 0, 10);
  ucg.drawVLine(146, 2, 10);
  ucg.drawHLine(148, 13, 10);
  ucg.drawVLine(159, 2, 10);
  ucg.setColor(random(255), random(255), random(255));
  ucg.drawBox(148, 2, 4, 4);
  ucg.setColor(0, 220, 0);
  ucg.drawBox(148, 8, 4, 4);
  ucg.setColor(random(255), random(255), random(255));
  ucg.drawBox(154, 8, 4, 4);
  ucg.setColor(random(255), random(255), random(255));
  ucg.drawBox(154, 2, 4, 4);

  // bottom base shape (center piece = alert indicator)
  ucg.setColor(0, 0, 90);
  ucg.drawTetragon(62, 123, 58, 127, 98, 127, 102, 123);
  ucg.setColor(0, 0, 160);
  ucg.drawTetragon(67, 123, 63, 127, 93, 127, 97, 123);
  drawAlert(alertShown, true);

  drawLabels();
}

void drawTarget(int angle, int cm, bool hit) {
  float r = radians(angle), c = cos(r), s = sin(r);  // computed once
  if (hit) {
    ucg.setColor(255, 0, 0);  // red = object
    ucg.drawDisc(XCENT + SCALE * cm * c, BASE - SCALE * cm * s, 1, UCG_DRAW_ALL);
  } else {
    ucg.setColor(255, 255, 0);  // yellow = nothing in range
    ucg.drawDisc(XCENT + EDGE_R * c, BASE - EDGE_R * s, 1, UCG_DRAW_ALL);
  }
}

void printPadded(int v, byte width) {
  byte digits = 1;
  for (int t = v; t >= 10; t /= 10) digits++;
  for (byte i = digits; i < width; i++) ucg.print(' ');
  ucg.print(v);
}

void drawInfo(int angle, int cm) {
  ucg.setColor(0, 0, 155, 0);  // text color
  ucg.setColor(1, 0, 0, 0);    // background (solid font mode)
  ucg.setPrintPos(0, 126);
  ucg.print("DEG:");
  printPadded(angle, 4);

  ucg.setPrintPos(122, 126);
  if (cm == 0) ucg.print(" ---cm");
  else {
    ucg.print(' ');
    printPadded(cm, 3);
    ucg.print("cm");
  }
}

// =========================================================
//                       ONE SCAN STEP
// =========================================================
// dir = +1 when angle increases, -1 when it decreases
void scanStep(int x, int dir) {
  baseServo.write(x);  // the ping gap gives the servo time to settle

  // scan line: bright head, dim tail, black eraser
  ucg.setColor(0, 255, 0);
  drawRay(x + 4 * dir);
  ucg.setColor(0, 128, 0);
  drawRay(x + 2 * dir);
  ucg.setColor(0, 0, 0);
  drawRay(x);

  int cm = readDistance();
  bool hit = (cm >= MIN_VALID_CM && cm <= MAX_CM);  // 0 is NOT an object

  if (hit) {
    targetCm = cm;
    lastDetect = millis();
  } else if (millis() - lastDetect > TARGET_HOLD_MS) {
    targetCm = 0;
  }

  drawTarget(x, cm, hit);
  if (x > 70 && x < 110) drawLabels();  // scan line crossed the labels
  drawInfo(x, cm);
  drawAlert(targetCm != 0, false);
  updateBuzzer();

#if DEBUG_SERIAL
  Serial.print("Degree: ");
  Serial.print(x);
  Serial.print(", Distance: ");
  Serial.println(cm);
#endif
}

// =========================================================
//                     SETUP / LOOP
// =========================================================
void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  buzzerOff();

  Serial.begin(115200);
  baseServo.attach(SERVO_PIN);

  ucg.begin(UCG_FONT_MODE_SOLID);
  ucg.setRotate90();  // use setRotate270() if the screen is upside down

  // ---- startup screen ----
  ucg.setFontMode(UCG_FONT_MODE_TRANSPARENT);
  ucg.setColor(0, 0, 100, 0);
  ucg.setColor(1, 0, 100, 0);
  ucg.setColor(2, 20, 20, 20);
  ucg.setColor(3, 20, 20, 20);
  ucg.drawGradientBox(0, 0, XMAX, YMAX);
  ucg.setPrintDir(0);

  ucg.setFont(ucg_font_logisoso18_tf);
  ucg.setColor(0, 5, 0);
  ucg.setPrintPos(27, 42);
  ucg.print("Mini Radar");  // shadow
  ucg.setColor(0, 255, 0);
  ucg.setPrintPos(25, 40);
  ucg.print("Mini Radar");

  ucg.setFont(ucg_font_helvB08_tf);
  ucg.setPrintPos(40, 100);
  ucg.print("Testing...");

  // ---- self test: buzzer + servo sweep ----
  beepTest();
  baseServo.write(90);
  delay(1000);
  for (int x = ANGLE_MIN; x <= ANGLE_MAX; x += 5) {
    baseServo.write(x);
    delay(50);
  }
  ucg.print("OK!");
  delay(500);

  ucg.setColor(1, 0, 0, 0);
  ucg.setColor(2, 0, 0, 0);
  ucg.setColor(3, 0, 0, 0);
  cls();

  ucg.setFont(ucg_font_orgv01_hr);
  ucg.setFontMode(UCG_FONT_MODE_SOLID);
}

void loop() {
  // right -> left
  drawBackground();
  for (int x = ANGLE_MAX; x >= ANGLE_MIN; x -= ANGLE_STEP) scanStep(x, -1);
  cls();

  // left -> right
  drawBackground();
  for (int x = ANGLE_MIN; x <= ANGLE_MAX; x += ANGLE_STEP) scanStep(x, +1);
  cls();
}
