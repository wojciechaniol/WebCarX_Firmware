#include "Drive.h"
#include "Logger.h"

void Drive::begin() {
  _esc.attach(PIN_ESC, ESC_MIN_US, ESC_MAX_US, 50);
  _servo.attach(PIN_SERVO, SERVO_MIN_US, SERVO_MAX_US, 50);

  _ready = false;
  _escUs = -1;
  _servoUs = -1;
  _power = 0;
  _steer = 0;
  _armStartMs = millis();

  writePower(0);
  applySteer();

  Logger::add("Drive: uzbrajanie ESC (%lu ms neutral)", (unsigned long)ESC_ARM_MS);
}

void Drive::setPower(int pct) {
  _power = constrain(pct, -1*CONSTRAINT_LIMIT_PCT, CONSTRAINT_LIMIT_PCT);
}

void Drive::setSteer(int pct) {
  _steer = constrain(pct, -1*CONSTRAINT_LIMIT_PCT, CONSTRAINT_LIMIT_PCT);
  applySteer();
}

void Drive::stop() {
  _power = 0;
  _steer = 0;
  writePower(0);
  applySteer();
}

void Drive::update() {
  const uint32_t now = millis();

  if (!_ready) {
    writePower(0);
    if (now - _armStartMs >= ESC_ARM_MS) {
      _ready = true;
      Logger::add("Drive: ESC gotowy.");
    }
    return;
  }

  writePower(_power);
}

void Drive::writePower(int pct) {
  pct = constrain(pct, -1*CONSTRAINT_LIMIT_PCT, CONSTRAINT_LIMIT_PCT);
  const int span = (pct >= 0) ? (ESC_MAX_US - ESC_NEUTRAL_US)
                              : (ESC_NEUTRAL_US - ESC_MIN_US);
  int us = ESC_NEUTRAL_US + (pct * span) / 100;
  us = constrain(us, ESC_MIN_US, ESC_MAX_US);

  _appliedPower = pct;
  if (us != _escUs) {
    _escUs = us;
    _esc.writeMicroseconds(us);
  }
}

void Drive::applySteer() {
  const int s = constrain(_steer, -1*CONSTRAINT_LIMIT_PCT, CONSTRAINT_LIMIT_PCT);
  const int span = (s >= 0) ? (SERVO_RIGHT_US - SERVO_CENTER_US)
                            : (SERVO_CENTER_US - SERVO_LEFT_US);
  int us = SERVO_CENTER_US + (s * span) / 100 + SERVO_TRIM_US;
  us = constrain(us, SERVO_MIN_US, SERVO_MAX_US);

  if (us != _servoUs) {
    _servoUs = us;
    _servo.writeMicroseconds(us);
  }
}