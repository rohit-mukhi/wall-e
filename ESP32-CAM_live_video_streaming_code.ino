#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

// =====================================
// WIFI CONFIGURATION
// =====================================

const char* ssid = "GestureCam";
const char* password = "gesture1234";

// =====================================
// AI THINKER ESP32-CAM PIN CONFIG
// =====================================

#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define FLASH_LED_PIN      4

// =====================================
// WEB SERVER
// =====================================

WebServer server(80);

// =====================================
// CAMERA INITIALIZATION
// =====================================

bool initializeCamera() {

  camera_config_t config = {};

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 12;

  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;

  esp_err_t result = esp_camera_init(&config);

  if (result != ESP_OK) {

    Serial.printf(
      "Camera initialization failed: 0x%x\n",
      result
    );

    return false;
  }

  sensor_t *sensor = esp_camera_sensor_get();

  sensor->set_brightness(sensor, 0);
  sensor->set_contrast(sensor, 0);
  sensor->set_saturation(sensor, 0);

  Serial.println("Camera initialized successfully");

  return true;
}

// =====================================
// CAMERA STREAMING
// =====================================

void handleStream() {

  WiFiClient client = server.client();

  const char* boundary = "frame";

  client.println("HTTP/1.1 200 OK");

  client.println(
    "Content-Type: multipart/x-mixed-replace; boundary=frame"
  );

  client.println("Access-Control-Allow-Origin: *");
  client.println("Cache-Control: no-cache");
  client.println("Connection: close");
  client.println();

  while (client.connected()) {

    camera_fb_t *fb = esp_camera_fb_get();

    if (!fb) {

      Serial.println("Camera frame capture failed");

      break;
    }

    client.printf("--%s\r\n", boundary);

    client.println("Content-Type: image/jpeg");

    client.printf(
      "Content-Length: %u\r\n\r\n",
      fb->len
    );

    client.write(fb->buf, fb->len);

    client.print("\r\n");

    esp_camera_fb_return(fb);

    delay(30);

    yield();
  }

  client.stop();
}

// =====================================
// CAMERA WEBPAGE
// =====================================

void handleRoot() {

  String webpage = R"rawliteral(

  <!DOCTYPE html>
  <html>

  <head>

    <title>Robot Live Camera</title>

    <meta name="viewport"
    content="width=device-width, initial-scale=1">

    <style>

      body {
        background: #111;
        color: white;
        text-align: center;
        font-family: Arial;
        margin: 0;
        padding: 20px;
      }

      h2 {
        margin-bottom: 20px;
      }

      img {
        width: 100%;
        max-width: 800px;
        border-radius: 10px;
      }

      .status {
        color: #00ff88;
        margin-top: 15px;
      }

    </style>

  </head>

  <body>

    <h2>Robotic Car Live Camera</h2>

    <img src="/stream">

    <p class="status">Camera Streaming</p>

  </body>

  </html>

  )rawliteral";

  server.send(200, "text/html", webpage);
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  Serial.println();

  Serial.println("============================");
  Serial.println("ESP32-CAM ROBOT CAMERA");
  Serial.println("============================");

  // Initialize flash LED
  pinMode(FLASH_LED_PIN, OUTPUT);

  digitalWrite(FLASH_LED_PIN, LOW);

  delay(500);

  digitalWrite(FLASH_LED_PIN, HIGH);

  Serial.println("Camera flash turned ON");

  // Initialize camera
  if (!initializeCamera()) {

    Serial.println("Restarting...");

    delay(3000);

    ESP.restart();
  }

  // Connect WiFi
  WiFi.mode(WIFI_STA);

  WiFi.begin(ssid, password);

  Serial.print("Connecting to GestureCam");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi connected!");

  Serial.print("Camera IP Address: ");

  Serial.println(WiFi.localIP());

  // Webpage
  server.on("/", HTTP_GET, handleRoot);

  // Continuous video stream
  server.on("/stream", HTTP_GET, handleStream);

  server.begin();

  Serial.println("Camera web server started");

  Serial.print("Open this address: http://");

  Serial.println(WiFi.localIP());
}

// =====================================
// LOOP
// =====================================

void loop() {

  server.handleClient();

}
