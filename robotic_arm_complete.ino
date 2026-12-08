/*
 * ESP-32 Robotic Arm Controller - Complete Project
 * 
 * This code sets up an ESP-32 as a WiFi Access Point and Web Server
 * to control a 5-servo robotic arm via a web interface.
 * 
 * All HTML, CSS, and JavaScript code is embedded in this file.
 * The web files are stored in SPIFFS (SPI Flash File System).
 * 
 * Features:
 * - WiFi Access Point mode
 * - REST API endpoints for servo control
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

// GPIO Pins for servos (adjust based on your ESP-32 board)
const int SERVO_PINS[SERVO_COUNT] = {
    13,  // Servo 1 - Base Rotation
    12,  // Servo 2 - Shoulder
    14,  // Servo 3 - Elbow
    27,  // Servo 4 - Wrist Rotation
    26   // Servo 5 - Gripper
};

// ============= Web Content =============
// All HTML, CSS, and JavaScript embedded as strings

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
    <meta name="description" content="Control a 5-servo robotic arm via WiFi using ESP-32">
    <meta name="mobile-web-app-capable" content="yes">
    <title>Robotic Arm Controller</title>
    <style>
        /* General Styles */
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

        /* Header */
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

        /* Main Content */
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

        .servo-control:active {
            transform: translateY(0);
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
            will-change: box-shadow, transform;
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

        /* Action Buttons */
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

        /* Info Section */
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

        /* Footer */
        footer {
            background: #f8f9fa;
            padding: clamp(15px, 3vw, 20px);
            text-align: center;
            color: #666;
            border-top: 1px solid #e0e0e0;
            margin-top: auto;
            font-size: clamp(0.85em, 2vw, 0.95em);
        }

        /* Tablet and Medium Devices (768px and below) */
        @media (max-width: 768px) {
            .container {
                border-radius: 10px;
                min-height: auto;
            }

            main {
                padding: 20px 15px;
            }

            .servo-group {
                grid-template-columns: 1fr;
                gap: 15px;
            }

            .button-group {
                grid-template-columns: 1fr;
            }

            .servo-control {
                padding: 15px;
            }

            .servo-input-group {
                gap: 12px;
            }
        }

        /* Mobile Devices (480px and below) */
        @media (max-width: 480px) {
            body {
                padding: 8px;
            }

            .container {
                border-radius: 8px;
                box-shadow: 0 10px 30px rgba(0, 0, 0, 0.2);
            }

            header {
                padding: 15px 10px;
            }

            header h1 {
                font-size: 1.3em;
                margin-bottom: 8px;
            }

            .status {
                font-size: 0.8em;
                padding: 5px 10px;
                margin-top: 8px;
            }

            main {
                padding: 15px 10px;
            }

            section h2 {
                font-size: 1.2em;
                margin-bottom: 12px;
                padding-bottom: 8px;
            }

            .servo-group {
                grid-template-columns: 1fr;
                gap: 12px;
            }

            .servo-control {
                padding: 12px;
                border-left-width: 4px;
            }

            .servo-control label {
                margin-bottom: 8px;
                font-size: 0.95em;
            }

            .servo-input-group {
                gap: 10px;
                flex-wrap: wrap;
            }

            .servo-slider {
                min-width: 80px;
                height: 6px;
            }

            .servo-slider::-webkit-slider-thumb {
                width: 20px;
                height: 20px;
                border-width: 2px;
            }

            .servo-slider::-moz-range-thumb {
                width: 20px;
                height: 20px;
                border-width: 2px;
            }

            .servo-value {
                min-width: 45px;
                font-size: 0.95em;
            }

            .button-group {
                grid-template-columns: 1fr;
                gap: 10px;
            }

            .action-btn {
                padding: 12px 15px;
                font-size: 0.95em;
                min-height: 40px;
            }

            .info-box {
                padding: 12px;
                border-left-width: 4px;
            }

            .info-box p {
                margin-bottom: 8px;
                font-size: 0.95em;
            }

            footer {
                padding: 12px;
                font-size: 0.8em;
            }
        }

        /* Small Mobile Devices (360px and below) */
        @media (max-width: 360px) {
            body {
                padding: 5px;
            }

            header {
                padding: 12px 8px;
            }

            header h1 {
                font-size: 1.1em;
            }

            main {
                padding: 12px 8px;
            }

            section h2 {
                font-size: 1.05em;
                margin-bottom: 10px;
            }

            .servo-control {
                padding: 10px;
            }

            .servo-control label {
                font-size: 0.9em;
                margin-bottom: 6px;
            }

            .servo-input-group {
                gap: 8px;
            }

            .servo-slider {
                min-width: 60px;
            }

            .servo-value {
                min-width: 40px;
                font-size: 0.9em;
            }

            .action-btn {
                padding: 10px 12px;
                font-size: 0.9em;
                min-height: 38px;
            }

            footer {
                padding: 10px;
                font-size: 0.75em;
            }
        }

        /* Large Screens (1200px and above) */
        @media (min-width: 1200px) {
            .servo-group {
                grid-template-columns: repeat(2, 1fr);
            }

            .button-group {
                grid-template-columns: repeat(2, 1fr);
            }
        }

        /* Landscape Orientation Adjustments */
        @media (orientation: landscape) and (max-height: 500px) {
            header {
                padding: 10px 15px;
            }

            header h1 {
                font-size: 1.5em;
                margin-bottom: 5px;
            }

            main {
                padding: 15px;
                max-height: calc(100vh - 150px);
            }

            section h2 {
                font-size: 1.3em;
                margin-bottom: 10px;
            }

            .servo-group {
                grid-template-columns: repeat(2, 1fr);
                gap: 10px;
            }

            .servo-control {
                padding: 10px;
            }

            .action-btn {
                padding: 8px 15px;
                font-size: 0.9em;
            }
        }

        /* Touch Device Optimizations */
        @media (hover: none) and (pointer: coarse) {
            .servo-slider::-webkit-slider-thumb {
                width: 28px;
                height: 28px;
                border-width: 3px;
            }

            .servo-slider::-moz-range-thumb {
                width: 28px;
                height: 28px;
                border-width: 3px;
            }

            .action-btn {
                min-height: 48px;
                padding: 15px 20px;
            }

            .servo-control {
                padding: 18px;
            }
        }

        /* Print Styles */
        @media print {
            body {
                background: white;
            }

            .container {
                box-shadow: none;
            }

            .action-btn,
            .status {
                display: none;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <header>
            <h1>Robotic Arm Controller</h1>
            <p class="status" id="status">Connecting...</p>
        </header>

        <main>
            <section class="servo-controls">
                <h2>Servo Controls</h2>
                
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

            <section class="actions">
                <h2>Quick Actions</h2>
                <div class="button-group">
                    <button class="action-btn" id="resetBtn">Reset All Servos</button>
                    <button class="action-btn" id="homeBtn">Home Position</button>
                </div>
            </section>

            <section class="info">
                <h2>Information</h2>
                <div class="info-box">
                    <p><strong>Connected Device:</strong> ESP-32 Robotic Arm</p>
                    <p><strong>IP Address:</strong> <span id="ipAddress">Loading...</span></p>
                </div>
            </section>
        </main>

        <footer>
            <p>&copy; 2024 Robotic Arm Controller | Powered by ESP-32</p>
        </footer>
    </div>

    <script>
        // Robotic Arm Controller - JavaScript

        // Configuration
        const CONFIG = {
            servoCount: 5,
            minAngle: 0,
            maxAngle: 180,
            updateDelay: 50
        };

        // State management
        let armState = {
            servos: [90, 90, 90, 90, 90],
            connected: false,
            lastUpdate: 0,
            touchEnabled: false
        };

        // DOM Elements
        const servoSliders = document.querySelectorAll('.servo-slider');
        const servoValues = document.querySelectorAll('.servo-value');
        const statusElement = document.getElementById('status');
        const resetBtn = document.getElementById('resetBtn');
        const homeBtn = document.getElementById('homeBtn');
        const ipAddressElement = document.getElementById('ipAddress');

        // Initialize
        document.addEventListener('DOMContentLoaded', () => {
            initializeEventListeners();
            checkConnection();
            getIPAddress();
            updateDisplay();
            detectTouchSupport();
            preventZoom();
        });

        function detectTouchSupport() {
            armState.touchEnabled = () => {
                try {
                    document.createEvent('TouchEvent');
                    return true;
                } catch (e) {
                    return false;
                }
            };
        }

        function preventZoom() {
            document.addEventListener('touchmove', (e) => {
                if (e.scale !== 1) {
                    e.preventDefault();
                }
            }, { passive: false });
        }

        function initializeEventListeners() {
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

            resetBtn.addEventListener('click', resetAllServos);
            homeBtn.addEventListener('click', homePosition);
            
            resetBtn.addEventListener('keydown', (e) => {
                if (e.key === 'Enter' || e.key === ' ') {
                    e.preventDefault();
                    resetAllServos();
                }
            });
            
            homeBtn.addEventListener('keydown', (e) => {
                if (e.key === 'Enter' || e.key === ' ') {
                    e.preventDefault();
                    homePosition();
                }
            });
        }

        function handleServoChange(e) {
            const servoNumber = parseInt(e.target.dataset.servo) - 1;
            const angle = parseInt(e.target.value);
            
            armState.servos[servoNumber] = angle;
            updateDisplay();
            
            clearTimeout(armState.updateTimeout);
            armState.updateTimeout = setTimeout(sendServoCommand, CONFIG.updateDelay);
        }

        function sendServoCommand() {
            if (!armState.connected) {
                console.warn('Not connected to ESP-32');
                return;
            }

            const command = {
                action: 'move_servo',
                servos: armState.servos
            };

            fetch('/api/servo', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify(command),
                signal: AbortSignal.timeout(5000)
            })
            .then(response => {
                if (!response.ok) {
                    throw new Error(`HTTP error! status: ${response.status}`);
                }
                return response.json();
            })
            .then(data => {
                console.log('Servo command sent:', data);
            })
            .catch(error => {
                console.error('Error sending servo command:', error);
                setStatus('Error sending command', false);
            });
        }

        function updateDisplay() {
            servoSliders.forEach((slider, index) => {
                slider.value = armState.servos[index];
                servoValues[index].textContent = `${armState.servos[index]}°`;
            });
        }

        function resetAllServos() {
            armState.servos = [90, 90, 90, 90, 90];
            updateDisplay();
            sendServoCommand();
            setStatus('Servos reset to 90°', true);
            announceToScreen('Servos reset to 90 degrees');
        }

        function homePosition() {
            armState.servos = [90, 120, 60, 90, 90];
            updateDisplay();
            sendServoCommand();
            setStatus('Arm moved to home position', true);
            announceToScreen('Arm moved to home position');
        }

        function announceToScreen(message) {
            const announcement = document.createElement('div');
            announcement.setAttribute('role', 'status');
            announcement.setAttribute('aria-live', 'polite');
            announcement.style.position = 'absolute';
            announcement.style.left = '-10000px';
            announcement.textContent = message;
            document.body.appendChild(announcement);
            
            setTimeout(() => {
                announcement.remove();
            }, 1000);
        }

        function checkConnection() {
            const controller = new AbortController();
            const timeoutId = setTimeout(() => controller.abort(), 5000);

            fetch('/api/status', {
                method: 'GET',
                signal: controller.signal
            })
            .then(response => {
                clearTimeout(timeoutId);
                if (!response.ok) {
                    throw new Error('Connection failed');
                }
                return response.json();
            })
            .then(data => {
                armState.connected = true;
                setStatus('Connected', true);
                console.log('Connected to ESP-32:', data);
            })
            .catch(error => {
                clearTimeout(timeoutId);
                armState.connected = false;
                setStatus('Disconnected', false);
                console.error('Connection check failed:', error);
                setTimeout(checkConnection, 3000);
            });
        }

        function getIPAddress() {
            fetch('/api/info', {
                method: 'GET',
                signal: AbortSignal.timeout(5000)
            })
            .then(response => response.json())
            .then(data => {
                if (data.ip) {
                    ipAddressElement.textContent = data.ip;
                }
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
            statusElement.setAttribute('aria-label', `Connection status: ${message}`);
        }

        window.addEventListener('resize', () => {
            const viewportWidth = window.innerWidth;
            console.log('Viewport width:', viewportWidth);
        });

        window.addEventListener('orientationchange', () => {
            setTimeout(() => {
                window.scrollTo(0, 0);
            }, 100);
        });

        document.addEventListener('keydown', (e) => {
            if (e.ctrlKey || e.metaKey) {
                if (e.key === 'r') {
                    e.preventDefault();
                    resetAllServos();
                }
                if (e.key === 'h') {
                    e.preventDefault();
                    homePosition();
                }
            }
        });

        setInterval(checkConnection, 10000);

        document.addEventListener('visibilitychange', () => {
            if (document.hidden) {
                console.log('Page hidden - pausing updates');
            } else {
                console.log('Page visible - resuming updates');
                checkConnection();
            }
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
    Serial.println("ESP-32 Robotic Arm Controller");
    Serial.println("Complete Version with Embedded Web UI");
    Serial.println("========================================");
    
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
        Serial.println("JSON parse error: " + String(error.c_str()));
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
    doc["name"] = "Robotic Arm Controller";
    doc["ip"] = WiFi.softAPIP().toString();
    doc["ssid"] = AP_SSID;
    doc["servo_count"] = SERVO_COUNT;
    doc["firmware_version"] = "2.0.0";
    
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

void printSystemStatus() {
    Serial.println("\n--- System Status ---");
    Serial.println("Connected Devices: " + String(WiFi.softAPgetStationNum()));
    Serial.println("Signal Strength: " + String(WiFi.RSSI()) + " dBm");
    Serial.print("Servo Positions: ");
    for (int i = 0; i < SERVO_COUNT; i++) {
        Serial.print(String(servoAngles[i]) + "° ");
    }
    Serial.println();
}
