/*
  TEST 3: MPU-6050 (GY-521) IMU
  Board: Arduino UNO R4 Minima
  Wiring: VCC -> 3.3V, GND -> GND, SDA -> A4, SCL -> A5

  This sketch talks to the sensor directly over I2C, so no extra
  library is needed.

  What it does:
    - Checks that the sensor answers at address 0x68.
    - Prints acceleration (in g) and rotation rate (in degrees/second)
      every 100 ms.

  What to expect with the sensor lying flat and still:
    ax, ay close to 0.00   az close to 1.00 (gravity)
    gx, gy, gz close to 0 (small offsets of a degree or two are normal)
  Tilt the sensor and watch the numbers change.

  Open the Serial Monitor at 115200 baud.
*/

#include <Wire.h>

const uint8_t MPU_ADDR = 0x68;   // GY-521 default (AD0 pin low)

// Register addresses (from the MPU-6050 datasheet)
const uint8_t REG_PWR_MGMT_1 = 0x6B;
const uint8_t REG_WHO_AM_I   = 0x75;
const uint8_t REG_ACCEL_XOUT = 0x3B;

// Default ranges: +/-2 g and +/-250 deg/s
const float ACCEL_LSB_PER_G   = 16384.0;
const float GYRO_LSB_PER_DEGS = 131.0;

void writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

uint8_t readRegister(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)1);
  return Wire.read();
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) { }

  Wire.begin();
  Wire.setClock(400000);   // fast I2C

  // Is anything answering at 0x68?
  Wire.beginTransmission(MPU_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println("ERROR: no device found at 0x68. Check SDA/SCL/power wiring.");
    while (true) { }       // stop here
  }

  uint8_t whoAmI = readRegister(REG_WHO_AM_I);
  Serial.print("WHO_AM_I register: 0x");
  Serial.println(whoAmI, HEX);   // expect 0x68

  // The chip starts asleep; write 0 to wake it up
  writeRegister(REG_PWR_MGMT_1, 0);
  delay(100);

  Serial.println("MPU-6050 awake. Reading data...");
}

void loop() {
  // Read 14 bytes in one go: accel X,Y,Z, temperature, gyro X,Y,Z
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_ACCEL_XOUT);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)14);

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  int16_t tempRaw = (Wire.read() << 8) | Wire.read();
  int16_t gx = (Wire.read() << 8) | Wire.read();
  int16_t gy = (Wire.read() << 8) | Wire.read();
  int16_t gz = (Wire.read() << 8) | Wire.read();

  Serial.print("Accel (g): ");
  Serial.print(ax / ACCEL_LSB_PER_G, 2); Serial.print("  ");
  Serial.print(ay / ACCEL_LSB_PER_G, 2); Serial.print("  ");
  Serial.print(az / ACCEL_LSB_PER_G, 2);

  Serial.print("   Gyro (deg/s): ");
  Serial.print(gx / GYRO_LSB_PER_DEGS, 1); Serial.print("  ");
  Serial.print(gy / GYRO_LSB_PER_DEGS, 1); Serial.print("  ");
  Serial.print(gz / GYRO_LSB_PER_DEGS, 1);

  Serial.print("   Temp (C): ");
  Serial.println(tempRaw / 340.0 + 36.53, 1);

  delay(100);
}
