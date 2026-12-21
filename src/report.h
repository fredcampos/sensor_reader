#pragma once
#include <stddef.h>

bool buildReport(char *out, size_t size, float humidity, float temperature,
                 const char *observedAt, const char *deviceId);