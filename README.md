# Robotic Arm & Locomotion Controller

A complete IoT-based robotic control system using ESP-32 and Arduino Nano with a responsive web interface.

## System Architecture

```
┌─────────────────────────────────────────────────────┐
│          ESP-32 (WiFi Access Point)                 │
│  ┌─────────────────────────────────────────────┐   │
│  │  Web Server (Port 80)                       │   │
│  │  - Hosts responsive web interface           │   │
│  │  - REST API endpoints                       │   │
│  │  - 5 Servo controls (Robotic Arm)           │   │
│  │  - Motor commands (Locomotion)              │   │
│  │  - Sensor data display (Obstacle Detection) │   │
│  └─────────────────────────────────────────────┘   │
│           ↕ Serial Communication (9600 baud)      │
│  ┌─────────────────────────────────────────────┐   │
│  │  Arduino Nano Motor & Sensor Controller     │   │
│  │  ┌─────────────────────────────────────┐   │   │
│  │  │ L298N Motor Driver (4 DC Motors)    │   │   │
│  │  │ - Forward, Backward, Left, Right    │   │   │
│  │  │ - Autonomous Obstacle Avoidance     │   │   │
│  │  └─────────────────────────────────────┘   │   │
│  │  ┌─────────────────────────────────────┐   │   │
│  │  │ HC-SR04 Ultrasonic Sensor           │   │   │
│  │  │ - Real-time distance measurement    │   │   │
│  │  │ - Safety threshold: 20cm            │   │   │
│  │  └─────────────────────────────────────┘   │   │
│  └─────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────┘
         ↕ WiFi Connection
   ┌──────────────────┐
   │  Web Browser     │
   │  (Mobile/Desktop)│
   │  Responsive UI   │
   └──────────────────┘
```

## Features

### ESP-32 Features
- WiFi Access Point (No internet required)
- Embedded web server with responsive design
- REST API for servo and motor control
- Real-time sensor data streaming
- Autonomous motor control

### Arduino Nano Features
- Controls 4 DC motors via L298N driver
- Reads HC-SR04 ultrasonic sensor
- Implements obstacle avoidance logic
- Serial communication with ESP-32
- Constant motor speed (5V)

### Web Interface Features
- 🕹️ **Directional Pad** - Intuitive motor control
- 📱 **Responsive Design** - Works on phones, tablets, and desktops
- 🤖 **5 Servo Controls** - Independent arm joint control
- 📏 **Obstacle Detection Display** - Real-time distance measurements
- ⚠️ **Obstacle Warning** - Visual alert when obstacle detected
- 🎨 **Turquoise Theme** - Modern, eye-friendly interface
- ⌨️ **Keyboard Support** - Arrow keys for motor control
- 🔄 **Auto-Reconnect** - Automatically reconnects if connection drops

## Hardware Requirements

### ESP-32
- ESP32 Development Board
- 5 Servo motors (3.3V or with voltage regulator)
- USB cable for programming

### Arduino Nano
- Arduino Nano (CH340 or FT232RL)
- L298N Motor Driver Module
- 4 DC Motors (5V)
- HC-SR04 Ultrasonic Sensor
- Power supply (5V, sufficient for 4 motors)
- USB cable for programming

### Wiring

#### ESP-32 to Servos
```
GPIO 13 → Servo 1 (Base Rotation)
GPIO 12 → Servo 2 (Shoulder)
GPIO 14 → Servo 3 (Elbow)
GPIO 27 → Servo 4 (Wrist Rotation)
GPIO 26 → Servo 5 (Gripper)
GND → All servo GND
5V → All servo VCC (through voltage regulator)
```

#### ESP-32 to Arduino Nano (Serial)
```
ESP-32 GPIO 17 (TX) → Arduino Nano Pin 0 (RX)
ESP-32 GPIO 16 (RX) → Arduino Nano Pin 1 (TX)
ESP-32 GND → Arduino Nano GND
```

#### Arduino Nano to L298N Motor Driver
```
IN1 (Pin 2)  → L298N IN1 (Motor 1 & 2 direction)
IN2 (Pin 3)  → L298N IN2 (Motor 1 & 2 direction)
IN3 (Pin 4)  → L298N IN3 (Motor 3 & 4 direction)
IN4 (Pin 5)  → L298N IN4 (Motor 3 & 4 direction)
ENA (Pin 6)  → L298N ENA (Motor 1 & 2 speed PWM)
ENB (Pin 10) → L298N ENB (Motor 3 & 4 speed PWM)
```

#### Arduino Nano to HC-SR04 Sensor
```
TRIG (Pin 7) → HC-SR04 TRIG
ECHO (Pin 8) → HC-SR04 ECHO
5V  → HC-SR04 VCC
GND → HC-SR04 GND
```

#### Arduino Nano to L298N Motor Driver Power
```
L298N IN1 Motor 1 & 2  → DC Motors (Left side)
L298N IN2 Motor 3 & 4  → DC Motors (Right side)
L298N GND → Common GND
L298N +5V → Power supply
```

## Software Installation

### ESP-32 Setup

1. **Install Arduino IDE** if not already installed
2. **Install ESP-32 Board Support**:
   - File → Preferences
   - Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Tools → Board Manager → Search "ESP32" → Install

3. **Install Required Libraries**:
   - Sketch → Include Library → Manage Libraries
   - Search and install:
     - `ArduinoJson` by Benoit Blanchon
     - `ESP32Servo` by John K. Bennett

4. **Configure Board Settings**:
   - Board: ESP32 Dev Module
   - Upload Speed: 115200
   - CPU Frequency: 80 MHz
   - Flash Size: 4 MB
   - Partition Scheme: Default
   - Core Debug Level: None

5. **Upload Code**:
   - Open `robotic_arm_complete.ino`
   - Select the correct COM port
   - Click Upload

### Arduino Nano Setup

1. **Select Board**:
   - Tools → Board → Arduino AVR Boards → Arduino Nano
   - Processor: ATmega328P (or ATmega328P (Old Bootloader) if needed)

2. **Configure Upload Settings**:
   - Upload Speed: 115200

3. **Upload Code**:
   - Open `arduino_nano_motors.ino`
   - Select the correct COM port
   - Click Upload

## Operation

### Connecting to the Robot

1. **Power on the ESP-32** and Arduino Nano
2. **Connect to WiFi**:
   - Network: `RoboticArm_ESP32`
   - Password: `12345678`
3. **Open Web Browser**:
   - Navigate to: `http://192.168.4.1`
4. **Wait for Connection**:
   - Status indicator will show "Connected" (green)
   - Sensor distance will display real-time measurements

### Web Interface Controls

#### Locomotion Section
- **⬆️ Forward Button**: Press to move forward
- **⬇️ Backward Button**: Press to move backward
- **⬅️ Left Button**: Press to turn left
- **➡️ Right Button**: Press to turn right
- **⏹️ Stop Button**: Press to stop immediately

**Keyboard Support**:
- Arrow Up → Forward
- Arrow Down → Backward
- Arrow Left → Left
- Arrow Right → Right

#### Obstacle Detection Section
- **Distance Display**: Shows real-time distance to nearest obstacle
- **Obstacle Warning**: Appears when distance < 20cm
- **Auto-Stop**: Robot stops automatically if obstacle detected

#### Arm Control Section
- **Servo Sliders**: Adjust each joint independently
- **Reset Button**: Returns all servos to 90°
- **Home Button**: Moves arm to predefined home position

## Motor Control Logic

### Speed Control
- All motors run at constant speed (PWM value: 255/full speed)
- Adjust `MOTOR_SPEED` in `arduino_nano_motors.ino` to change speed

### Direction Control

**Forward**: Both left and right motors move forward
```
Motor 1 & 2: HIGH, LOW  → Forward
Motor 3 & 4: HIGH, LOW  → Forward
```

**Backward**: Both left and right motors move backward
```
Motor 1 & 2: LOW, HIGH  → Backward
Motor 3 & 4: LOW, HIGH  → Backward
```

**Left Turn**: Right motors forward, left motors stop
```
Motor 1 & 2: LOW, LOW   → Stop
Motor 3 & 4: HIGH, LOW  → Forward (turning right side)
```

**Right Turn**: Left motors forward, right motors stop
```
Motor 1 & 2: HIGH, LOW  → Forward (turning left side)
Motor 3 & 4: LOW, LOW   → Stop
```

## Obstacle Avoidance Logic

1. HC-SR04 sensor continuously reads distance
2. If distance < 20cm (safe distance threshold):
   - `obstacleDetected` flag is set to TRUE
   - All motors are stopped immediately
   - Even if button is pressed, motors remain stopped
3. If distance > 20cm:
   - `obstacleDetected` flag is set to FALSE
   - Motors respond normally to commands

## REST API Endpoints

### Servo Control
```
POST /api/servo
Body: {"action":"move_servo","servos":[90,90,90,90,90]}
Response: {"status":"ok","servos":[90,90,90,90,90]}
```

### Motor Control
```
POST /api/motor
Body: {"action":"motor_control","command":"F"}
Commands: F=Forward, B=Backward, L=Left, R=Right, S=Stop
Response: {"status":"ok"}
```

### Sensor Data
```
GET /api/sensor
Response: {"distance":25,"obstacle":false}
```

### System Status
```
GET /api/status
Response: {"status":"online","uptime":12345,"signal":-45,"connected_devices":1}
```

### Device Info
```
GET /api/info
Response: {"device":"ESP32","ip":"192.168.4.1","servo_count":5,"firmware_version":"3.0.0"}
```

## Troubleshooting

### ESP-32 Issues

**Problem**: Can't upload code to ESP-32
- Solution: Hold BOOT button while uploading
- Check USB cable is working (try different port)
- Install CH340 drivers if using cheap ESP-32 clone

**Problem**: WiFi doesn't appear
- Solution: Wait 30 seconds after power-on
- Check SSID and password in serial monitor

**Problem**: Web page doesn't load
- Solution: Check IP address in serial monitor (should be 192.168.4.1)
- Ensure you're connected to `RoboticArm_ESP32` WiFi

### Arduino Nano Issues

**Problem**: Motors don't respond
- Solution: Check L298N wiring
- Verify motor power supply is connected
- Check serial communication (open serial monitor at 9600 baud)

**Problem**: Sensor not reading distance
- Solution: Check HC-SR04 wiring
- Verify trigger and echo pins are not connected to other devices
- Test sensor with simple distance reading code

**Problem**: Arduino Nano not communicating with ESP-32
- Solution: Cross-check RX/TX pins
- Verify serial baud rate is 9600
- Check ESP-32 serial port configuration

## Customization

### Change WiFi Credentials
In `robotic_arm_complete.ino`, modify:
```cpp
const char* AP_SSID = "RoboticArm_ESP32";
const char* AP_PASSWORD = "12345678";
```

### Change Motor Speed
In `arduino_nano_motors.ino`, modify:
```cpp
#define MOTOR_SPEED 255  // 0-255 (255 = full speed)
```

### Change Obstacle Threshold
In `arduino_nano_motors.ino`, modify:
```cpp
#define SAFE_DISTANCE 20  // centimeters
```

### Change Servo GPIO Pins
In `robotic_arm_complete.ino`, modify:
```cpp
const int SERVO_PINS[SERVO_COUNT] = {
    13,  // Servo 1 - Base Rotation
    12,  // Servo 2 - Shoulder
    14,  // Servo 3 - Elbow
    27,  // Servo 4 - Wrist Rotation
    26   // Servo 5 - Gripper
};
```

## Tips & Best Practices

1. **Power Supply**: Use a separate power supply for motors (minimum 2A for 4 motors)
2. **GND Connection**: Always connect GND between ESP-32, Arduino, and L298N
3. **Servo Power**: Consider using a voltage regulator for servo power (3.3V-5V)
4. **Testing**: Test each component individually before full integration
5. **Serial Monitor**: Use serial monitor for debugging (115200 baud for ESP-32, 9600 for Nano)
6. **WiFi Range**: Typical range is 10-20 meters from ESP-32
7. **Motor Direction**: Test motor direction before final assembly

## License

This project is provided as-is for educational and personal use.

## Support

For issues or questions:
1. Check the troubleshooting section
2. Review the hardware wiring diagram
3. Test individual components separately
4. Check serial monitor output for debug messages
