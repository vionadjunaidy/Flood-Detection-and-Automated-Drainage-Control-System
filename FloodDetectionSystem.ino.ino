#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// I2C LCD address 0x27, 16 columns x 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pins
const int sensorPin = A0;
const int greenLED  = 10;   // PWM
const int yellowLED = 9;    // PWM
const int redLED    = 5;    // PWM
const int buzzer    = 7;

const int relayPin  = 6;   // active LOW
const int PUMP_ON   = HIGH;
const int PUMP_OFF  = LOW;

// LED brightness (0–255)
const int DIM = 100;   // about 40 percent brightness

// Dynamic calibration
int minVal = 1023;
int maxVal = 0;

// Status enum
enum Status { S_GREEN, S_YELLOW, S_RED };

// Non-blocking beep
unsigned long lastBeep = 0;
bool beepState = false;


// -----------------------------
// LCD update function (safe)
// -----------------------------
void updateLCD(int pct, Status st) {
  lcd.setCursor(0,0);
  lcd.print("Water Level:");
  // if (pct < 100) lcd.print(' ');
  // if (pct < 10)  lcd.print(' ');
  lcd.print(pct);

  lcd.setCursor(0,1);
  lcd.print("Status: ");
  if (st == S_GREEN)  lcd.print("GREEN  ");
  if (st == S_YELLOW) lcd.print("YELLOW ");
  if (st == S_RED)    lcd.print("RED-WARNING ");
}


// -----------------------------
// Smoothed analog read
// -----------------------------
int readSmoothed() {
  long sum = 0;
  const int samples = 10;

  for (int i = 0; i < samples; i++) {
    sum += analogRead(sensorPin);
    delay(5);
  }
  return sum / samples;
}


void setup() {

  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, PUMP_OFF);

  pinMode(greenLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);
  pinMode(redLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  Serial.begin(9600);

  // LCD init
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("System Ready");
  delay(1000);
  lcd.clear();
}


void loop() {

  int raw = readSmoothed();

  // Update min/max calibration
  if (raw < minVal) minVal = raw;
  if (raw > maxVal) maxVal = raw;

  int range = maxVal - minVal;
  if (range < 80) range = 80;   // prevents collapse

  // Convert to 0–100%
  float norm = (float)(raw - minVal) / (float)range;
  if (norm < 0) norm = 0;
  if (norm > 1) norm = 1;

  int pct = norm * 100.0;

  Serial.print("RAW=");
  Serial.print(raw);
  Serial.print("  %=");
  Serial.println(pct);

  Status current;

  // -------------------------
  //  CLEAN 3-ZONE THRESHOLDS
  // -------------------------
  if (pct <= 50) {
    current = S_GREEN;

    analogWrite(greenLED, DIM);
    analogWrite(yellowLED, 0);
    analogWrite(redLED, 0);

    noTone(buzzer);
    digitalWrite(relayPin, PUMP_OFF);
  }
  else if (pct <= 90) {
    current = S_YELLOW;

    analogWrite(greenLED, 0);
    analogWrite(yellowLED, DIM);
    analogWrite(redLED, 0);

    // non-blocking beep
    if (millis() - lastBeep > 200) {
      if (beepState) noTone(buzzer);
      else tone(buzzer, 1000);
      beepState = !beepState;
      lastBeep = millis();
    }
  }
  else {
    current = S_RED;

    analogWrite(greenLED, 0);
    analogWrite(yellowLED, 0);
    analogWrite(redLED, DIM);

    tone(buzzer, 800);
    digitalWrite(relayPin, PUMP_ON);
  }

  updateLCD(pct, current);

  delay(50);
}