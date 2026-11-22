#include "Sensors.h"
#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include "Config.h"
#include "Shared.h"
#include "Logger.h"

namespace {

Adafruit_VL53L0X loxFront;
Adafruit_VL53L0X loxRear;
bool frontOk = false;
bool rearOk = false;

// XSHUT low = sensor held in reset
void holdInReset(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
}

// XSHUT released = pin floats, the sensor board pulls it up
void release(int pin) {
  pinMode(pin, INPUT);
}

bool startSensor(Adafruit_VL53L0X& lox, int xshutPin, uint8_t addr, const char* name) {
  release(xshutPin);
  delay(10);  // sensor boot time (datasheet: max 1.2 ms), only at startup
  if (!lox.begin(addr, false, &Wire)) {
    Logger::add("Sensors: %s VL53L0X not found", name);
    return false;
  }
  if (!lox.startRangeContinuous(SENSOR_PERIOD_MS)) {
    Logger::add("Sensors: %s VL53L0X cannot start ranging", name);
    return false;
  }
  Logger::add("Sensors: %s VL53L0X OK at 0x%02X", name, addr);
  return true;
}

// Picks up a finished measurement, if there is one. Never waits.
void poll(Adafruit_VL53L0X& lox, bool ok, SensorReading& out) {
  if (!ok) return;  // stays ERROR -> "null" in telemetry
  if (!lox.isRangeComplete()) return;

  const uint16_t mm = lox.readRangeResult();  // also clears the "ready" flag
  const uint8_t status = lox.readRangeStatus();

  // status 0 = valid measurement; anything else (mostly 4 = "phase fail",
  // no echo) and the 8190/8191 "out of range" codes mean nothing in range
  const bool valid = (status == 0) && (mm / 10 <= SENSOR_MAX_CM);
  out.status = valid ? SensorStatus::OK : SensorStatus::NOTHING_IN_RANGE;
  out.cm = valid ? mm / 10 : 0;
  out.atMs = millis();
}

}

namespace Sensors {

void begin() {
  Wire.begin(PIN_SDA, PIN_SCL, I2C_CLOCK_HZ);
  Wire.setTimeOut(I2C_TIMEOUT_MS);

  // both sensors start at address 0x29, so wake them one by one
  holdInReset(PIN_XSHUT_FRONT);
  holdInReset(PIN_XSHUT_REAR);
  delay(10);

  frontOk = startSensor(loxFront, PIN_XSHUT_FRONT, VL53_ADDR_FRONT, "front");
  rearOk = startSensor(loxRear, PIN_XSHUT_REAR, VL53_ADDR_REAR, "rear");
}

void update() {
  poll(loxFront, frontOk, Shared::sensors.front);
  poll(loxRear, rearOk, Shared::sensors.rear);
}

}
