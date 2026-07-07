// ============================================================
//  PID LINE FOLLOWER — Arduino Uno
//  EXACT PIN CONFIG — wire your bot to match this exactly
// ============================================================
//
//  L298N MOTOR DRIVER:
//    ENA → D3   (PWM, left motor speed)  — JUMPER REMOVED
//    IN1 → D2   (left motor direction)
//    IN2 → D4   (left motor direction)
//    IN3 → D5   (right motor direction)
//    IN4 → D6   (right motor direction)
//    ENB → D11  (PWM, right motor speed) — JUMPER REMOVED
//    GND → Arduino GND  ★ CRITICAL
//    12V → your 12V battery +
//
//  IR SENSORS (left to right, 1=leftmost, 8=rightmost):
//    Sensor 1 OUT → A0
//    Sensor 2 OUT → A1
//    Sensor 3 OUT → A2
//    Sensor 4 OUT → A3
//    Sensor 5 OUT → A4
//    Sensor 6 OUT → A5
//    Sensor 7 OUT → D7
//    Sensor 8 OUT → D8
//    ALL sensor VCC → Arduino 5V
//    ALL sensor GND → Arduino GND
//
// ============================================================

// ---- MOTOR PINS -------------------------------------------
const int ENA = 3;
const int IN1 = 2;
const int IN2 = 4;
const int IN3 = 5;
const int IN4 = 6;
const int ENB = 11;

// ---- IR SENSOR PINS (left to right) -----------------------
const int IR[8] = {A0, A1, A2, A3, A4, A5, 7, 8};

// ---- SPEED & PID ------------------------------------------
int   baseSpeed = 110;
float Kp = 25.0;
float Ki = 0.0;
float Kd = 10.0;

// ---- SENSOR WEIGHTS ---------------------------------------
const int weight[8] = {-35, -25, -15, -5, 5, 15, 25, 35};

// ---- GLOBALS ----------------------------------------------
float lastError = 0;
float integral  = 0;
int   val[8];

// ===========================================================
void setup() {
  Serial.begin(9600);

  // Motor pins
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  // Sensor pins
  for (int i = 0; i < 8; i++) pinMode(IR[i], INPUT);

  Serial.println("Starting motor test...");

  // ---- MOTOR TEST (2 seconds) ----
  // If motors don't spin here, it's a wiring problem not a code problem
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);   // left forward
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);   // right forward
  analogWrite(ENA, 150);
  analogWrite(ENB, 150);
  delay(2000);
  stopMotors();
  delay(500);

  Serial.println("Motor test done. Starting line follow...");
}

// ===========================================================
void loop() {
  readSensors();

  if (allWhite()) {
    stopMotors();
    Serial.println("No line detected!");
    return;
  }

  float error      = calculateError();
  float correction = pidCorrection(error);

  int leftSpeed  = constrain((int)(baseSpeed + correction), 0, 255);
  int rightSpeed = constrain((int)(baseSpeed - correction), 0, 255);

  driveMotors(leftSpeed, rightSpeed);

  // Debug output
  Serial.print("Sensors: ");
  for (int i = 0; i < 8; i++) Serial.print(val[i]);
  Serial.print("  Err: "); Serial.print(error);
  Serial.print("  L: ");   Serial.print(leftSpeed);
  Serial.print("  R: ");   Serial.println(rightSpeed);
}

// ===========================================================
void readSensors() {
  for (int i = 0; i < 8; i++) {
    val[i] = !digitalRead(IR[i]);  // 1 = black, 0 = white
    // If ALL sensors show 1 on white surface → remove the '!'
  }
}

float calculateError() {
  int sum   = 0;
  int count = 0;
  for (int i = 0; i < 8; i++) {
    if (val[i]) { sum += weight[i]; count++; }
  }
  if (count == 0) return lastError;
  return (float)sum / count;
}

float pidCorrection(float error) {
  integral += error;
  integral  = constrain(integral, -500, 500);
  float derivative = error - lastError;
  lastError = error;
  return (Kp * error) + (Ki * integral) + (Kd * derivative);
}

void driveMotors(int leftSpeed, int rightSpeed) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  analogWrite(ENA, leftSpeed);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENB, rightSpeed);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

bool allWhite() {
  for (int i = 0; i < 8; i++) if (val[i]) return false;
  return true;
}
