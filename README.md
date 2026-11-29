# Smart Trash Bin (Automated Waste Segregator & Alcohol Dispenser)

An Arduino-based automated smart trash bin that classifies incoming waste using inductive proximity, infrared (IR), and soil moisture sensors, rotates a multi-compartment chute via stepper motor and servo gate, displays status on a 16×2 I2C LCD, and includes a touchless ultrasonic alcohol hand-sanitizer dispenser.

---

## Repository Structure

| File | Description |
| :--- | :--- |
| [`fixed_smart_bin/fixed_smart_bin.ino`](fixed_smart_bin/fixed_smart_bin.ino) | Primary 3-way waste sorting sketch (**Recyclable/Metal**, **Biodegradable**, **Non-Biodegradable**) with buzzer tones and ultrasonic alcohol spray |
| [`CLient.ino`](CLient.ino) | Alternative/earlier 2-way sorting sketch (**Biodegradable** vs. **Non-Biodegradable**) with ultrasonic alcohol spray (Arduino Mega pin mapping) |
| [`smart_bin_alcohol_spray_step_by_step_guide.pdf`](smart_bin_alcohol_spray_step_by_step_guide.pdf) | Step-by-step hardware assembly, external 5V pump wiring, sensor calibration, and troubleshooting guide |
| `docs/images/` | Prototype photos (`full-assembly.jpg`, `prototype-1.jpg`, `prototype-2.jpg`) and `wiring-diagram.png` |
| `docs/videos/` | Hardware demonstration recordings (`demo-1.mp4` – `demo-4.mp4`) |

---

## Wiring Diagram, Prototype Photos & Demo Videos

### Prototype Photos
| Full-Assembly Rig | 3-Compartment Bin Assembly | Bench Prototype Setup |
| :---: | :---: | :---: |
| ![Smart Trashbin Full-Assembly Rig](docs/images/full-assembly.jpg) | ![Smart Trashbin 3-Compartment Prototype](docs/images/prototype-1.jpg) | ![Smart Trashbin Bench Prototype](docs/images/prototype-2.jpg) |

### Reference Wiring Diagram
![Reference Wiring Diagram](docs/images/wiring-diagram.png)

### Demo Videos
| Recording | File | Size |
| :--- | :--- | :--- |
| Prototype Demo 1 | [`docs/videos/demo-1.mp4`](docs/videos/demo-1.mp4) | 1.36 MB |
| Prototype Demo 2 | [`docs/videos/demo-2.mp4`](docs/videos/demo-2.mp4) | 0.68 MB |
| Prototype Demo 3 | [`docs/videos/demo-3.mp4`](docs/videos/demo-3.mp4) | 2.36 MB |
| Prototype Demo 4 | [`docs/videos/demo-4.mp4`](docs/videos/demo-4.mp4) | 1.85 MB |

---

## Waste Classification & Features

### 1. Primary 3-Way Segregation ([`fixed_smart_bin/fixed_smart_bin.ino`](fixed_smart_bin/fixed_smart_bin.ino))
1. **Recyclable / Metal (`PROXI_PIN == LOW`):**
   - An inductive proximity sensor detects metallic items.
   - Sounds a triple metal-detection beep, displays `Detected: RECYCLABLE`, rotates the stepper `240°` CW (`CheapStepper`), opens and closes the servo trapdoor (`180°` → `70°`), and rotates `240°` CCW back to home.
2. **Biodegradable (`IR_PIN == LOW` and moisture `> 35%`):**
   - When the IR obstacle sensor detects trash, the soil moisture sensor samples 5 analog readings (`485–1023` mapped to `100–0%`).
   - If moisture exceeds `35%`, the LCD shows `Detected: BIO`, the stepper rotates `120°` CW, cycles the servo gate, and returns `120°` CCW.
3. **Non-Biodegradable (`IR_PIN == LOW` and moisture `<= 35%`):**
   - Dry waste keeps the chute at the home (`0°`) compartment, displays `Detected: NON BIO`, and cycles the servo gate to drop the waste.
4. **Touchless Alcohol Spray Dispenser:**
   - An ultrasonic sensor (`HC-SR04`) continuously checks for a hand within `≤ 10 cm`.
   - When triggered (with a `2500 ms` cooldown), the LCD shows `ALCOHOL DISPENSING...`, the buzzer beeps, and an active-low relay activates the 5V pump for `700 ms`.

### 2. Alternative 2-Way Sketch ([`CLient.ino`](CLient.ino))
- Uses an Arduino Mega-style pinout (`TRIG 22`, `ECHO 23`, `RELAY 25` active-high for `900 ms` spray).
- On IR detection (`IR_SENSOR == LOW`), compares raw `analogRead(A0)` against `wetThreshold = 700` (`< 700` → `BIODEGRADABLE` bin `0`, otherwise `NON-BIODEGRAD` bin `1`), opens the servo gate (`90°`), steps `682` steps (`2048` steps/rev) using `<Stepper.h>`, and closes the gate (`10°`).

---

## Hardware Components

- **Microcontroller:** Arduino Mega 2560 / Arduino Uno (pin mapping differs between `CLient.ino` and `fixed_smart_bin.ino`)
- **Display:** 16×2 Character LCD with I2C backpack (`0x27`)
- **Actuators:**
  - 28BYJ-48 5V Stepper Motor + ULN2003 Driver Board
  - Micro/Standard Servo Motor (sorting gate / flap)
  - Mini 5V Submersible Water/Alcohol Pump + Silicone Tube
  - 1-Channel 5V Relay Module
- **Sensors:**
  - Ultrasonic Distance Sensor (HC-SR04) for touchless hand detection
  - Infrared (IR) Obstacle Sensor for trash drop detection
  - Soil Moisture Sensor (analog output) for wet/dry classification
  - Inductive Proximity Sensor (e.g., `LJ12A3-4-Z/BX NPN`, used in `fixed_smart_bin.ino` for metal detection)
- **Audio & Power:** Active Buzzer, Breadboard, Jumper Wires, External 5V power supply for the pump/motors (common ground with Arduino)

---

## Pinout & Wiring

### Primary Sketch (`fixed_smart_bin/fixed_smart_bin.ino`)

| Component | Pin / Signal | Arduino Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Ultrasonic Sensor** | `TRIG` / `ECHO` | `D2` / `D3` | Hand detection (`≤ 10 cm`) |
| **Relay Module (Pump)** | `IN` | `D4` | Active-LOW (`LOW` = ON, `HIGH` = OFF) |
| **IR Trash Sensor** | `OUT` | `D5` | Active `LOW` on object detection |
| **Inductive Proximity Sensor** | `OUT` | `D6` | `INPUT_PULLUP`, active `LOW` for metal |
| **Gate Servo** | `PWM` | `D7` | `70°` closed, `180°` open |
| **Stepper Driver (ULN2003)** | `IN1, IN2, IN3, IN4` | `D8, D9, D10, D11` | `CheapStepper(8, 9, 10, 11)` at 15 RPM |
| **Active Buzzer** | `+` | `D12` | Active-HIGH audio alerts |
| **Soil Moisture Sensor** | `AO` | `A0` | Mapped `485–1023` → `100–0%` |
| **16×2 I2C LCD** | `SDA` / `SCL` | `A4` / `A5` (Uno) or `20` / `21` (Mega) | I2C address `0x27` |

### Alternative Sketch (`CLient.ino` — Arduino Mega)

| Component | Arduino Mega Pin | Notes |
| :--- | :--- | :--- |
| **Ultrasonic `TRIG` / `ECHO`** | `D22` / `D23` | Hand detection (`≤ 10 cm`) |
| **Relay Module (`RELAY`)** | `D25` | Active-HIGH (`HIGH` = ON for `900 ms`) |
| **Gate Servo (`SERVO_PIN`)** | `D6` | `10°` closed, `90°` open |
| **IR Sensor (`IR_SENSOR`)** | `D7` | Active `LOW` |
| **Stepper (`IN1, IN2, IN3, IN4`)** | `D8, D9, D10, D11` | `Stepper(2048, 8, 10, 9, 11)` |
| **Soil Moisture (`MOISTURE`)** | `A0` | `wetThreshold = 700` |
| **16×2 I2C LCD** | `D20` (SDA) / `D21` (SCL) | I2C address `0x27` |

> **Important Power Note:** Do **not** power the 5V submersible pump directly from the Arduino `5V` pin. Use an external 5V USB power source or battery pack wired through the relay `COM`/`NO` terminals, and tie the external negative lead to Arduino `GND` (common ground).

---

## Required Libraries

- **Wire** (built-in)
- **LiquidCrystal_I2C**
- **Servo** (built-in)
- **CheapStepper** (for `fixed_smart_bin/fixed_smart_bin.ino`)
- **Stepper** (built-in, for `CLient.ino`)

---

## Setup & Usage

1. Read [`smart_bin_alcohol_spray_step_by_step_guide.pdf`](smart_bin_alcohol_spray_step_by_step_guide.pdf) for staged assembly instructions (alcohol spray → I2C LCD → soil moisture calibration → inductive proximity integration).
2. Wire the components according to the pin table for the sketch you plan to upload.
3. Install the required libraries in Arduino IDE and verify your I2C LCD address (`0x27` by default; try `0x3F` if blank).
4. Calibrate your soil moisture threshold (`fsoil > 35` in `fixed_smart_bin.ino` or `wetThreshold = 700` in `CLient.ino`) using Serial Monitor at `9600` baud.
5. Upload the sketch, power the pump via its dedicated external 5V supply, and test both the hand-sanitizer spray and waste classification chutes.
