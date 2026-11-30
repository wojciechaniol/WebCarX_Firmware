#pragma once
#include <Arduino.h>
#include "Config.h"
#include "LedcServo.h"

class Drive {
public:
  void begin();
  void update();

  bool ready() const { return _ready; }

  void setPower(int pct);
  void setSteer(int pct);
  void stop();

  int escUs() const { return _escUs; }
  int servoUs() const { return _servoUs; }
  bool ready() const { return _ready; }

private:
  void writePower(int pct);
  void applySteer();

  LedcServo _esc, _servo;
  bool _ready = false;
  int _power = 0, _steer = 0;
  int _escUs = -1, _servoUs = -1;
  uint32_t _armStartMs = 0;
};
