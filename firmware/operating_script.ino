/*
  thrust_stand_logger.ino  -  Arduino UNO R4 Minima
  Runs the motor, reads every sensor, and prints CSV to the Serial Monitor.

  WIRING
    ACS712   VCC 5V,   OUT -> A0   (in series on +12V to the ESC)
    TCRT5000 VCC 5V,   D0  -> D2
    MPU-6050 VCC 3.3V, SDA -> A4, SCL -> A5  (address 0x68)
    HX711    VCC 5V,   DT  -> D6, SCK -> D7
    ESC      signal -> D9, ground -> GND  (ESC red wire NOT connected)

  SERIAL MONITOR: 115200 baud, line ending = Newline, timestamps OFF

  COMMANDS
    arm        allow throttle
    0 to 100   throttle percent (limited by the current max)
    x          emergency stop (also disarms)
    max 30     change the throttle limit (motor stopped only)
    log        print a CSV header, then 10 rows per second
    stoplog    stop printing rows
    vib        record 1 s of IMU data at 1000 Hz, then print it (log off)
    tare       zero the load cell (motor stopped only)
    zero       zero the current sensor (motor stopped only)
    cal 412.5  set load cell counts-per-gram (motor stopped only)
    status     show current settings

  Lines starting with # are messages, so Python can skip them:
    pd.read_csv("run1.csv", comment="#")

  HOW IT FITS TOGETHER
    setup() runs once and prepares the hardware. loop() then repeats very
    fast, and each pass does a small job from every part:
      1. read a command      2. read sensors
      3. safety checks       4. ramp the throttle
      5. print a CSV row if one is due
    Nothing in loop() waits for long, so all of these stay responsive.
*/

#include <Servo.h>   // makes the control pulses the ESC expects
#include <Wire.h>    // I2C, used to talk to the IMU
#include <HX711.h>   // load cell amplifier (by Bogdan Necula)

// ---------------- SETTINGS (safe to edit) ----------------
float countsPerGram = -360.602;             // PUT YOUR CALIBRATION FACTOR HERE
int   maxThrottle   = 60;              // starting throttle limit, percent
const float    CURRENT_LIMIT_A    = 9.0;    // cut the motor above this
const uint32_t COMMAND_TIMEOUT_MS = 15000;  // stop if you go quiet
const uint32_t RAMP_STEP_MS       = 50;     // 1% of throttle per step
const uint32_t LOG_PERIOD_MS      = 100;    // 10 CSV rows per second
const int      PULSES_PER_REV     = 1;      // pieces of tape on the bell

// ---------------- PINS AND FIXED VALUES ----------------
// "const" means the value never changes.
const int PIN_CURRENT = A0;
const int PIN_IR      = 2;
const int PIN_HX_DT   = 6;
const int PIN_HX_SCK  = 7;
const int PIN_ESC     = 9;

const int ESC_MIN_US = 1000;           // pulse width for stopped
const int ESC_MAX_US = 2000;           // pulse width for full throttle

const uint8_t MPU_ADDR = 0x68;
const float ACCEL_LSB_PER_G  = 4096.0;  // for the +/-8 g range
const float GYRO_LSB_PER_DPS = 65.5;    // for the +/-500 deg/s range

const int      VIB_SAMPLES   = 1000;
const uint32_t VIB_PERIOD_US = 1000;    // 1000 us = 1000 Hz

// A "struct" bundles related values, like a small Python dataclass.
// int16_t is a 16-bit whole number, the format the IMU sends.
struct ImuSample {
  uint32_t t_us;
  int16_t ax, ay, az;
  int16_t gx, gy, gz;
};

// ---------------- OBJECTS AND STATE ----------------
// These live outside any function, so every function can use them.
Servo esc;
HX711 scale;

ImuSample vibData[VIB_SAMPLES];   // a fixed-size list for the vib burst

bool  armed          = false;
bool  logging        = false;
int   targetThrottle = 0;       // what you asked for
int   throttle       = 0;       // what the ESC is getting right now
float currentZero    = 2048;    // sensor reading at 0 A (measured in setup)
float currentA       = 0;
float thrustG        = NAN;     // NAN = "not a number", meaning no data yet
float rpm            = 0;

uint32_t lastCommandMs = 0;
uint32_t lastRampMs    = 0;
uint32_t lastLogMs     = 0;
uint32_t logStartMs    = 0;

// "volatile" warns the compiler that the interrupt changes these at any time.
volatile uint32_t pulseCount  = 0;
volatile uint32_t lastPulseUs = 0;

// ---------------- RPM ----------------
// An interrupt: the board jumps here each time the IR output falls,
// no matter what else the code is doing.
void onPulse() {
  uint32_t now = micros();
  if (now - lastPulseUs > 1500) {   // ignore flicker at the tape edge
    pulseCount++;
    lastPulseUs = now;
  }
}

// Every 200 ms or more: rpm = revolutions / time between pulses.
void updateRpm() {
  static uint32_t prevCount = 0;    // "static" keeps the value between calls
  static uint32_t prevPulseUs = 0;
  static uint32_t lastCalcMs = 0;

  if (millis() - lastCalcMs < 200) return;
  lastCalcMs = millis();

  noInterrupts();                   // pause so both values match
  uint32_t count = pulseCount;
  uint32_t pulseUs = lastPulseUs;
  interrupts();

  if (count != prevCount) {
    float revs = float(count - prevCount) / PULSES_PER_REV;
    rpm = revs * 60000000.0 / (pulseUs - prevPulseUs);
    prevCount = count;
    prevPulseUs = pulseUs;
  } else if (micros() - pulseUs > 2000000) {
    rpm = 0;                        // no pulse for 2 s = stopped
  }
}

// ---------------- CURRENT AND THRUST ----------------
// Average several readings to reduce electrical noise.
float readCurrentCounts(int n) {
  uint32_t sum = 0;
  for (int i = 0; i < n; i++) sum += analogRead(PIN_CURRENT);
  return float(sum) / n;
}

void updateCurrent() {
  float volts = (readCurrentCounts(50) - currentZero) * 5.0 / 4095.0;
  currentA = volts / 0.100;         // 20 A version: 100 mV per amp
}

// The HX711 only has new data about 10 times a second, so take it
// when it is ready instead of waiting for it.
void updateThrust() {
  if (countsPerGram != 0 && scale.is_ready()) {
    thrustG = (scale.read() - scale.get_offset()) / countsPerGram;
  }
}

// ---------------- IMU ----------------
void mpuWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

// The "&" means the function fills in YOUR variable, not a copy of it.
// Returns false if the IMU didn't answer.
bool readImu(ImuSample &s) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);                               // first data register
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, 14) != 14) return false;

  int16_t v[7];                                   // accel, temp, gyro
  for (int i = 0; i < 7; i++) {
    uint8_t high = Wire.read();                   // each value is 2 bytes
    uint8_t low  = Wire.read();
    v[i] = (int16_t)((high << 8) | low);          // glue them together
  }
  s.t_us = micros();
  s.ax = v[0]; s.ay = v[1]; s.az = v[2];          // v[3] is temperature
  s.gx = v[4]; s.gy = v[5]; s.gz = v[6];
  return true;
}

// Prints the six IMU values in real units, comma separated.
void printImu(const ImuSample &s) {
  Serial.print(s.ax / ACCEL_LSB_PER_G, 4);  Serial.print(',');
  Serial.print(s.ay / ACCEL_LSB_PER_G, 4);  Serial.print(',');
  Serial.print(s.az / ACCEL_LSB_PER_G, 4);  Serial.print(',');
  Serial.print(s.gx / GYRO_LSB_PER_DPS, 2); Serial.print(',');
  Serial.print(s.gy / GYRO_LSB_PER_DPS, 2); Serial.print(',');
  Serial.println(s.gz / GYRO_LSB_PER_DPS, 2);
}

// ---------------- MOTOR AND SAFETY ----------------
void writeThrottle(int percent) {
  esc.writeMicroseconds(map(percent, 0, 100, ESC_MIN_US, ESC_MAX_US));
}

void stopMotor(const char *reason) {      // stops at once, no ramp
  targetThrottle = 0;
  throttle = 0;
  armed = false;
  writeThrottle(0);
  Serial.print("# STOP: ");
  Serial.println(reason);
}

void safetyChecks() {
  if (!armed) return;
  if (fabs(currentA) > CURRENT_LIMIT_A) {
    stopMotor("over current");
  } else if (targetThrottle > 0 && millis() - lastCommandMs > COMMAND_TIMEOUT_MS) {
    stopMotor("no command for 15 s");
  }
}

// Move 1% at a time toward the target, so the motor never jumps.
void rampThrottle() {
  if (millis() - lastRampMs < RAMP_STEP_MS) return;
  lastRampMs = millis();
  if (throttle < targetThrottle) throttle++;
  else if (throttle > targetThrottle) throttle--;
  writeThrottle(throttle);
}

// ---------------- COMMANDS ----------------
// Announces a function that is written further down, so it can be used here.
void recordVibration();

bool motorStopped() {
  if (throttle == 0 && targetThrottle == 0) return true;
  Serial.println("# Stop the motor first (0 or x)");
  return false;
}

void zeroCurrent() {
  currentZero = readCurrentCounts(1000);
  Serial.print("# Current zero (volts, expect about 2.5): ");
  Serial.println(currentZero * 5.0 / 4095.0, 3);
}

void printStatus() {
  Serial.print("# armed=");           Serial.print(armed);
  Serial.print(" max=");              Serial.print(maxThrottle);
  Serial.print(" countsPerGram=");    Serial.println(countsPerGram, 3);
}

// Checks for typed commands and acts on them.
void checkSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  lastCommandMs = millis();         // any command resets the 15 s timer

  if (cmd == "x") {
    stopMotor("x");
  } else if (cmd == "arm") {
    armed = true;
    Serial.println("# ARMED");
  } else if (cmd == "log") {
    logging = true;
    logStartMs = millis();
    Serial.println("time_ms,throttle_pct,thrust_g,current_A,rpm,ax,ay,az,gx,gy,gz");
  } else if (cmd == "stoplog") {
    logging = false;
    Serial.println("# log stopped");
  } else if (cmd == "vib") {
    if (logging) Serial.println("# type stoplog first");
    else recordVibration();
  } else if (cmd == "tare") {
    if (motorStopped()) { scale.tare(20); Serial.println("# tared"); }
  } else if (cmd == "zero") {
    if (motorStopped()) zeroCurrent();
  } else if (cmd.startsWith("cal ")) {
    if (motorStopped()) { countsPerGram = cmd.substring(4).toFloat(); printStatus(); }
  } else if (cmd.startsWith("max ")) {
    if (motorStopped()) {
      maxThrottle = constrain(cmd.substring(4).toInt(), 0, 100);
      printStatus();
    }
  } else if (cmd == "status") {
    printStatus();
  } else if (isDigit(cmd[0])) {
    if (!armed) { Serial.println("# type arm first"); return; }
    targetThrottle = constrain(cmd.toInt(), 0, maxThrottle);
    Serial.print("# target throttle ");
    Serial.println(targetThrottle);
  } else {
    Serial.println("# unknown command");
  }
}

// Commands, current, safety and ramp. Also called during the vib burst,
// so "x" and the current cutoff keep working there.
void keepSafe() {
  checkSerial();
  updateCurrent();
  safetyChecks();
  rampThrottle();
}

// ---------------- VIBRATION BURST ----------------
// Record first and print afterwards, because printing is too slow
// to do between samples.
void recordVibration() {
  static bool busy = false;         // stops a second vib starting inside one
  if (busy) return;
  busy = true;
  Serial.println("# recording vibration...");

  updateRpm();
  float rpmAtStart = rpm;
  uint32_t next = micros();
  int count = 0;

  while (count < VIB_SAMPLES) {
    while ((int32_t)(micros() - next) < 0) {}   // wait for the sample time
    next += VIB_PERIOD_US;
    if (!readImu(vibData[count])) {
      Serial.println("# IMU read failed, burst cancelled");
      busy = false;
      return;
    }
    count++;
    if (count % 50 == 0) {                      // every 50 ms
      checkSerial();
      float v = (readCurrentCounts(5) - currentZero) * 5.0 / 4095.0;
      currentA = v / 0.100;
      safetyChecks();
    }
  }

  updateRpm();
  Serial.print("# vib throttle_pct="); Serial.print(throttle);
  Serial.print(" rpm_start=");         Serial.print(rpmAtStart, 0);
  Serial.print(" rpm_end=");           Serial.println(rpm, 0);
  Serial.println("time_us,ax,ay,az,gx,gy,gz");
  for (int i = 0; i < VIB_SAMPLES; i++) {
    Serial.print(vibData[i].t_us - vibData[0].t_us);
    Serial.print(',');
    printImu(vibData[i]);
    if (i % 20 == 0) keepSafe();
  }
  Serial.println("# vib done");
  busy = false;
}

// ---------------- CSV LOG ----------------
void logRow() {
  if (!logging || millis() - lastLogMs < LOG_PERIOD_MS) return;
  lastLogMs = millis();

  ImuSample s = {0, 0, 0, 0, 0, 0, 0};
  bool imuOk = readImu(s);

  Serial.print(millis() - logStartMs); Serial.print(',');
  Serial.print(throttle);              Serial.print(',');
  Serial.print(thrustG, 1);            Serial.print(',');   // prints nan if unset
  Serial.print(currentA, 2);           Serial.print(',');
  Serial.print(rpm, 0);                Serial.print(',');
  if (imuOk) printImu(s);
  else Serial.println("nan,nan,nan,nan,nan,nan");
}

// ---------------- SETUP AND LOOP ----------------
void setup() {
  // Motor first: send "stopped" before doing anything else.
  esc.attach(PIN_ESC, ESC_MIN_US, ESC_MAX_US);
  writeThrottle(0);

  Serial.begin(115200);
  Serial.setTimeout(50);
  while (!Serial && millis() < 3000) {}

  analogReadResolution(12);           // readings from 0 to 4095

  pinMode(PIN_IR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_IR), onPulse, FALLING);

  Wire.begin();
  Wire.setClock(400000);              // fast I2C, needed for 1000 Hz
  mpuWrite(0x6B, 0x00);               // wake the IMU
  mpuWrite(0x1A, 0x00);               // widest filter (about 260 Hz accel)
  mpuWrite(0x1B, 0x08);               // gyro +/-500 deg/s
  mpuWrite(0x1C, 0x10);               // accel +/-8 g
  ImuSample test;
  if (!readImu(test)) Serial.println("# WARNING: IMU not found");

  scale.begin(PIN_HX_DT, PIN_HX_SCK);
  if (scale.wait_ready_timeout(2000)) scale.tare(20);
  else Serial.println("# WARNING: HX711 not found");

  zeroCurrent();                      // motor is off, so this is 0 A
  printStatus();
  Serial.println("# ready");
}

void loop() {
  keepSafe();        // commands, current, cutoff, ramp
  updateThrust();
  updateRpm();
  logRow();
}
