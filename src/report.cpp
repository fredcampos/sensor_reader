#include "report.h"
#include <ArduinoJson.h>

bool buildReport(char *out, size_t size, float humidity, float temperature,
                 const char *observedAt, const char *deviceId) {
  JsonDocument doc;
  doc["humidity"]["value"] = humidity;
  doc["humidity"]["unit"] = "%";
  doc["temperature"]["value"] = temperature;
  doc["temperature"]["unit"] = "C";
  doc["observedAt"] = observedAt;
  doc["deviceId"] = deviceId;

  if (measureJson(doc) >= size) return false;
  serializeJson(doc, out, size);
  return true;
}