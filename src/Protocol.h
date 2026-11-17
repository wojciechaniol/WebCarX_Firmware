/*
  - Knows the message format and NOTHING about WiFi or sockets: text goes in, text comes out.
  - Makes no decisions: it validates a message and calls the matching
     Control::on...() function. Failsafe, E-STOP, limits all in Control.
  - No timers, no state, no hardware

  Output goes into a caller-supplied char buffer (no String, no heap
  growth over hours of running). All functions return the number of
  characters written, 0 = nothing to send (or the buffer was too small).
*/
#pragma once
#include <Arduino.h>

namespace Protocol {
  size_t handle(const char* json, size_t len, char* reply, size_t cap);

  size_t hello(char* out, size_t cap);

  size_t telemetry(char* out, size_t cap, int rssi, int tempC);
}