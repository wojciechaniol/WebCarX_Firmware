#include "Control.h"

namespace Control {
static int reqG = 0, reqS = 0;
static bool reqCruise = false, reqEstop = false;
static uint32_t lastDrvMs = 0, lastMsgMs = 0;
static Drive* drv = nullptr;

void begin(Drive* drive) {
    drv = drive;
    reqG = 0;
    reqS = 0;
    reqCruise = false;
    reqEstop = false;
    lastDrvMs = millis();
    lastMsgMs = millis();
}

void update() {
    
}

void onDrv(int g, int s, bool c) {
    reqG = g;
    reqS = s;
    reqCruise = c;
    lastDrvMs = millis();
}

void onHorn() {
    Shared::pushAudio({AudioCmdType::HORN, 0});
}

void onLed(bool on) {
    Shared::underglowOn = on;
}

void onEstop(bool on) {
    reqEstop = on;
}

void onRadio(uint8_t track) {
    Shared::pushAudio({AudioCmdType::RADIO, track});
}

void onDisconnect() {
    Shared::appAlive = false;
}

void onAnyMessage() {
    lastMsgMs = millis();
}

void onCfg(const Settings& settings, uint32_t mask) {
    Settings s = Shared::settings();
    if (mask & CFG_LIMIT) s.limitPct = settings.limitPct;
    if (mask & CFG_STOP) s.autoStopCm = settings.autostopCm;
}

}