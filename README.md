# ThrustStand

> Low-cost instrumented thrust and vibration test stand for small brushless motor / propeller combinations. Measures thrust, current and power draw, prop RPM, and vibration, then computes propulsive efficiency with python in google colab.

![Stand running](docs/images/hero.jpg)
<!-- Replace with a photo or short GIF of the stand with the prop spinning -->

**Highlights**

- Measures thrust (g), current (A), power (W), RPM, and vibration (IMU) simultaneously
- Total build cost: **$[114.96]**
- Arduino-based data acquisition with a Python/Colab analysis pipeline
- Calibrated against known masses; measurement uncertainty documented below

---

## Table of Contents

1. [Objective](#objective)
2. [Results](#results)
3. [System Design](#system-design)
4. [Bill of Materials](#bill-of-materials)
5. [Build and Wiring](#build-and-wiring)
6. [Calibration](#calibration)
7. [Quickstart](#quickstart)
8. [Data Analysis](#data-analysis)
9. [Safety](#safety)
10. [Limitations and Future Work](#limitations-and-future-work)
11. [Repository Structure](#repository-structure)
12. [Development Log](#development-log)
13. [License](#license)

---

## Objective

Selecting the correct motor and propeller pairing depends heavily on the specifications of the motor and the propeller, and how well they work together. This poses an issue: what to do if manufacture specs are missing, overly optimistic, or incompatible for a specific pairing? A thrust stand solves this issue by allowing the user to run precise tests on their specific pairing; however, many commercial test stands are in the range of hundreds, if not thousands of dollars. This project provides a low-cost ($114.96), open-source alternative built around an Arduino Uno R4 that simultaneously measures thrust, current, power draw, RPM, and vibration. In combination with Python analysis ran in Google Colab, it answers practical sizing questions—such as how much thrust a given motor/prop produces at a specific throttle, its true propulsive efficiency (g/W), and where mechanical vibration peaks—using personal and repeatable data.

## Results

<!-- Put this section in early: reviewers skim. Fill in after testing. -->

| Test | Motor / Prop | Max Thrust (g) | Peak Current (A) | Efficiency (g/W) |
|------|--------------|----------------|------------------|------------------|
| 1    | [2306 2400KV / 5x4.3x3 ]          | [ ]            | [ ]              | [ ]              |

![Thrust vs throttle](docs/images/thrust_vs_throttle.png)
![Thrust vs current](docs/images/thrust_vs_current.png)
![Vibration spectrum](docs/images/vibration_fft.png)

**Key findings:** [2-3 bullets: what the data shows, and how it compares to manufacturer specs or momentum theory.]

## System Design

### Block diagram

![Block diagram](hardware/wiring_block_diagram.png)

Sensors -> Arduino Uno R4 -> USB serial -> CSV log -> Python / Colab analysis

### Mechanical

- [Frame / mounting approach and materials]
- [Why the thrust axis is oriented the way it is (e.g., horizontal to limit ground effect)]
- [Load cell mounting and how thrust is transferred to it]

![CAD render](docs/images/cad.png)

### Electrical

![Schematic](docs/images/schematic.png)

| Component | Function | Arduino Pin | Notes |
|-----------|----------|-------------|-------|
| ACS712 current sensor | Motor current | A0 | In series on the +12 V line to the ESC |
| TCRT5000 IR sensor | Prop RPM | D2 | Interrupt-capable pin |
| MPU-6050 IMU | Vibration / acceleration | A4 (SDA), A5 (SCL) | I2C |
| HX711 + load cell | Thrust | D6 (DT), D7 (SCK) | |
| ESC signal | Throttle command | D9 | PWM |

**Power path:** [12 V supply -> ACS712 -> ESC -> motor; Arduino powered over USB. Note grounding and any decoupling you added.]

### Firmware

- [Sampling rate and loop structure]
- [How RPM is computed from the IR interrupts]
- [Serial output format, e.g. `timestamp_ms, throttle, thrust_g, current_A, rpm, ax, ay, az`]

## Bill of Materials

| Part | Role | Qty | Cost | Link |
|------|------|-----|------|------|
| Arduino Uno R4 | Controller | 1 | $[ ] | [ ] |
| Load cell + HX711 | Thrust | 1 | $[ ] | [ ] |
| ACS712 | Current | 1 | $[ ] | [ ] |
| MPU-6050 | Vibration | 1 | $[ ] | [ ] |
| TCRT5000 | RPM | 1 | $[ ] | [ ] |
| Brushless motor + ESC | Unit under test | 1 | $[ ] | [ ] |
| **Total** | | | **$[ ]** | |

## Build and Wiring

1. [Mechanical assembly steps, with photos]
2. [Wire each sensor, and test each with its own sketch first]
3. [Final integration]

Individual test sketches live in `firmware/tests/`:

- `test_current/` - ACS712
- `test_rpm/` - TCRT5000
- `test_imu/` - MPU-6050

<details>
<summary>Full wiring photos</summary>

![Wiring](docs/images/wiring.jpg)

</details>

## Calibration

| Sensor | Method | Result |
|--------|--------|--------|
| Load cell | Known masses at [ ] points | Scale factor [ ], linearity error [ ] |
| ACS712 | Zero-current offset, then known load | Offset [ ], sensitivity [ ] |
| IMU | Static bias measurement | Bias [ ] |
| RPM | Cross-check against [phone tachometer / strobe] | Error [ ]% |

**Measurement uncertainty:** [State overall thrust, current, and RPM uncertainty and how you estimated it.]

## Quickstart

### Prerequisites

- Arduino IDE [version] with libraries: `HX711` [version], `MPU6050` [version]
- Python [version] with `pandas`, `numpy`, `matplotlib`

### Run a test

```bash
git clone https://github.com/[user]/ThrustStand.git
cd ThrustStand
```

1. Open `firmware/thrust_stand/thrust_stand.ino` and upload to the Arduino.
2. Open the serial monitor at [baud] baud and confirm you see: `[expected sample output]`.
3. Run a throttle sweep: [exact steps / commands].
4. Save the log as `data/run_001.csv`.

## Data Analysis

Analysis runs in Google Colab: [Open the notebook](link)

1. Upload your CSV or paste its URL into the setup cell.
2. Map columns and set parameters (prop diameter, air density).
3. Run all cells to produce thrust, efficiency, and momentum-theory comparisons.

[Briefly describe the momentum-theory comparison and what ideal vs. measured efficiency tells you.]

## Safety

- Mount the stand rigidly to a heavy base or clamp it to a bench.
- Use a prop guard or shield; wear eye protection.
- Keep hands clear after arming; always disarm before touching the prop.
- Follow the ESC arming sequence: [steps].
- Current limit / fuse: [rating].
- Test in a clear area; keep loose items away from prop wash.

## Limitations and Future Work

**Known limitations**

- HX711 drift over [time]; mitigated by [re-zeroing].
- ESC switching noise coupling into the current sensor
- Prop wash affecting the load cell reading
- Vibration coupling between motor and frame

**Future work**

- [ ] [Add voltage sensing for true electrical power]
- [ ] [Thermal monitoring]
- [ ] [Automated throttle sweep]

## Repository Structure

```
ThrustStand/
├── firmware/
│   ├── thrust_stand/      # main sketch
│   └── tests/             # per-sensor test sketches
├── analysis/              # Python / Colab notebooks
├── data/                  # sample CSV logs
├── docs/images/           # photos, plots, diagrams
├── DailyLog.md            # development log
└── README.md
```

## Development Log

See [DailyLog.md](docs/DailyLog.md) for the build process, debugging notes, and design decisions.

## License

See [LICENSE](LICENSE).

## Acknowledgments

[Credit libraries, tutorials, datasheets, and anyone who helped.]
