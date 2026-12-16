/*
   Single LEDs on J_SWIATLA (MAIN task). Fully automatic - the app has no
   buttons for them (kontekst section 4).

     - headlights (GPIO17): on all the time while the car is powered
     - tail lights (GPIO18): on only while reversing (throttlePct < 0)
     - blinkers (GPIO15 left / GPIO16 right): blink on the side of the turn.
       On at |steer| >= BLINK_ON_PCT, off below BLINK_OFF_PCT (hysteresis).
       Disabled by settings.blinkers (cfg.blk = 0). They work during E-STOP;
       after failsafe Drive straightens the wheels, so they go off by themselves.

   Reads only Shared::vehicle and Shared::settings(). Writes nothing shared.
*/
#pragma once

namespace Lights {
  void begin();
  void update();
}
