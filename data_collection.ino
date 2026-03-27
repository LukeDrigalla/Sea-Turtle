#include <Arduino.h>
#include <Wire.h>

// SHT30 I2C address
#define SHT30_ADDR 0x44

// ESP32-C6 I2C pins
#define SDA_PIN 6
#define SCL_PIN 7

unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 15000; // 15 seconds

// CRC-8 check (polynomial 0x31)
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
  // Send measurement command (high repeatability)
  Wire.beginTransmission(SHT30_ADDR);
  Wire.write(0x2C);  // Clock stretching enabled
  Wire.write(0x06);  // High repeatability
  if (Wire.endTransmission() != 0) {
    Serial.println("Error: SHT30 not found or transmission failed");
    return false;
  }

  delay(20); // Wait for measurement

  // Request 6 bytes of data
  Wire.requestFrom(SHT30_ADDR, (uint8_t)6);
  if (Wire.available() != 6) {
    Serial.println("Error: Incomplete data received");
    return false;
  }

  uint8_t data[6];
  for (int i = 0; i < 6; i++) {
    data[i] = Wire.read();
  }

  // Verify CRC
  if (!checkCRC(data[0], data[1], data[2]) ||
      !checkCRC(data[3], data[4], data[5])) {
    Serial.println("Error: CRC check failed");
    return false;
  }

  // Convert raw data
  uint16_t rawTemp = (data[0] << 8) | data[1];
  uint16_t rawHum  = (data[3] << 8) | data[4];

  temperature = -45.0 + 175.0 * ((float)rawTemp / 65535.0);
  humidity    = 100.0 * ((float)rawHum  / 65535.0);

  return true;
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("SHT30 Sensor - ESP32-C6");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000); // 100kHz I2C

  // Trigger first read immediately
  lastReadTime = millis() - READ_INTERVAL;
}

void loop() {
  unsigned long currentTime = millis();

  if (currentTime - lastReadTime >= READ_INTERVAL) {
    lastReadTime = currentTime;

    float temperature, humidity;
    if (readSHT30(temperature, humidity)) {
      Serial.println("-------------------------");
      Serial.printf("Temperature: %.2f °C\n", temperature);
      Serial.printf("Humidity:    %.2f %%\n", humidity);
      Serial.println("-------------------------");
    }
  }
}