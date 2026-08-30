/*
 * Smart Dustbin Waste Compressor
 * Microcontroller: ESP32 DevKit V1
 * Sensor: HC-SR04 Ultrasonic Sensor
 * Actuator: 12V Johnson DC Motor on 35cm Lead Screw
 * Driver: L298N / Dual Relay / H-Bridge Motor Driver
 */

#include <Arduino.h>

// ==========================================
// PIN CONFIGURATION
// ==========================================
// HC-SR04 Ultrasonic Sensor Pins
const int PIN_TRIG = 5;       // ESP32 GPIO 5 -> HC-SR04 Trig
const int PIN_ECHO = 18;      // ESP32 GPIO 18 -> HC-SR04 Echo (via voltage divider)

// Motor Driver Pins (L298N)
const int PIN_MOTOR_IN1 = 19; // GPIO 19 -> IN1 (Direction CW - Downward)
const int PIN_MOTOR_IN2 = 21; // GPIO 21 -> IN2 (Direction CCW - Upward)
const int PIN_MOTOR_ENA = 27; // GPIO 27 -> ENA (PWM Speed Control)

// Limit Switches / Endstops (Optional but Highly Recommended for Safety)
// Wire between GPIO and GND (using internal pull-ups)
const int PIN_LIMIT_TOP = 23;    // GPIO 23 -> Top/Home limit switch (Active LOW)
const int PIN_LIMIT_BOTTOM = 4;  // GPIO 4  -> Bottom limit switch (Active LOW)

// Onboard Status LED
const int PIN_LED = 2; // ESP32 built-in LED

// ==========================================
// SYSTEM TUNING & SETTINGS
// ==========================================
// Ultrasonic Settings
const float FULL_THRESHOLD_DISTANCE_CM = 15.0; // Trigger compression if waste is closer than 15 cm
const int CONSECUTIVE_DETECTIONS_REQUIRED = 3;  // Debounce: must detect full 3 times consecutively

// Lead Screw Travel Timing (Fallback if no limit switches are installed)
// Travel Time (ms) = (35cm / (Lead_cm_per_rev * (RPM / 60))) * 1000
// Gearless 775 at PWM 80 (~940 RPM) on T8 lead screw: ~12.5 cm/s → 35cm in ~2.8s
const unsigned long TRAVEL_TIME_DOWN_MS = 4000;  // ~2.8s travel + safety margin
const unsigned long TRAVEL_TIME_UP_MS   = 4500;  // Slightly longer for return stroke
const unsigned long COMPRESSION_HOLD_MS = 1500;  // Pause at bottom to compress waste
const unsigned long COOLDOWN_DELAY_MS   = 10000; // Wait 10s after cycle before checking waste again

// PWM Speed (0 to 255)
// Gearless 775: Use 60-100. Too high = dangerously fast. Too low = motor stalls.
// If motor stalls under load, increase to 100. If too fast, decrease to 60.
const int MOTOR_PWM_SPEED = 80; // ~31% duty cycle — safe speed for gearless 775 on lead screw

// Feature Flags
const bool USE_LIMIT_SWITCHES = false; // Set to TRUE if you have installed physical limit switches

// ==========================================
// STATE MACHINE
// ==========================================
enum CompressorState {
  STATE_IDLE,
  STATE_COMPRESSING_DOWN,
  STATE_HOLDING,
  STATE_RETRACTING_UP,
  STATE_COOLDOWN,
  STATE_EMERGENCY_STOP
};

CompressorState currentState = STATE_IDLE;
unsigned long stateStartTime = 0;
int fullDetectionCount = 0;
unsigned long lastSensorReadTime = 0;

// PWM Channels for ESP32 (LED Control API)
const int PWM_CHANNEL = 0;
const int PWM_FREQ = 1000;
const int PWM_RES = 8;

// ==========================================
// MOTOR CONTROL HELPERS
// ==========================================
void stopMotor() {
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  ledcWrite(PWM_CHANNEL, 0);
}

void runMotorDown(int speed = 255) {
  // Clockwise rotation (Forward / Downwards)
  digitalWrite(PIN_MOTOR_IN1, HIGH);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  ledcWrite(PWM_CHANNEL, speed);
}

void runMotorUp(int speed = 255) {
  // Counter-Clockwise rotation (Reverse / Upwards)
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, HIGH);
  ledcWrite(PWM_CHANNEL, speed);
}

// ==========================================
// ULTRASONIC SENSOR HELPER
// ==========================================
float measureDistanceCM() {
  // Clear trigger
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);

  // Send 10µs pulse
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Read Echo pulse duration (timeout: 30ms ~ 5m max distance)
  long durationUs = pulseIn(PIN_ECHO, HIGH, 30000);

  if (durationUs == 0) {
    return 999.0; // Timeout / Out of range
  }

  // Speed of sound = 343 m/s = 0.0343 cm/µs. (Time / 2) * 0.0343
  float distanceCm = (durationUs * 0.0343) / 2.0;
  return distanceCm;
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("==========================================");
  Serial.println("   SMART DUSTBIN COMPRESSOR INITIALIZED   ");
  Serial.println("==========================================");

  // Pin Modes
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  pinMode(PIN_LED, OUTPUT);

  // Limit Switch Inputs with Internal Pullup
  pinMode(PIN_LIMIT_TOP, INPUT_PULLUP);
  pinMode(PIN_LIMIT_BOTTOM, INPUT_PULLUP);

  // Configure ESP32 PWM for motor speed control
  ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_MOTOR_ENA, PWM_CHANNEL);

  stopMotor();
  digitalWrite(PIN_LED, LOW);
  currentState = STATE_IDLE;
}

// ==========================================
// MAIN LOOP
// ==========================================
void loop() {
  unsigned long now = millis();

  switch (currentState) {

    // ----------------------------------------------------
    // 1. IDLE: Monitor distance to waste
    // ----------------------------------------------------
    case STATE_IDLE: {
      digitalWrite(PIN_LED, LOW);

      // Read sensor every 500ms
      if (now - lastSensorReadTime >= 500) {
        lastSensorReadTime = now;
        float distance = measureDistanceCM();

        Serial.printf("[IDLE] Measured Distance: %.1f cm (Threshold: <= %.1f cm)\n", 
                      distance, FULL_THRESHOLD_DISTANCE_CM);

        // Check if waste reached threshold
        if (distance > 0.5 && distance <= FULL_THRESHOLD_DISTANCE_CM) {
          fullDetectionCount++;
          Serial.printf(">>> Threshold reached! Confirming count: %d/%d\n", 
                        fullDetectionCount, CONSECUTIVE_DETECTIONS_REQUIRED);

          if (fullDetectionCount >= CONSECUTIVE_DETECTIONS_REQUIRED) {
            Serial.println("\n[TRIGGER] Dustbin Full! Starting Compression Cycle...\n");
            fullDetectionCount = 0;
            stateStartTime = now;
            runMotorDown(MOTOR_PWM_SPEED);
            digitalWrite(PIN_LED, HIGH);
            currentState = STATE_COMPRESSING_DOWN;
          }
        } else {
          fullDetectionCount = 0; // Reset counter if reading clears
        }
      }
      break;
    }

    // ----------------------------------------------------
    // 2. COMPRESSING DOWN: Lead screw moves plate down
    // ----------------------------------------------------
    case STATE_COMPRESSING_DOWN: {
      bool reachedBottom = false;

      // Check limit switch if enabled (Active LOW)
      if (USE_LIMIT_SWITCHES && digitalRead(PIN_LIMIT_BOTTOM) == LOW) {
        Serial.println("[LIMIT] Bottom limit switch triggered!");
        reachedBottom = true;
      }

      // Check timer fallback
      if (now - stateStartTime >= TRAVEL_TIME_DOWN_MS) {
        Serial.println("[TIMER] Downward travel timeout reached.");
        reachedBottom = true;
      }

      if (reachedBottom) {
        stopMotor();
        Serial.println("[COMPRESS] Pausing at maximum compression...");
        stateStartTime = now;
        currentState = STATE_HOLDING;
      }
      break;
    }

    // ----------------------------------------------------
    // 3. HOLDING: Squeeze waste briefly
    // ----------------------------------------------------
    case STATE_HOLDING: {
      if (now - stateStartTime >= COMPRESSION_HOLD_MS) {
        Serial.println("[RETRACT] Retracting plate back to top (anti-clockwise)...");
        stateStartTime = now;
        runMotorUp(MOTOR_PWM_SPEED);
        currentState = STATE_RETRACTING_UP;
      }
      break;
    }

    // ----------------------------------------------------
    // 4. RETRACTING UP: Return to original home position
    // ----------------------------------------------------
    case STATE_RETRACTING_UP: {
      bool reachedTop = false;

      // Check limit switch if enabled (Active LOW)
      if (USE_LIMIT_SWITCHES && digitalRead(PIN_LIMIT_TOP) == LOW) {
        Serial.println("[LIMIT] Top/Home limit switch reached!");
        reachedTop = true;
      }

      // Check timer fallback
      if (now - stateStartTime >= TRAVEL_TIME_UP_MS) {
        Serial.println("[TIMER] Upward travel timeout reached.");
        reachedTop = true;
      }

      if (reachedTop) {
        stopMotor();
        digitalWrite(PIN_LED, LOW);
        Serial.println("[HOME] Plate is back in home position.");
        Serial.println("[COOLDOWN] Entering cooldown to allow waste settling...\n");
        stateStartTime = now;
        currentState = STATE_COOLDOWN;
      }
      break;
    }

    // ----------------------------------------------------
    // 5. COOLDOWN: Prevent immediate re-triggering
    // ----------------------------------------------------
    case STATE_COOLDOWN: {
      if (now - stateStartTime >= COOLDOWN_DELAY_MS) {
        Serial.println("[READY] Ready for next detection cycle.");
        currentState = STATE_IDLE;
      }
      break;
    }

    // ----------------------------------------------------
    // 6. EMERGENCY STOP (Safety fallback)
    // ----------------------------------------------------
    case STATE_EMERGENCY_STOP: {
      stopMotor();
      digitalWrite(PIN_LED, (millis() / 200) % 2); // Fast Blink
      break;
    }
  }
}
