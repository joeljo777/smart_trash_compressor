# 📐 Detailed Circuit Diagram — Smart Dustbin Compressor

> Use this document as a prompt/reference to draw or generate the complete circuit diagram in any schematic tool (Fritzing, EasyEDA, KiCad, Tinkercad, etc.)

![Smart Dustbin Compressor — Complete Circuit Diagram](ckt.png)

---

## 🔧 Bill of Materials (BOM)

| # | Component | Specification | Qty |
|---|---|---|---|
| 1 | ESP32 DevKit V1 (30-pin) | Espressif ESP-WROOM-32, 3.3V logic, Micro-USB powered | 1 |
| 2 | HC-SR04 Ultrasonic Sensor | 5V, 4-pin (VCC, Trig, Echo, GND), 2cm–400cm range | 1 |
| 3 | L298N Dual H-Bridge Motor Driver Module | 5V–35V motor supply, 2A per channel, onboard 5V regulator | 1 |
| 4 | Johnson 775 DC Motor | 12V, high torque, 2-wire (M+ / M−) | 1 |
| 5 | Lead Screw Assembly | T8 threaded rod (35cm), coupling, lead screw nut on compressor plate | 1 |
| 6 | 12V DC Power Supply | 12V, minimum 3A (to handle motor stall current) | 1 |
| 7 | Resistor — 1 kΩ (¼W) | For Echo voltage divider (upper leg) | 1 |
| 8 | Resistor — 2 kΩ (¼W) | For Echo voltage divider (lower leg to GND) | 1 |
| 9 | Breadboard + Jumper Wires | Male-to-Male, Male-to-Female | As needed |

---

## 📌 Component Pin Descriptions (Per Datasheet)

### A. ESP32 DevKit V1 (30-Pin) — Pins Used

| Physical Pin | GPIO Label | Direction | Connected To | Notes |
|---|---|---|---|---|
| `VIN` | — | Power IN/OUT | HC-SR04 VCC, L298N 5V out (optional) | Accepts 5V input; can power board if USB is disconnected |
| `GND` (any) | — | Ground | Common GND bus (HC-SR04 GND, L298N GND, Power Supply −) | **All grounds MUST be tied together** |
| `D5` | **GPIO 5** | OUTPUT | HC-SR04 Trig pin | 3.3V output, sufficient to trigger HC-SR04 (>2V HIGH threshold) |
| `D18` | **GPIO 18** | INPUT | Echo voltage divider junction | Receives 3.3V-scaled echo pulse |
| `D19` | **GPIO 19** | OUTPUT | L298N IN1 | Motor direction control: HIGH = forward (CW / compress down) |
| `D21` | **GPIO 21** | OUTPUT | L298N IN2 | Motor direction control: HIGH = reverse (CCW / retract up) |
| `D27` | **GPIO 27** | OUTPUT (PWM) | L298N ENA | PWM speed control signal; 0–3.3V maps to 0–100% duty cycle |
| `D23` | **GPIO 23** | INPUT_PULLUP | Top limit switch (optional) | Internal 45kΩ pull-up; reads LOW when switch closes to GND |
| `D4` | **GPIO 4** | INPUT_PULLUP | Bottom limit switch (optional) | Internal 45kΩ pull-up; reads LOW when switch closes to GND |
| `D2` | **GPIO 2** | OUTPUT | Onboard blue LED (built-in) | Status indicator; HIGH = LED ON |

> **ESP32 GPIO Notes:**
> - GPIO 5, 18, 19, 21, 27, 23, 4 are all safe general-purpose pins with no boot-strapping conflicts at these logic levels.
> - GPIO 2 is connected to the onboard LED on most DevKit V1 boards.
> - All GPIO pins output **3.3V logic** (HIGH = 3.3V, LOW = 0V).
> - Maximum source current per GPIO: **40 mA** (12 mA recommended).

---

### B. HC-SR04 Ultrasonic Sensor — 4 Pins

| Pin # | Label | Direction | Connected To | Electrical Detail |
|---|---|---|---|---|
| 1 | **VCC** | Power | ESP32 `VIN` (5V rail) | Operating voltage: **5V DC** (do NOT connect to 3.3V) |
| 2 | **Trig** | Input | ESP32 **GPIO 5** (direct wire) | Trigger pulse input. Requires a **10µs HIGH pulse** to initiate measurement. Input HIGH threshold ≥ 2V, so 3.3V from ESP32 is valid. |
| 3 | **Echo** | Output | ESP32 **GPIO 18** (via voltage divider) | Outputs a HIGH pulse (duration proportional to distance). **Output is 5V logic** — must be stepped down to 3.3V for ESP32. |
| 4 | **GND** | Ground | Common GND bus | Ground reference |

#### Echo Pin Voltage Divider Detail:
```
HC-SR04 Echo (Pin 3, 5V output)
        │
       [R1 = 1 kΩ]
        │
        ├──────────────────► ESP32 GPIO 18 (input, reads ~3.3V)
        │
       [R2 = 2 kΩ]
        │
       GND

    Vout = 5V × (R2 / (R1 + R2))
         = 5V × (2000 / 3000)
         = 3.33V  ✅ Safe for ESP32
```

> **Why this is necessary:** The ESP32's GPIO absolute maximum rating is **3.6V**. Feeding 5V directly from the Echo pin risks damaging the input buffer. The 1kΩ/2kΩ divider scales 5V → 3.33V.

---

### C. L298N Dual H-Bridge Motor Driver Module — Pin-by-Pin

The L298N module has **3 groups of connections**: Power screw terminals, Motor output screw terminals, and Logic input header pins.

#### Power Screw Terminals (3-pin terminal block):

| Terminal | Label | Connected To | Electrical Detail |
|---|---|---|---|
| Left | **+12V** (Motor Supply) | +12V DC Power Supply positive terminal | Accepts **5V to 35V**. This powers the motor through the H-bridge. Connect your 12V adapter here. |
| Center | **GND** | Common GND bus (Power Supply −, ESP32 GND) | **Critical: This ground MUST be shared** with the ESP32 and sensor ground. Failure to do so will cause erratic behavior. |
| Right | **+5V** (Regulator Output / Input) | ESP32 `VIN` pin (optional) | If the **12V jumper cap is installed** (factory default), the onboard 7805 regulator outputs 5V here — can power the ESP32. If jumper is removed, you must supply external 5V here to power the L298N's logic. |

> **12V Jumper Cap:**  
> - **Installed (default):** The module's onboard voltage regulator derives 5V from the 12V input. The +5V terminal becomes an OUTPUT. You can use it to power the ESP32 via VIN.  
> - **Removed:** The regulator is bypassed. You must supply 5V externally to the +5V terminal to power the L298N logic IC.  
> - For motor supply voltages > 12V, **remove the jumper** to protect the onboard regulator.

#### Motor Output Screw Terminals:

| Terminal | Label | Connected To | Detail |
|---|---|---|---|
| **OUT1** | Motor A Output + | Johnson Motor **Terminal 1** (e.g., Red wire) | H-bridge output channel A, pin 1 |
| **OUT2** | Motor A Output − | Johnson Motor **Terminal 2** (e.g., Black wire) | H-bridge output channel A, pin 2 |
| OUT3 | Motor B Output + | *(Not used)* | Second motor channel — unused in this project |
| OUT4 | Motor B Output − | *(Not used)* | Second motor channel — unused in this project |

> **Motor direction is determined by polarity on OUT1/OUT2.** If the motor rotates in the wrong direction (compresses upward instead of downward), simply **swap the OUT1 and OUT2 wires** at the motor terminals.

#### Logic Input Header Pins (6-pin row):

| Pin | Label | Connected To | Electrical Detail |
|---|---|---|---|
| 1 | **ENA** | ESP32 **GPIO 27** | **Enable + Speed control for Motor A (OUT1/OUT2).** When HIGH (or PWM), Motor A is enabled. When LOW, motor is disabled (coasts). **Remove the black jumper cap** from the ENA pin pair to use PWM speed control. With the jumper installed, the motor always runs at full speed when IN1/IN2 are set. |
| 2 | **IN1** | ESP32 **GPIO 19** | **Direction input 1 for Motor A.** IN1=HIGH + IN2=LOW → Motor rotates **clockwise** (forward / compress down). |
| 3 | **IN2** | ESP32 **GPIO 21** | **Direction input 2 for Motor A.** IN1=LOW + IN2=HIGH → Motor rotates **counter-clockwise** (reverse / retract up). |
| 4 | **IN3** | *(Not connected)* | Direction input 1 for Motor B — unused |
| 5 | **IN4** | *(Not connected)* | Direction input 2 for Motor B — unused |
| 6 | **ENB** | *(Not connected / leave jumper on)* | Enable for Motor B — unused, leave factory jumper cap in place |

#### L298N Motor A Truth Table:

| ENA | IN1 | IN2 | Motor Action |
|---|---|---|---|
| HIGH (or PWM) | HIGH | LOW | **Clockwise (CW)** — Compressor plate moves DOWN |
| HIGH (or PWM) | LOW | HIGH | **Counter-Clockwise (CCW)** — Compressor plate retracts UP |
| HIGH (or PWM) | LOW | LOW | **Brake** — Motor stops (shorted) |
| HIGH (or PWM) | HIGH | HIGH | **Brake** — Motor stops (shorted) |
| LOW | X | X | **Coast / Free spin** — Motor disabled, outputs floating |

---

### D. Johnson 775 DC Motor — 2 Terminals

| Terminal | Label | Connected To | Detail |
|---|---|---|---|
| **M+** | Positive (Red wire) | L298N **OUT1** | Motor positive terminal. Polarity determines rotation direction. |
| **M−** | Negative (Black wire) | L298N **OUT2** | Motor negative terminal. |

> **Specs (typical Johnson 775):**
> - Rated Voltage: **12V DC**
> - No-load RPM: ~3000–12000 RPM (varies by model; geared variants: 60–300 RPM)
> - Stall Current: **4A–10A** (ensure your 12V supply can handle this briefly)
> - The motor shaft connects to the **T8 lead screw (35cm)** via a **rigid shaft coupling**.

---

## 🔗 Complete Net List (Wire-by-Wire)

Below is every single wire in the circuit, listed as a net:

### Net 1 — 5V Power Rail
```
ESP32 VIN ←——→ HC-SR04 VCC (Pin 1) ←——→ L298N +5V terminal (if 12V jumper installed)
```

### Net 2 — Common Ground (GND)
```
ESP32 GND ←——→ HC-SR04 GND (Pin 4) ←——→ L298N GND terminal ←——→ 12V Power Supply (−)
                                                                ←——→ Voltage divider R2 bottom leg
```

### Net 3 — 12V Motor Power
```
12V Power Supply (+) ——→ L298N +12V terminal
```

### Net 4 — Ultrasonic Trigger
```
ESP32 GPIO 5 ——→ HC-SR04 Trig (Pin 2)
```
*(Direct wire, no components in between)*

### Net 5 — Ultrasonic Echo (with voltage divider)
```
HC-SR04 Echo (Pin 3) ——→ R1 (1kΩ) ——→ Junction Node ——→ ESP32 GPIO 18
                                            │
                                       R2 (2kΩ)
                                            │
                                           GND
```

### Net 6 — Motor Direction: IN1 (CW / Down)
```
ESP32 GPIO 19 ——→ L298N IN1
```

### Net 7 — Motor Direction: IN2 (CCW / Up)
```
ESP32 GPIO 21 ——→ L298N IN2
```

### Net 8 — Motor Speed / Enable: ENA
```
ESP32 GPIO 27 ——→ L298N ENA (jumper cap removed)
```

### Net 9 — Motor Output A
```
L298N OUT1 ——→ Johnson Motor Terminal 1 (Red / M+)
L298N OUT2 ——→ Johnson Motor Terminal 2 (Black / M−)
```

### Net 10 — Top Limit Switch (Optional)
```
ESP32 GPIO 23 ——→ Limit Switch COM (common terminal)
GND           ——→ Limit Switch NO (normally open terminal)
```
*(When plate reaches top: switch closes → GPIO 23 reads LOW)*

### Net 11 — Bottom Limit Switch (Optional)
```
ESP32 GPIO 4 ——→ Limit Switch COM (common terminal)
GND          ——→ Limit Switch NO (normally open terminal)
```
*(When plate reaches bottom: switch closes → GPIO 4 reads LOW)*

---

## 🖼️ Schematic Layout Description (For Drawing)

```
                          +12V DC SUPPLY
                          ┌──────────┐
                          │  + 12V   │
                          │  − GND   │
                          └──┬───┬───┘
                             │   │
         ┌───────────────────┘   │
         │                       │
    ┌────▼───────────────────────▼────────────────┐
    │            L298N MODULE                      │
    │                                              │
    │  [+12V]  [GND]  [+5V]     ← Power terminals │
    │                  │(output if jumper on)       │
    │                  │                            │
    │  [ENA]───────────│──── GPIO 27 (ESP32)        │
    │  [IN1]───────────│──── GPIO 19 (ESP32)        │
    │  [IN2]───────────│──── GPIO 21 (ESP32)        │
    │  [IN3] (NC)      │                            │
    │  [IN4] (NC)      │                            │
    │  [ENB] (jumper)   │                            │
    │                  │                            │
    │  [OUT1]──────────│───► Motor Red (+)           │
    │  [OUT2]──────────│───► Motor Black (−)         │
    │  [OUT3] (NC)     │                            │
    │  [OUT4] (NC)     │                            │
    └──────────────────┼────────────────────────────┘
                       │
                       │ +5V (to power ESP32 & sensor)
                       │
    ┌──────────────────▼──────────────────────────┐
    │          ESP32 DEVKIT V1                     │
    │                                              │
    │   VIN ←── 5V from L298N / USB                │
    │   GND ←── Common Ground                      │
    │                                              │
    │   GPIO 5  ──────────► HC-SR04 Trig           │
    │   GPIO 18 ◄── (via voltage divider) ── Echo  │
    │   GPIO 19 ──────────► L298N IN1              │
    │   GPIO 21 ──────────► L298N IN2              │
    │   GPIO 27 ──────────► L298N ENA              │
    │   GPIO 23 ◄────────── Top Limit Switch       │
    │   GPIO 4  ◄────────── Bottom Limit Switch    │
    │   GPIO 2  ──────────► Onboard LED            │
    │                                              │
    └──────────────────┬──────────────────────────┘
                       │
              ┌────────▼────────┐
              │    HC-SR04      │
              │                 │
              │  VCC ← 5V rail  │
              │  GND ← GND bus  │
              │  Trig ← GPIO 5  │
              │  Echo ──┐       │
              └─────────┼───────┘
                        │
                       [R1 = 1kΩ]
                        │
                        ├────────► ESP32 GPIO 18
                        │
                       [R2 = 2kΩ]
                        │
                       GND


    ┌─────────────────────────┐
    │   JOHNSON 775 MOTOR     │
    │                         │
    │   Red  (M+) ← OUT1     │
    │   Black(M−) ← OUT2     │
    │                         │
    │   ┌─[Shaft Coupling]──► T8 Lead Screw (35cm)
    │   │                     │       │
    └───┘                     │       ▼
                              │   [Lead Screw Nut]
                              │   on Compressor Plate
                              │
```

---

## ⚠️ Critical Safety & Electrical Notes

1. **Common Ground is MANDATORY.** The ESP32 GND, L298N GND, HC-SR04 GND, and 12V power supply negative terminal must ALL be connected together. Without a common ground reference, logic signals will be unreliable and the motor may behave erratically.

2. **Never connect the motor directly to ESP32 GPIO.** The Johnson 775 motor draws several amps — ESP32 GPIO can only source ~12mA. The L298N H-bridge isolates and amplifies the control signals.

3. **Echo voltage divider is essential.** The HC-SR04 Echo outputs 5V. ESP32 GPIO absolute max is 3.6V. The 1kΩ/2kΩ divider brings this to a safe 3.33V.

4. **Remove the ENA jumper cap.** The factory jumper cap on ENA hard-wires the enable pin to 5V (always full speed). Remove it to allow PWM speed control from GPIO 27.

5. **Flyback protection.** The L298N module has built-in flyback diodes for back-EMF from the motor. No external diodes are needed across the motor terminals when using this module.

6. **Power supply sizing.** The Johnson 775 motor can draw 4A–10A at stall. Use a power supply rated for at least **3A continuous** (5A recommended) to avoid voltage sag and ESP32 resets during motor startup.

7. **Decoupling capacitor (recommended).** Place a **100µF electrolytic capacitor** across the 12V and GND terminals at the L298N to smooth voltage spikes during motor switching.
