#include "Protocol.h"
#include <ArduinoJson.h>
#include "Config.h"
#include "Shared.h"
#include "Control.h"
#include "Logger.h"

namespace {

void logBad(const char* why) {
    static uint32_t last = 0;
    const uint32_t now = millis();
    if (now - last < 1000) return;
    last = now;
    Logger::add("Protocol: %s", why);
}

bool getInt(JsonVariantConst v, int& out) {
    if (!v.is<int>()) return false;
    out = v.as<int>();
    return true;
}

bool parseColor(const char* s, uint32_t& out) {
    if (!s || strlen(s) != 7 || s[0] != '#') return false;
    uint32_t v = 0;
    for (int i = 1; i < 7; i++) {
        const char c = s[i];
        uint8_t n;
        if (c >= '0' && c <= '9') n = c - '0';
        else if (c >= 'a' && c <= 'f') n = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') n = c - 'A' + 10;
        else return false;
        v = (v << 4) | n;
    }
    out = v;
    return true;
}

void fmtDist(const SensorReading& r, char* buf, size_t cap) {
    const bool stale = (millis() - r.atMs) > SENSOR_STALE_MS;
    if (stale || r.status == SensorStatus::ERROR) snprintf(buf, cap, "null");
    else if (r.status == SensorStatus::NOTHING_IN_RANGE) snprintf(buf, cap, "-1");
    else snprintf(buf, cap, "%u", (unsigned)r.cm);
}

void handleDrv(JsonObjectConst d) {
    int g, s;
    if (!getInt(d["g"], g) || !getInt(d["s"], s)) {
        logBad("drv without integer g/s ignored");
        return;
    }
    int c = 0;
    getInt(d["c"], c);
    Control::onDrv(constrain(g, -100, 100), constrain(s, -100, 100), c != 0);
}

void handleAct(JsonObjectConst d) {
    const char* a = d["a"] | "";
    int v;

    if (strcmp(a, "horn") == 0) {
        Control::onHorn();
    } else if (strcmp(a, "led") == 0) {
        if (getInt(d["on"], v)) Control::onLed(v != 0);
        else logBad("act led without on");
    } else if (strcmp(a, "estop") == 0) {
        if (getInt(d["on"], v)) Control::onEstop(v != 0);
        else logBad("act estop without on");
    } else if (strcmp(a, "radio") == 0) {
        if (getInt(d["n"], v) && v >= 0 && v <= RADIO_TRACKS) Control::onRadio(v);
        else logBad("act radio: bad n");
    } else {
        logBad("unknown act");
    }
}

void handleCfg(JsonObjectConst d) {
    Settings p;
    uint32_t mask = 0;
    int v;

    if (getInt(d["limit"], v)) { 
        p.limitPct = constrain(v, 0, 100);        
        mask |= CFG_LIMIT; 
    }
    if (getInt(d["stop"], v)) { 
        p.autoStopCm = constrain(v, 0, 100);        
        mask |= CFG_STOP;  
    }
    if (getInt(d["bri"], v)) { 
        p.brightnessPct = constrain(v, 0, 100);       
        mask |= CFG_BRI;   
    }
    if (getInt(d["vol"], v)) { 
        p.volume = constrain(v, 0, 30);         
        mask |= CFG_VOL;   
    }
    if (getInt(d["horn"], v)) {
        p.hornTrack = constrain(v, 1, HORN_TRACKS);
        mask |= CFG_HORN; 
    }

    JsonVariantConst blk = d["blk"];
    if (blk.is<bool>()) { 
        p.blinkers = blk.as<bool>(); 
        mask |= CFG_BLK; 
    }
    else if (getInt(blk, v)) { 
        p.blinkers = (v != 0);      
        mask |= CFG_BLK; 
    }

    JsonVariantConst led = d["led"];
    if (led.is<const char*>()) {
        uint32_t rgb;
        if (parseColor(led.as<const char*>(), rgb)) { p.ledRgb = rgb; mask |= CFG_LED; }
        else logBad("cfg: bad led colour ignored");
    }

    if (mask) Control::onCfg(p, mask);
}

size_t handlePing(JsonObjectConst d, char* reply, size_t cap) {
    JsonVariantConst id = d["id"];
    if (!id.is<long long>()) { 
        logBad("ping without id"); 
        return 0; 
    }
    const int n = snprintf(reply, cap, "{\"t\":\"pong\",\"id\":%lld}", (long long)id.as<long long>());
    return (n > 0 && (size_t)n < cap) ? (size_t)n : 0;
}

}

namespace Protocol {

size_t handle(const char* json, size_t len, char* reply, size_t cap) {
    if (reply && cap) reply[0] = '\0';

    static JsonDocument doc;
    if (deserializeJson(doc, json, len)) {
        logBad("bad JSON");
        return 0;
    }

    JsonObjectConst obj = doc.as<JsonObjectConst>();
    if (obj.isNull()) { 
        logBad("frame is not a JSON object"); 
        return 0; 
    }

    const char* t = obj["t"] | "";
    if (strcmp(t, "drv") == 0) handleDrv(obj);
    else if (strcmp(t, "act") == 0) handleAct(obj);
    else if (strcmp(t, "cfg") == 0) handleCfg(obj);
    else if (strcmp(t, "ping") == 0) return handlePing(obj, reply, cap);
    else logBad("unknown message type");
    return 0;
}

size_t hello(char* out, size_t cap) {
    const int n = snprintf(out, cap, "{\"t\":\"hello\",\"fw\":\"%s\"}", FW_VERSION);
    return (n > 0 && (size_t)n < cap) ? (size_t)n : 0;
}

size_t telemetry(char* out, size_t cap, int rssi, int tempC) {
    char d1[12], d2[12];
    fmtDist(Shared::sensors.front, d1, sizeof d1);
    fmtDist(Shared::sensors.rear,  d2, sizeof d2);

    const int n = snprintf(out, cap,
        "{\"t\":\"tel\",\"d1\":%s,\"d2\":%s,\"rssi\":%d,\"temp\":%d,"
        "\"es\":%d,\"as\":%d,\"fs\":%d,\"r\":%d}",
        d1, d2, rssi, tempC,
        Shared::vehicle.estop ? 1 : 0,
        Shared::vehicle.autoStopLock ? 1 : 0,
        Shared::vehicle.failsafeLock ? 1 : 0,
        (int)Shared::radioTrack
    );
    return (n > 0 && (size_t)n < cap) ? (size_t)n : 0;
}

}