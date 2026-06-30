#include <Servo.h>

Servo servoX;
Servo servoY;

// ── Pin assignments ────────────────────────────────────────────────────────────
const int TRIG_PIN    = 4;
const int ECHO_PIN    = 5;
const int SERVO_X_PIN = 8;
const int SERVO_Y_PIN = 9;

// ── Scan parameters ────────────────────────────────────────────────────────────
const int X_START = 0;
const int X_END   = 90;
const int X_STEP  = 5;
const int Y_START = 30;
const int Y_END   = 90;
const int Y_STEP  = 5;

// ── Timing ─────────────────────────────────────────────────────────────────────
const int SETTLE_MS       = 100;
const int X_SETTLE_MS     = 300;
const int RETURN_DELAY_MS = 8;

// ── State ──────────────────────────────────────────────────────────────────────
bool stopRequest = false;

// ──────────────────────────────────────────────────────────────────────────────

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

void slowMove(Servo &servo, int toAngle) {
  int fromAngle = servo.read();
  if (fromAngle > toAngle) {
    for (int pos = fromAngle; pos >= toAngle; pos--) {
      servo.write(pos);
      delay(RETURN_DELAY_MS);
    }
  } else {
    for (int pos = fromAngle; pos <= toAngle; pos++) {
      servo.write(pos);
      delay(RETURN_DELAY_MS);
    }
  }
}

void runScan() {
  stopRequest = false;
  Serial.println("SCAN_START");

  for (int x = X_START; x <= X_END; x += X_STEP) {
    if (stopRequest) break;
    servoX.write(x);
    delay(X_SETTLE_MS);

    for (int y = Y_START; y <= Y_END; y += Y_STEP) {
      if (stopRequest) break;

      if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        if (cmd == "STOP") stopRequest = true;
      }

      servoY.write(y);
      delay(SETTLE_MS);

      float dist = readDistance();
      if (dist > 0 && dist < 400) {
        Serial.print(x);   Serial.print(",");
        Serial.print(y);   Serial.print(",");
        Serial.println(dist, 1);
      }
    }

    if (!stopRequest) slowMove(servoY, Y_START);
  }

  Serial.println(stopRequest ? "SCAN_STOPPED" : "SCAN_DONE");
  slowMove(servoX, X_START);
  slowMove(servoY, Y_START);
}

void handleCommand(String cmd) {
  cmd.trim();

  if      (cmd == "SCAN") {
    runScan();
  } else if (cmd == "STOP") {
    stopRequest = true;
    Serial.println("STOP received — finishing current point...");
  } else if (cmd == "HOME") {
    Serial.println("Returning to home...");
    slowMove(servoX, X_START);
    slowMove(servoY, Y_START);
    Serial.println("HOME_DONE");
  } else if (cmd == "STATUS") {
    Serial.print("X: "); Serial.print(X_START); Serial.print(" -> "); Serial.print(X_END); Serial.print(" step "); Serial.println(X_STEP);
    Serial.print("Y: "); Serial.print(Y_START); Serial.print(" -> "); Serial.print(Y_END); Serial.print(" step "); Serial.println(Y_STEP);
  } else if (cmd == "HELP") {
    Serial.println("Commands: SCAN | STOP | HOME | STATUS | HELP");
  } else {
    Serial.print("Unknown command: "); Serial.println(cmd);
    Serial.println("Type HELP for commands.");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  servoX.attach(SERVO_X_PIN);
  servoY.attach(SERVO_Y_PIN);

  slowMove(servoX, 0);
  slowMove(servoY, 0);

  delay(500);
  Serial.println("Ready. Type HELP for commands.");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    handleCommand(cmd);
  }
}