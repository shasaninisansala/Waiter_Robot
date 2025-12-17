#include <PID_v1.h>

// --- Motor pins ---
const int leftMotorFwd = 2;
const int leftMotorRev = 3;
const int rightMotorFwd = 4;
const int rightMotorRev = 5;

const int ENA = 9;   // Motor A speed (PWM)
const int ENB = 10;  // Motor B speed (PWM)

// --- IR sensor pins ---
const int irLeft = 6;       
const int irMidLeft = 7;
const int irCenter = 8;
const int irMidRight = 11;
const int irRight = 12;     

// --- Slave signal pins (from master) ---
const int pinForward = A0;   
const int pinRight   = A1;
const int pinLeft    = A2;     

// --- Ultrasonic + Buzzer ---
const int trigPin = A4;   
const int echoPin = A5;  
const int buzzerPin = A3;  

// --- Motor speed ---
int baseSpeed = 100;   

// --- PID variables ---
double Setpoint, Input, Output;
double Kp = 40, Ki = 0, Kd = 25;   

PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

void setup() {
  pinMode(leftMotorFwd, OUTPUT);
  pinMode(leftMotorRev, OUTPUT);
  pinMode(rightMotorFwd, OUTPUT);
  pinMode(rightMotorRev, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(irLeft, INPUT);
  pinMode(irMidLeft, INPUT);
  pinMode(irCenter, INPUT);
  pinMode(irMidRight, INPUT);
  pinMode(irRight, INPUT);

  // Slave pins as input
  pinMode(pinForward, OUTPUT);
  pinMode(pinRight, OUTPUT);
  pinMode(pinLeft, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);

  Serial.begin(9600);

  // PID setup
  Setpoint = 0;
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(-255, 255);
}

void loop() {
  // --- Check for obstacle ---
  long distance = getDistance();
  if (distance > 0 && distance < 20) {   // Object within 20 cm
    stopWheels();
    digitalWrite(buzzerPin, HIGH);   // buzzer ON
    return; // skip rest of loop
  } else {
    digitalWrite(buzzerPin, LOW);    // buzzer OFF
  }

  // --- Handle slave signals using analogRead ---
  if (analogRead(pinForward) > LOW) {
    moveOrderMotor();
    return;
  }
  if (analogRead(pinRight) > LOW) {
    moveHardRightMotor();
    return;
  }
  if (analogRead(pinLeft) > LOW) {
    moveLeftMotor();
    return;
  }

  // ---- Read sensors ----
  int l = digitalRead(irLeft);
  int ml = digitalRead(irMidLeft);
  int c = digitalRead(irCenter);
  int mr = digitalRead(irMidRight);
  int r = digitalRead(irRight);

  // --- Sharp Bend Handling ---
  if (l == LOW) { sharpLeft(); return; }
  if (r == LOW) { sharpRight(); return; }

  // ---- Normal PID Line Following ----
  int weights[5] = {-2, -1, 0, 1, 2};
  int sensors[5] = {l, ml, c, mr, r};

  int sum = 0, count = 0;
  for (int i = 0; i < 5; i++) {
    if (sensors[i] == LOW) {
      sum += weights[i];
      count++;
    }
  }

  if (count > 0) {
    Input = (double)sum / count;
  } else {
    stopWheels();
    return;
  }

  myPID.Compute();

  int currentSpeed = baseSpeed;
  if (count > 1) {
    currentSpeed = baseSpeed - 40;
  }

  int leftSpeed = currentSpeed - Output;
  int rightSpeed = currentSpeed + Output;

  leftSpeed = constrain(leftSpeed, 0, 100);
  rightSpeed = constrain(rightSpeed, 0, 100);

  moveForward(leftSpeed, rightSpeed);
}

// --- Motor functions ---
void moveForward(int leftSpeed, int rightSpeed) {
  digitalWrite(leftMotorFwd, HIGH);
  digitalWrite(leftMotorRev, LOW);
  digitalWrite(rightMotorFwd, HIGH);
  digitalWrite(rightMotorRev, LOW);
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
}

void sharpLeft() {
  digitalWrite(leftMotorFwd, LOW);
  digitalWrite(leftMotorRev, HIGH);
  digitalWrite(rightMotorFwd, HIGH);
  digitalWrite(rightMotorRev, LOW);
  analogWrite(ENA, 150);
  analogWrite(ENB, 180);
}

void sharpRight() {
  digitalWrite(leftMotorFwd, HIGH);
  digitalWrite(leftMotorRev, LOW);
  digitalWrite(rightMotorFwd, LOW);
  digitalWrite(rightMotorRev, HIGH);
  analogWrite(ENA, 180);
  analogWrite(ENB, 150);
}

void stopWheels() {
  digitalWrite(leftMotorFwd, LOW);
  digitalWrite(leftMotorRev, LOW);
  digitalWrite(rightMotorFwd, LOW);
  digitalWrite(rightMotorRev, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

// --- Pushbutton motor functions ---
void moveOrderMotor() {
  moveForward(120, 120);
  delay(10);
  stopWheels();
}

void moveHardRightMotor() {
  digitalWrite(leftMotorFwd, LOW);
  digitalWrite(leftMotorRev, HIGH);
  digitalWrite(rightMotorFwd, HIGH);
  digitalWrite(rightMotorRev, LOW);
  analogWrite(ENA, 150);
  analogWrite(ENB, 180);
  delay(10);
  stopWheels();
}

void moveLeftMotor() {
  digitalWrite(leftMotorFwd, HIGH);
  digitalWrite(leftMotorRev, LOW);
  digitalWrite(rightMotorFwd, LOW);
  digitalWrite(rightMotorRev, HIGH);
  analogWrite(ENA, 180);
  analogWrite(ENB, 150);
  delay(10);
  stopWheels();
}

// --- Ultrasonic function ---
long getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // timeout 30ms
  long distance = duration * 0.034 / 2; // convert to cm
  return distance;
}
