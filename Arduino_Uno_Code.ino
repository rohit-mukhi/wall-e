#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <string.h>

// ==================================================
// CONFIGURATION
// ==================================================

const uint16_t CALIBRATION_MM_PER_SECOND = 100;
const uint32_t MILESTONE_MM = 100000UL;

const uint16_t LCD_PAGE_MS = 3000;
const uint16_t MILESTONE_NOTICE_MS = 2500;

const uint8_t DISPLAY_CLK_PIN = A0;
const uint8_t DISPLAY_DIO_PIN = A3;

// L298N
const uint8_t ENA = 5;
const uint8_t IN1 = 2;
const uint8_t IN2 = 4;

const uint8_t ENB = 6;
const uint8_t IN3 = 7;
const uint8_t IN4 = 8;

// Ultrasonic and buzzer
const uint8_t TRIG_PIN = 9;
const uint8_t ECHO_PIN = 10;
const uint8_t BUZZER_PIN = A1;

// LEDs
const uint8_t LED_GREEN = 3;
const uint8_t LED_RED = 11;
const uint8_t LED_BLUE = 12;
const uint8_t LED_ORANGE = 13;
const uint8_t LED_YELLOW = A2;

// Nano I2C
const uint8_t ARM_NANO_ADDRESS = 0x12;

// Motor settings
const uint8_t MOTOR_SPEED = 165;
const uint16_t OBSTACLE_CM = 20;

const uint32_t COMMAND_TIMEOUT_MS = 650;
const uint16_t LED_HALF_PERIOD_MS = 500;

// ==================================================
// OBJECTS
// ==================================================

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==================================================
// VARIABLES
// ==================================================

uint32_t lastCommandAt = 0;
uint32_t lastRangeCheck = 0;
uint32_t lastArmPoll = 0;

uint32_t armStatusUntil = 0;
uint32_t lastTravelUpdateMs = 0;
uint32_t lcdPageChangedAt = 0;
uint32_t milestoneNoticeUntil = 0;

uint64_t totalTravelMm = 0;
uint64_t travelFraction = 0;

uint32_t lastDisplayedMilestone = 0;

bool forwardBlocked = false;
bool actionBusy = false;
bool motorsMoving = false;

bool lcdStatusPage = true;
bool milestoneNoticeActive = false;

uint16_t rearDistanceCm = 0;

char lastCommand = 'S';
char shownArmState = 0;
char indicatorMode = 'S';

char lcdStatusLine1[17] = "";
char lcdStatusLine2[17] = "";

// ==================================================
// FUNCTION DECLARATIONS
// ==================================================

void showStatus(const char *, const char *);
void updateTravelEstimate();
void showMilestoneNotice(uint32_t);

// ==================================================
// TM1637 DISPLAY
// ==================================================

void tmStart() {
  pinMode(DISPLAY_CLK_PIN, OUTPUT);
  pinMode(DISPLAY_DIO_PIN, OUTPUT);

  digitalWrite(DISPLAY_DIO_PIN, HIGH);
  digitalWrite(DISPLAY_CLK_PIN, HIGH);

  delayMicroseconds(3);

  digitalWrite(DISPLAY_DIO_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(DISPLAY_CLK_PIN, LOW);
}

void tmStop() {
  pinMode(DISPLAY_DIO_PIN, OUTPUT);

  digitalWrite(DISPLAY_CLK_PIN, LOW);
  digitalWrite(DISPLAY_DIO_PIN, LOW);

  delayMicroseconds(3);

  digitalWrite(DISPLAY_CLK_PIN, HIGH);
  delayMicroseconds(3);

  digitalWrite(DISPLAY_DIO_PIN, HIGH);
  delayMicroseconds(3);
}

void tmWriteByte(uint8_t value) {
  pinMode(DISPLAY_DIO_PIN, OUTPUT);

  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(DISPLAY_CLK_PIN, LOW);

    digitalWrite(
      DISPLAY_DIO_PIN,
      (value & 1) ? HIGH : LOW
    );

    delayMicroseconds(3);

    digitalWrite(DISPLAY_CLK_PIN, HIGH);

    delayMicroseconds(3);

    value >>= 1;
  }

  digitalWrite(DISPLAY_CLK_PIN, LOW);

  pinMode(DISPLAY_DIO_PIN, INPUT_PULLUP);

  delayMicroseconds(3);

  digitalWrite(DISPLAY_CLK_PIN, HIGH);

  delayMicroseconds(3);

  digitalWrite(DISPLAY_CLK_PIN, LOW);

  pinMode(DISPLAY_DIO_PIN, OUTPUT);
}

void tmCommand(uint8_t command) {
  tmStart();
  tmWriteByte(command);
  tmStop();
}

void initMilestoneDisplay() {
  pinMode(DISPLAY_CLK_PIN, OUTPUT);
  pinMode(DISPLAY_DIO_PIN, OUTPUT);

  digitalWrite(DISPLAY_CLK_PIN, HIGH);
  digitalWrite(DISPLAY_DIO_PIN, HIGH);

  tmCommand(0x40);
  tmCommand(0x8F);
}

void showMilestoneCount(uint32_t count) {
  static const uint8_t segments[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
  };

  uint16_t shown = count > 9999 ? 9999 : count;

  uint8_t digits[4] = {
    segments[(shown / 1000) % 10],
    segments[(shown / 100) % 10],
    segments[(shown / 10) % 10],
    segments[shown % 10]
  };

  tmCommand(0x40);

  tmStart();
  tmWriteByte(0xC0);

  for (uint8_t i = 0; i < 4; i++) {
    tmWriteByte(digits[i]);
  }

  tmStop();
  tmCommand(0x8F);
}

// ==================================================
// LCD
// ==================================================

void renderStatusPage() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(lcdStatusLine1);

  lcd.setCursor(0, 1);
  lcd.print(lcdStatusLine2);
}

void renderDistancePage() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Distance (est.)");

  lcd.setCursor(0, 1);
  lcd.print("Trip: ");

  uint64_t meters = totalTravelMm / 1000ULL;

  uint8_t tenths =
    (totalTravelMm % 1000ULL) / 100ULL;

  if (meters > 999999ULL) {
    lcd.print("999999");
  } else {
    lcd.print((unsigned long)meters);
  }

  lcd.print('.');
  lcd.print(tenths);
  lcd.print(" m");
}

void showStatus(const char *line1, const char *line2) {
  if (
    strncmp(lcdStatusLine1, line1, 16) == 0 &&
    strncmp(lcdStatusLine2, line2, 16) == 0
  ) return;

  snprintf(lcdStatusLine1, sizeof(lcdStatusLine1), "%s", line1);
  snprintf(lcdStatusLine2, sizeof(lcdStatusLine2), "%s", line2);

  milestoneNoticeActive = false;
  lcdStatusPage = true;
  lcdPageChangedAt = millis();

  renderStatusPage();
}

void showMilestoneNotice(uint32_t milestone) {
  char line1[17];
  char line2[17];

  unsigned long meters = milestone * 100UL;

  snprintf(line1, sizeof(line1), "%lum covered", meters);
  snprintf(line2, sizeof(line2), "Counter: %lu", (unsigned long)milestone);

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(line1);

  lcd.setCursor(0, 1);
  lcd.print(line2);

  milestoneNoticeActive = true;
  milestoneNoticeUntil = millis() + MILESTONE_NOTICE_MS;
}

void updateLcdPages() {
  uint32_t now = millis();

  if (milestoneNoticeActive) {
    if ((int32_t)(now - milestoneNoticeUntil) < 0) return;

    milestoneNoticeActive = false;
    lcdStatusPage = true;
    lcdPageChangedAt = now;

    renderStatusPage();
    return;
  }

  if (now - lcdPageChangedAt >= LCD_PAGE_MS) {
    lcdPageChangedAt = now;
    lcdStatusPage = !lcdStatusPage;

    if (lcdStatusPage) {
      renderStatusPage();
    } else {
      renderDistancePage();
    }
  }
}

// ==================================================
// DISTANCE ESTIMATION
// ==================================================

void updateTravelEstimate() {
  uint32_t now = millis();

  uint32_t elapsedMs = now - lastTravelUpdateMs;

  lastTravelUpdateMs = now;

  if (!motorsMoving || elapsedMs == 0) return;

  travelFraction +=
    (uint64_t)elapsedMs * CALIBRATION_MM_PER_SECOND;

  totalTravelMm += travelFraction / 1000ULL;

  travelFraction %= 1000ULL;

  uint32_t reached = totalTravelMm / MILESTONE_MM;

  while (lastDisplayedMilestone < reached) {
    ++lastDisplayedMilestone;

    showMilestoneCount(lastDisplayedMilestone);
    showMilestoneNotice(lastDisplayedMilestone);
  }
}

// ==================================================
// LED INDICATORS
// ==================================================

void updateCarIndicators() {
  uint32_t now = millis();

  if (
    (indicatorMode == 'P' || indicatorMode == 'X') &&
    now > armStatusUntil
  ) {
    indicatorMode = 'S';
  }

  bool phase = ((now / LED_HALF_PERIOD_MS) & 1U) == 0;

  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_ORANGE, LOW);
  digitalWrite(LED_BLUE, LOW);

  switch (indicatorMode) {

    case 'F':
      digitalWrite(LED_GREEN, phase);
      break;

    case 'B':
      digitalWrite(LED_RED, phase);
      break;

    case 'P':
      digitalWrite(LED_BLUE, phase);
      digitalWrite(LED_ORANGE, !phase);
      break;

    case 'X':
      digitalWrite(LED_RED, phase);
      digitalWrite(LED_ORANGE, !phase);
      break;

    case 'L':
    case 'R':
      digitalWrite(LED_YELLOW, phase);
      digitalWrite(LED_ORANGE, HIGH);
      break;

    default:
      digitalWrite(LED_YELLOW, phase);
      digitalWrite(LED_ORANGE, !phase);
      break;
  }
}

// ==================================================
// MOTOR CONTROL
// ==================================================

void stopDrive() {
  updateTravelEstimate();

  motorsMoving = false;

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void driveForward() {
  updateTravelEstimate();

  motorsMoving = true;

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void driveBackward() {
  updateTravelEstimate();

  motorsMoving = true;

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void turnLeft() {
  updateTravelEstimate();

  motorsMoving = true;

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

void turnRight() {
  updateTravelEstimate();

  motorsMoving = true;

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
}

// ==================================================
// FRONT ULTRASONIC
// ==================================================

long distanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long us = pulseIn(ECHO_PIN, HIGH, 25000UL);

  if (us == 0) return 0;

  return us / 58UL;
}

// ==================================================
// NANO I2C COMMUNICATION
// ==================================================

bool sendArmCommand(char command) {
  Wire.beginTransmission(ARM_NANO_ADDRESS);

  Wire.write(command);

  return Wire.endTransmission() == 0;
}

void requestArmAction(char command) {
  if (actionBusy) {
    stopDrive();
    return;
  }

  stopDrive();

  if (!sendArmCommand(command)) {
    showStatus("ARM LINK ERROR", "Check Nano I2C");
    return;
  }

  actionBusy = true;
  shownArmState = command;
  indicatorMode = command;

  showStatus(
    command == 'P' ? "ARM: PICKING" : "ARM: DROPPING",
    command == 'P' ? "Approach object" : "Move to drop zone"
  );
}

// ==================================================
// RECEIVE NANO STATUS
// ==================================================

void serviceArmStatus() {
  if (millis() - lastArmPoll < 100) return;

  lastArmPoll = millis();

  Wire.requestFrom(ARM_NANO_ADDRESS, (uint8_t)3);

  if (Wire.available() < 3) {
    while (Wire.available()) Wire.read();
    return;
  }

  char state = (char)Wire.read();

  uint8_t lo = (uint8_t)Wire.read();
  uint8_t hi = (uint8_t)Wire.read();

  rearDistanceCm = (uint16_t)lo | ((uint16_t)hi << 8);

  if (!actionBusy || state == shownArmState) return;

  shownArmState = state;

  if (state == 'P') {
    indicatorMode = 'P';
    showStatus("ARM: PICKING", "Moving joints");
  }

  else if (state == 'X') {
    indicatorMode = 'X';
    showStatus("ARM: DROPPING", "Moving joints");
  }

  else if (state == 'D') {
    actionBusy = false;
    indicatorMode = 'P';
    armStatusUntil = millis() + 3000;

    showStatus("ARM: PICK COMPLETE", "Object carried");
  }

  else if (state == 'I') {
    actionBusy = false;
    indicatorMode = 'X';
    armStatusUntil = millis() + 3000;

    showStatus("ARM: COMPLETE", "Arm at home");
  }
}

// ==================================================
// ESP32 COMMAND HANDLER
// ==================================================

void handleCommand(char c) {
  lastCommandAt = millis();
  lastCommand = c;

  if (c == 'S') {
    stopDrive();

    forwardBlocked = false;

    if (!actionBusy) {
      indicatorMode = 'S';
      showStatus("Robot Stopped", "Gesture: STOP");
    }

    return;
  }

  if (c == 'P' || c == 'X') {
    requestArmAction(c);
    return;
  }

  // Current Nano sketch does not support C/V.
  if (c == 'C' || c == 'V') {
    stopDrive();
    showStatus("BASE CMD UNSUPPORTED", "Update Nano code");
    return;
  }

  if (actionBusy) {
    stopDrive();
    return;
  }

  if (c == 'F') {
    if (millis() - lastRangeCheck >= 60) {
      lastRangeCheck = millis();

      long frontCm = distanceCm();

      if (frontCm > 0 && frontCm <= OBSTACLE_CM) {
        tone(BUZZER_PIN, 1800, 180);

        if (rearDistanceCm > OBSTACLE_CM) {
          indicatorMode = 'B';

          driveBackward();
          delay(500);
          stopDrive();

          showStatus("OBSTACLE AHEAD", "Reversed 0.5 sec");
        } else {
          stopDrive();
          showStatus("OBSTACLE BOTH", "Stopped safely");
        }

        forwardBlocked = true;
        return;
      }
    }

    if (forwardBlocked) {
      stopDrive();
      indicatorMode = 'S';
      return;
    }

    indicatorMode = 'F';

    driveForward();

    showStatus("Moving Forward", "Path clear");
  }

  else if (c == 'B') {
    if (
      rearDistanceCm > 0 &&
      rearDistanceCm <= OBSTACLE_CM
    ) {
      stopDrive();

      tone(BUZZER_PIN, 1800, 180);

      showStatus("REAR OBSTACLE", "Reverse blocked");
    } else {
      indicatorMode = 'B';

      driveBackward();

      showStatus("Moving Backward", "Gesture control");
    }
  }

  else if (c == 'L') {
    indicatorMode = 'L';

    turnLeft();

    showStatus("Turning Left", "Gesture control");
  }

  else if (c == 'R') {
    indicatorMode = 'R';

    turnRight();

    showStatus("Turning Right", "Gesture control");
  }

  else {
    stopDrive();

    indicatorMode = 'S';
    showStatus("Robot Stopped", "Unknown command");
  }
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_ORANGE, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);

  stopDrive();

  const uint8_t startupLeds[] = {
    LED_GREEN,
    LED_RED,
    LED_YELLOW,
    LED_ORANGE,
    LED_BLUE
  };

  for (uint8_t blink = 0; blink < 5; blink++) {

    for (uint8_t i = 0; i < sizeof(startupLeds); i++) {
      digitalWrite(startupLeds[i], HIGH);
    }

    delay(500);

    for (uint8_t i = 0; i < sizeof(startupLeds); i++) {
      digitalWrite(startupLeds[i], LOW);
    }

    delay(500);
  }

  // I2C master communication with Nano
  Wire.begin();

  // LCD
  lcd.init();
  lcd.backlight();

  // TM1637 display
  initMilestoneDisplay();
  showMilestoneCount(0);

  lastTravelUpdateMs = millis();
  lcdPageChangedAt = millis();
  lastCommandAt = millis();

  showStatus("Robot Ready", "ESP32 + Nano");

  // ESP32 TX2 GPIO17 -> UNO D0/RX
  Serial.begin(9600);
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  updateTravelEstimate();

  serviceArmStatus();

  // Receive commands from robot-side ESP32
  while (Serial.available() > 0) {

    char c = (char)Serial.read();

    if (
      c == 'F' || c == 'B' ||
      c == 'L' || c == 'R' ||
      c == 'S' || c == 'P' ||
      c == 'X' || c == 'C' ||
      c == 'V'
    ) {
      handleCommand(c);
    }
  }

  // Communication timeout safety
  if (
    !actionBusy &&
    millis() - lastCommandAt > COMMAND_TIMEOUT_MS
  ) {
    stopDrive();

    if (lastCommand != 'S') {
      showStatus("Link Timeout", "Robot stopped");
      indicatorMode = 'S';
    }

    lastCommand = 'S';
  }

  // Rear obstacle protection
  if (
    !actionBusy &&
    lastCommand == 'B' &&
    millis() - lastRangeCheck >= 100
  ) {
    lastRangeCheck = millis();

    if (
      rearDistanceCm > 0 &&
      rearDistanceCm <= OBSTACLE_CM
    ) {
      stopDrive();

      lastCommand = 'S';

      tone(BUZZER_PIN, 1800, 180);

      showStatus("REAR OBSTACLE", "Reverse stopped");
    }
  }

  // Front obstacle protection
  if (
    !actionBusy &&
    lastCommand == 'F' &&
    !forwardBlocked &&
    millis() - lastRangeCheck >= 100
  ) {
    lastRangeCheck = millis();

    long frontCm = distanceCm();

    if (frontCm > 0 && frontCm <= OBSTACLE_CM) {

      tone(BUZZER_PIN, 1800, 180);

      if (rearDistanceCm > OBSTACLE_CM) {

        indicatorMode = 'B';

        driveBackward();
        delay(500);
        stopDrive();

        showStatus("OBSTACLE AHEAD", "Reversed 0.5 sec");

      } else {

        stopDrive();

        showStatus("OBSTACLE BOTH", "Stopped safely");
      }

      forwardBlocked = true;
    }
  }

  updateLcdPages();
  updateCarIndicators();
}
