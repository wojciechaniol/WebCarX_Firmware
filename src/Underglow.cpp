#include "Underglow.h"
#include <FastLED.h>
#include "Config.h"
#include "Shared.h"

namespace {

CRGB leds[NUM_LED];
CRGB shownColor = CRGB::Black;
uint32_t lastShowMs = 0;

// Colour of every diode, brightness already applied (0..UNDERGLOW_MAX_BRIGHT)
CRGB wantedColor() {
  if (!Shared::underglowOn || !Shared::appAlive) return CRGB::Black;

  const Settings s = Shared::settings();
  CRGB c(s.ledRgb);  // 0xRRGGBB
  c.nscale8_video(s.brightnessPct * UNDERGLOW_MAX_BRIGHT / 100);
  return c;
}

void show(const CRGB& c) {
  fill_solid(leds, NUM_LED, c);
  FastLED.show();
  shownColor = c;
  lastShowMs = millis();
}

}

namespace Underglow {

void begin() {
  FastLED.addLeds<WS2813, PIN_UNDERGLOW, GRB>(leds, NUM_LED);
  FastLED.setBrightness(255);  // brightness is applied per colour in wantedColor()
  show(CRGB::Black);           // strip off after power-on (kontekst section 3)
}

void update() {
  const CRGB c = wantedColor();
  if (c != shownColor || millis() - lastShowMs >= UNDERGLOW_REFRESH_MS) show(c);
}

}
