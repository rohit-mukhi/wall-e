#include <WiFi.h>
#include <WiFiUdp.h>
#include <RF24.h>

// =====================================
// WIFI CONFIGURATION
// =====================================

const char* WIFI_SSID = "GestureCam";
const char* WIFI_PASS = "gesture1234";

const uint16_t UDP_PORT = 4210;

WiFiUDP udp;

bool udpReady = false;

// =====================================
// NRF24L01 CONFIGURATION
// =====================================

// CE  = GPIO 15
// CSN = GPIO 13

const byte RADIO_ADDRESS[6] = "RBT01";

RF24 radio(15, 13);

bool radioReady = false;

// =====================================
// UART CONFIGURATION
// =====================================

// ESP32 TX2 = GPIO 17
// ESP32 RX2 = GPIO 16

#define ESP32_RX2 16
#define ESP32_TX2 17

#define UART_BAUDRATE 9600

// =====================================
// COMMAND VARIABLES
// =====================================

bool actionLatched = false;
bool haveLastCommand = false;

char lastCommand = 0;

uint32_t lastForwardAt = 0;
uint32_t lastActionAt = 0;

// =====================================
// COMMAND VALIDATION
// =====================================

bool isValidCommand(char command) {

  return (
    command == 'F' ||
    command == 'B' ||
    command == 'L' ||
    command == 'R' ||
    command == 'S' ||
    command == 'P' ||
    command == 'X' ||
    command == 'C' ||
    command == 'V'
  );
}

// =====================================
// FORWARD COMMAND TO ARDUINO UNO
// =====================================

void forwardCommand(char command) {

  if (!isValidCommand(command)) {
    return;
  }

  uint32_t now = millis();

  // One-shot servo/action commands
  bool oneShot = (
    command == 'P' ||
    command == 'X' ||
    command == 'C' ||
    command == 'V'
  );

  if (oneShot) {

    if (
      actionLatched ||
      (lastActionAt != 0 &&
       now - lastActionAt < 500)
    ) {
      return;
    }

    actionLatched = true;
    lastActionAt = now;
  }

  else if (command == 'S') {

    actionLatched = false;
  }

  // Avoid duplicate commands
  if (
    haveLastCommand &&
    command == lastCommand &&
    now - lastForwardAt < 80
  ) {
    return;
  }

  // Send command to Arduino UNO
  Serial2.write((uint8_t)command);

  Serial.print("Command forwarded: ");
  Serial.println(command);

  lastCommand = command;
  lastForwardAt = now;
  haveLastCommand = true;
}

// =====================================
// INITIALIZE NRF24
// =====================================

void initializeRadio() {

  radioReady = radio.begin();

  if (radioReady) {

    radio.setChannel(76);

    radio.setDataRate(RF24_1MBPS);

    radio.setPALevel(RF24_PA_LOW);

    radio.setAutoAck(true);

    radio.openReadingPipe(1, RADIO_ADDRESS);

    radio.startListening();

    Serial.println("NRF24: READY");
  }

  else {

    Serial.println("NRF24: ERROR");
  }
}

// =====================================
// INITIALIZE WIFI
// =====================================

void initializeWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.println("Connecting to GestureCam...");
}

// =====================================
// WIFI UDP RECEIVER
// =====================================

void receiveUDPCommands() {

  if (
    WiFi.status() == WL_CONNECTED &&
    !udpReady
  ) {

    udpReady = udp.begin(UDP_PORT);

    if (udpReady) {

      Serial.println("UDP SERVER: READY");

      Serial.print("Robot ESP32 IP: ");

      Serial.println(WiFi.localIP());
    }
  }

  if (!udpReady) return;

  int packetSize = udp.parsePacket();

  if (packetSize > 0) {

    while (packetSize-- > 0) {

      int value = udp.read();

      if (value >= 0) {

        forwardCommand((char)value);
      }
    }
  }
}

// =====================================
// NRF24 RECEIVER
// =====================================

void receiveRadioCommands() {

  if (!radioReady) return;

  if (radio.available()) {

    char command = 0;

    radio.read(&command, sizeof(command));

    Serial.print("NRF24 received: ");

    Serial.println(command);

    forwardCommand(command);
  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  // Communication with Arduino UNO
  Serial2.begin(
    UART_BAUDRATE,
    SERIAL_8N1,
    ESP32_RX2,
    ESP32_TX2
  );

  Serial.println();

  Serial.println("==============================");

  Serial.println("ROBOT ESP32 RECEIVER");

  Serial.println("==============================");

  initializeRadio();

  initializeWiFi();
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  receiveUDPCommands();

  receiveRadioCommands();

  // Reconnect WiFi if disconnected
  if (WiFi.status() != WL_CONNECTED) {

    udpReady = false;

    static uint32_t lastReconnect = 0;

    if (millis() - lastReconnect > 5000) {

      lastReconnect = millis();

      WiFi.reconnect();
    }
  }
}