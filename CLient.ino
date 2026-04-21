#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Stepper.h>
#include <Servo.h>

// =========================
// PINS
// =========================
#define TRIG 22
#define ECHO 23
#define RELAY 25
#define MOISTURE A0
#define IR_SENSOR 7
#define SERVO_PIN 6

#define IN1 8
#define IN2 9
#define IN3 10
#define IN4 11

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Stepper
Stepper stepper(2048, IN1, IN3, IN2, IN4);

// Servo
Servo gateServo;

int wetThreshold = 700;
int currentBin = 0;
const int stepPerBin = 682;

long duration;
float distance;
int moisture;

// =========================
// SETUP
// =========================
void setup() {
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(RELAY, OUTPUT);
  pinMode(MOISTURE, INPUT);
  pinMode(IR_SENSOR, INPUT);

  digitalWrite(RELAY, LOW);

  Serial.begin(9600);

  lcd.init();
  lcd.backlight();

  stepper.setSpeed(10);

  gateServo.attach(SERVO_PIN);
  gateServo.write(10); // closed

  lcd.setCursor(0, 0);
  lcd.print("SMART BIN");
  lcd.setCursor(0, 1);
  lcd.print("READY");

  delay(1500);
}

// =========================
// LOOP
// =========================
void loop() {

  // =========================
  // 1. Alcohol Spray
  // =========================
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  duration = pulseIn(ECHO, HIGH, 30000);

  if (duration != 0) {
    distance = duration * 0.034 / 2.0;

    if (distance > 0 && distance <= 10) {
      lcd.clear();
      lcd.print("SPRAYING...");

      digitalWrite(RELAY, HIGH);
      delay(900);
      digitalWrite(RELAY, LOW);

      delay(1000);
    }
  }

  // =========================
  // 2. WAIT FOR OBJECT (IR)
  // =========================
  if (digitalRead(IR_SENSOR) == LOW) { // adjust if reversed

    lcd.clear();
    lcd.print("OBJECT DETECTED");
    delay(300);

    // =========================
    // 3. READ MOISTURE
    // =========================
    moisture = readMoisture();

    Serial.print("Moisture: ");
    Serial.println(moisture);

    int targetBin;

    if (moisture < wetThreshold) {
      targetBin = 0;

      lcd.clear();
      lcd.print("BIODEGRADABLE");
    } else {
      targetBin = 1;

      lcd.clear();
      lcd.print("NON-BIODEGRAD");
    }

    delay(800);

    // =========================
    // 4. OPEN GATE (SERVO)
    // =========================
    lcd.clear();
    lcd.print("OPEN GATE");

    gateServo.write(90);
    delay(1000);

    // =========================
    // 5. ROTATE STEPPER
    // =========================
    rotateToBin(targetBin);

    // =========================
    // 6. CLOSE GATE
    // =========================
    lcd.clear();
    lcd.print("CLOSING");

    gateServo.write(10);
    delay(1000);

    lcd.clear();
    lcd.print("DONE");
    delay(1000);

    lcd.clear();
    lcd.print("READY");
  }

  delay(200);
}

// =========================
// MOISTURE FAST READ
// =========================
int readMoisture() {
  long total = 0;

  for (int i = 0; i < 5; i++) {
    total += analogRead(MOISTURE);
    delay(5);
  }

  return total / 5;
}

// =========================
// STEPPER FUNCTION
// =========================
void rotateToBin(int target) {

  if (target == currentBin) return;

  int steps = (target - currentBin) * stepPerBin;

  lcd.clear();
  lcd.print("ROTATING...");

  stepper.step(steps);

  currentBin = target;

  delay(500);
}