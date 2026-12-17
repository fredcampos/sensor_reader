#include <DHT.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>

#include "secrets.h"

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

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected, IP: ");
    Serial.println(WiFi.localIP());

    Serial.println("Setting time...");
    configTime(0, 0, "pool.ntp.org");

  } else {
    Serial.println("Wi-Fi connection failed");
  }
}

/**
{
  "sensorId": "sensor-1",
  "sensorName": "greenhouse-west",
  "observedAt": "2026-01-30T12:00:00Z",
  "temperature": { "value": 22.5, "unit": "C" },
  "moisture": { "value": 45, "unit": "%" }
}


*/

int submitReadings(float humidity, float temperature) {
  if (WiFi.status() != WL_CONNECTED) return 0;

  char observedAt[11]; 
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10000)) {
    strftime(observedAt, sizeof(observedAt), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  }
  String hostname = "192.168.1.7";
  String port = "3000";
  String path = "/api/v1/reports";
  String url = "http://" + hostname + ":" + port + "" + path;

  JSONVar doc;
  doc["humidity"]["value"] = humidity;
  doc["humidity"]["unit"] =  "%"";
  doc["temperature"]["unit"] = temperature;
  doc["temperature"]["value"] = "C";
  doc["observedAt"] = observedAt;
  String jsonString = JSON.stringify(doc);

  //Serial.println(jsonString);

  // HTTPClient http;
  // http.begin(url);
  // http.addHeader("Content-Type", "application/json");

  // int httpCode = http.POST(jsonString);
  // if (httpCode > 0) {
    
  //   if (httpCode == HTTP_CODE_OK) {
  //     String payload = http.getString();
  //     Serial.println(payload);
  //   } else {
  //     // HTTP header has been send and Server response header has been handled
  //     Serial.printf("[HTTP] GET/POST... code: %d\n", httpCode);
  //   }
  // }
  // http.end();
  // free(observedAt);
}

  void setup() {
    Serial.begin(115200);
    dht.begin();
    connectWiFi();
    delay(3000);
    
  }


  void loop() {
    delay(5000);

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

    Serial.printf("Temp: %.1f C  Humidity: %.1f %%\n", temperature, humidity);

    int result = submitReadings(humidity, temperature);
  }