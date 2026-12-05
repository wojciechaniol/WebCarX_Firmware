#include "Audio.h"
#include <DFRobotDFPlayerMini.h>
#include "Config.h"
#include "Shared.h"
#include "Logger.h"

namespace {

DFRobotDFPlayerMini df;
bool dfOk = false;

uint8_t radioWanted = 0;     // radio track the app asked for, 0 = off
bool playing = false;        // last answer of the DFPlayer to "are you playing?"
uint8_t appliedVolume = 255; // 255 = nothing sent yet
uint32_t seenSettingsVersion = 0;
uint32_t lastPollMs = 0;
uint32_t startedAtMs = 0;    // when we last started a track (radio or horn)

// Right after play the DFPlayer may still answer "stopped" - trust our own
// "playing" for one poll period instead of restarting the track again
constexpr uint32_t START_GRACE_MS = AUDIO_POLL_MS;

void setVolume(uint8_t v) {
  v = constrain(v, 0, 30);
  if (v == appliedVolume) return;
  df.volume(v);
  appliedVolume = v;
}

void startRadio(uint8_t n) {
  df.playFolder(RADIO_FOLDER, n);
  playing = true;  // until the next poll says otherwise
  startedAtMs = millis();
}

void horn() {
  const uint8_t n = Shared::settings().hornTrack;
  // advert works only while something is playing; at a wrong moment it can stop playback
  if (radioWanted && playing) {
    df.advertise(n);
  } else {
    df.playFolder(HORN_FOLDER, n);
    playing = true;
    startedAtMs = millis();
  }
}

void handle(const AudioCmd& c) {
  switch (c.type) {
    case AudioCmdType::HORN:
      horn();
      break;
    case AudioCmdType::RADIO:
      radioWanted = (c.value <= RADIO_TRACKS) ? c.value : 0;
      if (radioWanted) startRadio(radioWanted);
      else { df.stop(); playing = false; }
      break;
    case AudioCmdType::VOLUME:
      setVolume(c.value);
      break;
  }
}

// Asks the DFPlayer whether it plays. Restarts the radio when its track ended
// (or when a horn played with playFolder() replaced it).
void poll() {
  if (millis() - startedAtMs < START_GRACE_MS) return;

  const int state = df.readState();  // waits for the answer, up to ~0.5 s
  if (state < 0) return;             // no answer - keep the previous value
  playing = (state & 0xFF) == 1;     // low byte: 0 stopped, 1 playing, 2 paused

  if (radioWanted && !playing) startRadio(radioWanted);
}

// Drain messages the DFPlayer sends by itself (track finished, card removed, errors)
void readEvents() {
  while (df.available()) {
    const uint8_t type = df.readType();
    const int value = df.read();
    if (type == DFPlayerError) Logger::add("Audio: DFPlayer error %d", value);
    else if (type == DFPlayerCardRemoved) Logger::add("Audio: SD card removed");
    else if (type == DFPlayerCardInserted) Logger::add("Audio: SD card inserted");
  }
}

}

namespace Audio {

void begin() {
  Serial1.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  dfOk = df.begin(Serial1, /*isACK=*/true, /*doReset=*/true);
  if (!dfOk) {
    Logger::add("Audio: DFPlayer not responding (wiring, 1k resistor, SD card?)");
    return;
  }
  seenSettingsVersion = Shared::settingsVersion();
  setVolume(Shared::settings().volume);
  Logger::add("Audio: DFPlayer OK");
}

void update() {
  AudioCmd c;
  if (!dfOk) {
    while (Shared::popAudio(c)) {}  // nobody to play it - just empty the queue
    Shared::radioTrack = 0;
    return;
  }

  while (Shared::popAudio(c)) handle(c);

  const uint32_t v = Shared::settingsVersion();
  if (v != seenSettingsVersion) {
    seenSettingsVersion = v;
    setVolume(Shared::settings().volume);
  }

  readEvents();

  const uint32_t now = millis();
  if (now - lastPollMs >= AUDIO_POLL_MS) {
    lastPollMs = now;
    poll();
  }

  Shared::radioTrack = (radioWanted && playing) ? radioWanted : 0;
}

}
