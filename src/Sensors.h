/*
   Two VL53L0X distance sensors (MAIN task - the only task that touches Wire).

   Responsibilities:
     - at boot give the sensors their own addresses: both XSHUT low, release #1
       -> 0x30 (front), release #2 -> 0x31 (rear). "Release" = switch the pin to
       INPUT, the Pololu board pulls XSHUT up by itself (XSHUT is not 5 V tolerant
       on the board side, so we never drive it HIGH)
     - continuous ranging: update() only picks up a finished measurement,
       it never waits for one (rangingTest() would block ~30 ms per sensor)
     - write results to Shared::sensors.front / .rear with a timestamp.
       Protocol turns them into d1/d2 (number / -1 / null, stale -> null)

   Readers: Control (auto-stop, front), Buzzer (reverse beeping, rear), Protocol.
*/
#pragma once

namespace Sensors {
  void begin();   // call once in setup(), before the main loop starts
  void update();  // call every loop()
}
