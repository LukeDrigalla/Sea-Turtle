#include <Arduino.h>
#include <WiFi.h>

const char* WIFI_SSID = "TAMU_VISITOR";

const int MAX_ATTEMPTS = 5;    // Number of times to retry
const int RETRY_DELAY  = 3000; // Milliseconds between retries

bool connectWiFi() {
  for (int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++) {
    Serial.printf("Attempt %d of %d - Connecting to %s", attempt, MAX_ATTEMPTS, WIFI_SSID);
    WiFi.begin(WIFI_SSID);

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

void setup() {
  Serial.begin(115200);
  delay(2000);
  connectWiFi();
}

void loop() {}