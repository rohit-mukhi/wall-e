#include <Wire.h>
#include <Servo.h>
#include <SoftwareSerial.h>

// ---------------- SERVO CONFIGURATION ----------------

// false = 180-degree positional servo
// true  = 360-degree continuous rotation servo

const bool SERVO_360[6] = {
  true, true, true,
  false, false, false
};

const uint8_t I2C_ADDRESS = 0x12;

// Servo pins: J1 to J6
const uint8_t SERVO_PINS[6] = {5, 6, 7, 8, A3, 4};

Servo joints[6];

// 360-degree servo neutral values
// Adjust these individually if the servos do not stop at 90.
const uint8_t SERVO_STOP[3] = {90, 90, 90};

// Speed values for continuous rotation servos
// Values below 90 and above 90 rotate in opposite directions.
const uint8_t SERVO_FORWARD[3] = {110, 110, 110};
const uint8_t SERVO_REVERSE[3] = {70, 70, 70};

// Rotation durations (milliseconds)
const uint16_t ARM_APPROACH_TIME = 500;
const uint16_t ARM_RETURN_TIME   = 500;

// ---------------- POSITIONAL SERVO POSES ----------------

// These angles apply only to J4, J5 and J6.

const uint8_t HOME_POSE[6]     = {90, 90, 90, 90, 25, 90};
const uint8_t APPROACH_POSE[6] = {90, 90, 90, 80, 25, 90};
const uint8_t GRASP_POSE[6]    = {90, 90, 90, 75, 78, 90};
const uint8_t CARRY_POSE[6]    = {90, 90, 90, 90, 78, 90};
const uint8_t DROP_POSE[6]     = {90, 90, 90, 80, 78, 90};
const uint8_t RELEASE_POSE[6]  = {90, 90, 90, 80, 25, 90};

// ---------------- ULTRASONIC SENSOR ----------------

const uint8_t REAR_TRIG_PIN = 9;
const uint8_t REAR_ECHO_PIN = 10;

uint16_t rearDistanceCm = 0;
uint32_t lastRearPing = 0;

// ---------------- LED CONFIGURATION ----------------

const uint8_t WHITE_LEFT_PIN = 11;
const uint8_t WHITE_RIGHT_PIN = 12;

const uint16_t WHITE_BLINK_MS = 500;
uint32_t lastBlink = 0;
bool ledState = false;

// ---------------- BLUETOOTH CONFIGURATION ----------------

// HC-05 TXD -> Nano D2
// Nano D3 -> HC-05 RXD through voltage divider

const uint8_t BT_RX_PIN = 2;
const uint8_t BT_TX_PIN = 3;

SoftwareSerial bluetooth(BT_RX_PIN, BT_TX_PIN);

char btLine[20];
uint8_t btLineLength = 0;

// ---------------- I2C CONFIGURATION ----------------

volatile char pendingAction = 0;

volatile char armStatus = 'I';

// ---------------- ACTION CONTROL ----------------

char activeAction = 0;
uint8_t actionPhase = 0;

uint32_t phaseDeadline = 0;

// ---------------- SERVO FUNCTIONS ----------------

void stopContinuousServos() {
  for (uint8_t i = 0; i < 3; i++) {
    joints[i].write(SERVO_STOP[i]);
  }
}

void moveContinuousForward() {
  for (uint8_t i = 0; i < 3; i++) {
    joints[i].write(SERVO_FORWARD[i]);
  }
}

void moveContinuousReverse() {
  for (uint8_t i = 0; i < 3; i++) {
    joints[i].write(SERVO_REVERSE[i]);
  }
}

void setPose(const uint8_t pose[6]) {
  for (uint8_t i = 0; i < 6; i++) {
    if (!SERVO_360[i]) {
      joints[i].write(constrain(pose[i], 5, 175));
    }
  }
}

// ---------------- ARM ACTIONS ----------------

void startAction(char action) {
  if (activeAction) return;

  activeAction = action;
  actionPhase = 0;

  if (action == 'P') {
    armStatus = 'P';
    setPose(APPROACH_POSE);

    moveContinuousForward();
    phaseDeadline = millis() + ARM_APPROACH_TIME;
  }

  else if (action == 'X') {
    armStatus = 'X';
    stopContinuousServos();

    setPose(DROP_POSE);
    phaseDeadline = millis() + 1000;
  }
}

void updateAction() {
  if (!activeAction) return;

  if (millis() < phaseDeadline) return;

  // PICK / CARRY sequence
  if (activeAction == 'P') {

    if (actionPhase == 0) {
      stopContinuousServos();

      setPose(GRASP_POSE);

      actionPhase = 1;
      phaseDeadline = millis() + 800;
    }

    else if (actionPhase == 1) {
      moveContinuousReverse();

      setPose(CARRY_POSE);

      actionPhase = 2;
      phaseDeadline = millis() + ARM_RETURN_TIME;
    }

    else {
      stopContinuousServos();

      armStatus = 'D';
      activeAction = 0;
    }
  }

  // RELEASE / HOME sequence
  else if (activeAction == 'X') {

    if (actionPhase == 0) {
      setPose(RELEASE_POSE);

      actionPhase = 1;
      phaseDeadline = millis() + 800;
    }

    else {
      setPose(HOME_POSE);

      stopContinuousServos();

      armStatus = 'I';
      activeAction = 0;
    }
  }
}

// ---------------- I2C COMMUNICATION ----------------

void receiveCommand(int count) {
  while (Wire.available()) {
    char command = Wire.read();

    if (command == 'P' || command == 'X') {
      pendingAction = command;
    }
  }
}

void reportStatus() {
  uint8_t lowByte = rearDistanceCm & 0xFF;
  uint8_t highByte = rearDistanceCm >> 8;

  Wire.write(armStatus);
  Wire.write(lowByte);
  Wire.write(highByte);
}

// ---------------- ULTRASONIC SENSOR ----------------

uint16_t readRearDistanceCm() {
  digitalWrite(REAR_TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(REAR_TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(REAR_TRIG_PIN, LOW);

  unsigned long duration = pulseIn(
    REAR_ECHO_PIN,
    HIGH,
    25000
  );

  if (duration == 0) return 0;

  return duration / 58;
}

// ---------------- BLUETOOTH CONTROL ----------------

void handleBluetoothLine(char *line) {

  if (strcmp(line, "P") == 0) {
    startAction('P');
    return;
  }

  if (strcmp(line, "X") == 0) {
    startAction('X');
    return;
  }

  // Format: J1:90, J2:100 ... J6:120

  if (line[0] != 'J') return;

  char *separator = strchr(line, ':');

  if (!separator) return;

  *separator = '\0';

  int jointNumber = atoi(line + 1);
  int value = atoi(separator + 1);

  if (jointNumber < 1 || jointNumber > 6) return;

  if (value < 0 || value > 180) return;

  uint8_t index = jointNumber - 1;

  // Manual control overrides automatic action
  activeAction = 0;
  stopContinuousServos();

  if (SERVO_360[index]) {
    joints[index].write(value);
  } else {
    joints[index].write(value);
  }

  armStatus = 'M';
}

void serviceBluetooth() {
  while (bluetooth.available()) {

    char c = bluetooth.read();

    if (c == '\n' || c == '\r') {

      if (btLineLength > 0) {
        btLine[btLineLength] = '\0';

        handleBluetoothLine(btLine);

        btLineLength = 0;
      }
    }

    else if (btLineLength < sizeof(btLine) - 1) {
      btLine[btLineLength++] = c;
    }

    else {
      btLineLength = 0;
    }
  }
}

// ---------------- SETUP ----------------

void setup() {

  // Attach all six servos
  for (uint8_t i = 0; i < 6; i++) {
    joints[i].attach(SERVO_PINS[i]);
  }

  stopContinuousServos();
  setPose(HOME_POSE);

  // Ultrasonic sensor
  pinMode(REAR_TRIG_PIN, OUTPUT);
  pinMode(REAR_ECHO_PIN, INPUT);

  // White LEDs
  pinMode(WHITE_LEFT_PIN, OUTPUT);
  pinMode(WHITE_RIGHT_PIN, OUTPUT);

  digitalWrite(WHITE_LEFT_PIN, LOW);
  digitalWrite(WHITE_RIGHT_PIN, LOW);

  // Bluetooth
  bluetooth.begin(9600);

  // I2C slave
  Wire.begin(I2C_ADDRESS);
  Wire.onReceive(receiveCommand);
  Wire.onRequest(reportStatus);

  armStatus = 'I';
}

// ---------------- MAIN LOOP ----------------

void loop() {

  serviceBluetooth();

  // Read ultrasonic sensor
  if (millis() - lastRearPing >= 80) {
    lastRearPing = millis();
    rearDistanceCm = readRearDistanceCm();
  }

  // Blink white LEDs
  if (millis() - lastBlink >= WHITE_BLINK_MS) {
    lastBlink = millis();

    ledState = !ledState;

    digitalWrite(WHITE_LEFT_PIN, ledState);
    digitalWrite(WHITE_RIGHT_PIN, ledState);
  }

  // Receive I2C action
  if (pendingAction) {
    char command = pendingAction;
    pendingAction = 0;

    startAction(command);
  }

  // Update automatic arm sequence
  updateAction();
}