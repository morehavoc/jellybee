// Small shared helpers: logging and one lock for state that several tasks touch.
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// The USB console is only plugged in for service (main power off), so never let a print wait for a host.
#define logf(...) do { if (Serial) Serial.printf(__VA_ARGS__); } while (0)

// Guards settings Strings, the history ring and the last result. Hold it briefly; never across a move or HTTP call.
extern SemaphoreHandle_t stateMutex;
struct StateLock {
  StateLock()  { xSemaphoreTakeRecursive(stateMutex, portMAX_DELAY); }
  ~StateLock() { xSemaphoreGiveRecursive(stateMutex); }
};

// Constant-time compare so the response time does not leak how much of a guessed key was right.
inline bool safeEquals(const String &a, const String &b) {
  size_t n = a.length() > b.length() ? a.length() : b.length();
  uint8_t diff = a.length() != b.length();
  for (size_t i = 0; i < n; i++) {
    uint8_t x = i < a.length() ? a[i] : 0, y = i < b.length() ? b[i] : 0;
    diff |= x ^ y;
  }
  return diff == 0;
}
