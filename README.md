# 2D CNC Robotic Plotter

A low-cost 2D CNC plotter built using recycled CD/DVD drive stepper motors and an Arduino Mega. The machine accepts G-code input and plots vector drawings on paper with a pen mounted on a servo-controlled Z-axis.

---

## Demo

> The plotter drawing a test image at ~4×4 cm print area.

*(Add your photos/video here)*

---

## How It Works

The system has three axes:
- **X and Y** — Stepper motors salvaged from CD/DVD drives, driven by A4988 motor driver modules
- **Z (pen up/down)** — A servo motor that raises and lowers the pen

A drawing is prepared in **Inkscape**, which exports it as G-code. That G-code is then streamed to the Arduino over serial using a **Processing** sketch. The Arduino parses each G-code command and moves the motors accordingly using Bresenham's line algorithm.

---

## Hardware

| Component            | Details                                      |
|----------------------|----------------------------------------------|
| Microcontroller      | Arduino Mega 2560 (ATmega2560)               |
| Motor driver         | A4988 Stepper Motor Driver (×2)              |
| Stepper motors       | Salvaged from CD/DVD drives (×2, for X and Y)|
| Servo motor          | Standard hobby servo (for Z-axis / pen)      |
| Power supply         | 12V, 3A regulated supply                     |
| Frame                | CD drive metallic covers, welded together    |
| Pen mount            | HDF (High-Density Fibre board) + spring mechanism |
| Paper base           | Metallic sheet with magnets to hold paper    |

**Print area:** ~4×4 cm (limited by the CD drive rail travel)

---

## Software & Tools

| Tool           | Version | Purpose                                  |
|----------------|---------|------------------------------------------|
| Arduino IDE    | Latest  | Upload firmware to the Arduino           |
| Inkscape       | 0.48.5  | Convert images/SVGs to G-code            |
| Processing     | 3.0.2   | Stream G-code to the plotter over serial |

### Arduino Libraries Required
- `Servo.h` — built into Arduino IDE
- `A4988.h` — install via Arduino Library Manager

---

## Repository Structure

```
2d-cnc-plotter/
│
├── arduino/
│   └── cnc_plotter.ino       # Arduino firmware (G-code parser + motor control)
│
├── processing/
│   └── gcode_sender/
│       └── gcode_sender.pde  # Processing sketch to stream G-code over serial
│
├── docs/
│   └── (add circuit diagrams, block diagrams, photos here)
│
└── README.md
```

---

## Setup & Usage

### Step 1 — Build the Hardware
1. Disassemble two CD/DVD drives and extract the stepper motors along with their rails.
2. Weld the CD drive covers together perpendicularly to form the X-Y frame.
3. Mount the X and Y stepper motor assemblies onto the frame.
4. Attach the pen mount (HDF block + servo) to the X-axis carriage as the Z-axis.
5. Attach a metallic base to the Y-axis for the paper (use magnets to hold it in place).

### Step 2 — Wire the Electronics
1. Mount the A4988 motor driver modules onto the Arduino Mega.
2. Connect the X-axis stepper motor to the first A4988 driver.
3. Connect the Y-axis stepper motor to the second A4988 driver.
4. Connect the servo motor to PWM pin 22.
5. Connect the 12V external power supply.

> See `docs/` for the full circuit diagram.

### Step 3 — Upload the Firmware
1. Open `arduino/cnc_plotter.ino` in Arduino IDE.
2. Select board: **Arduino Mega 2560** and the correct COM port.
3. Click **Upload**.

### Step 4 — Generate G-code with Inkscape
1. Open or create your design in Inkscape (0.48.5).
2. Install the **Gcodetools** extension for Inkscape.
3. Go to **Extensions → Gcodetools → Path to G-code** to generate a `.gcode` file.

### Step 5 — Stream G-code with Processing
1. Open `processing/gcode_sender/gcode_sender.pde` in Processing 3.
2. Run the sketch.
3. Press **`p`** to select your Arduino's serial port.
4. Press **`g`** to load your `.gcode` file and start plotting.

---

## Calibration

To calibrate steps per mm:
1. Uncomment `verbose = true` in the Arduino sketch.
2. Send a command to move 100 steps.
3. Measure the actual distance traveled.
4. Update `StepsPerMillimeterX` and `StepsPerMillimeterY` accordingly.

Default values (tuned for CD drive steppers):
```cpp
float StepsPerMillimeterX = 12.50;
float StepsPerMillimeterY = 18.00;
```

---

## Limitations

- Print area is limited to approximately **4×4 cm** due to the short rail length of CD drive stepper motors.
- Uses an **open-loop** control system — no position feedback, so steps can slip under heavy load.
- Drawing speed is relatively slow compared to commercial plotters.

---

## Future Work

- **PCB Milling** — modify the Z-axis to hold a rotary tool for etching PCB boards.
- **Larger build area** — use longer linear rails and NEMA 17 stepper motors.
- **Closed-loop control** — add encoders for position feedback.

---

## References

1. Ramachandran, V. — *Evaluation of Performance Criteria of CNC Machine Tool Drive System*, IEEE Trans. Industrial Electronics, Vol. 45, No. 3, 1998.
2. Jeon, J.W. & Ha, Y.Y. — *A Generalized Approach for Acceleration and Deceleration of Industrial Robots and CNC Machine Tools*, IEEE Trans. Industrial Electronics, Vol. 47, No. 1, 2000.
3. Shivakumar, M. et al. — *Robotic 2D Plotter*, IJEIT, Vol. 3, Issue 10, 2014.
4. Pabolu, V.K. et al. — *Design and Implementation of a Three Dimensional CNC Machine*, IJCSE, Vol. 02, No. 08, 2010.
5. Durfee, W. — *Arduino Microcontroller Guide*, University of Minnesota.
6. [Mini CNC Plotter — Instructables](http://www.instructables.com/id/Mini-CNC-Plotter-Arduino-Based/)

---

## License

This project was developed as an undergraduate final year project at TKM College of Engineering, Kerala (2016–17). Feel free to use, modify, and build upon it.
