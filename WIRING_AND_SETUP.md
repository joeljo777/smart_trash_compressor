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

## ⏱️ 3. Lead Screw Travel Time Calibration

If you are using **timing-based travel** instead of physical limit switches:

### Formula:
$$\text{Linear Speed } (v) = \text{Motor RPM} \times \text{Lead Pitch (cm/rev)} \div 60$$
$$\text{Travel Time } (t) = \frac{\text{Lead Screw Travel Distance (e.g. 35 cm)}}{v}$$

#### Example:
- Motor Speed under load: **100 RPM**
- Standard T8 Lead Screw (8mm lead per revolution = 0.8 cm/rev):
  $$v = 100 \times 0.8 / 60 = 1.33\text{ cm/s}$$
- Time for 35 cm:
  $$t = \frac{35\text{ cm}}{1.33\text{ cm/s}} \approx 26.3\text{ seconds}$$

In [smart_trash_compressor.ino](file:///c:/Users/josab/davinci%20media/Dustbin_compress/smart_trash_compressor.ino), update these values to match your exact motor RPM and lead screw pitch:
```cpp
const unsigned long TRAVEL_TIME_DOWN_MS = 12000; // Time to travel 35cm down
const unsigned long TRAVEL_TIME_UP_MS   = 12500; // Time to return to home
const float FULL_THRESHOLD_DISTANCE_CM = 15.0;  // Threshold distance to trigger compress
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
