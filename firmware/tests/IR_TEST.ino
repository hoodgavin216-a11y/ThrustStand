/*
  TEST 2: TCRT5000 reflective IR sensor (pulse counter + RPM)
  Board: Arduino UNO R4 Minima
  Wiring: TCRT5000 VCC -> 5V, GND -> GND, D0 -> D2

  What it does:
    - Counts a pulse every time the sensor sees a change from
      "no reflection" to "reflection" (or the reverse, see EDGE below).
    - Prints the pulse count and an RPM estimate every 500 ms.

  How to test BEFORE the motor is involved:
    Open the Serial Monitor at 115200 baud. Wave a piece of white paper
    (or your finger) in front of the sensor, about 5-10 mm away.
    You should see the pulse count go up. Use the little potentiometer
    on the module to adjust sensitivity if it triggers too easily
    or not at all.

  PULSES_PER_REV: how many reflective marks pass the sensor per
  prop revolution. Start with 1 (one strip of white tape on a black hub).
*/

const int IR_PIN = 2;                       // must be D2 or D3 for interrupts
const int PULSES_PER_REV = 1;
const unsigned long MIN_PULSE_GAP_US = 1000; // ignore pulses closer than 1 ms (noise)
const unsigned long REPORT_MS = 500;

// Variables shared with the interrupt must be "volatile"
volatile unsigned long pulseCount = 0;
volatile unsigned long lastPulseUs = 0;

// This function runs automatically on every pulse
void onPulse() {
  unsigned long now = micros();
  if (now - lastPulseUs >= MIN_PULSE_GAP_US) {
    pulseCount++;
    lastPulseUs = now;
  }
}

unsigned long lastReportMs = 0;
unsigned long lastCount = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) { }

  pinMode(IR_PIN, INPUT);
  // The module output normally goes LOW when it sees a reflection.
  // If you get no counts, change FALLING to RISING.
  attachInterrupt(digitalPinToInterrupt(IR_PIN), onPulse, FALLING);

  lastReportMs = millis();
  Serial.println("IR sensor test started. Wave something in front of it.");
}

void loop() {
  unsigned long nowMs = millis();
  unsigned long elapsed = nowMs - lastReportMs;

  if (elapsed >= REPORT_MS) {
    // Copy the count safely (pause interrupts for a moment)
    noInterrupts();
    unsigned long count = pulseCount;
    interrupts();

    unsigned long newPulses = count - lastCount;
    float rpm = (newPulses / (float)PULSES_PER_REV) * (60000.0 / elapsed);

    Serial.print("Total pulses: ");
    Serial.print(count);
    Serial.print("   New: ");
    Serial.print(newPulses);
    Serial.print("   RPM: ");
    Serial.println(rpm, 0);

    lastCount = count;
    lastReportMs = nowMs;
  }
}
