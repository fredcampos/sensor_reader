#include <DHT.h>
#include <WiFi.h>
#include <ArduinoHttpClient.h>
#include <Arduino_JSON.h>
#include <base64.h>
#include "env.h"

#define DHTPIN 4
#define DHTTYPE DHT11


DHT dht(DHTPIN, DHTTYPE);

WiFiClient wifi;
HttpClient http = HttpClient(wifi, host_name, 3000);

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  String deviceName = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  WiFi.setHostname(deviceName.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(" Connected to WiFi\n");
  } else {
    Serial.println("Wi-Fi connection failed");
  }

  WiFiClient test;
  IPAddress ip;
  ip.fromString(host_name);   
  Serial.printf("WiFi status: %d, my IP: %s, device name: %s\n", WiFi.status(), WiFi.localIP().toString().c_str(), deviceName.c_str());
  Serial.println(test.connect(ip, 3000) ? "TCP ok :-D" : "TCP failed :-(... is your backend sever running?"); 
  test.stop();
}

int submitReadings(float humidity, float temperature) {
  if (WiFi.status() != WL_CONNECTED) return 0;

  char observedAt[21] = "";
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10000)) {
    strftime(observedAt, sizeof(observedAt), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  }

  JSONVar doc;
  doc["humidity"]["value"] = humidity;
  doc["humidity"]["unit"] = "%";
  doc["temperature"]["unit"] = "C";
  doc["temperature"]["value"] = temperature;
  doc["observedAt"] = observedAt;
  doc["deviceId"] = WiFi.getHostname();
  String json = JSON.stringify(doc);
  Serial.print("Uploading: ");
  Serial.println(json);

  http.beginRequest();
  http.post("/api/v1/reports");
  http.sendBasicAuth(auth_username, auth_password);
  http.sendHeader("Content-Type", "application/json");
  http.sendHeader("Content-Length", json.length());
  http.beginBody();
  http.print(json);
  http.endRequest();

  int httpCode = http.responseStatusCode();
  
  if (httpCode > 0) {    
    if (httpCode >= 200 && httpCode < 300) {
      Serial.print("Result: ");
      Serial.println(http.responseBody());
    } else {
      Serial.printf("[HTTP] POST... code: %d\n", httpCode);
      return 0;
    }
  } else {
     Serial.printf("[HTTP] failed: %d (%s)\n", httpCode, http.responseBody().c_str());    
     return 0;
  }

  return 1;
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  connectWiFi();
  delay(3000);
  Serial.println("Setting time...");
  delay(3000);
  configTime(0, 0, "pool.ntp.org", "time.google.com");    
}

void loop() {
  delay(reading_delay);

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost, reconnecting");
    connectWiFi();
  }

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Read failed, check wiring");
    return;
  }

  submitReadings(humidity, temperature);
}