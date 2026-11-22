/*
   DFPlayer Mini on Serial1 (TX GPIO12, RX GPIO14, 9600 bps) - PERIPH task,
   the only task that touches the DFPlayer UART.

   Commands come from the MAIN task through Shared::popAudio():
     HORN       - plays settings.hornTrack. Radio playing -> advertise(n)
                  (/ADVERT/, music resumes afterwards); otherwise playFolder(1, n)
     RADIO n    - playFolder(2, n); n = 0 stops the radio
     VOLUME v   - volume 0..30 (also applied by itself when settings.volume changes)

   Radio is a "station": when the track ends it starts again from the beginning.
   Every AUDIO_POLL_MS we ask the DFPlayer whether it is playing (BUSY pin is not
   connected) and publish the result in Shared::radioTrack -> telemetry "r".
   r = number of the radio track that is really playing, 0 = radio silent.
*/
#pragma once

namespace Audio {
  void begin();   // blocks up to ~3 s (DFPlayer reset) - call from the PERIPH task
  void update();
}
