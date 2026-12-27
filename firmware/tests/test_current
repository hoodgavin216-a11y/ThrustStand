/*
  TEST 4: Brushless motor control through the ESC
  Board: Arduino UNO R4 Minima
  Wiring: ESC signal (white/orange) -> D9
          ESC ground (black/brown)  -> GND
          ESC red wire (5V)         -> NOT CONNECTED
          ACS712 in series on the +12 V line, OUT -> A0

  HOW TO USE (Serial Monitor, 115200 baud, line ending = "Newline"):
    arm     -> enables throttle commands (type it AFTER the ESC finishes beeping)
    0..100  -> throttle in percent (limited by MAX_THROTTLE_PERCENT below)
    x       -> emergency stop, motor off immediately

  SAFETY FEATURES:
    - Throttle is capped at MAX_THROTTLE_PERCENT.
    - Throttle changes ramp up/down slowly (no sudden jumps).
    - If measured current exceeds MAX_AMPS, the motor is cut off.
    - If you don't send any command for MAX_RUN_MS, the motor stops.
    - Commands are ignored until you type "arm".
*/

#include <Servo.h>

const int ESC_PIN = 9;
const int CURRENT_PIN = A0;

// ---------- SAFETY SETTINGS: change these deliberately ----------
const int   MAX_THROTTLE_PERCENT = 20;      // raise in small steps over time
const float MAX_AMPS = 9.0;                 // supply is rated 10 A
const unsigned long MAX_RUN_MS = 15000;     // auto-stop with no new command
// ----------------------------------------------------------------

const int ESC_MIN_US = 1000;                // 0 % throttle
const int ESC_MAX_US = 2000;                // 100 % throttle
const unsigned long RAMP_STEP_MS = 50;      // changes throttle by 1 % every 50 ms
const unsigned long PRINT_MS = 500;

// Current sensor (same settings as test 1)
const float VREF = 5.0;
const float ADC_MAX = 4095.0;
const float SENSITIVITY = 0.100;            // 20 A version: 100 mV per amp
float zeroVolts = 2.5;

Servo esc;

bool armed = false;
int targetPct = 0;
int currentPct = 0;
int overCurrentCount = 0;

unsigned long lastRampMs = 0;
unsigned long lastPrintMs = 0;
unsigned long lastCommandMs = 0;

void setThrottle(int pct) {
  int us = map(pct, 0, 100, ESC_MIN_US, ESC_MAX_US);
  esc.writeMicroseconds(us);
}

float readVolts(int samples) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(CURRENT_PIN);
    delayMicroseconds(200);
  }
  return ((float)sum / samples) * VREF / ADC_MAX;
}

float readAmps() {
  return (readVolts(50) - zeroVolts) / SENSITIVITY;
}

void stopMotorNow() {
  targetPct = 0;
  currentPct = 0;
  setThrottle(0);
}

void handleSerial() {
  if (Serial.available() == 0) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  lastCommandMs = millis();

  if (line == "x" || line == "X") {
    stopMotorNow();
    Serial.println(">>> STOP");
    return;
  }

  if (line == "arm") {
    armed = true;
    Serial.println(">>> Software armed. Enter a throttle percent.");
    return;
  }

  if (!armed) {
    Serial.println("Not armed. Type 'arm' after the ESC finishes beeping.");
    return;
  }

  if (!isDigit(line[0])) {
    Serial.println("Unknown command. Use: arm, x, or a number 0-100.");
    return;
  }

  int pct = line.toInt();
  if (pct > MAX_THROTTLE_PERCENT) {
    Serial.print("Requested ");
    Serial.print(pct);
    Serial.print("% but the cap is ");
    Serial.print(MAX_THROTTLE_PERCENT);
    Serial.println("%. Using the cap.");
    pct = MAX_THROTTLE_PERCENT;
  }
  targetPct = pct;
  Serial.print(">>> Target throttle: ");
  Serial.print(targetPct);
  Serial.println("%");
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) { }
  Serial.setTimeout(50);

  analogReadResolution(12);

  // Start sending the minimum (0 %) signal right away so the ESC can arm
  esc.attach(ESC_PIN, ESC_MIN_US, ESC_MAX_US);
  esc.writeMicroseconds(ESC_MIN_US);

  // Measure the current sensor's zero point (no current should be flowing now)
  delay(500);
  zeroVolts = readVolts(500);

  Serial.println("=== Motor test ===");
  Serial.print("Current sensor zero: ");
  Serial.print(zeroVolts, 3);
  Serial.println(" V (expect about 2.5)");
  Serial.print("Throttle cap: ");
  Serial.print(MAX_THROTTLE_PERCENT);
  Serial.print("%   Current cutoff: ");
  Serial.print(MAX_AMPS, 1);
  Serial.println(" A");
  Serial.println("Now plug in the 12 V supply, wait for the ESC beeps to finish,");
  Serial.println("then type 'arm'.");

  lastCommandMs = millis();
}

void loop() {
  handleSerial();
  unsigned long now = millis();

  // Over-current protection (fabs = absolute value, so wiring direction doesn't matter)
  float amps = readAmps();
  if (fabs(amps) > MAX_AMPS) {
    overCurrentCount++;
  } else {
    overCurrentCount = 0;
  }
  if (overCurrentCount >= 3) {
    stopMotorNow();
    armed = false;
    overCurrentCount = 0;
    Serial.println("!!! OVER-CURRENT: motor stopped and disarmed. Type 'arm' to re-enable.");
  }

  // Auto-stop if no command for a while
  if (currentPct > 0 && (now - lastCommandMs) > MAX_RUN_MS) {
    stopMotorNow();
    Serial.println("!!! Timeout: no command received, motor stopped.");
  }

  // Slow ramp toward the target throttle
  if (now - lastRampMs >= RAMP_STEP_MS) {
    lastRampMs = now;
    if (currentPct < targetPct) currentPct++;
    else if (currentPct > targetPct) currentPct--;
    setThrottle(currentPct);
  }

  // Status line
  if (now - lastPrintMs >= PRINT_MS) {
    lastPrintMs = now;
    Serial.print("Throttle: ");
    Serial.print(currentPct);
    Serial.print("%  (");
    Serial.print(map(currentPct, 0, 100, ESC_MIN_US, ESC_MAX_US));
    Serial.print(" us)   Current: ");
    Serial.print(amps, 2);
    Serial.print(" A   ");
    Serial.println(armed ? "[armed]" : "[not armed]");
  }
}
