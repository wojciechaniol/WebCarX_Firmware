/*
   WS2813 underglow strip on GPIO6, NUM_LED diodes (PERIPH task - the only
   task that touches FastLED).

   Lit only when BOTH:
     - Shared::underglowOn  (app sent act led on=1)
     - Shared::appAlive     (app spoke in the last APP_ALIVE_MS)
   so the strip goes dark by itself when the app disappears (kontekst section 3).

   Colour = settings.ledRgb, brightness = settings.brightnessPct, where 100 %
   in the app = UNDERGLOW_MAX_BRIGHT (power limit of the 5 V converter).
*/
#pragma once

namespace Underglow {
  void begin();
  void update();
}
