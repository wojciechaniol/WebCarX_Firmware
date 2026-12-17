#pragma once
#include <Arduino.h>
#include <freertos/semphr.h>

constexpr uint8_t LOG_LINES = 40;
constexpr uint8_t LOG_WIDTH = 96;

class Logger {
public:
  static void begin();
  static void add(const char* fmt, ...);

  static uint32_t nextSeq() { return _next; }
  static String json(uint32_t since);

private:
  static char _buf[LOG_LINES][LOG_WIDTH];
  static uint32_t _next;
  static SemaphoreHandle_t _mutex;
};
