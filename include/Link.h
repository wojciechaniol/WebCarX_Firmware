/*
   Moves text. Does NOT understand it (that is Protocol) and makes no
   decisions about the car (that is Control).

   Responsibilities:
     - join the iPhone hotspot with a static IP, WiFi power-save OFF
     - WebSocket server on WS_PORT (the app uses ws://172.20.10.13/ws)
     - exactly one active client: a new connection replaces the old one
     - send "hello" on connect, a reply when Protocol returns one,
       and "tel" every TEL_PERIOD_MS
     - tell Control when the active client disconnects
*/
#pragma once

namespace Link {
  void begin();
  void update();
  bool connected();
  int  rssi();
}
