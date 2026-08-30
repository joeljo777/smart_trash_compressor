# 🗑️ Smart Trash Compressor

An ESP32-based automatic dustbin waste compressor that detects when the bin is full using an ultrasonic sensor and compresses the waste using a lead screw mechanism driven by a 12V DC motor.

---

## 📸 Project Overview

The system is mounted inside a dustbin. An **HC-SR04 ultrasonic sensor** is placed at a set height inside the bin, facing downward. When waste accumulates and reaches the sensor's threshold distance, the **ESP32** triggers a **12V Johnson 775 DC motor** connected to a **35cm T8 lead screw**. The motor drives a compressor plate downward to crush the waste, then reverses to retract the plate back to its home position — all fully automatic.

### How It Works

```
   ┌──────────────────────┐
   │     Dustbin Lid       │
   ├──────────────────────┤
   │  [HC-SR04 Sensor] ↓  │  ← Measures distance to waste surface
   │                       │
   │  ═══[Compressor]═══  │  ← Plate on lead screw nut
   │       ║ Lead Screw    │
   │       ║ (35cm T8)     │
   │       ║               │
   │  [Johnson Motor]      │  ← 12V DC motor with shaft coupling
   │                       │
   │  ▒▒▒▒ WASTE ▒▒▒▒▒▒▒  │
   │  ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒  │
   └──────────────────────┘
```

### Circuit Diagram

![Smart Dustbin Compressor — Complete Circuit Diagram](ckt.png)

---

## 🔩 Components

| Component | Specification |
|---|---|
| Microcontroller | **ESP32 DevKit V1** (30-pin, ESP-WROOM-32) |
| Ultrasonic Sensor | **HC-SR04** (5V, 2cm–400cm range) |
| Motor | **Johnson 775 DC Motor** (12V, high torque) |
| Motor Driver | **L298N Dual H-Bridge** Module |
| Lead Screw | **T8 Threaded Rod** — 35cm length with nut on compressor plate |
| Power Supply | **12V DC, 3A minimum** (5A recommended) |
| Voltage Divider | **1kΩ + 2kΩ resistors** (for HC-SR04 Echo → ESP32 level shifting) |
| *(Optional)* | 2× Limit switches (microswitches) for top/bottom endstops |

---

## ⚡ Wiring Summary

| Signal | ESP32 Pin | Connected To |
|---|---|---|
| Ultrasonic Trig | **GPIO 5** | HC-SR04 Trig |
| Ultrasonic Echo | **GPIO 18** | HC-SR04 Echo *(via 1kΩ/2kΩ voltage divider)* |
| Motor Direction CW | **GPIO 19** | L298N **IN1** |
| Motor Direction CCW | **GPIO 21** | L298N **IN2** |
| Motor PWM / Enable | **GPIO 27** | L298N **ENA** *(remove jumper cap)* |
| Top Limit Switch | **GPIO 23** | Microswitch → GND *(optional)* |
| Bottom Limit Switch | **GPIO 4** | Microswitch → GND *(optional)* |
| Status LED | **GPIO 2** | Onboard LED (built-in) |

> ⚠️ **Common ground is mandatory** — ESP32 GND, L298N GND, HC-SR04 GND, and 12V supply (−) must all be connected together.

For full pin-by-pin wiring with datasheet references, see:
- 📄 [WIRING_AND_SETUP.md](WIRING_AND_SETUP.md)
- 📐 [CIRCUIT_DIAGRAM_DETAIL.md](CIRCUIT_DIAGRAM_DETAIL.md)

---

## 🔄 State Machine / Operation Flow

```
 ┌──────────┐   Waste ≤ 15cm    ┌─────────────────┐
 │          │   (confirmed 3×)  │                 │
 │   IDLE   │──────────────────►│ COMPRESSING DOWN │
 │          │                   │   (Motor CW)     │
 └──────────┘                   └───────┬─────────┘
      ▲                                 │ Bottom limit / timer
      │                                 ▼
      │                         ┌───────────────┐
      │                         │   HOLDING      │
      │                         │  (1.5s pause)  │
      │                         └───────┬───────┘
      │                                 │
      │                                 ▼
      │                         ┌─────────────────┐
      │      10s cooldown       │ RETRACTING UP    │
      │◄────────────────────────│   (Motor CCW)    │
      │                         └─────────────────┘
```

1. **IDLE** — Sensor reads distance every 500ms. If waste is within threshold for 3 consecutive readings, trigger compression.
2. **COMPRESSING DOWN** — Motor turns **clockwise**, lead screw pushes plate down. Stops at bottom limit switch or after timer expires.
3. **HOLDING** — Motor stops for 1.5 seconds to maintain compression pressure.
4. **RETRACTING UP** — Motor turns **anti-clockwise**, plate returns to home position.
5. **COOLDOWN** — 10-second pause to let waste settle before resuming monitoring.

---

## ⚙️ Configuration

All tuneable parameters are at the top of [`smart_trash_compressor.ino`](smart_trash_compressor.ino):

```cpp
// Trigger compression when waste is closer than this distance
const float FULL_THRESHOLD_DISTANCE_CM = 15.0;

// Number of consecutive positive readings before triggering (debounce)
const int CONSECUTIVE_DETECTIONS_REQUIRED = 3;

// Motor travel times (calibrate for your motor RPM + lead screw pitch)
// Gearless 775 at PWM 80 (~940 RPM) on T8 lead screw: ~2.8s for 35cm
const unsigned long TRAVEL_TIME_DOWN_MS = 4000;   // Downward stroke + margin
const unsigned long TRAVEL_TIME_UP_MS   = 4500;   // Upward return stroke
const unsigned long COMPRESSION_HOLD_MS = 1500;   // Squeeze pause at bottom
const unsigned long COOLDOWN_DELAY_MS   = 10000;  // Delay before next cycle

// Motor PWM speed (0–255)
// Gearless 775: use 60-100. Full speed (255) is dangerously fast!
const int MOTOR_PWM_SPEED = 80;  // ~31% duty cycle for gearless 775

// Set to true if you have physical limit switches installed
const bool USE_LIMIT_SWITCHES = false;
```

### Calculating Travel Time

```
Travel Time (s) = Lead Screw Length (cm) / (Pitch (cm/rev) × (RPM / 60))
```

Example: 35cm lead screw, T8 pitch (0.8 cm/rev), gearless 775 at PWM 80 (~940 RPM):
```
Speed = 940 × 0.8 / 60 = 12.5 cm/s
Time  = 35 / 12.5 = 2.8 seconds → set TRAVEL_TIME_DOWN_MS = 4000 (with margin)
```

---

## 🚀 Getting Started

### Prerequisites

- [Arduino IDE](https://www.arduino.cc/en/software) (v2.x recommended)
- ESP32 Board Package installed:
  1. Go to **File → Preferences**
  2. Add to *Additional Board Manager URLs*:
     ```
     https://dl.espressif.com/dl/package_esp32_index.json
     ```
  3. Go to **Tools → Board → Board Manager**, search **esp32**, and install **esp32 by Espressif Systems**

### Upload Steps

1. Open [`smart_trash_compressor.ino`](smart_trash_compressor.ino) in Arduino IDE
2. Select board: **Tools → Board → ESP32 Dev Module** (or DOIT ESP32 DEVKIT V1)
3. Select your COM port under **Tools → Port**
4. Click **Upload** (→ button)
5. Open **Tools → Serial Monitor** at **115200 baud** to see live output

### Serial Monitor Output (Example)

```
==========================================
   SMART DUSTBIN COMPRESSOR INITIALIZED
==========================================
[IDLE] Measured Distance: 42.3 cm (Threshold: <= 15.0 cm)
[IDLE] Measured Distance: 38.1 cm (Threshold: <= 15.0 cm)
[IDLE] Measured Distance: 12.7 cm (Threshold: <= 15.0 cm)
>>> Threshold reached! Confirming count: 1/3
[IDLE] Measured Distance: 11.4 cm (Threshold: <= 15.0 cm)
>>> Threshold reached! Confirming count: 2/3
[IDLE] Measured Distance: 10.9 cm (Threshold: <= 15.0 cm)
>>> Threshold reached! Confirming count: 3/3

[TRIGGER] Dustbin Full! Starting Compression Cycle...

[TIMER] Downward travel timeout reached.
[COMPRESS] Pausing at maximum compression...
[RETRACT] Retracting plate back to top (anti-clockwise)...
[TIMER] Upward travel timeout reached.
[HOME] Plate is back in home position.
[COOLDOWN] Entering cooldown to allow waste settling...

[READY] Ready for next detection cycle.
```

---

## 📂 Project Files

| File | Description |
|---|---|
| [`smart_trash_compressor.ino`](smart_trash_compressor.ino) | Main Arduino firmware — all logic, sensor reading, motor control |
| [`WIRING_AND_SETUP.md`](WIRING_AND_SETUP.md) | Wiring guide, pin connections, and lead screw timing calibration |
| [`CIRCUIT_DIAGRAM_DETAIL.md`](CIRCUIT_DIAGRAM_DETAIL.md) | Full circuit diagram prompt with datasheet-level pin descriptions and net list |

---

## ⚠️ Safety Notes

- **Never power the motor directly from ESP32 GPIO.** Always use the L298N motor driver.
- **Use a voltage divider** on the HC-SR04 Echo pin (5V → 3.3V) to protect the ESP32.
- **Tie all grounds together** — ESP32, L298N, HC-SR04, and 12V power supply.
- **Remove the L298N ENA jumper cap** to enable PWM speed control from GPIO 27.
- Consider adding a **100µF decoupling capacitor** across the 12V/GND at the L298N to absorb motor switching spikes.
- **Limit switches are highly recommended** to prevent the motor from over-travelling and jamming the lead screw mechanism. Set `USE_LIMIT_SWITCHES = true` after installing them.

---

## 📄 License

This project is open source for educational and personal use.