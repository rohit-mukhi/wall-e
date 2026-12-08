/*
 * Arduino Nano - Motor & Sensor Controller (IMPROVED)
 * 
 * Critical Fixes Applied:
 * - Upgraded baud rate to 115200
 * - Added command validation
 * - Proper error checking
 * - Improved buzzer state machine
 * - Motor command echo verification
 */

// ============= Pin Configuration =============

#define IN1 8
#define IN2 9
#define IN3 10
#define IN4 11
#define ENA 7
#define ENB 12

#define TRIG_PIN 5
#define ECHO_PIN 6
#define BUZZER_PIN 4

// ============= Configuration =============

#define MOTOR_SPEED 255
#define SAFE_DISTANCE 20
#define SENSOR_READ_INTERVAL 100
#define NANO_BAUD_RATE 115200  // UPGRADED from 9600

// ============= Global Variables =============

unsigned long lastSensorRead = 0;
unsigned long lastDistanceUpdate = 0;
unsigned long lastBuzzerTime = 0;
int currentDistance = 0;
boolean obstacleDetected = false;
boolean buzzerActive = false;
char currentCommand = 'S';
char lastAcknowledgedCommand = 'S';

// ============= Setup =============

void setup() {
    Serial.begin(NANO_BAUD_RATE);
    delay(500);
    
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);
    pinMode(ENA, OUTPUT);
    pinMode(ENB, OUTPUT);
    
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    
    stopAllMotors();
    
    Serial.println("Arduino Nano - Motor & Sensor Controller");
    Serial.println("Status: Ready");
}

// ============= Main Loop =============

void loop() {
    // Check for commands from ESP-32
    if (Serial.available()) {
        char cmd = Serial.read();
        
        // Validate command
        if (cmd == 'F' || cmd == 'B' || cmd == 'L' || cmd == 'R' || cmd == 'S') {
            currentCommand = cmd;
            lastAcknowledgedCommand = cmd;
            
            // Send acknowledgement
            Serial.print("ACK:");
            Serial.println(cmd);
            Serial.println("Command executed: " + String(cmd));
        } else {
            Serial.println("ERR:Invalid command: " + String(cmd));
        }
    }
    
    // Read sensor periodically
    if (millis() - lastSensorRead >= SENSOR_READ_INTERVAL) {
        currentDistance = getDistance();
        lastSensorRead = millis();
        
        // Send distance data every 500ms
        if (millis() - lastDistanceUpdate >= 500) {
            Serial.print("DISTANCE:");
            Serial.println(currentDistance);
            lastDistanceUpdate = millis();
        }
        
        // Check for obstacle
        if (currentDistance < SAFE_DISTANCE && currentDistance > 0) {
            if (!obstacleDetected) {
                obstacleDetected = true;
                Serial.println("OBSTACLE_DETECTED");
                stopAllMotors();
                triggerBuzzer();
            } else {
                updateBuzzer();
            }
        } else {
            if (obstacleDetected) {
                obstacleDetected = false;
                stopBuzzer();
                Serial.println("OBSTACLE_CLEARED");
            }
        }
    }
    
    // Execute motor command if no obstacle
    if (!obstacleDetected) {
        executeMotorCommand(currentCommand);
    }
    
    delay(10);
}

// ============= Motor Control =============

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

void moveForward() {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, MOTOR_SPEED);
    
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, MOTOR_SPEED);
}

void moveBackward() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(ENA, MOTOR_SPEED);
    
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENB, MOTOR_SPEED);
}

void turnLeft() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
    
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, MOTOR_SPEED);
}

void turnRight() {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, MOTOR_SPEED);
    
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
}

void stopAllMotors() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
    
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
}

// ============= Sensor Functions =============

int getDistance() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    
    long duration = pulseIn(ECHO_PIN, HIGH, 30000);
    int distance = (duration * 0.034) / 2;
    
    if (distance > 0 && distance < 400) {
        return distance;
    }
    return 0;
}

// ============= Buzzer Functions =============

void triggerBuzzer() {
    buzzerActive = true;
    lastBuzzerTime = millis();
}

void updateBuzzer() {
    if (!buzzerActive) return;
    
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - lastBuzzerTime;
    
    if (elapsed % 250 < 100) {
        digitalWrite(BUZZER_PIN, HIGH);
    } else {
        digitalWrite(BUZZER_PIN, LOW);
    }
}

void stopBuzzer() {
    buzzerActive = false;
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("Buzzer stopped");
}
