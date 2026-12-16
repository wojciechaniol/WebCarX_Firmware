#pragma once

class LedcServo {
public:
  static constexpr uint8_t BITS = 14;

  bool attach(int pin, int minUs, int maxUs, int hz = 50) {
    _pin = pin;
    _minUs = minUs;
    _maxUs = maxUs;
    _periodUs = 1000000UL / (uint32_t)hz;
    _ok = ledcAttach(pin, hz, BITS);
    return _ok;
  }

  void writeMicroseconds(int us) {
    if (!_ok) return;
    us = constrain(us, _minUs, _maxUs);
    const uint32_t duty = ((uint32_t)us * (1UL << BITS)) / _periodUs;
    ledcWrite(_pin, duty);
  }

  bool attached() const { return _ok; }

private:
  int _pin = -1;
  int _minUs = 1000;
  int _maxUs = 2000;
  uint32_t _periodUs = 20000;
  bool _ok = false;
};