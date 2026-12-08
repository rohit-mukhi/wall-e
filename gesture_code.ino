
#include <WiFi.h>
#include <WiFiUdp.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

// WiFi configuration
static const char *WIFI_SSID = "GestureCam";
static const char *WIFI_PASS = "gesture1234";
static const uint16_t UDP_PORT = 4210;

// nRF24 configuration
static const byte RADIO_ADDRESS[6] = "RBT01";
RF24 radio(27, 13);

WiFiUDP udp;

bool radioReady = false;
bool udpReady = false;
bool oledReady = false;

bool actionLatched = false;
bool haveLastCommand = false;

char lastCommand = 0;

uint32_t lastForwardAt = 0;
uint32_t lastActionAt = 0;
uint32_t lastDisplayAt = 0;

const char* commandName(char command) {
  switch (command) {
    case 'F': return "FORWARD";
    case 'B': return "BACKWARD";
    case 'L': return "LEFT";
    case 'R': return "RIGHT";
    case 'S': return "STOP";
    case 'P': return "ACTION P";
    case 'X': return "ACTION X";
    case 'C': return "ACTION C";
    case 'V': return "ACTION V";
    default:  return "WAITING";
  }
}

// OLED display function
void updateDisplay() {
  if (!oledReady) return;

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(15, 0);
  display.println("GESTURE ROBOT");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setCursor(0, 18);
  display.print("WiFi: ");
  display.println(
    WiFi.status() == WL_CONNECTED ? "CONNECTED" : "WAITING"
  );

  display.setCursor(0, 29);
  display.print("RF24: ");
  display.println(radioReady ? "READY" : "ERROR");

  display.setCursor(0, 40);
  display.print("Command: ");
  display.println(commandName(lastCommand));

  display.setCursor(0, 52);
  display.print("UDP: ");
  display.println(udpReady ? "READY" : "WAITING");

  display.display();
}

// Forward valid commands to UNO
void forwardCommand(char command) {

  if (!(command == 'F' || command == 'B' ||
        command == 'L' || command == 'R' ||
        command == 'S' || command == 'P' ||
        command == 'X' || command == 'C' ||
        command == 'V')) return;

  uint32_t now = millis();

  bool oneShot = (
    command == 'P' || command == 'X' ||
    command == 'C' || command == 'V'
  );

  if (oneShot) {
    if (actionLatched ||
        (lastActionAt != 0 && now - lastActionAt < 500))
      return;

    actionLatched = true;
    lastActionAt = now;

  } else if (command == 'S') {
    actionLatched = false;
  }

  if (haveLastCommand &&
      command == lastCommand &&
      now - lastForwardAt < 80)
    return;

  Serial2.write((uint8_t)command);

  lastCommand = command;
  lastForwardAt = now;
  haveLastCommand = true;
}

// Setup
void setup() {

  Serial.begin(115200);

  // UNO communication
  Serial2.begin(9600, SERIAL_8N1, 16, 17);

  // OLED initialization
  Wire.begin(21, 22);

  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC, OLED_ADDRESS
  );

  if (oledReady) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 20);
    display.println("GESTURE ROBOT");
    display.setCursor(10, 35);
    display.println("INITIALIZING...");
    display.display();
  }

  // nRF24 initialization
  radioReady = radio.begin();

  if (radioReady) {
    radio.setChannel(76);
    radio.setDataRate(RF24_1MBPS);
    radio.setPALevel(RF24_PA_LOW);

    radio.openReadingPipe(1, RADIO_ADDRESS);
    radio.startListening();
  }

  // WiFi initialization
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  updateDisplay();
}

// Main loop
void loop() {

  // WiFi and UDP
  if (WiFi.status() == WL_CONNECTED && !udpReady) {
    udpReady = (udp.begin(UDP_PORT) != 0);
  }

  if (udpReady) {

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

  // nRF24 backup communication
  if (radioReady && radio.available()) {

    char command = 0;

    radio.read(&command, sizeof(command));

    forwardCommand(command);
  }

  // Refresh OLED every 500 milliseconds
  if (millis() - lastDisplayAt >= 500) {

    lastDisplayAt = millis();

    updateDisplay();
  }
}
