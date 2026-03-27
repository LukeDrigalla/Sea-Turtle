#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "Luke17Pro";
const char* WIFI_PASSWORD = "ESP32TestNetwork";

const char* GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/AKfycbynGEa2FxpcRfJSs6OiCPvPVOf-Ri1XUmrl4MbrUw7xuEzpJhn3vWfw5M_Yv4zcLX_a/exec";

// SHT30 I2C address
#define SHT30_ADDR 0x44

// Update these to your working pins
#define SDA_PIN 6
#define SCL_PIN 7

unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 10000;

const int MAX_ATTEMPTS = 5;
const int RETRY_DELAY  = 3000;

bool checkCRC(uint8_t msb, uint8_t lsb, uint8_t crc) {
  uint8_t calculated = 0xFF;
  uint8_t data[2] = {msb, lsb};
  for (int i = 0; i < 2; i++) {
    calculated ^= data[i];
    for (int bit = 0; bit < 8; bit++) {
      if (calculated & 0x80)
        calculated = (calculated << 1) ^ 0x31;
      else
        calculated <<= 1;
    }
  }
  return calculated == crc;
}

bool readSHT30(float &temperature, float &humidity) {
  Wire.beginTransmission(SHT30_ADDR);
  Wire.write(0x2C);
  Wire.write(0x06);
  if (Wire.endTransmission() != 0) {
    Serial.println("Error: SHT30 not found or transmission failed");
    return false;
  }

  delay(20);

  Wire.requestFrom(SHT30_ADDR, (uint8_t)6);
  if (Wire.available() != 6) {
    Serial.println("Error: Incomplete data received");
    return false;
  }

  uint8_t data[6];
  for (int i = 0; i < 6; i++) {
    data[i] = Wire.read();
  }

  if (!checkCRC(data[0], data[1], data[2]) ||
      !checkCRC(data[3], data[4], data[5])) {
    Serial.println("Error: CRC check failed");
    return false;
  }

  uint16_t rawTemp = (data[0] << 8) | data[1];
  uint16_t rawHum  = (data[3] << 8) | data[4];

  temperature = -45.0 + 175.0 * ((float)rawTemp / 65535.0);
  humidity    = 100.0 * ((float)rawHum  / 65535.0);

  return true;
}

bool connectWiFi() {
  for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
    Serial.printf("Attempt %d of %d - Connecting to %s", attempt, MAX_ATTEMPTS, WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int dots = 0;
    while (WiFi.status() != WL_CONNECTED && dots < 20) {
      delay(500);
      Serial.print(".");
      dots++;
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nWiFi connected!");
      Serial.printf("IP Address: %s\n", WiFi.localIP().toString().c_str());
      return true;
    }

    Serial.println("\nFailed, retrying...");
    WiFi.disconnect();
    delay(RETRY_DELAY);
  }

  Serial.println("Could not connect after all attempts.");
  return false;
}

bool sendToGoogleSheets(float temperature, float humidity) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected, skipping upload.");
    return false;
  }

  HTTPClient http;

  String url = String(GOOGLE_SCRIPT_URL) +
               "?temp=" + String(temperature, 2) +
               "&hum="  + String(humidity, 2);

  Serial.println("Sending to Google Sheets...");

  http.begin(url);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  int httpCode = http.GET();

  if (httpCode == 200) {
    Serial.println("Google Sheets updated successfully!");
    http.end();
    return true;
  } else {
    Serial.printf("HTTP Error: %d\n", httpCode);
    http.end();
    return false;
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("SHT30 + Google Sheets - ESP32-C6");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  connectWiFi();

  lastReadTime = millis() - READ_INTERVAL;
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost, reconnecting...");
    connectWiFi();
  }

  unsigned long currentTime = millis();
  if (currentTime - lastReadTime >= READ_INTERVAL) {
    lastReadTime = currentTime;

    float temperature, humidity;
    if (readSHT30(temperature, humidity)) {
      Serial.println("-------------------------");
      Serial.printf("Temperature: %.2f °C\n", temperature);
      Serial.printf("Humidity:    %.2f %%\n", humidity);
      Serial.println("-------------------------");

      sendToGoogleSheets(temperature, humidity);
    }
  }
}