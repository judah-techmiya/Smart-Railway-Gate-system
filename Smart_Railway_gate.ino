#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

#define TRIG_PIN 5
#define ECHO_PIN 18
#define RED_LED 15
#define GREEN_LED 2
#define SERVO_PIN 23
#define BUZZER_PIN 26       
#define AMB_BUZZER_PIN 25   
#define AMB_LED 33          

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo gateServo;

long duration;
float distance;
int closeRange = 20;
bool gateIsClosed = false;

int servoDelay = 100; // Delay for servo movement

String serialData = "";

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(AMB_BUZZER_PIN, OUTPUT);
  pinMode(AMB_LED, OUTPUT);

  gateServo.attach(SERVO_PIN);
  gateOpenSlow(); // Start open

  lcd.setCursor(0, 0);
  lcd.print("Smart Railway Gate Sys");
  delay(2000);
  lcd.clear();
}

void loop() {
  // ---- Listen for Python signal ----
  if (Serial.available()) {
    serialData = Serial.readStringUntil('\n');
    serialData.trim();

    if (serialData == "AMBULANCE") {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("AMBULANCE ALERT!");
      Serial.println("AMBULANCE ALERT RECEIVED");

      digitalWrite(RED_LED, LOW);
      digitalWrite(GREEN_LED, HIGH);

      // 🚨 Ambulance buzzer + LED alert
      ambulanceAlert();

      // Open gate for ambulance
      gateOpenSlow();

      // Keep open for few seconds
      delay(5000);

      // Stop alert after ambulance passes
      digitalWrite(AMB_BUZZER_PIN, LOW);
      digitalWrite(AMB_LED, LOW);
    }
  }

  // ---- Normal ultrasonic train logic ----
  distance = getDistance();

  if (distance <= closeRange && distance > 0) {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Train Approaching");

    if (!gateIsClosed) {
      gateCloseSlow();
      gateIsClosed = true;
    }
  } else {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Train Not Approaching");

    if (gateIsClosed) {
      gateOpenSlow();
      gateIsClosed = false;
    }
  }

  delay(300);
}

// ---- Distance Measurement ----
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH);
  float dist = duration * 0.034 / 2;
  return dist;
}

// ---- Normal Railway Buzzer ----
void buzzerAlert() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(400);
    digitalWrite(BUZZER_PIN, LOW);
    delay(300);
  }
}

// ---- Ambulance Alert (New Buzzer + LED) ----
void ambulanceAlert() {
  for (int i = 0; i < 6; i++) {
    digitalWrite(AMB_BUZZER_PIN, HIGH);
    digitalWrite(AMB_LED, HIGH);
    delay(300);
    digitalWrite(AMB_BUZZER_PIN, LOW);
    digitalWrite(AMB_LED, LOW);
    delay(300);
  }
}

// ---- Gate Movement ----
void gateCloseSlow() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Gate Closing...");
  Serial.println("Gate Closing");

  digitalWrite(BUZZER_PIN, HIGH); // Beep while closing
  for (int pos = 90; pos >= 0; pos -= 2) {
    gateServo.write(pos);
    delay(servoDelay);
  }
  digitalWrite(BUZZER_PIN, LOW);


  lcd.clear();
  lcd.print("Gate Closed");
  Serial.println("Gate Closed");
}

void gateOpenSlow() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Gate Opening...");
  Serial.println("Gate Opening");

  digitalWrite(BUZZER_PIN, HIGH); // Beep while opening
  for (int pos = 0; pos <= 90; pos += 2) {
    gateServo.write(pos);
    delay(servoDelay);
  }
  digitalWrite(BUZZER_PIN, LOW);

  lcd.clear();
  lcd.print("Gate Opened");
  Serial.println("Gate Opened");
}
