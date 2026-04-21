#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <CheapStepper.h>
#include <Servo.h>

Servo servo1;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= PINS =================
#define IR_PIN 5
#define PROXI_PIN 6
#define BUZZER 12
#define SOIL_PIN A0
#define SERVO_PIN 7

// ===== NEW: ULTRASONIC + RELAY =====
#define TRIG_PIN 2
#define ECHO_PIN 3
#define RELAY_PIN 4

CheapStepper stepper(8, 9, 10, 11);

// ================= VARIABLES =================
int fsoil = 0;
unsigned long lastActionTime = 0;
const unsigned long actionCooldown = 2000;

// ===== NEW: Alcohol spray control =====
unsigned long lastSprayTime = 0;
const unsigned long sprayCooldown = 2500;   // para hindi tuloy-tuloy ang spray
const int handDetectDistance = 10;          // cm
const int sprayDuration = 700;              // ms, haba ng andar ng pump

// ================= LCD =================
void showMainDisplay() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SMART BIN");
  lcd.setCursor(0, 1);
  lcd.print("READY");
}

void showDetected(const char* text) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Detected:");
  lcd.setCursor(0, 1);
  lcd.print(text);
}

void showAlcoholDispense() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ALCOHOL");
  lcd.setCursor(0, 1);
  lcd.print("DISPENSING...");
}

// ================= BUZZER (ACTIVE HIGH) =================
void buzzerOn(int ms) {
  digitalWrite(BUZZER, HIGH);
  delay(ms);
  digitalWrite(BUZZER, LOW);
  delay(60);
}

void shortBeep() {
  buzzerOn(80);
  buzzerOn(80);
}

void metalBeep() {
  buzzerOn(120);
  buzzerOn(120);
  buzzerOn(120);
}

void gateOpenBeep() {
  buzzerOn(70);
  buzzerOn(70);
}

void gateCloseBeep() {
  buzzerOn(70);
  buzzerOn(70);
}

void sprayBeep() {
  buzzerOn(50);
}

// ================= SERVO =================
void openCloseServo() {
  servo1.attach(SERVO_PIN);

  gateOpenBeep();
  servo1.write(180);
  delay(700);

  gateCloseBeep();
  servo1.write(70);
  delay(700);

  servo1.detach();
}

// ================= SOIL READING =================
int readSoilPercent() {
  int total = 0;

  for (int i = 0; i < 5; i++) {
    int soil = analogRead(SOIL_PIN);
    soil = constrain(soil, 485, 1023);
    total += map(soil, 485, 1023, 100, 0);
    delay(40);
  }

  return total / 5;
}

// ================= ULTRASONIC =================
long readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 25000); // timeout 25ms

  if (duration == 0) return -1; // walang nabasa

  long distance = duration * 0.034 / 2;
  return distance;
}

// ================= PUMP / RELAY =================
// NOTE:
// Karamihan ng relay module ay ACTIVE LOW.
// Ibig sabihin LOW = ON, HIGH = OFF
void sprayAlcohol() {
  Serial.println("Hand detected -> Alcohol pump ON");
  showAlcoholDispense();
  sprayBeep();

  digitalWrite(RELAY_PIN, LOW);   // RELAY ON
  delay(sprayDuration);
  digitalWrite(RELAY_PIN, HIGH);  // RELAY OFF

  delay(300);
  showMainDisplay();
}

// ================= SETUP =================
void setup() {
  Serial.begin(9600);

  pinMode(PROXI_PIN, INPUT_PULLUP);
  pinMode(IR_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);

  // ===== NEW =====
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(BUZZER, LOW);
  digitalWrite(RELAY_PIN, HIGH); // RELAY OFF by default

  stepper.setRpm(15);

  servo1.attach(SERVO_PIN);
  servo1.write(70);
  delay(700);
  servo1.detach();

  Wire.begin();
  lcd.begin(16, 2);
  lcd.backlight();
  showMainDisplay();

  Serial.println("System Ready...");
}

// ================= LOOP =================
void loop() {
  // ===== NEW: ALCOHOL SPRAY USING ULTRASONIC =====
  long distance = readDistanceCM();

  if (distance > 0) {
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");
  }

  if (distance > 0 && distance <= handDetectDistance) {
    if (millis() - lastSprayTime >= sprayCooldown) {
      sprayAlcohol();
      lastSprayTime = millis();
    }
  }

  int proxiState = digitalRead(PROXI_PIN);
  int irState = digitalRead(IR_PIN);

  if (millis() - lastActionTime < actionCooldown) {
    delay(50);
    return;
  }

  // ================= METAL / RECYCLABLE =================
  if (proxiState == LOW) {
    Serial.println("Metal detected!");
    metalBeep();

    showDetected("RECYCLABLE");

    stepper.moveDegreesCW(240);
    delay(1000);
    stepper.stop();

    openCloseServo();

    stepper.moveDegreesCCW(240);
    delay(1000);
    stepper.stop();

    delay(500);
    showMainDisplay();

    lastActionTime = millis();
  }

  // ================= TRASH DETECT =================
  else if (irState == LOW) {
    shortBeep();
    delay(200);

    fsoil = readSoilPercent();

    Serial.print("Moisture: ");
    Serial.print(fsoil);
    Serial.println("%");

    // ===== BIO =====
    if (fsoil > 35) {
      Serial.println("BIO");

      showDetected("BIO");

      stepper.moveDegreesCW(120);
      delay(1000);
      stepper.stop();

      openCloseServo();

      stepper.moveDegreesCCW(120);
      delay(1000);
      stepper.stop();

      delay(500);
      showMainDisplay();
    }

    // ===== NON BIO =====
    else {
      Serial.println("NON BIO");

      showDetected("NON BIO");

      openCloseServo();

      delay(500);
      showMainDisplay();
    }

    lastActionTime = millis();
  }

  delay(100);
}