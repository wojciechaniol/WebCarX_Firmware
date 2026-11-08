/* =====================================================================
   Logger.h - wspolny log dla Serial i przegladarki.
   Bufor kolowy: przegladarka pyta "daj mi linie od numeru N".
   ===================================================================== */
#pragma once
#include <Arduino.h>

constexpr uint8_t  LOG_LINES = 40;
constexpr uint8_t  LOG_WIDTH = 96;

class Logger {
public:
  static void begin();
  static void add(const char* fmt, ...);

  static uint32_t nextSeq() { return _next; }
  // Zwraca linie o numerach >= since jako tablice JSON.
  static String json(uint32_t since);

private:
  static char     _buf[LOG_LINES][LOG_WIDTH];
  static uint32_t _next;   // numer, ktory dostanie nastepna linia
};
