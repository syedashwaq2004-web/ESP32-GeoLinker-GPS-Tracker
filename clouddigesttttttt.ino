#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>
#include <Wire.h>
#include <time.h>

// --- WiFi Credentials ---
const char* ssid = "12345";
const char* password = "12345678";

// --- GeoLinker API Config ---
const char* apiKey    = "rX6QeJdoMtMg";   // Your GeoLinker API key
const char* deviceID  = "ESP32_Tracker1"; // Device ID
const char* endpoint  = "https://www.circuitdigest.cloud/geolinker";

// --- GPS Config ---
HardwareSerial gpsSerial(1);
#define GPS_RX    16
#define GPS_TX    17
#define GPS_BAUD  9600
TinyGPSPlus gps;

// --- Timing ---
const unsigned long updateInterval = 10000;  // 10 sec interval (recommended)
unsigned long lastUpdate = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("GPS initialized.");

  // Connect WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nWiFi connected, IP: " + WiFi.localIP().toString());

  // Init NTP time for timestamps
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("NTP configured.");
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (millis() - lastUpdate >= updateInterval) {
    lastUpdate = millis();

    if (gps.location.isValid()) {
      double lat  = gps.location.lat();
      double lon  = gps.location.lng();
      double alt  = gps.altitude.meters();
      int sats    = gps.satellites.value();

      // Print GPS values in your requested format
      Serial.print("Lat: "); Serial.print(lat, 6);
      Serial.print(" | Lon: "); Serial.print(lon, 6);
      Serial.print(" | Alt: "); Serial.print(alt, 1);
      Serial.print(" m | Sats: "); Serial.println(sats);

      // Build timestamp
      time_t now = time(nullptr);
      struct tm* tm_info = gmtime(&now);
      char buf[20];
      strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm_info);

      // Build JSON payload
      String jsonPayload = String("{") +
        "\"device_id\":\"" + deviceID + "\"," +
        "\"timestamp\":[\"" + buf + "\"]," +
        "\"lat\":[" + String(lat, 6) + "]," +
        "\"long\":[" + String(lon, 6) + "]" +
        "}";

      if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        http.begin(endpoint);
        http.addHeader("Authorization", apiKey);
        http.addHeader("Content-Type", "application/json");
        int httpCode = http.POST(jsonPayload);

        if (httpCode > 0) {
          String res = http.getString();
          Serial.println("Server Response: OK");
        } else {
          Serial.println("Server Response: ERROR");
        }
        http.end();
      } else {
        Serial.println("⚠ WiFi disconnected, data not sent.");
      }
    } else {
      Serial.println("Waiting for valid GPS fix...");
    }
  }
}
