#pragma once
#include <Arduino.h>
#include "Shared.h"

class Drive;

enum CfgField : uint32_t {
  CFG_LIMIT = 1u << 0,  // binary 0000001
  CFG_STOP = 1u << 1,   // binary 0000010
  CFG_BLK = 1u << 2,
  CFG_LED = 1u << 3,
  CFG_BRI = 1u << 4,
  CFG_VOL = 1u << 5,
  CFG_HORN = 1u << 6,
};

namespace Control {
    void begin(Drive* drive);
    void update();
    void onDrv(int g, int s, bool c);
    void onHorn();
    void onLed(bool on);
    void onEstop(bool on);
    void onRadio(uint8_t track);
    void onDisconnect();
    void onAnyMessage();
    void onCfg(const Settings& settings, uint32_t mask);
}