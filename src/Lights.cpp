#include "Lights.h"
#include "Config.h"
#include "Shared.h"

namespace {

int blinkSide = 0;          // -1 = left, 0 = none, 1 = right
uint32_t phaseStartMs = 0;  // when the current blinking started

void setOutput(int pin, bool on) {
  digitalWrite(pin, on ? HIGH : LOW);
}

// Which side should blink, with hysteresis: a small correction does not
// start the blinker, and a turn near the threshold does not make it flicker.
int sideFor(int steer, bool enabled) {
  if (!enabled) return 0;
  if (steer >= BLINK_ON_PCT) return 1;
  if (steer <= -BLINK_ON_PCT) return -1;
  if (abs(steer) < BLINK_OFF_PCT) return 0;
  // between OFF and ON: keep blinking only if we are still turning to the same side
  if (blinkSide == 1 && steer > 0) return 1;
  if (blinkSide == -1 && steer < 0) return -1;
  return 0;
}

}

namespace Lights {

void begin() {
  pinMode(PIN_HEADLIGHT, OUTPUT);
  pinMode(PIN_TAILLIGHT, OUTPUT);
  pinMode(PIN_BLINK_L, OUTPUT);
  pinMode(PIN_BLINK_R, OUTPUT);

  setOutput(PIN_HEADLIGHT, true);  // headlights: always on
  setOutput(PIN_TAILLIGHT, false);
  setOutput(PIN_BLINK_L, false);
  setOutput(PIN_BLINK_R, false);
}

void update() {
  const uint32_t now = millis();
  const VehicleState& v = Shared::vehicle;

  setOutput(PIN_TAILLIGHT, v.throttlePct < 0);

  const int side = sideFor(v.steer, Shared::settings().blinkers);
  if (side != blinkSide) {
    blinkSide = side;
    phaseStartMs = now;  // a new blink always starts with the LED on
  }

  const bool lit = blinkSide != 0 && ((now - phaseStartMs) / BLINK_HALF_PERIOD_MS) % 2 == 0;
  setOutput(PIN_BLINK_L, lit && blinkSide == -1);
  setOutput(PIN_BLINK_R, lit && blinkSide == 1);
}

}
