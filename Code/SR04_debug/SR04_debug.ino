#include <ESP32Servo.h>

const int TRIG_PIN = 4;
const int ECHO_PIN = 5;

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.println("Distance debug — reading every 500ms");
}

void loop() {
  float dist = readDistance();
  if (dist < 0) {
    Serial.println("No echo / out of range");
  } else {
    Serial.print(dist, 1);
    Serial.println(" cm");
  }
  delay(500);
}