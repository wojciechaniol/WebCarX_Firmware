#include "Control.h"
#include "Drive.h"

namespace Control {
static int reqG = 0, reqS = 0;
static bool reqCruise = false, reqEstop = false, failsafeLock = false;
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
    const uint32_t now = millis();

    int g = reqG;
    int s = reqS;
    const Settings cfg = Shared::settings();

    if (now - lastDrvMs > FAILSAFE_MS) {
        g = 0;
        s = 0;
        failsafeLock = true;
    }

    if (now - lastMsgMs > APP_ALIVE_MS) {
        Shared::appAlive = false;
    }

    if (reqEstop) {
        g = 0;
    }

    int applied_g = g*cfg.limitPct / 100;
    applied_g = constrain(applied_g, -HARD_CAP_PCT, HARD_CAP_PCT);
    int applied_s = constrain(s, -100, 100);

    if (!drv->ready()) applied_g = 0;

    drv->setPower(applied_g);
    drv->setSteer(applied_s);
    Shared::vehicle.throttlePct = applied_g;
    Shared::vehicle.steer = applied_s;
    Shared::vehicle.estop = reqEstop;
    Shared::vehicle.failsafeLock = failsafeLock;
}

void onDrv(int g, int s, bool c) {
    reqG = g;
    reqS = s;
    reqCruise = c;

    if (g == 0) {
        failsafeLock = false;
    }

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
    Shared::appAlive = true;
}

void onCfg(const Settings& settings, uint32_t mask) {
    Settings s = Shared::settings();
    if (mask & CFG_LIMIT) s.limitPct = settings.limitPct;
    if (mask & CFG_STOP) s.autoStopCm = settings.autoStopCm;
    if (mask & CFG_BLK) s.blinkers = settings.blinkers;
    if (mask & CFG_LED) s.ledRgb = settings.ledRgb;
    if (mask & CFG_BRI) s.brightnessPct = settings.brightnessPct;
    if (mask & CFG_VOL) s.volume = settings.volume;
    if (mask & CFG_HORN) s.hornTrack = settings.hornTrack;

    Shared::setSettings(s);
}

}