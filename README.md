# ThrustStand

> Low-cost instrumented thrust and vibration test stand for small brushless motor / propeller combinations. Measures thrust, current and power draw, prop RPM, and vibration, then computes propulsive efficiency with python in google colab.

![Stand running](docs/running_stand.jpeg)
<!-- Replace with a photo or short GIF of the stand with the prop spinning -->

**Highlights**

- Measures thrust (g), current (A), power (W), RPM, and vibration (IMU) simultaneously
- Total build cost: **$114.96**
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
7. [Data Analysis](#data-analysis)
8. [Safety](#safety)
9. [Limitations and Future Work](#limitations-and-future-work)
10. [Repository Structure](#repository-structure)
11. [Development Log](#development-log)
12. [License](#license)

---

## Objective

Selecting the correct motor and propeller pairing depends heavily on the specifications of the motor and the propeller, and how well they work together. This poses an issue: what to do if manufacture specs are missing, overly optimistic, or incompatible for a specific pairing? A thrust stand solves this issue by allowing the user to run precise tests on their specific pairing; however, many commercial test stands are in the range of hundreds, if not thousands of dollars. This project provides a low-cost ($114.96), open-source alternative built around an Arduino Uno R4 that simultaneously measures thrust, current, power draw, RPM, and vibration. In combination with Python analysis ran in Google Colab, it answers practical sizing questions—such as how much thrust a given motor/prop produces at a specific throttle, its true propulsive efficiency (g/W), and where mechanical vibration peaks—using personal and repeatable data.

## Results

<!-- Put this section in early: reviewers skim. Fill in after testing. -->

| Test | Motor / Prop | Max Thrust (g) | Peak Current (A) | Efficiency (P_ideal / P_elec) |
|------|--------------|----------------|------------------|------------------|
| 1    | [2306 2400KV / 5x4.3x3 ]          | [120.73291]            | [3.39646 ]              | [0.12504 ]              |

![Thrust vs throttle](analysis/results/momentum/Momentum_Analysis_IMAGE.png)
![Vibration spectrum](analysis/results/vibration/0-50_FFT_IMAGE.png)

**Key findings:** 
- **Repeatable thrust curve:** Across all four runs, thrust scaled smoothly and consistently from ~0.39 N at 20% throttle to ~1.18 N (120.73 g) at 50% throttle with very low run-to-run variance.
- **Efficiency improves with load:** Overall propulsive efficiency increased from ~8.8% at 20% throttle to ~12.5% at 50% throttle, peaking at the top of the tested range.
- **Strong momentum-theory agreement:** Ideal aerodynamic power plots linearly against $T^{3/2}$ as predicted by actuator disk theory, while the gap between ~40 W electrical input and ~5 W ideal power at 50% throttle highlights combined motor, ESC, and propeller losses.

## System Design

### Block diagram

![Block diagram](hardware/wiring_block_diagram.png)

Sensors -> Arduino Uno R4 -> USB serial -> CSV log -> Python / Colab analysis

### Mechanical

- Used 3D printed support structure bolted to plywood base to provide support to motor: Plywood -> Support Structure Print -> Loadcell -> Head Plate -> Motor
- Thrust Stand is oriented vertically--the motor is parallel to the ground--in order to avoid ground effect: when a nearby surface interferes with the propeller's airflow, either restricting air intake or exhaust.
- - **Thrust transfer:** The motor mounts to the head plate, which bolts directly to the free end of the load cell; thrust pushes or pulls straight along the load cell's sensing axis into the fixed 3D-printed support structure and plywood base, producing bending strain measured by the HX711.

![CAD render](cad/print/cad.png)

### Electrical

| Component | Function | Arduino Pin | Notes |
|-----------|----------|-------------|-------|
| ACS712 current sensor | Motor current | A0 | In series on the +12 V line to the ESC |
| TCRT5000 IR sensor | Prop RPM | D2 | Interrupt-capable pin |
| MPU-6050 IMU | Vibration / acceleration | A4 (SDA), A5 (SCL) | I2C |
| HX711 + load cell | Thrust | D6 (DT), D7 (SCK) | |
| ESC signal | Throttle command | D9 | PWM |

**Power path:** [12 V supply -> ACS712 -> ESC -> motor; Arduino powered over USB. Note grounding and any decoupling you added.]

## Firmware

- **Sampling rate and loop structure:** Runs a continuous non-blocking loop using `millis()` that reads the ACS712 current sensor (`A0`), MPU-6050 IMU (`A4/A5` over I2C), and HX711 load cell (`D6/D7`) while driving the ESC PWM throttle command on `D9`.
- **RPM calculation:** Uses a hardware interrupt on `D2` triggered by the TCRT5000 reflective IR sensor to count blade passes over a fixed window (or measure time between pulses with `micros()`), converting counts to RPM based on the passes of the black mark on the motor. 
- **Serial output format:** Streams comma-separated rows over USB serial for an easy reformatting into a CSV in the format of:
  `timestamp_ms, throttle, thrust_g, current_A, rpm, ax, ay, az`

## Bill of Materials

| # | Part | Link | Price | Role |
| :---: | :--- | :--- | :---: | :--- |
| 1 | RC 2212 1000KV motor + 30A ESC + 1045 prop kit | [Amazon](https://www.amazon.com/powerday-Brushless-Controller-Multicopter-Description/dp/B01ACTJAQ8/) | $15.39 | Makes thrust |
| 2 | BTF-LIGHTING 12V 10A 120W Power Supply Adapter (ETL Listed) | [Amazon](https://www.amazon.com/BTF-LIGHTING-DC12V-Aluminum-Supply-Modules/dp/B01D8FLXJU/) | $26.34 | Bench power |
| 3 | Arduino UNO R4 Minima | [Amazon](https://www.amazon.com/dp/B0C78K4CD4?plpRedirect=mhFallback&ref=clp_hp_h_pc) | $19.99 | Controller and data logger |
| 4 | 5 kg load cell + HX711 kit | [ShillehTek](https://shillehtek.com/products/load-cell-5kg-hx711-arduino-esp32-kit) | $9.99 | Thrust sensor |
| 5 | MPU-6050 (GY-521) IMU, unsoldered | [ShillehTek](https://shillehtek.com/products/shillehtek-mpu-6050-module-gy-521-module-unsoldered-version) | $6.99 | Vibration sensor |
| 6 | TCRT5000 reflective IR module (digital + analog out) | [Amazon](https://www.amazon.com/DAOKI-TCRT5000-Infrared-Reflective-Photoelectric/dp/B00XT0PBC0/) | $5.49 | RPM sensor |
| 7 | ACS712 20 A current sensor, 2-pack | [Amazon](https://www.amazon.com/Current-Sensor-ACS712-Module-Arduino/dp/B08R5RBNFK/) | $10.64 | Current sensor |
| 8 | 830 Point Solderless Breadboard | [ShillehTek](https://shillehtek.com/products/shillehtek-830-point-breadboard-for-arduino-raspberry-pi-esp32-and-other-microcontrollers) | $6.99 | Wiring |
| 9 | 120pcs 20cm Jumper wires | [ShillehTek](https://shillehtek.com/products/shillehtek-120pcs-multicolored-dupont-wire) | $6.25 | Wiring |
| 10 | 2 Pcs 8060 8"×6" Propeller, Gray Nylon, CCW | [Amazon](https://www.amazon.com/FOCMKEAS-Propeller-Control-Quadcopter-Propellers/dp/B0F7LHPY6J/) | $6.89 | Thrust |
| 11 | 461Pcs M3 Socket Head Cap Screws Metric Assortment | [Amazon](https://www.amazon.com/461Pcs-Socket-Head-Screws-Metric/dp/B0FGJ9FRGQ/) | $0.00 | Mounting hardware (on hand) |
| | **Subtotal** | | **$114.96** | |


## Build and Wiring

1. **Mechanical assembly:** Bolt the 3D-printed support structure to the plywood base, mount the 5 kg load cell horizontally as a cantilever, and attach the head plate and RC 2212 1000KV motor using M3 socket head cap screws. Place a single piece of reflective/dark tape on the motor bell for the RPM sensor, and mount the MPU-6050 firmly near the motor mount to capture vibration along with the RPM sensor parallel to the ground 1-3 mm away from the rotating side of the motor.
2. **Wire and test each sensor individually:** Connect one sensor at a time on the breadboard and verify it using its matching sketch in `firmware/tests/` before moving to full integration:
   - **ACS712 (20 A):** `VCC` → `5V`, `GND` → `GND`, `OUT` → `A0` (wired in series on the `+12V` line to the ESC) — test with `test_current/`
   - **TCRT5000 (IR RPM):** `VCC` → `5V`, `GND` → `GND`, `D0` → `D2` — test with `test_rpm.ino`
   - **MPU-6050 (IMU):** `VCC` → `3.3V`, `GND` → `GND`, `SDA` → `A4`, `SCL` → `A5` (I2C address `0x68`) — test with `test_imu.ino`
   - **HX711 + Load Cell:** `VCC` → `5V`, `GND` → `GND`, `DT` → `D6`, `SCK` → `D7` — test with `test_load_cell.ino`
3. **Final integration:** Connect the ESC signal wire to `D9` and ESC ground to Arduino `GND` (**leave the ESC red +5V BEC wire disconnected** since the Arduino is powered over USB). Confirm all grounds are shared, then upload `firmware/operating_script.ino` and open the Serial Monitor at **115200 baud** (`Newline` line ending, timestamps off).

Individual test sketches live in `firmware/tests/`:

- `test_current/` - ACS712
- `test_rpm/` - TCRT5000
- `test_imu/` - MPU-6050
- `test_load_cell` - Load_Cell + HX711

## Calibration

Before logging test runs, each sensor is calibrated using the constants and serial commands in `firmware/operating_script.ino`:

| Sensor | Parameter / Constant | Value | Method |
| :--- | :--- | :--- | :--- |
| **HX711 + Load Cell** | `countsPerGram` | `-360.602` | Automatically tared in `setup()` (`scale.tare(20)`) and re-zeroed via the `tare` command (motor stopped). Set counts-per-gram with `cal <value>` against a known reference mass. |
| **ACS712 (20 A)** | `currentZero` / Sensitivity | Auto-measured (`~2.5 V` / `2048` default) / `0.100` V/A | Measured automatically in `setup()` by averaging 1,000 samples at 0 A (12-bit ADC, `0–4095`), and re-zeroed via the `zero` command when the motor is stopped. Uses `100 mV/A` sensitivity for the 20 A sensor. |
| **TCRT5000 (IR RPM)** | `PULSES_PER_REV` / Debounce | `1` / `1500` µs | Counts 1 piece of reflective/dark tape per revolution on the motor bell using a falling-edge interrupt on `D2`, ignoring edge flicker shorter than `1500` µs. |
| **MPU-6050 (IMU)** | Range & scaling (`0x68`) | Accel `±8 g` (`4096.0` LSB/g), Gyro `±500 °/s` (`65.5` LSB/°/s) | Configured with the widest digital filter (`0x1A = 0x00`, ~260 Hz accel) and sampled at `1000 Hz` (`VIB_SAMPLES = 1000`, `VIB_PERIOD_US = 1000`) during `vib` bursts. |

*Measurement uncertainty:* Uncertainty estimates are based on sensor resolution, averaging/sampling settings, and datasheet/environmental error sources:
- **Thrust (HX711 + 5 kg load cell):** Resolution is 0.003 g/count (`1 / 360.602`), logged to `0.1 g`, with practical uncertainty dominated by thermal drift, hysteresis, and vibration/prop-wash coupling (verify by hanging a known mass repeatedly and taking the standard deviation).
- **Current (ACS712 20 A):** At 12-bit ADC resolution (`5.0 V / 4095`) and `100 mV/A` sensitivity, the single-step resolution is **~0.012 A** (`12.2 mA`). Readings average 50 samples (`0.01 A` display), with practical uncertainty dominated by ESC switching noise and zero-drift (~`2±0.56 A`).
- **RPM (TCRT5000 IR):** Using `PULSES_PER_REV = 1` over a **≥200 ms** window with a `1500 µs` debounce filter, microsecond timing resolution is well under 1% at typical speeds; dominant error comes from tape-edge jitter and missed/double-triggered pulses under vibration (caps cleanly below ~40,000 RPM).
- **Vibration (MPU-6050):** Accel resolution is `1 / 4096.0 g` (`±0.00024 g/LSB`) at `±8 g` range, and gyro resolution is `1 / 65.5 °/s` (`±0.015 °/s/LSB`). During `vib` bursts (`1000 Hz` sample rate, `1 s` window), the FFT frequency resolution is **1 Hz** with a Nyquist limit of **500 Hz** (hardware LPF set to ~260 Hz accel bandwidth).

### Prerequisites

- **Arduino IDE** 2.x with the **HX711** library (by Bogdan Necula) installed
- **Python 3.x** (or Google Colab) with `pandas`, `numpy`, and `matplotlib`

### Run a test

```bash
git clone https://github.com/hoodgavin216-a11y/ThrustStand.git
cd ThrustStand
```

1. Open `firmware/operating_script.ino` and upload it to the Arduino Uno R4 Minima.
2. Open the Serial Monitor at **115200 baud** (`Newline` line ending, timestamps **OFF**) and confirm you see: 
   ``# Current zero` (volts, expect about 2.5): 2.500``
   ``# armed=0 max=60 countsPerGram=-360.602``
   ``# ready``
3. Run a throttle sweep: send `zero`, then `tare`, wait for message `tared`, plug in bench power, wait for esc beeps, send `arm`, and then send some number 1 through 100 as many times as needed (motor power is capped at 60 by default, adjust by `max= ` followed by some number). If another number is not sent within 15 seconds the motor will automatically shut of and de-arm. Send `x` to stop the motor. At any point, send `log` to begin logging data in the serial monitor, and send `stoplog` to end logging. 
4. Save the log as `data/run_001.csv` in a csv or plain text file. 

## Data Analysis

Analysis runs in Google Colab: [Open the notebook](https://colab.research.google.com/)

1. Upload your CSV or paste its URL into the setup cell.
2. Map columns and set parameters (prop diameter, air density).
3. Run all cells to produce thrust, efficiency, and momentum-theory comparisons.

The notebook compares measured electrical input power ($P_{\text{elec}} = V \cdot I$) against the **ideal aerodynamic power** predicted by actuator disk momentum theory:

$$P_{\text{ideal}} = \frac{T^{3/2}}{\sqrt{2 \rho A}}$$

where $T$ is thrust (N), $\rho$ is air density (kg/m³), and $A$ is the propeller disk area (m²). Plotting $P_{\text{ideal}}$ against $T^{3/2}$ checks whether the stand's thrust readings follow the expected $T^{3/2}$ scaling law, while the ratio $\eta = P_{\text{ideal}} / P_{\text{elec}}$ (**ideal vs. measured efficiency**) quantifies how much electrical power is actually converted into useful hover thrust versus lost to propeller drag/tip vortices, motor copper and iron losses, and ESC switching inefficiency.

## Safety

- Mount the stand rigidly to a heavy base or clamp it to a bench.
- Use a prop guard or shield; wear eye protection.
- Keep hands clear after arming; always disarm before touching the prop.
- Follow the ESC arming sequence: Plug in power supply, wait for ESC beeps/confirmation, and send `arm` to the Arduino through the serial terminal.
- Current limit / fuse: 10 amps.
- Test in a clear area; keep loose items away from prop wash.

## Limitations and Future Work

**Known limitations**

- HX711 drift over time; mitigated by re-zeroing.
- ESC switching noise coupling into the current sensor
- Prop wash affecting the load cell reading
- Vibration coupling between motor and frame

**Future work**

- [ ] [Add voltage sensing for true electrical power]
- [ ] [Revise momentum theory script to include non-uniform inflow, viscous losses, and slipstream contraction]
- [ ] [Thermal monitoring]
- [ ] [Automated throttle sweep]
- [ ] [Upgrade HX711 to CS1237 for faster readings (0.78 ms instead of 12.5 ms)]

## Repository Structure

```
ThrustStand/
├── analysis/
│   ├── results/                # analysis outputs, plots, and summaries
│   ├── scripts/                # Python / Colab notebooks
│   └── OverviewAnalysis
├── cad/
│   ├── print/                  # printable STL/3MF files
│   ├── source/                 # source CAD files
│   └── .OverviewCad
├── data/
│   ├── full_stand_test/        # full test run CSV logs
│   ├── setup/                  # setup and calibration data
│   ├── vibration_test/         # vibration test logs
│   └── read
├── docs/
│   ├── DailyLog.md             # development log
│   └── OverviewDocs
├── firmware/
│   ├── tests/                  # per-sensor test sketches
│   ├── OverviewFirmware
│   └── operating_script.ino    # main acquisition & control sketch
├── hardware/
│   ├── parts_list.md           # bill of materials
│   ├── read
│   └── wiring_block_diagram.png
├── LICENSE
└── README.md
```

## Development Log

See [DailyLog.md](docs/DailyLog.md) for the build process, debugging notes, and design decisions.

## License

See [LICENSE](LICENSE).

## Acknowledgments

Thank you to:
- Ms. Segasser
- Mrs. Marx
- Ms. Artzer
- Indently on Youtube
