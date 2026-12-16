/* =====================================================================
   Optional debug switches (see platformio.ini, env car-debug):
     -DDEBUG_SERIAL_CMD paste JSON frames into the Serial monitor (no WiFi)
     -DDEBUG_LOOP_TIME log the slowest loop() pass every 5 s (failsafe needs << 300 ms)
   ===================================================================== */
#include <Arduino.h>
#include "Config.h"
#include "Logger.h"
#include "Shared.h"
#include "Storage.h"
#include "Drive.h"
#include "Control.h"
#include "Sensors.h"
#include "Lights.h"
#include "Buzzer.h"
#include "Link.h"
#include "Periph.h"
#ifdef DEBUG_SERIAL_CMD
#include "Protocol.h"
#endif

static Drive drive;

// main without rtos tasks for now

void setup() {
  Serial.begin(115200);
  Logger::begin();
  Shared::begin();      // mutex + audio queue, before anything touches Shared

  drive.begin();

  Storage::load();
  Control::begin(&drive);

  Sensors::begin();
  Lights::begin();
  Buzzer::begin();
  Link::begin();

  Periph::begin();

#ifdef DEBUG_SERIAL_CMD
  Serial.setTimeout(10);
  Logger::add("DEBUG: paste a JSON frame + Enter to inject it");
#endif
}

void loop() {
#ifdef DEBUG_LOOP_TIME
  static uint32_t worstUs = 0, reportMs = 0;
  const uint32_t t0 = micros();
#endif

#ifdef DEBUG_SERIAL_CMD
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    char reply[64];
    const size_t n = Protocol::handle(line.c_str(), line.length(), reply, sizeof reply);
    if (n) Serial.println(reply);
    Control::onAnyMessage();
  }
#endif

  Link::update();
  Sensors::update();
  Control::update();
  drive.update();
  Lights::update();
  Buzzer::update();

#ifdef DEBUG_LOOP_TIME
  const uint32_t dt = micros() - t0;
  if (dt > worstUs) worstUs = dt;
  if (millis() - reportMs >= 5000) {
    reportMs = millis();
    Logger::add("loop: worst pass %lu us", (unsigned long)worstUs);
    worstUs = 0;
  }
#endif

  delay(1);
}