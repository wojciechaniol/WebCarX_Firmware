#include "Logger.h"

char Logger::_buf[LOG_LINES][LOG_WIDTH];
uint32_t Logger::_next = 0;
SemaphoreHandle_t Logger::_mutex = nullptr;

void Logger::begin() {
  _mutex = xSemaphoreCreateMutex();
  _next = 0;
  for (uint8_t i = 0; i < LOG_LINES; i++) _buf[i][0] = '\0';
}

void Logger::add(const char* fmt, ...) {
  char line[LOG_WIDTH];
  va_list args;
  va_start(args, fmt);
  vsnprintf(line, sizeof(line), fmt, args);
  va_end(args);

  for (char* p = line; *p; p++) {
    if (*p == '"' || *p == '\\') *p = '\'';
    else if ((uint8_t)*p < 32)   *p = ' ';
  }

  char stamp[LOG_WIDTH + 16];
  uint32_t s = millis() / 1000;
  snprintf(stamp, sizeof(stamp), "[%02u:%02u] %s",
           (unsigned)(s / 60), (unsigned)(s % 60), line);

  if (_mutex) xSemaphoreTake(_mutex, portMAX_DELAY);
  strncpy(_buf[_next % LOG_LINES], stamp, LOG_WIDTH - 1);
  _buf[_next % LOG_LINES][LOG_WIDTH - 1] = '\0';
  _next++;

  Serial.println(stamp);
  if (_mutex) xSemaphoreGive(_mutex);
}

String Logger::json(uint32_t since) {
  uint32_t first = (_next > LOG_LINES) ? (_next - LOG_LINES) : 0;
  if (since < first) since = first;

  String out = "[";
  bool comma = false;
  for (uint32_t i = since; i < _next; i++) {
    if (comma) out += ',';
    out += '"';
    out += _buf[i % LOG_LINES];
    out += '"';
    comma = true;
  }
  out += ']';
  return out;
}
