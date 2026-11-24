#include "Link.h"
#include <WiFi.h>
#include <WebSocketsServer.h>
#include "Config.h"
#include "Control.h"
#include "Protocol.h"
#include "Logger.h"

static WebSocketsServer ws(WS_PORT);
static int activeClient = -1;     // client number, -1 = nobody
static uint32_t lastTelMs = 0;
static uint32_t lastWifiTry = 0;
static bool wifiWasUp = false;

static void sendTo(int client, const char* text, size_t len) {
  if (client < 0 || len == 0) return;
  ws.sendTXT((uint8_t)client, text, len);
}

static void onEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {

    case WStype_CONNECTED: {
      const int old = activeClient;
      activeClient = num;
      if (old >= 0 && old != (int)num) ws.disconnect((uint8_t)old);
      Logger::add("WS: client %u connected%s", (unsigned)num, old >= 0 ? " (replaced old one)" : "");

      Control::onAnyMessage();

      char buf[48];
      sendTo(num, buf, Protocol::hello(buf, sizeof buf));
      break;
    }

    case WStype_DISCONNECTED:
      if ((int)num == activeClient) {
        activeClient = -1;
        Control::onDisconnect();
        Logger::add("WS: client %u disconnected", (unsigned)num);
      }
      break;

    case WStype_TEXT: {
      if ((int)num != activeClient) break;
      if (length == 0 || length > WS_MAX_FRAME_BYTES) break;

      Control::onAnyMessage();

      char reply[64];
      sendTo(num, reply, Protocol::handle((const char*)payload, length, reply, sizeof reply));
      break;
    }

    default:
      break;
  }
}

static void checkWifi() {
  const bool up = (WiFi.status() == WL_CONNECTED);
  const uint32_t now = millis();

  if (up != wifiWasUp) {
    wifiWasUp = up;
    if (up) Logger::add("WiFi: connected, IP %s, RSSI %d dBm", WiFi.localIP().toString().c_str(), WiFi.RSSI());
    else Logger::add("WiFi: connection lost");
  }

  if (!up && (now - lastWifiTry) >= WIFI_RETRY_MS) {
    lastWifiTry = now;
    WiFi.reconnect();
  }
}

namespace Link {

void begin() {
  WiFi.persistent(false); // do not rewrite flash on every connect
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.config(IPAddress(IP_CAR[0], IP_CAR[1], IP_CAR[2], IP_CAR[3]),
              IPAddress(IP_GATEWAY[0], IP_GATEWAY[1], IP_GATEWAY[2], IP_GATEWAY[3]),
              IPAddress(IP_MASK[0], IP_MASK[1], IP_MASK[2], IP_MASK[3])
            );
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiTry = millis();

  ws.begin();
  ws.onEvent(onEvent);
  Logger::add("Link: connecting to \"%s\", WebSocket on port %u", WIFI_SSID, (unsigned)WS_PORT);
}

void update() {
  ws.loop();
  checkWifi();

  const uint32_t now = millis();
  if (activeClient >= 0 && (now - lastTelMs) >= TEL_PERIOD_MS) {
    lastTelMs = now;
    char buf[192];
    const int temp = (int)lroundf(temperatureRead());
    sendTo(activeClient, buf, Protocol::telemetry(buf, sizeof buf, WiFi.RSSI(), temp));
  }
}

bool connected() { return activeClient >= 0; }
int  rssi()      { return WiFi.RSSI(); }

}