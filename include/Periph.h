/*
   Starts the PERIPH task (low priority, core 0): Underglow, Audio, Storage.
   Slow things live here (DFPlayer UART answers, flash writes), so they never
   delay the MAIN loop with WebSocket, failsafe and driving.

   Order in setup():
     Shared::begin();
     Storage::load();      // before anything reads settings
     Sensors::begin(); Lights::begin(); Buzzer::begin();
     Periph::begin();
*/
#pragma once

namespace Periph {
  void begin();
}
