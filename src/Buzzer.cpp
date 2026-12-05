#include "Buzzer.h"
#include "Config.h"
#include "Shared.h"

namespace {

uint32_t periodStartMs = 0;
bool wasBeeping = false;

// Distance to the obstacle behind, or -1 when there is nothing to warn about
int rearObstacleCm() {
  const SensorReading& r = Shared::sensors.rear;
  const bool fresh = (millis() - r.atMs) <= SENSOR_STALE_MS;
  if (!fresh || r.status != SensorStatus::OK) return -1;
  return r.cm;
}

// Beep period: BEEP_SLOW at BEEP_START_CM, BEEP_FAST at BEEP_CONTINUOUS_CM
uint32_t beepPeriodMs(int cm) {
  return map(cm, BEEP_CONTINUOUS_CM, BEEP_START_CM, BEEP_FAST_PERIOD_MS, BEEP_SLOW_PERIOD_MS);
}

}

namespace Buzzer {

void begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
}

void update() {
  const uint32_t now = millis();
  const int cm = (Shared::vehicle.throttlePct < 0) ? rearObstacleCm() : -1;

  bool on = false;
  if (cm >= 0 && cm < BEEP_CONTINUOUS_CM) {
    on = true;  // very close: continuous tone
  } else if (cm >= 0 && cm <= BEEP_START_CM) {
    if (!wasBeeping) periodStartMs = now;  // start with a beep, not with silence
    const uint32_t period = beepPeriodMs(cm);
    on = ((now - periodStartMs) % period) < period / 2;
  }
  wasBeeping = (cm >= 0 && cm <= BEEP_START_CM);

  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

}
