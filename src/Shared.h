/*
   Two FreeRTOS tasks only:
     MAIN task  (loop): Link, Control, Drive, Sensors, Buzzer, Lights
     PERIPH task (low prio): Audio, Underglow, Storage (NVS writes)

   RULES
     1. Only the MAIN task touches Drive and Wire (I2C)
     2. Only the PERIPH task touches the DFPlayer UART, FastLED and NVS
     3. Data crosses tasks ONLY through what is declared in the
        "cross-talk" section below. Nothing else is shared
*/

#pragma once
#include <Arduino.h>
#include "Config.h"

// Sensors (main task)
enum class SensorStatus : uint8_t { OK, NOTHING_IN_RANGE, ERROR };

struct SensorReading {
  SensorStatus status = SensorStatus::ERROR;
  uint16_t cm = 0; // valid only when status == OK
  uint32_t atMs = 0; // millis() of the last completed measurement
};

struct SensorData {
  SensorReading front; // VL53L0X #1 (0x30)
  SensorReading rear; // VL53L0X #2 (0x31)
};

// Vehicle state (main task)
// Written by Control/Drive, READ by Lights, Buzzer, Link (telemetry).
struct VehicleState {
  int8_t throttlePct = 0; // what is really sent to the ESC, -100..100
  int8_t steer = 0; // -100..100 (%), sign = side, 0 = straight
  bool estop = false; // latched E-STOP  -> telemetry "es"
  bool autoStopLock = false; // forward throttle blocked after auto-stop -> "as"
  bool failsafeLock = false; // blocked after failsafe until g == 0
  bool failsafeActive = false; // no 'drv' for > FAILSAFE_MS
};

// Settings - profile
// Written by Control (when 'cfg' arrives) or Storage (at boot). Read by everyone
// Always access through Shared::settings() / Shared::setSettings() (mutex inside)
struct Settings {
  uint8_t limitPct = DEFAULT_LIMIT_PCT; // cfg.limit
  uint8_t autoStopCm = DEFAULT_AUTOSTOP_CM; // cfg.stop
  bool blinkers = true; // cfg.blk
  uint32_t ledRgb = DEFAULT_LED_RGB; // cfg.led  ("#RRGGBB" parsed to 0xRRGGBB)
  uint8_t brightnessPct = 50; // cfg.bri
  uint8_t volume = DEFAULT_VOLUME; // cfg.vol 0..30
  uint8_t hornTrack = 1; // cfg.horn 1..6
};

// Audio commands (main -> periph)
enum class AudioCmdType : uint8_t { HORN, RADIO, VOLUME };
struct AudioCmd {
  AudioCmdType type;
  uint8_t value;   // behavior depends on type: HORN: unused (uses settings.hornTrack) | RADIO: 1..5, 0 = stop | VOLUME: 0..30
};

namespace Shared {
  void begin();

  // main task
  extern VehicleState vehicle;
  extern SensorData sensors;

  // cross-talk
  Settings settings(); // returns a copy
  void setSettings(const Settings& s);

  bool pushAudio(const AudioCmd& c); // main -> periph (non-blocking, false if queue full)
  bool popAudio(AudioCmd& c); // periph side

  extern volatile uint8_t radioTrack; // periph writes, main reads (telemetry "r"); 0 = silence
  extern volatile bool appAlive; // main writes (any message < APP_ALIVE_MS ago)
  extern volatile bool underglowOn; // main writes (act led)

  // +1 on every setSettings(). PERIPH watches it: Storage saves to NVS after
  // NVS_SAVE_DELAY_MS without changes, Underglow and Audio apply new colour/volume.
  uint32_t settingsVersion();
}