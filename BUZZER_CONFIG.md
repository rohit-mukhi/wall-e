# Buzzer Configuration Guide

## Overview

The buzzer is connected to Arduino Nano and will ring with a beeping pattern when an obstacle is detected (distance < 20cm).

## Pin Configuration

### Current Configuration
```cpp
#define BUZZER_PIN 4   // Buzzer pin (can be any digital pin)
```

### How to Change Buzzer Pin

If you want to use a different pin, edit `arduino_nano_motors.ino`:

**Find this line:**
```cpp
#define BUZZER_PIN 4   // Buzzer pin (can be any digital pin)
```

**Replace 4 with your pin number:**
```cpp
#define BUZZER_PIN 2   // Example: using pin 2
```

## Available Pins on Arduino Nano

| Pin | Function | Notes |
|-----|----------|-------|
| 0 | Serial RX | Reserved for Serial communication |
| 1 | Serial TX | Reserved for Serial communication |
| 2 | Available | General purpose |
| 3 | PWM | Currently used for IN2 |
| 4 | Available | ✅ **BUZZER PIN** (default) |
| 5 | Sensor TRIG | Reserved for HC-SR04 trigger |
| 6 | Sensor ECHO | Reserved for HC-SR04 echo |
| 7 | Motor ENA | Reserved for motor speed control |
| 8 | Motor IN1 | Reserved for motor direction |
| 9 | Motor IN2 | Reserved for motor direction |
| 10 | Motor IN3 | Reserved for motor direction |
| 11 | Motor IN4 | Reserved for motor direction |
| 12 | Motor ENB | Reserved for motor speed control |
| A0 | Analog | Can be used as digital |
| A1 | Analog | Can be used as digital |

## Buzzer Behavior

### Normal Operation
- **No obstacle detected**: Buzzer is OFF (silent)
- **Obstacle detected** (distance < 20cm): Buzzer beeps continuously
- **Buzzer pattern**: 100ms ON, 150ms OFF (repeating cycle)

### When Buzzer Activates
1. Distance reading < 20cm
2. Motors stop immediately
3. Buzzer starts beeping pattern
4. Web interface shows obstacle warning

### When Buzzer Stops
1. Distance reading > 20cm (obstacle cleared)
2. Buzzer stops immediately
3. Web interface warning disappears
4. Motors respond to commands again

## Buzzer Customization

### Change Beep Pattern

**Edit the beep timing in `arduino_nano_motors.ino`:**

```cpp
// Current pattern: 100ms on, 150ms off (250ms total cycle)
if (elapsed % 250 < 100) {
    digitalWrite(BUZZER_PIN, HIGH);  // ON
} else {
    digitalWrite(BUZZER_PIN, LOW);   // OFF
}
```

**To change the pattern, adjust these values:**
- Change `250` = total cycle time (in milliseconds)
- Change `100` = ON time (in milliseconds)

**Examples:**
```cpp
// Faster beeps (50ms on, 100ms off)
if (elapsed % 150 < 50) {

// Slower beeps (200ms on, 300ms off)
if (elapsed % 500 < 200) {

// Continuous tone (always on)
digitalWrite(BUZZER_PIN, HIGH);
```

### Change Safe Distance

**Edit this line in `arduino_nano_motors.ino`:**

```cpp
#define SAFE_DISTANCE 20     // cm - change 20 to your desired distance
```

**Examples:**
```cpp
#define SAFE_DISTANCE 15     // Trigger buzzer at 15cm
#define SAFE_DISTANCE 30     // Trigger buzzer at 30cm
#define SAFE_DISTANCE 50     // Trigger buzzer at 50cm
```

## Wiring Diagram

```
Arduino Nano Pin 4 ----[220Ω Resistor]---- Buzzer Positive (+)
Arduino Nano GND ------ Buzzer Negative (-)
```

**OR** (if using active buzzer with built-in oscillator):

```
Arduino Nano Pin 4 ---- Buzzer Positive (+)
Arduino Nano GND ------- Buzzer Negative (-)
```

## Buzzer Types

### Passive Buzzer (Requires Frequency Signal)
- Needs PWM signal for sound
- Lower cost
- Can produce different frequencies
- **Not used in this project** (uses digital ON/OFF)

### Active Buzzer (Built-in Oscillator)
- Produces sound with simple HIGH/LOW signal
- Higher cost
- Only produces one frequency
- **Recommended for this project** ✅

## Troubleshooting

### Problem: Buzzer doesn't ring

**Solution 1: Check pin configuration**
```cpp
// Verify BUZZER_PIN in arduino_nano_motors.ino
#define BUZZER_PIN 4   // Should match your physical connection
```

**Solution 2: Check wiring**
- Positive wire to Arduino Pin 4
- Negative wire to Arduino GND
- Try different pin if pin 4 is in use

**Solution 3: Check buzzer polarity**
- Active buzzers are polarity-sensitive
- If no sound, try reversing wires

**Solution 4: Monitor serial output**
- Open Serial Monitor (9600 baud)
- Move hand near sensor to trigger obstacle
- Should see "OBSTACLE DETECTED! Stopping motors and sounding alarm..."
- If you see this but no sound, buzzer may be defective

### Problem: Buzzer rings continuously

**Check in `arduino_nano_motors.ino`:**

```cpp
// Make sure obstacle detection logic works
if (currentDistance < SAFE_DISTANCE && currentDistance > 0) {
    if (!obstacleDetected) {
        obstacleDetected = true;
        stopAllMotors();
        triggerBuzzer();  // Should trigger
    }
} else {
    if (obstacleDetected) {
        obstacleDetected = false;
        stopBuzzer();     // Should stop
    }
}
```

If logic looks correct, sensor may be faulty or distance reading is incorrect.

## Testing Buzzer

### Method 1: Using Serial Monitor

```cpp
// Add this to your loop() temporarily for testing:
Serial.println("Distance: " + String(currentDistance) + " cm");
Serial.println("Buzzer Status: " + String(buzzerActive ? "ON" : "OFF"));
```

### Method 2: Manual Test

```cpp
// Add this code temporarily in setup() after servo initialization:
Serial.println("Testing Buzzer...");
digitalWrite(BUZZER_PIN, HIGH);  // Buzzer ON
delay(500);
digitalWrite(BUZZER_PIN, LOW);   // Buzzer OFF
delay(500);
digitalWrite(BUZZER_PIN, HIGH);
delay(500);
digitalWrite(BUZZER_PIN, LOW);
Serial.println("Buzzer test complete.");
```

## Specifications

| Property | Value |
|----------|-------|
| Pin Type | Digital GPIO |
| Pin Number | 4 (configurable) |
| Trigger Condition | Distance < 20cm |
| Beep Pattern | 100ms ON, 150ms OFF |
| Total Cycle | 250ms |
| Duration | Continues until obstacle cleared |
| Power | 5V from Arduino |
| Current | Depends on buzzer (typically 10-100mA) |

## Safety Notes

1. **Power Supply**: Ensure Arduino Nano 5V pin can supply enough current for buzzer (typically 20-50mA)
2. **Current Limiting**: If buzzer draws > 100mA, use a transistor to drive it
3. **Noise Level**: Active buzzers can be loud; test before final assembly
4. **Polarity**: Active buzzers must be connected correctly (+ and -)

## Final Checklist

- [ ] Pin 4 is connected to buzzer positive wire
- [ ] Arduino GND is connected to buzzer negative wire
- [ ] Buzzer polarity is correct (if active buzzer)
- [ ] `#define BUZZER_PIN 4` in code matches hardware
- [ ] Code uploaded to Arduino Nano
- [ ] HC-SR04 sensor working (can detect obstacles)
- [ ] Buzzer beeps when obstacle detected
- [ ] Buzzer stops when obstacle cleared
