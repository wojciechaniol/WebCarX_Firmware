/*
   Active buzzer ST1143 on GPIO7 (MAIN task) - parking sensor while reversing.

   Beeps only when throttle is negative and the rear sensor has a fresh reading
   closer than BEEP_START_CM: the closer, the faster; below BEEP_CONTINUOUS_CM
   a continuous tone. The car does not stop (kontekst section 4).
   Independent of the DFPlayer, so it works while the radio is playing.
*/
#pragma once

namespace Buzzer {
  void begin();
  void update();
}
