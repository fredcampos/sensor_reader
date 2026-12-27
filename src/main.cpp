#include <Arduino.h>
#include <ArduinoHttpClient.h>
#include <DHT.h>
#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <stdarg.h>

#include "env.h"
#include "report.h"

namespace {

constexpr uint8_t DHT_PIN = 4;
constexpr uint16_t SERVER_PORT = 3000;
constexpr uint32_t WIFI_TIMEOUT_MS = 20000;

DHT dht(DHT_PIN, DHT11);
WiFiClient wifi;
HttpClient http(wifi, host_name, SERVER_PORT);
char deviceName[20];
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool oledConnected() {
  Wire.beginTransmission(0x3C);
  return Wire.endTransmission() == 0;  // 0 means the device answered 
}

void showMessage(const char *format, ...) {
  if (!oledConnected()) return;

  char buffer[128];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf(buffer);
  display.display();

}

bool connectWiFi() {
  WiFi.setHostname(deviceName);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting");

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
    delay(500);
    Serial.print('.');
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(" failed");
    return false;
  }
  Serial.printf(" connected, IP %s, name %s\n",
                WiFi.localIP().toString().c_str(), deviceName);
  showMessage("IP %s\n%s", 
    WiFi.localIP().toString().c_str(), 
    deviceName);
  return true;
}

bool currentTimeUtc(char *out, size_t size) {
  struct tm now;
  if (!getLocalTime(&now)) return false;
  return strftime(out, size, "%Y-%m-%dT%H:%M:%SZ", &now) > 0;
}

void showReadings(float humidity, float temperature) {
  if (!oledConnected()) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("%.1f C\n%.0f %% hum", temperature, humidity);
  display.display();
}

bool postReport(const char *json) {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }
  http.beginRequest();
  if (http.post("/api/v1/reports") != 0) {
    Serial.println("[HTTP] could not connect");
    http.stop();
    return false;
  }
  http.sendBasicAuth(auth_username, auth_password);
  http.sendHeader("Content-Type", "application/json");
  http.sendHeader("Content-Length", static_cast<int>(strlen(json)));
  http.beginBody();
  http.print(json);
  http.endRequest();

  const int status = http.responseStatusCode();
  if (status < 0) {
    Serial.printf("[HTTP] failed: %d\n", status);
    http.stop();
    return false;
  }

  const String body = http.responseBody();
  Serial.printf("[HTTP] %d %s\n", status, body.c_str());
  http.stop();
  return status >= 200 && status < 300;
}

void readAndSubmit() {
  const float humidity = dht.readHumidity();
  const float temperature = dht.readTemperature();
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Read failed, check wiring");
    return;
  }
  showReadings(humidity, temperature);

  char observedAt[21];
  if (!currentTimeUtc(observedAt, sizeof(observedAt))) {
    Serial.println("Time not synced yet, skipping");
    return;
  }

  char json[256];
  if (!buildReport(json, sizeof(json), humidity, temperature, observedAt, deviceName)) {
    Serial.println("Payload too large");
    return;    
  }

  Serial.printf("Uploading: %s\n", json);
  postReport(json);
}

}  // namespace

void setup() {
  Serial.begin(115200);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
  }
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  dht.begin();

  snprintf(deviceName, sizeof(deviceName), "esp32-%06x",
           static_cast<unsigned>(ESP.getEfuseMac() >> 24));

  connectWiFi();
  configTime(0, 0, "pool.ntp.org", "time.google.com");


}

void loop() {
  delay(reading_delay);

  if (WiFi.status() != WL_CONNECTED && !connectWiFi()) return;

  readAndSubmit();
}