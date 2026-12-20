#include <DHT.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <base64.h>
#include "env.h"

#define DHTPIN 4
#define DHTTYPE DHT11

#ifdef ESP8266
int chip_id = ESP.getChipId();
#elif defined(ESP32)
int chip_id = ESP.getEfuseMac();
#endif

DHT dht(DHTPIN, DHTTYPE);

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
    Serial.print(" Connected to WiFi");
  } else {
    Serial.println("Wi-Fi connection failed");
  }

  WiFiClient test;
  IPAddress ip;
  ip.fromString(host_name);   
  Serial.printf("WiFi status: %d, my IP: %s, device name: %s\n", WiFi.status(), WiFi.localIP().toString().c_str(), deviceName.c_str());
  Serial.println(test.connect(ip, 3000) ? "TCP ok :-D" : "TCP failed :-()"); 
  test.stop();
}

int submitReadings(float humidity, float temperature) {
  if (WiFi.status() != WL_CONNECTED) return 0;

  char observedAt[21] = "";
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10000)) {
    strftime(observedAt, sizeof(observedAt), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  }
  char url[60] = "";
  sprintf(url, "http://%s:%s/api/v1/reports", host_name, "3000");
  JSONVar doc;
  doc["humidity"]["value"] = humidity;
  doc["humidity"]["unit"] = "%";
  doc["temperature"]["unit"] = "C";
  doc["temperature"]["value"] = temperature;
  doc["observedAt"] = observedAt;
  doc["deviceId"] = WiFi.getHostname();

  char auth[20];
  sprintf(auth, "%s:%s", auth_username, auth_password);
  String authString = "Basic " +  base64::encode(String(auth));
  HTTPClient http;  
  http.begin(url);  
  
  http.addHeader("Authorization", authString);
  http.addHeader("Content-Type", "application/json");
  String json = JSON.stringify(doc);
  Serial.print("Uploading: ");
  Serial.println(json);

  int httpCode = http.POST(json);
  
  if (httpCode > 0) {    
    if (httpCode >= 200 && httpCode < 300) {
      Serial.print("Result: ");
      Serial.println(http.getString());
    } else {
      Serial.printf("[HTTP] GET/POST... code: %d\n", httpCode);
    }
  } else {
     Serial.printf("[HTTP] failed: %d (%s)\n", httpCode, http.errorToString(httpCode).c_str());
    
  }
  http.end();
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

  int result = submitReadings(humidity, temperature);
}