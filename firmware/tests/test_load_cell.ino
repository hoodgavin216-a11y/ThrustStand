/*
  test5_loadcell_cal.ino
  HX711 + 5 kg load cell: test and calibration (Arduino UNO R4 Minima)

  Wiring: HX711 VCC -> 5V, GND -> GND, DT -> D6, SCK -> D7
  Library: "HX711 Arduino Library" by Bogdan Necula (Library Manager)
  Serial Monitor: 115200 baud, line ending = Newline

  Commands:
    t         tare (zero) with no load on the cell
    c 500     calibrate, with a known 500 g load on the cell
    r         print the raw (unscaled) reading
*/

#include <HX711.h>

const int PIN_DT  = 6;
const int PIN_SCK = 7;

const int  SAMPLES_LIVE = 5;    // readings averaged per printed line
const int  SAMPLES_CAL  = 30;   // readings averaged for tare/calibration
const float MAX_LOAD_G  = 5000.0;

HX711 scale;

float countsPerGram = 1.0;
bool  calibrated    = false;

void doTare() {
  Serial.println("Taring... don't touch the stand.");
  scale.tare(SAMPLES_CAL);
  Serial.print("Done. Zero offset = ");
  Serial.println(scale.get_offset());
}

void doCalibrate(float knownGrams) {
  if (knownGrams <= 0 || knownGrams > MAX_LOAD_G) {
    Serial.println("Enter a weight from 1 to 5000 g, e.g. c 500");
    return;
  }

  Serial.println("Measuring... don't touch the stand.");
  // get_value() = averaged raw reading minus the tare offset
  float counts = scale.get_value(SAMPLES_CAL);

  if (fabs(counts) < 1000) {
    Serial.println("Reading barely changed. Check the load, mounting and wiring.");
    return;
  }

  countsPerGram = counts / knownGrams;
  scale.set_scale(countsPerGram);
  calibrated = true;

  Serial.print(">>> CALIBRATION FACTOR (counts per gram) = ");
  Serial.println(countsPerGram, 3);
  Serial.println("Write this number down.");
}

void handleCommand(String cmd) {
  cmd.trim();                       // strip spaces and line endings
  if (cmd.length() == 0) return;

  if (cmd == "t") {
    doTare();
  } else if (cmd == "r") {
    Serial.print("Raw = ");
    Serial.println(scale.read_average(SAMPLES_LIVE));
  } else if (cmd.startsWith("c ")) {
    doCalibrate(cmd.substring(2).toFloat());
  } else {
    Serial.println("Commands: t | c <grams> | r");
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {}   // wait briefly for USB

  scale.begin(PIN_DT, PIN_SCK);

  // Stop here with a message if the HX711 never answers
  while (!scale.wait_ready_timeout(1000)) {
    Serial.println("HX711 not responding. Check VCC, GND, DT=D6, SCK=D7.");
  }

  doTare();
  Serial.println("Now add a known weight and type: c <grams>");
}

void loop() {
  if (Serial.available()) {
    handleCommand(Serial.readStringUntil('\n'));
  }

  if (!scale.wait_ready_timeout(1000)) {
    Serial.println("HX711 stopped responding.");
    return;
  }

  if (calibrated) {
    float grams = scale.get_units(SAMPLES_LIVE);
    Serial.print(grams, 1);
    Serial.print(" g   ");
    Serial.print(grams * 0.00980665, 3);
    Serial.println(" N");
  } else {
    Serial.print("uncalibrated, counts above zero: ");
    Serial.println(scale.get_value(SAMPLES_LIVE), 0);
  }
}
