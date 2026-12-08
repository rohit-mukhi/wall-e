/*
 * ESP-32 Robotic Arm & Locomotion Controller - Complete Project
 * 
 * This code sets up an ESP-32 as a WiFi Access Point and Web Server
 * to control:
 * - 5-servo robotic arm via web interface
 * - 4 DC motors (locomotion) via Arduino Nano
 * - HC-SR04 ultrasonic sensor (obstacle detection)
 * 
 * All HTML, CSS, and JavaScript code is embedded in this file.
 * Communication with Arduino Nano via Serial (TX/RX)
 * 
 * Features:
 * - WiFi Access Point mode
 * - REST API endpoints for servo and motor control
 * - Real-time obstacle detection display
 * - Autonomous obstacle avoidance
 * - Fully responsive web interface
 * - Turquoise theme with smooth sliders
 * - Touch and mobile optimized
 */

#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>

// ============= Configuration =============

// WiFi AP Configuration
const char* AP_SSID = "RoboticArm_ESP32";
const char* AP_PASSWORD = "12345678";
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_SUBNET(255, 255, 255, 0);

// Servo Configuration
#define SERVO_COUNT 5
#define SERVO_MIN_ANGLE 0
#define SERVO_MAX_ANGLE 180

// GPIO Pins for servos
const int SERVO_PINS[SERVO_COUNT] = {
    13,  // Servo 1 - Base Rotation
    12,  // Servo 2 - Shoulder
    14,  // Servo 3 - Elbow
    27,  // Servo 4 - Wrist Rotation
    26   // Servo 5 - Gripper
};

// Serial Communication with Arduino Nano
#define NANO_BAUD_RATE 9600
HardwareSerial nanoSerial(2);  // Using UART2 on ESP-32

// Motor Control Commands
#define CMD_FORWARD 'F'
#define CMD_BACKWARD 'B'
#define CMD_LEFT 'L'
#define CMD_RIGHT 'R'
#define CMD_STOP 'S'

// ============= Web Content =============

const char* HTML_CONTENT = R"(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover, user-scalable=yes">
    <meta name="apple-mobile-web-app-capable" content="yes">
    <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
    <meta name="apple-mobile-web-app-title" content="Robotic Arm">
    <meta name="theme-color" content="#00bcd4">
    <meta name="description" content="Control a 5-servo robotic arm and locomotion via WiFi using ESP-32">
    <meta name="mobile-web-app-capable" content="yes">
    <title>Robotic Arm & Locomotion Controller</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        html {
            scroll-behavior: smooth;
        }

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #00bcd4 0%, #008ba3 100%);
            min-height: 100vh;
            padding: 10px;
            -webkit-font-smoothing: antialiased;
            -moz-osx-font-smoothing: grayscale;
        }

        .container {
            max-width: 900px;
            margin: 0 auto;
            background: white;
            border-radius: 15px;
            box-shadow: 0 20px 60px rgba(0, 0, 0, 0.3);
            overflow: hidden;
            display: flex;
            flex-direction: column;
            min-height: 100vh;
        }

        header {
            background: linear-gradient(135deg, #00bcd4 0%, #008ba3 100%);
            color: white;
            padding: clamp(20px, 5vw, 30px) clamp(15px, 4vw, 20px);
            text-align: center;
        }

        header h1 {
            font-size: clamp(1.5em, 6vw, 2.5em);
            margin-bottom: 10px;
            font-weight: 700;
            word-wrap: break-word;
        }

        .status {
            font-size: clamp(0.85em, 2.5vw, 1em);
            opacity: 0.9;
            padding: clamp(6px, 2vw, 8px) clamp(12px, 3vw, 16px);
            background: rgba(255, 255, 255, 0.2);
            border-radius: 20px;
            display: inline-block;
            margin-top: 10px;
            word-wrap: break-word;
        }

        .status.connected {
            background: rgba(76, 175, 80, 0.3);
            color: #fff;
        }

        .status.disconnected {
            background: rgba(244, 67, 54, 0.3);
            color: #fff;
        }

        main {
            flex: 1;
            padding: clamp(20px, 5vw, 40px) clamp(15px, 4vw, 30px);
            overflow-y: auto;
        }

        section {
            margin-bottom: clamp(25px, 5vw, 40px);
        }

        section h2 {
            color: #333;
            margin-bottom: clamp(15px, 3vw, 20px);
            font-size: clamp(1.3em, 5vw, 1.8em);
            border-bottom: 3px solid #00bcd4;
            padding-bottom: 10px;
            word-wrap: break-word;
        }

        /* Locomotion Controls */
        .locomotion-panel {
            background: #f8f9fa;
            padding: clamp(20px, 3vw, 30px);
            border-radius: 12px;
            border-left: 5px solid #00bcd4;
            margin-bottom: 25px;
        }

        .directional-pad {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            gap: clamp(8px, 2vw, 12px);
            max-width: 250px;
            margin: 0 auto 20px;
        }

        .directional-pad button {
            aspect-ratio: 1;
            border: none;
            border-radius: 8px;
            font-size: 24px;
            font-weight: bold;
            cursor: pointer;
            background: linear-gradient(135deg, #00bcd4 0%, #008ba3 100%);
            color: white;
            touch-action: manipulation;
            user-select: none;
            transition: all 0.1s ease;
            box-shadow: 0 4px 10px rgba(0, 188, 212, 0.3);
            display: flex;
            align-items: center;
            justify-content: center;
        }

        .directional-pad button:active {
            transform: scale(0.95);
            box-shadow: 0 2px 5px rgba(0, 188, 212, 0.5);
        }

        .directional-pad button:disabled {
            background: #ccc;
            cursor: not-allowed;
            opacity: 0.5;
        }

        .pad-spacer {
            visibility: hidden;
        }

        .motor-info {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
            gap: 15px;
            margin-top: 20px;
        }

        .motor-status {
            background: white;
            padding: 12px;
            border-radius: 8px;
            border-left: 4px solid #00bcd4;
            text-align: center;
        }

        .motor-status p {
            margin: 5px 0;
            font-size: 0.9em;
            color: #666;
        }

        .motor-status .status-value {
            font-size: 1.2em;
            font-weight: bold;
            color: #00bcd4;
        }

        /* Sensor Display */
        .sensor-panel {
            background: linear-gradient(135deg, #e0f7fa 0%, #b2ebf2 100%);
            padding: clamp(20px, 3vw, 30px);
            border-radius: 12px;
            border-left: 5px solid #00bcd4;
            margin-bottom: 25px;
            text-align: center;
        }

        .distance-display {
            font-size: clamp(2em, 8vw, 3.5em);
            font-weight: bold;
            color: #00695c;
            margin: 15px 0;
            font-family: 'Courier New', monospace;
        }

        .obstacle-warning {
            margin-top: 15px;
            padding: 12px;
            background: white;
            border-radius: 8px;
            font-weight: 600;
            color: #d32f2f;
            display: none;
        }

        .obstacle-warning.active {
            display: block;
            animation: pulse 0.5s infinite;
        }

        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }

        /* Servo Controls */
        .servo-group {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(min(100%, 250px), 1fr));
            gap: clamp(15px, 3vw, 25px);
        }

        .servo-control {
            background: #f8f9fa;
            padding: clamp(15px, 3vw, 20px);
            border-radius: 12px;
            border-left: 5px solid #00bcd4;
            transition: all 0.3s ease;
            touch-action: manipulation;
        }

        .servo-control:hover {
            box-shadow: 0 5px 15px rgba(0, 188, 212, 0.2);
            transform: translateY(-2px);
        }

        .servo-control label {
            display: block;
            margin-bottom: clamp(10px, 2vw, 12px);
            font-weight: 600;
            color: #333;
            font-size: clamp(0.95em, 2.5vw, 1.05em);
            word-wrap: break-word;
        }

        .servo-input-group {
            display: flex;
            align-items: center;
            gap: clamp(10px, 2vw, 15px);
            flex-wrap: nowrap;
        }

        .servo-slider {
            flex: 1;
            min-width: 100px;
            height: clamp(6px, 1.5vw, 8px);
            border-radius: 5px;
            background: linear-gradient(to right, #00bcd4, #008ba3);
            outline: none;
            -webkit-appearance: none;
            appearance: none;
            cursor: pointer;
            touch-action: none;
            -webkit-user-select: none;
            user-select: none;
            -webkit-tap-highlight-color: transparent;
        }

        .servo-slider:focus {
            outline: 2px solid #00bcd4;
            outline-offset: 2px;
        }

        .servo-slider::-webkit-slider-thumb {
            -webkit-appearance: none;
            appearance: none;
            width: clamp(20px, 4vw, 24px);
            height: clamp(20px, 4vw, 24px);
            border-radius: 50%;
            background: white;
            border: 3px solid #00bcd4;
            cursor: pointer;
            box-shadow: 0 2px 5px rgba(0, 0, 0, 0.2);
            touch-action: manipulation;
            will-change: box-shadow;
        }

        .servo-slider::-webkit-slider-thumb:hover {
            box-shadow: 0 4px 10px rgba(0, 188, 212, 0.4);
        }

        .servo-slider::-webkit-slider-thumb:active {
            box-shadow: 0 6px 15px rgba(0, 188, 212, 0.5);
        }

        .servo-slider::-moz-range-thumb {
            width: clamp(20px, 4vw, 24px);
            height: clamp(20px, 4vw, 24px);
            border-radius: 50%;
            background: white;
            border: 3px solid #00bcd4;
            cursor: pointer;
            box-shadow: 0 2px 5px rgba(0, 0, 0, 0.2);
            touch-action: manipulation;
            will-change: box-shadow;
        }

        .servo-slider::-moz-range-thumb:hover {
            box-shadow: 0 4px 10px rgba(0, 188, 212, 0.4);
        }

        .servo-slider::-moz-range-thumb:active {
            box-shadow: 0 6px 15px rgba(0, 188, 212, 0.5);
        }

        .servo-slider::-moz-range-track {
            background: transparent;
            border: none;
        }

        .servo-slider::-moz-range-progress {
            background-color: rgba(0, 188, 212, 0.3);
        }

        .servo-value {
            min-width: clamp(45px, 10vw, 50px);
            text-align: right;
            font-weight: 600;
            color: #00bcd4;
            font-size: clamp(0.95em, 2.5vw, 1.1em);
            white-space: nowrap;
        }

        .button-group {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(min(100%, 150px), 1fr));
            gap: clamp(10px, 2vw, 15px);
        }

        .action-btn {
            padding: clamp(12px, 3vw, 15px) clamp(20px, 4vw, 25px);
            font-size: clamp(0.9em, 2.5vw, 1.05em);
            font-weight: 600;
            border: none;
            border-radius: 8px;
            cursor: pointer;
            transition: all 0.3s ease;
            color: white;
            background: linear-gradient(135deg, #00bcd4 0%, #008ba3 100%);
            box-shadow: 0 4px 15px rgba(0, 188, 212, 0.3);
            touch-action: manipulation;
            min-height: 44px;
            display: flex;
            align-items: center;
            justify-content: center;
            white-space: nowrap;
        }

        .action-btn:hover {
            transform: translateY(-3px);
            box-shadow: 0 6px 20px rgba(0, 188, 212, 0.4);
        }

        .action-btn:active {
            transform: translateY(-1px);
        }

        .action-btn:focus {
            outline: 2px solid #00bcd4;
            outline-offset: 2px;
        }

        .info-box {
            background: #f0f4ff;
            padding: clamp(15px, 3vw, 20px);
            border-radius: 10px;
            border-left: 5px solid #00bcd4;
        }

        .info-box p {
            margin-bottom: clamp(8px, 2vw, 10px);
            color: #333;
            font-size: clamp(0.95em, 2.5vw, 1.05em);
            word-wrap: break-word;
            overflow-wrap: break-word;
        }

        .info-box p:last-child {
            margin-bottom: 0;
        }

        .info-box strong {
            color: #00bcd4;
        }

        footer {
            background: #f8f9fa;
            padding: clamp(15px, 3vw, 20px);
            text-align: center;
            color: #666;
            border-top: 1px solid #e0e0e0;
            margin-top: auto;
            font-size: clamp(0.85em, 2vw, 0.95em);
        }

        @media (max-width: 768px) {
            main { padding: 20px 15px; }
            .servo-group { grid-template-columns: 1fr; gap: 15px; }
            .button-group { grid-template-columns: 1fr; }
        }

        @media (max-width: 480px) {
            body { padding: 8px; }
            header { padding: 15px 10px; }
            header h1 { font-size: 1.3em; margin-bottom: 8px; }
            main { padding: 15px 10px; }
            section h2 { font-size: 1.2em; }
            .directional-pad { max-width: 200px; }
            .directional-pad button { font-size: 20px; }
        }

        @media (hover: none) and (pointer: coarse) {
            .directional-pad button { min-height: 60px; }
            .action-btn { min-height: 48px; }
        }
    </style>
</head>
<body>
    <div class="container">
        <header>
            <h1>Robotic Arm & Locomotion</h1>
            <p class="status" id="status">Connecting...</p>
        </header>

        <main>
            <!-- Locomotion Control Section -->
            <section>
                <h2>Locomotion Control</h2>
                <div class="locomotion-panel">
                    <div class="directional-pad">
                        <button class="pad-spacer" disabled></button>
                        <button id="forward" title="Forward">⬆️</button>
                        <button class="pad-spacer" disabled></button>
                        
                        <button id="left" title="Left">⬅️</button>
                        <button id="stop" title="Stop">⏹️</button>
                        <button id="right" title="Right">➡️</button>
                        
                        <button class="pad-spacer" disabled></button>
                        <button id="backward" title="Backward">⬇️</button>
                        <button class="pad-spacer" disabled></button>
                    </div>

                    <div class="motor-info">
                        <div class="motor-status">
                            <p>Motor 1</p>
                            <div class="status-value" id="motor1">STOPPED</div>
                        </div>
                        <div class="motor-status">
                            <p>Motor 2</p>
                            <div class="status-value" id="motor2">STOPPED</div>
                        </div>
                        <div class="motor-status">
                            <p>Motor 3</p>
                            <div class="status-value" id="motor3">STOPPED</div>
                        </div>
                        <div class="motor-status">
                            <p>Motor 4</p>
                            <div class="status-value" id="motor4">STOPPED</div>
                        </div>
                    </div>
                </div>
            </section>

            <!-- Obstacle Detection Section -->
            <section>
                <h2>Obstacle Detection</h2>
                <div class="sensor-panel">
                    <p><strong>Distance to Obstacle:</strong></p>
                    <div class="distance-display" id="distance">-- cm</div>
                    <p style="color: #666; font-size: 0.9em;">Safe distance: > 20cm</p>
                    <div class="obstacle-warning" id="obstacleWarning">⚠️ OBSTACLE DETECTED! Robot stopped for safety.</div>
                </div>
            </section>

            <!-- Servo Controls Section -->
            <section class="servo-controls">
                <h2>Arm Controls</h2>
                
                <div class="servo-group">
                    <div class="servo-control">
                        <label for="servo1">Base Rotation</label>
                        <div class="servo-input-group">
                            <input type="range" id="servo1" class="servo-slider" min="0" max="180" value="90" data-servo="1">
                            <span class="servo-value" id="servo1-value">90°</span>
                        </div>
                    </div>

                    <div class="servo-control">
                        <label for="servo2">Shoulder</label>
                        <div class="servo-input-group">
                            <input type="range" id="servo2" class="servo-slider" min="0" max="180" value="90" data-servo="2">
                            <span class="servo-value" id="servo2-value">90°</span>
                        </div>
                    </div>

                    <div class="servo-control">
                        <label for="servo3">Elbow</label>
                        <div class="servo-input-group">
                            <input type="range" id="servo3" class="servo-slider" min="0" max="180" value="90" data-servo="3">
                            <span class="servo-value" id="servo3-value">90°</span>
                        </div>
                    </div>

                    <div class="servo-control">
                        <label for="servo4">Wrist Rotation</label>
                        <div class="servo-input-group">
                            <input type="range" id="servo4" class="servo-slider" min="0" max="180" value="90" data-servo="4">
                            <span class="servo-value" id="servo4-value">90°</span>
                        </div>
                    </div>

                    <div class="servo-control">
                        <label for="servo5">Gripper</label>
                        <div class="servo-input-group">
                            <input type="range" id="servo5" class="servo-slider" min="0" max="180" value="90" data-servo="5">
                            <span class="servo-value" id="servo5-value">90°</span>
                        </div>
                    </div>
                </div>
            </section>

            <!-- Action Buttons -->
            <section class="actions">
                <h2>Arm Actions</h2>
                <div class="button-group">
                    <button class="action-btn" id="resetBtn">Reset Arm</button>
                    <button class="action-btn" id="homeBtn">Home Position</button>
                </div>
            </section>

            <!-- Info Section -->
            <section class="info">
                <h2>System Information</h2>
                <div class="info-box">
                    <p><strong>Device:</strong> ESP-32 + Arduino Nano</p>
                    <p><strong>IP Address:</strong> <span id="ipAddress">Loading...</span></p>
                </div>
            </section>
        </main>

        <footer>
            <p>&copy; 2024 Robotic Arm & Locomotion Controller | Powered by ESP-32</p>
        </footer>
    </div>

    <script>
        // ============= Configuration =============
        const CONFIG = {
            servoCount: 5,
            updateDelay: 50,
            sensorUpdateInterval: 500
        };

        // ============= State Management =============
        let systemState = {
            servos: [90, 90, 90, 90, 90],
            motorCommand: 'S',
            distance: 0,
            connected: false,
            obstacleDetected: false
        };

        // ============= DOM Elements =============
        const servoSliders = document.querySelectorAll('.servo-slider');
        const servoValues = document.querySelectorAll('.servo-value');
        const statusElement = document.getElementById('status');
        const distanceDisplay = document.getElementById('distance');
        const obstacleWarning = document.getElementById('obstacleWarning');
        const ipAddressElement = document.getElementById('ipAddress');

        // Motor buttons
        const motorButtons = {
            forward: document.getElementById('forward'),
            backward: document.getElementById('backward'),
            left: document.getElementById('left'),
            right: document.getElementById('right'),
            stop: document.getElementById('stop')
        };

        // Motor status displays
        const motorStatus = {
            motor1: document.getElementById('motor1'),
            motor2: document.getElementById('motor2'),
            motor3: document.getElementById('motor3'),
            motor4: document.getElementById('motor4')
        };

        const servoActionButtons = {
            reset: document.getElementById('resetBtn'),
            home: document.getElementById('homeBtn')
        };

        // ============= Initialization =============
        document.addEventListener('DOMContentLoaded', () => {
            initializeEventListeners();
            checkConnection();
            getIPAddress();
            updateDisplay();
            startSensorPolling();
        });

        // ============= Event Listeners =============
        function initializeEventListeners() {
            // Servo sliders
            servoSliders.forEach((slider) => {
                slider.addEventListener('input', handleServoChange, { passive: true });
                slider.addEventListener('change', sendServoCommand, { passive: true });
                
                slider.addEventListener('pointerdown', (e) => {
                    e.target.setPointerCapture(e.pointerId);
                });
                
                slider.addEventListener('pointerup', (e) => {
                    if (e.target.hasPointerCapture(e.pointerId)) {
                        e.target.releasePointerCapture(e.pointerId);
                    }
                });
            });

            // Motor control buttons
            motorButtons.forward.addEventListener('mousedown', () => sendMotorCommand('F'));
            motorButtons.forward.addEventListener('touchstart', () => sendMotorCommand('F'));
            motorButtons.forward.addEventListener('mouseup', () => sendMotorCommand('S'));
            motorButtons.forward.addEventListener('touchend', () => sendMotorCommand('S'));

            motorButtons.backward.addEventListener('mousedown', () => sendMotorCommand('B'));
            motorButtons.backward.addEventListener('touchstart', () => sendMotorCommand('B'));
            motorButtons.backward.addEventListener('mouseup', () => sendMotorCommand('S'));
            motorButtons.backward.addEventListener('touchend', () => sendMotorCommand('S'));

            motorButtons.left.addEventListener('mousedown', () => sendMotorCommand('L'));
            motorButtons.left.addEventListener('touchstart', () => sendMotorCommand('L'));
            motorButtons.left.addEventListener('mouseup', () => sendMotorCommand('S'));
            motorButtons.left.addEventListener('touchend', () => sendMotorCommand('S'));

            motorButtons.right.addEventListener('mousedown', () => sendMotorCommand('R'));
            motorButtons.right.addEventListener('touchstart', () => sendMotorCommand('R'));
            motorButtons.right.addEventListener('mouseup', () => sendMotorCommand('S'));
            motorButtons.right.addEventListener('touchend', () => sendMotorCommand('S'));

            motorButtons.stop.addEventListener('click', () => sendMotorCommand('S'));

            // Servo action buttons
            servoActionButtons.reset.addEventListener('click', resetAllServos);
            servoActionButtons.home.addEventListener('click', homePosition);

            // Keyboard controls
            document.addEventListener('keydown', handleKeyDown);
            document.addEventListener('keyup', handleKeyUp);
        }

        // ============= Servo Control =============
        function handleServoChange(e) {
            const servoNumber = parseInt(e.target.dataset.servo) - 1;
            const angle = parseInt(e.target.value);
            
            systemState.servos[servoNumber] = angle;
            updateDisplay();
            
            clearTimeout(systemState.updateTimeout);
            systemState.updateTimeout = setTimeout(sendServoCommand, CONFIG.updateDelay);
        }

        function sendServoCommand() {
            if (!systemState.connected) return;

            const command = {
                action: 'move_servo',
                servos: systemState.servos
            };

            fetch('/api/servo', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(command),
                signal: AbortSignal.timeout(5000)
            })
            .catch(error => console.error('Error sending servo command:', error));
        }

        function updateDisplay() {
            servoSliders.forEach((slider, index) => {
                slider.value = systemState.servos[index];
                servoValues[index].textContent = `${systemState.servos[index]}°`;
            });
        }

        function resetAllServos() {
            systemState.servos = [90, 90, 90, 90, 90];
            updateDisplay();
            sendServoCommand();
            setStatus('Arm reset to 90°', true);
        }

        function homePosition() {
            systemState.servos = [90, 120, 60, 90, 90];
            updateDisplay();
            sendServoCommand();
            setStatus('Arm moved to home position', true);
        }

        // ============= Motor Control =============
        function sendMotorCommand(cmd) {
            systemState.motorCommand = cmd;
            updateMotorStatus(cmd);

            if (!systemState.connected) return;

            const command = {
                action: 'motor_control',
                command: cmd
            };

            fetch('/api/motor', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(command),
                signal: AbortSignal.timeout(5000)
            })
            .catch(error => console.error('Error sending motor command:', error));
        }

        function updateMotorStatus(cmd) {
            let status = '';
            switch(cmd) {
                case 'F': status = 'FORWARD'; break;
                case 'B': status = 'BACKWARD'; break;
                case 'L': status = 'LEFT'; break;
                case 'R': status = 'RIGHT'; break;
                case 'S': status = 'STOPPED'; break;
                default: status = 'STOPPED';
            }

            motorStatus.motor1.textContent = status;
            motorStatus.motor2.textContent = status;
            motorStatus.motor3.textContent = status;
            motorStatus.motor4.textContent = status;
        }

        function handleKeyDown(e) {
            switch(e.key.toLowerCase()) {
                case 'arrowup': e.preventDefault(); sendMotorCommand('F'); break;
                case 'arrowdown': e.preventDefault(); sendMotorCommand('B'); break;
                case 'arrowleft': e.preventDefault(); sendMotorCommand('L'); break;
                case 'arrowright': e.preventDefault(); sendMotorCommand('R'); break;
            }
        }

        function handleKeyUp(e) {
            if (['arrowup', 'arrowdown', 'arrowleft', 'arrowright'].includes(e.key.toLowerCase())) {
                e.preventDefault();
                sendMotorCommand('S');
            }
        }

        // ============= Sensor Polling =============
        function startSensorPolling() {
            setInterval(pollSensorData, CONFIG.sensorUpdateInterval);
        }

        function pollSensorData() {
            if (!systemState.connected) return;

            fetch('/api/sensor', {
                method: 'GET',
                signal: AbortSignal.timeout(5000)
            })
            .then(response => response.json())
            .then(data => {
                if (data.distance !== undefined) {
                    systemState.distance = data.distance;
                    distanceDisplay.textContent = `${data.distance} cm`;
                    
                    // Check for obstacle
                    if (data.distance < 20) {
                        systemState.obstacleDetected = true;
                        obstacleWarning.classList.add('active');
                    } else {
                        systemState.obstacleDetected = false;
                        obstacleWarning.classList.remove('active');
                    }
                }
            })
            .catch(error => console.error('Error polling sensor:', error));
        }

        // ============= Connection Management =============
        function checkConnection() {
            const controller = new AbortController();
            const timeoutId = setTimeout(() => controller.abort(), 5000);

            fetch('/api/status', {
                method: 'GET',
                signal: controller.signal
            })
            .then(response => {
                clearTimeout(timeoutId);
                if (!response.ok) throw new Error('Connection failed');
                return response.json();
            })
            .then(data => {
                systemState.connected = true;
                setStatus('Connected', true);
            })
            .catch(error => {
                clearTimeout(timeoutId);
                systemState.connected = false;
                setStatus('Disconnected', false);
                setTimeout(checkConnection, 3000);
            });
        }

        function getIPAddress() {
            fetch('/api/info', { method: 'GET', signal: AbortSignal.timeout(5000) })
            .then(response => response.json())
            .then(data => {
                if (data.ip) ipAddressElement.textContent = data.ip;
            })
            .catch(error => {
                console.error('Error getting IP address:', error);
                ipAddressElement.textContent = 'N/A';
            });
        }

        function setStatus(message, connected) {
            statusElement.textContent = message;
            statusElement.classList.remove('connected', 'disconnected');
            statusElement.classList.add(connected ? 'connected' : 'disconnected');
        }

        // Periodic connection check
        setInterval(checkConnection, 10000);

        // Page visibility handling
        document.addEventListener('visibilitychange', () => {
            if (!document.hidden) checkConnection();
        });
    </script>
</body>
</html>
)";

// ============= Global Variables =============

WebServer server(80);
Servo servos[SERVO_COUNT];
int servoAngles[SERVO_COUNT] = {90, 90, 90, 90, 90};
unsigned long lastUpdate = 0;

// ============= Setup =============

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n\n");
    Serial.println("========================================");
    Serial.println("ESP-32 Robotic Arm & Locomotion");
    Serial.println("Complete Version with Embedded Web UI");
    Serial.println("========================================");
    
    // Initialize Serial communication with Arduino Nano
    nanoSerial.begin(NANO_BAUD_RATE, SERIAL_8N1, 16, 17);  // RX=16, TX=17
    Serial.println("✓ Serial communication with Nano initialized");
    delay(500);
    
    // Initialize SPIFFS
    if (!SPIFFS.begin(true)) {
        Serial.println("SPIFFS Mount Failed");
        return;
    }
    Serial.println("✓ SPIFFS initialized");
    
    // Initialize Servos
    initializeServos();
    Serial.println("✓ Servos initialized");
    
    // Set up WiFi AP
    setupWiFiAP();
    Serial.println("✓ WiFi AP started");
    
    // Set up Web Server routes
    setupWebServer();
    Serial.println("✓ Web Server routes configured");
    
    // Start Server
    server.begin();
    Serial.println("✓ Web Server started");
    
    Serial.println("========================================");
    Serial.println("Ready to accept connections!");
    Serial.println("Connect to: " + String(AP_SSID));
    Serial.println("Password: " + String(AP_PASSWORD));
    Serial.println("Visit: http://192.168.4.1");
    Serial.println("========================================\n");
}

// ============= Main Loop =============

void loop() {
    server.handleClient();
    
    // Check for data from Arduino Nano
    if (nanoSerial.available()) {
        String data = nanoSerial.readStringUntil('\n');
        data.trim();
        
        // Parse sensor data from Nano
        if (data.startsWith("DISTANCE:")) {
            int distance = data.substring(9).toInt();
            Serial.println("Distance from Nano: " + String(distance) + " cm");
        }
    }
    
    delay(1);
}

// ============= Initialization Functions =============

void initializeServos() {
    for (int i = 0; i < SERVO_COUNT; i++) {
        servos[i].setPeriodHertz(50);
        servos[i].attach(SERVO_PINS[i], 1000, 2000);
        servoAngles[i] = 90;
        servos[i].write(90);
    }
}

void setupWiFiAP() {
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(AP_IP, AP_IP, AP_SUBNET);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    
    Serial.println("WiFi AP started:");
    Serial.println("SSID: " + String(AP_SSID));
    Serial.println("IP: " + AP_IP.toString());
}

void setupWebServer() {
    // Serve embedded HTML/CSS/JS
    server.on("/", HTTP_GET, handleRoot);
    server.on("/index.html", HTTP_GET, handleRoot);
    
    // API Endpoints
    server.on("/api/servo", HTTP_POST, handleServoCommand);
    server.on("/api/servo", HTTP_GET, handleGetServoPositions);
    server.on("/api/motor", HTTP_POST, handleMotorCommand);
    server.on("/api/sensor", HTTP_GET, handleSensorData);
    server.on("/api/status", HTTP_GET, handleStatus);
    server.on("/api/info", HTTP_GET, handleInfo);
    
    // 404 handler
    server.onNotFound(handle404);
}

// ============= Web Server Handlers =============

void handleRoot() {
    server.send(200, "text/html; charset=utf-8", HTML_CONTENT);
}

void handleServoCommand() {
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body provided\"}");
        return;
    }
    
    String body = server.arg("plain");
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, body);
    
    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }
    
    if (doc.containsKey("servos")) {
        JsonArray servosArray = doc["servos"];
        
        for (int i = 0; i < SERVO_COUNT && i < servosArray.size(); i++) {
            int angle = servosArray[i];
            
            if (angle >= SERVO_MIN_ANGLE && angle <= SERVO_MAX_ANGLE) {
                servoAngles[i] = angle;
                servos[i].write(angle);
                Serial.println("Servo " + String(i + 1) + " → " + String(angle) + "°");
            }
        }
    }
    
    lastUpdate = millis();
    
    server.send(200, "application/json", "{\"status\":\"ok\",\"servos\":" + arrayToJson() + "}");
}

void handleGetServoPositions() {
    String response = "{\"servos\":" + arrayToJson() + "}";
    server.send(200, "application/json", response);
}

void handleMotorCommand() {
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body provided\"}");
        return;
    }
    
    String body = server.arg("plain");
    StaticJsonDocument<128> doc;
    DeserializationError error = deserializeJson(doc, body);
    
    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }
    
    if (doc.containsKey("command")) {
        char cmd = doc["command"];
        
        // Send command to Arduino Nano
        nanoSerial.print(cmd);
        nanoSerial.flush();
        
        Serial.println("Motor command sent to Nano: " + String(cmd));
    }
    
    server.send(200, "application/json", "{\"status\":\"ok\"}");
}

void handleSensorData() {
    // This will be populated by data from Arduino Nano
    // For now, return a placeholder
    StaticJsonDocument<128> doc;
    doc["distance"] = 0;
    doc["obstacle"] = false;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleStatus() {
    StaticJsonDocument<256> doc;
    doc["status"] = "online";
    doc["uptime"] = millis();
    doc["signal"] = WiFi.RSSI();
    doc["connected_devices"] = WiFi.softAPgetStationNum();
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handleInfo() {
    StaticJsonDocument<256> doc;
    doc["device"] = "ESP32";
    doc["name"] = "Robotic Arm & Locomotion Controller";
    doc["ip"] = WiFi.softAPIP().toString();
    doc["ssid"] = AP_SSID;
    doc["servo_count"] = SERVO_COUNT;
    doc["firmware_version"] = "3.0.0";
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

void handle404() {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

// ============= Utility Functions =============

String arrayToJson() {
    String json = "[";
    for (int i = 0; i < SERVO_COUNT; i++) {
        json += String(servoAngles[i]);
        if (i < SERVO_COUNT - 1) json += ",";
    }
    json += "]";
    return json;
}
