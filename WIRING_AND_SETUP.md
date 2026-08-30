# 🗑️ Smart Dustbin Compressor — Complete Wiring & Setup Guide

This guide explains the electrical connections, motor driving, and timing/limit switch setup for your **ESP32 DevKit V1**, **HC-SR04 Ultrasonic Sensor**, and **12V Johnson Geared DC Motor with a 35cm Lead Screw**.

---

## ⚡ 1. System Architecture & Components Needed

1. **Microcontroller**: ESP32 DevKit V1 (30-pin or 36-pin)
2. **Sensor**: HC-SR04 Ultrasonic Sensor (Trig & Echo)
3. **Actuator**: 12V Johnson Geared DC Motor connected to a 35cm Lead Screw
4. **Motor Driver**: **L298N** / **BTS7960** / **Dual Relay Module** (Crucial: ESP32 cannot drive a 12V high-torque motor directly from GPIO)
5. **Power Supply**: 12V DC Adapter / Li-ion Battery (at least 2A–5A for Johnson motor torque) + 5V step-down (or power ESP32 via USB/5V regulator)
6. **Resistors for Voltage Divider**: $1\,\text{k}\Omega$ and $2\,\text{k}\Omega$ (or $2.2\,\text{k}\Omega$ / $4.7\,\text{k}\Omega$) to step down the 5V Echo signal to 3.3V for ESP32 safety.
7. *(Recommended)* **2x Limit Switches (Microswitches)** for Top (Home) and Bottom (End-of-travel) detection.

---

## 🔌 2. Wiring & Pin Connections

### A. HC-SR04 Ultrasonic Sensor to ESP32
> **⚠️ Critical Note on 5V Logic:** HC-SR04 runs on 5V and outputs 5V on the **Echo** pin. The ESP32 GPIO pins are rated for **3.3V maximum**. Use a simple 2-resistor voltage divider on the Echo pin.

```
HC-SR04 VCC   -----> ESP32 VIN (5V) or 5V Power Rail
HC-SR04 GND   -----> ESP32 GND (Common Ground)
HC-SR04 Trig  -----> ESP32 GPIO 5

HC-SR04 Echo  -----> [ 1kΩ Resistor ] --+--> ESP32 GPIO 18
                                        |
                                 [ 2kΩ Resistor ]
                                        |
                                       GND
```

---

### B. Motor Driver (e.g. L298N Dual H-Bridge) to ESP32 & 12V Motor

```
L298N 12V Screw Terminal  -----> +12V DC External Power Supply
L298N GND Screw Terminal  -----> Power Supply Ground AND ESP32 GND (MUST BE COMMON GND)
L298N 5V Terminal         -----> (If 12V jumper is in place, this gives 5V to power ESP32 VIN)

L298N IN1                 -----> ESP32 GPIO 19 (Clockwise / Downward stroke)
L298N IN2                 -----> ESP32 GPIO 21 (Counter-Clockwise / Retract stroke)
L298N ENA (Speed Control) -----> ESP32 GPIO 27 (Remove the black jumper cap on ENA)

L298N OUT1 & OUT2         -----> Johnson 12V Motor Terminals
```

*(If using a 2-Channel Relay module instead: Relay 1 to GPIO 19, Relay 2 to GPIO 21 configured as an H-Bridge)*

---

### C. (Optional but Recommended) Limit Switches / Endstops
Limit switches prevent the motor from jamming or stripping the lead screw nut when it reaches the bottom of the bin or returns to the top.

- **Top Limit Switch (Home)**: One pin to **ESP32 GPIO 23**, the other pin to **GND**.
- **Bottom Limit Switch (Max Compress)**: One pin to **ESP32 GPIO 4**, the other pin to **GND**.
*(Uses ESP32 internal `INPUT_PULLUP`). When pressed, the pin reads `LOW`.*

---

### D. 16mm Emergency Stop (E-Stop) Button — Master Power Kill Switch

The E-stop is a **latching push button** that physically disconnects power to the entire circuit when pressed. Twist or pull the button to release and restore power.

#### Understanding the 3 Pins on the Button

Look at the back/bottom of your 16mm E-stop button. You will see **3 solder terminals** (or screw terminals), typically stamped or labelled:

```
    ┌───────────────────────────┐
    │   16mm E-STOP BUTTON      │
    │      (viewed from back)   │
    │                           │
    │   [COM]   [NC]   [NO]     │
    │     1      2       3      │
    └───────────────────────────┘

    COM = Common (centre terminal, usually)
    NC  = Normally Closed (connected to COM when button is UP / NOT pressed)
    NO  = Normally Open   (connected to COM when button is DOWN / pressed)
```

> **If your button is not labelled**, use a multimeter in continuity mode:
> 1. With the button **released (up)** — find the two pins that **beep** (have continuity). Those are **COM** and **NC**.
> 2. Press the button **down** — those same two pins should now show **no continuity** (open). That confirms COM and NC.
> 3. The remaining pin is **NO** (not used for E-stop).

#### Which Pins to Use

| Pin | Use? | Why |
|---|---|---|
| **COM** | ✅ Yes | Power input side |
| **NC** | ✅ Yes | Power output side (closed during normal operation) |
| **NO** | ❌ No — leave unconnected | Only closes when pressed, which is the opposite of what we want |

#### Where in the Circuit — The +12V Main Line

The E-stop goes on the **+12V positive wire**, between the power supply and everything else. It acts as a master switch for the entire system.

```
WITHOUT E-STOP (current wiring):
─────────────────────────────────────────────────────
12V Power Supply (+) ──── directly to ──┬──► L298N +12V
                                        └──► LM2596 IN+


WITH E-STOP (new wiring):
─────────────────────────────────────────────────────
12V Power Supply (+) ──► [E-STOP COM]
                                │
                          (inside button:
                           COM─NC closed
                           when released)
                                │
                         [E-STOP NC] ──┬──► L298N +12V terminal
                                       └──► LM2596 IN+ (→ 5V → ESP32)

12V Power Supply (−) ─────────────────────► Common GND bus (unchanged)
```

#### Step-by-Step Physical Wiring

**What you need:** 1× 16mm E-stop button, 2× short wire pieces (14–18 AWG recommended for 12V/3A+), solder or screw connectors.

**Step 1 — Disconnect power.** Unplug your 12V power supply before wiring.

**Step 2 — Identify your current +12V wire.** This is the wire that currently goes from your 12V adapter's positive (+) terminal directly to the L298N +12V screw terminal (and LM2596 IN+ if installed).

**Step 3 — Cut the +12V wire.** Cut this wire in the middle. You now have two loose ends:
  - **End A** — the wire coming FROM the 12V power supply (+)
  - **End B** — the wire going TO the L298N +12V and LM2596 IN+

**Step 4 — Connect End A to COM.**
```
  Wire from 12V Power Supply (+)  ──────►  E-STOP pin COM
```
Strip ~5mm of insulation from End A. Solder or screw it into the **COM** terminal of the E-stop button.

**Step 5 — Connect End B to NC.**
```
  E-STOP pin NC  ──────►  Wire going to L298N +12V & LM2596 IN+
```
Strip ~5mm of insulation from End B. Solder or screw it into the **NC** terminal of the E-stop button.

**Step 6 — Leave NO empty.** Do NOT connect anything to the NO pin. You can put a small piece of heat-shrink or electrical tape over it to prevent accidental shorts.

**Step 7 — Mount the button.** Drill a 16mm hole in your dustbin enclosure / project box. Push the button through and tighten the lock nut from behind.

**Step 8 — Reconnect power and test.**
  - With the button **released (up)**: Everything should power on normally.
  - **Press** the button down: Everything should instantly shut off (motor stops, ESP32 powers down, all LEDs off).
  - **Twist clockwise** (or pull up, depending on your button model): Power should be restored and the ESP32 reboots.

#### Final Wired Power Path (Complete)

```
[12V DC Adapter]
      │(+)                              │(−)
      │                                 │
  [E-STOP COM]                          │
      │                                 │
  [E-STOP NC]                           │
      │                                 │
      ├──► L298N +12V terminal          ├──► L298N GND terminal
      │         │                       │         │
      │     [OUT1/OUT2]──►Motor         │     Common GND Bus
      │                                 │         │
      └──► LM2596 IN+                   └──► LM2596 IN−
                │                                 │
           LM2596 OUT+ (5V)                  LM2596 OUT−
                │                                 │
                ├──► ESP32 VIN                    ├──► ESP32 GND
                └──► HC-SR04 VCC                  └──► HC-SR04 GND
```

#### E-Stop Behaviour Summary

| Button Position | COM ↔ NC | Power | System |
|---|---|---|---|
| **Released / Up** (normal) | Closed (connected) | 12V flows | ✅ System runs |
| **Pressed / Down** (emergency) | Open (disconnected) | 12V cut | 🛑 Everything off |
| **Twist to reset** | Closed again | 12V restored | ✅ ESP32 reboots, returns to IDLE |

> ⚠️ **Always wire the E-stop on the positive (+12V) line, never on the ground.** Cutting the ground while leaving +12V connected can cause unpredictable behaviour and is unsafe.

> ⚠️ **No code changes are needed.** The E-stop is a pure hardware power disconnect. When released after an emergency stop, the ESP32 reboots cleanly and re-enters `STATE_IDLE`.

---

## ⏱️ 3. Lead Screw Travel Time Calibration

If you are using **timing-based travel** instead of physical limit switches:

### Formula:
$$\text{Linear Speed } (v) = \text{Motor RPM} \times \text{Lead Pitch (cm/rev)} \div 60$$
$$\text{Travel Time } (t) = \frac{\text{Lead Screw Travel Distance (e.g. 35 cm)}}{v}$$

#### Example (Gearless Johnson 775 at PWM 80):
- Motor Speed at ~31% PWM: **~940 RPM**
- Standard T8 Lead Screw (8mm lead per revolution = 0.8 cm/rev):
  $$v = 940 \times 0.8 / 60 = 12.5\text{ cm/s}$$
- Time for 35 cm:
  $$t = \frac{35\text{ cm}}{12.5\text{ cm/s}} = 2.8\text{ seconds}$$

In [smart_trash_compressor.ino](smart_trash_compressor.ino), the values are set with a safety margin:
```cpp
const unsigned long TRAVEL_TIME_DOWN_MS = 4000;  // ~2.8s travel + margin
const unsigned long TRAVEL_TIME_UP_MS   = 4500;  // Slightly longer for return
const int MOTOR_PWM_SPEED = 80;                  // ~31% duty — safe for gearless 775
const float FULL_THRESHOLD_DISTANCE_CM = 15.0;   // Threshold distance to trigger compress
```

---

## 🔄 4. Logic & State Machine Flow

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> COMPRESSING_DOWN : Waste distance <= 15cm (Confirmed 3x)
    COMPRESSING_DOWN --> HOLDING : Bottom limit reached OR Down-Timer expires
    HOLDING --> RETRACTING_UP : Squeeze pause done (1.5s)
    RETRACTING_UP --> COOLDOWN : Top limit reached OR Up-Timer expires
    COOLDOWN --> IDLE : Cooldown timer done (10s)
```

1. **IDLE**: The HC-SR04 checks the trash level every 500ms.
2. **DEBOUNCE**: To avoid false triggers (e.g., somebody passing a hand over the bin), it requires 3 consecutive positive readings.
3. **COMPRESSING (Downwards / CW)**: Motor turns clockwise, pushing the compression plate down over the 35cm lead screw.
4. **HOLDING**: Pauses at the bottom for 1.5 seconds to ensure waste is thoroughly crushed.
5. **RETRACTING (Upwards / CCW)**: Reverses the motor counter-clockwise until it reaches the home position.
6. **COOLDOWN**: Waits 10 seconds before reading the sensor again so debris has settled.
