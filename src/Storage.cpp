#include "Storage.h"
#include <Preferences.h>
#include "Config.h"
#include "Shared.h"
#include "Logger.h"

namespace {

constexpr char NVS_NAMESPACE[] = "webcar";
constexpr char KEY_SETTINGS[] = "settings";
// Change this whenever struct Settings changes - old data is then ignored
constexpr char KEY_LAYOUT[] = "layout";
constexpr uint8_t LAYOUT_VERSION = 1;

Preferences prefs;
uint32_t savedVersion = 0;    // settings version that is in flash
uint32_t seenVersion = 0;     // last version we noticed
uint32_t changedAtMs = 0;     // when we noticed it

// Values from flash could be from an older firmware - keep them in range
void clampSettings(Settings& s) {
  s.limitPct = constrain(s.limitPct, 0, 100); // add const in config so that no hard coded values of 0 and 100
  s.autoStopCm = constrain(s.autoStopCm, 0, 100);
  s.brightnessPct = constrain(s.brightnessPct, 0, 100);
  s.volume = constrain(s.volume, 0, 30);
  s.hornTrack = constrain(s.hornTrack, 1, HORN_TRACKS);
  s.ledRgb &= 0xFFFFFF;
}

void save() {
  const Settings s = Shared::settings();
  prefs.putUChar(KEY_LAYOUT, LAYOUT_VERSION);
  prefs.putBytes(KEY_SETTINGS, &s, sizeof s);
  Logger::add("Storage: settings saved");
}

}

namespace Storage {

void load() {
  prefs.begin(NVS_NAMESPACE, false);

  Settings s;
  const bool sameLayout = prefs.getUChar(KEY_LAYOUT, 0) == LAYOUT_VERSION;
  if (sameLayout && prefs.getBytes(KEY_SETTINGS, &s, sizeof s) == sizeof s) {
    clampSettings(s);
    Shared::setSettings(s);
    Logger::add("Storage: settings loaded (limit %u%%, vol %u)", s.limitPct, s.volume);
  } else {
    Logger::add("Storage: no saved settings, using defaults");
  }

  savedVersion = seenVersion = Shared::settingsVersion();  // what we loaded is already in flash
}

void update() {
  const uint32_t v = Shared::settingsVersion();
  const uint32_t now = millis();

  if (v != seenVersion) {  // something changed - restart the waiting time
    seenVersion = v;
    changedAtMs = now;
  }
  if (seenVersion != savedVersion && now - changedAtMs >= NVS_SAVE_DELAY_MS) {
    save();
    savedVersion = seenVersion;
  }
}

}
