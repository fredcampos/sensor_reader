#include <ArduinoJson.h>
#include <unity.h>
#include "report.h"

void setUp() {}
void tearDown() {}

void test_builds_expected_fields() {
  char json[256];
  TEST_ASSERT_TRUE(buildReport(json, sizeof(json), 55.0f, 23.0f,
                               "2026-12-21T07:11:10Z", "esp32-abc123"));

  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, static_cast<const char *>(json)));

  TEST_ASSERT_EQUAL_FLOAT(55.0f, doc["humidity"]["value"].as<float>());
  TEST_ASSERT_EQUAL_STRING("%", doc["humidity"]["unit"]);
  TEST_ASSERT_EQUAL_FLOAT(23.0f, doc["temperature"]["value"].as<float>());
  TEST_ASSERT_EQUAL_STRING("C", doc["temperature"]["unit"]);
  TEST_ASSERT_EQUAL_STRING("2026-12-21T07:11:10Z", doc["observedAt"]);
  TEST_ASSERT_EQUAL_STRING("esp32-abc123", doc["deviceId"]);
}

void test_rejects_small_buffer() {
  char json[16];
  TEST_ASSERT_FALSE(buildReport(json, sizeof(json), 55.0f, 23.0f,
                                "2026-12-21T07:11:10Z", "esp32-abc123"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_builds_expected_fields);
  RUN_TEST(test_rejects_small_buffer);
  return UNITY_END();
}