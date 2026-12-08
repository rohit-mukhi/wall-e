/*
 * Arduino Nano - Motor & Sensor Controller
 * 
 * This code runs on Arduino Nano and controls:
 * - 4 DC motors via L298N motor driver
 * - HC-SR04 ultrasonic sensor (obstacle detection)
 * - Serial communication with ESP-32
 * 
 * Features:
 * - Receives motor commands from ESP-32 via Serial
 * - Controls motor speed (constant 5V)
 * - Reads HC-SR04 distance sensor continuously
 * - Sends distance data back to ESP-32
 * - Implements autonomous obstacle avoidance (stops if distance < 20cm)
 * 
 * Motor Commands from ESP-32:
 * - 'F' = Forward (all motors forward)
 * - 'B' = Backward (all motors backward)
 * - 'L' = Left (left motors slower, right motors faster)
 * - 'R' = Right (right motors slower, left motors faster)
 * - 'S' = Stop (all motors stop)
 */

// ============= Pin Configuration =============

// L298N Motor Driver Pins
#define IN1 8    // Motor 1 & 2 direction (left side)
#define IN2 9    // Motor 1 & 2 direction (left side)
#define IN3 10    // Motor 3 & 4 direction (right side)
#define IN4 11    // Motor 3 & 4 direction (right side)

#define ENA 7    // Motor 1 & 2 speed (PWM)
#define ENB 12   // Motor 3 & 4 speed (PWM)

// HC-SR04 Ultrasonic Sensor Pins
#define TRIG_PIN 5   // Trigger pin
#define ECHO_PIN 6   // Echo pin

// Buzzer Pin
#define BUZZER_PIN 2   // Buzzer pin (can be any digital pin)

// ============= Motor Speed Configuration =============
#define MOTOR_SPEED 255      // Full speed (5V) - PWM value 0-255
#define SAFE_DISTANCE 20     // cm - minimum safe distance before obstacle avoidance
#define SENSOR_READ_INTERVAL 100  // milliseconds

// ============= Buzzer Configuration =============
#define BUZZER_PATTERN_DELAY 150  // ms - delay between beeps

// ============= Global Variables =============

unsigned long lastSensorRead = 0;
unsigned long lastDistanceUpdate = 0;
unsigned long lastBuzzerTime = 0;
int currentDistance = 0;
boolean obstacleDetected = false;
boolean buzzerActive = false;
char currentCommand = 'S';  // Current motor command

// ============= Setup =============

void setup() {
    // Initialize Serial communication with ESP-32
    Serial.begin(9600);
    
    // Set motor driver pins as outputs
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);
    pinMode(ENA, OUTPUT);
    pinMode(ENB, OUTPUT);
    
    // Set sensor pins
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    
    // Set buzzer pin
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);  // Start with buzzer off
    
    // Initialize all motors to stop
    stopAllMotors();
    
    Serial.println("Arduino Nano - Motor & Sensor Controller");
    Serial.println("=====================================");
    Serial.println("Status: Ready");
    delay(500);
}

// ============= Main Loop =============

void loop() {
    // Check for commands from ESP-32
    if (Serial.available()) {
        char cmd = Serial.read();
        
        if (cmd == 'F' || cmd == 'B' || cmd == 'L' || cmd == 'R' || cmd == 'S') {
            currentCommand = cmd;
            Serial.println("Command received: " + String(cmd));
        }
    }
    
    // Read sensor periodically
    if (millis() - lastSensorRead >= SENSOR_READ_INTERVAL) {
        currentDistance = getDistance();
        lastSensorRead = millis();
        
        // Send distance data to ESP-32 every 500ms
        if (millis() - lastDistanceUpdate >= 500) {
            Serial.print("DISTANCE:");
            Serial.println(currentDistance);
            lastDistanceUpdate = millis();
        }
        
        // Check for obstacle
        if (currentDistance < SAFE_DISTANCE && currentDistance > 0) {
            if (!obstacleDetected) {
                obstacleDetected = true;
                Serial.println("OBSTACLE DETECTED! Stopping motors and sounding alarm...");
                stopAllMotors();
                triggerBuzzer();
            } else {
                // Continue buzzing while obstacle is detected
                updateBuzzer();
            }
        } else {
            if (obstacleDetected) {
                obstacleDetected = false;
                stopBuzzer();
                Serial.println("Obstacle cleared.");
            }
        }
    }
    
    // Execute motor command if no obstacle detected
    if (!obstacleDetected) {
        executeMotorCommand(currentCommand);
    }
    
    delay(10);
}

// ============= Motor Control Functions =============

/**
 * Execute motor command
 * F = Forward, B = Backward, L = Left, R = Right, S = Stop
 */
void executeMotorCommand(char cmd) {
    switch(cmd) {
        case 'F':
            moveForward();
            break;
        case 'B':
            moveBackward();
            break;
        case 'L':
            turnLeft();
            break;
        case 'R':
            turnRight();
            break;
        case 'S':
            stopAllMotors();
            break;
        default:
            stopAllMotors();
            break;
    }
}

/**
 * Move robot forward
 * All motors move in the same direction at full speed
 */
void moveForward() {
    // Left motors (Motor 1 & 2) forward
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, MOTOR_SPEED);
    
    // Right motors (Motor 3 & 4) forward
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, MOTOR_SPEED);
}

/**
 * Move robot backward
 * All motors move in opposite direction at full speed
 */
void moveBackward() {
    // Left motors (Motor 1 & 2) backward
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, MOTOR_SPEED);
    
    // Right motors (Motor 3 & 4) backward
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENB, MOTOR_SPEED);
}

/**
 * Turn robot left
 * Left motors stop, right motors move forward
 */
void turnLeft() {
    // Left motors stop
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
    
    // Right motors forward (faster speed for turning)
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, MOTOR_SPEED);
}

/**
 * Turn robot right
 * Right motors stop, left motors move forward
 */
void turnRight() {
    // Left motors forward (faster speed for turning)
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, MOTOR_SPEED);
    
    // Right motors stop
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
}

/**
 * Stop all motors immediately
 */
void stopAllMotors() {
    // Stop left motors
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
    
    // Stop right motors
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
}

// ============= Sensor Functions =============

/**
 * Get distance from HC-SR04 ultrasonic sensor
 * Returns distance in centimeters
 */
int getDistance() {
    // Send ultrasonic pulse
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    
    // Measure echo time
    long duration = pulseIn(ECHO_PIN, HIGH, 30000);  // 30ms timeout
    
    // Calculate distance in centimeters
    // Speed of sound = 343 m/s = 34300 cm/s
    // Distance = (time in microseconds * speed of sound in cm/microseconds) / 2
    int distance = (duration * 0.034) / 2;
    
    // Return distance (0 if out of range)
    if (distance > 0 && distance < 400) {
        return distance;
    }
    return 0;
}

// ============= Buzzer Functions =============

/**
 * Trigger buzzer alarm pattern when obstacle detected
 * Creates a beeping pattern
 */
void triggerBuzzer() {
    buzzerActive = true;
    lastBuzzerTime = millis();
}

/**
 * Update buzzer state - creates beeping pattern
 * Buzzes for 100ms, pauses for 150ms, repeats
 */
void updateBuzzer() {
    if (!buzzerActive) return;
    
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - lastBuzzerTime;
    
    // Beep pattern: 100ms on, 150ms off (total 250ms cycle)
    if (elapsed % 250 < 100) {
        // Buzzer ON
        digitalWrite(BUZZER_PIN, HIGH);
    } else {
        // Buzzer OFF
        digitalWrite(BUZZER_PIN, LOW);
    }
}

/**
 * Stop buzzer immediately
 */
void stopBuzzer() {
    buzzerActive = false;
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("Buzzer stopped.");
}

// ============= Debug Functions =============

/**
 * Print system status to Serial
 */
void printStatus() {
    Serial.println("\n--- System Status ---");
    Serial.println("Current Command: " + String(currentCommand));
    Serial.println("Distance: " + String(currentDistance) + " cm");
    Serial.println("Obstacle Detected: " + String(obstacleDetected ? "YES" : "NO"));
    Serial.println("Buzzer Active: " + String(buzzerActive ? "YES" : "NO"));
    Serial.println("Motor Speed: " + String(MOTOR_SPEED));
    Serial.println("Safe Distance: " + String(SAFE_DISTANCE) + " cm");
}
