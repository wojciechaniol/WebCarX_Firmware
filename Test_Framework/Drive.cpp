#include "Drive.h"
#include "Logger.h"

void Drive::begin() {
  // LEDC przydziela timery/kanaly automatycznie - allocateTimer() nie jest potrzebne.
  _esc.attach(PIN_ESC, ESC_MIN_US, ESC_MAX_US, 50);
  _servo.attach(PIN_SERVO, SERVO_MIN_US, SERVO_MAX_US, 50);

  _limit    = THROTTLE_LIMIT_PCT;
  _armStart = millis();
  _lastCmd  = millis();
  _arming   = true;
  _escReady = false;
  _armed    = false;

  // Wymus zapis pierwszych wartosci: writeThrottle()/applySteer() pomijaja zapis,
  // gdy wartosc sie nie zmienila, a LEDC nie wysyla sygnalu, dopoki nie dostanie duty.
  _escUs   = -1;
  _servoUs = -1;

  writeThrottle(0);
  _reqSteer = 0;
  applySteer();

  Logger::add("Drive: uzbrajanie ESC (%lu ms neutral)", (unsigned long)ESC_ARM_MS);
}

bool Drive::arm() {
  if (!_escReady) { Logger::add("ARM odrzucony: ESC jeszcze sie uzbraja"); return false; }
  if (_armed) return true;
  _reqThrottle = 0;
  _armed = true;
  feed();
  Logger::add("ARM: naped UZBROJONY");
  return true;
}

void Drive::disarm() {
  if (_armed) Logger::add("DISARM: naped zablokowany");
  _armed = false;
  _reqThrottle = 0;
  _rev = REV_NONE;
  _reverseUnlocked = false;
  writeThrottle(0);
}

void Drive::setThrottle(int pct) {
  _reqThrottle = constrain(pct, -_limit, _limit);
  feed();
}

void Drive::setSteer(int pct) {
  _reqSteer = constrain(pct, -100, 100);
  applySteer();
  feed();
}

void Drive::stop() {
  _reqThrottle = 0;
  _reqSteer    = 0;
  _rev = REV_NONE;
  writeThrottle(0);
  applySteer();
  feed();
}

void Drive::update() {
  const uint32_t now = millis();

  // 1) Uzbrajanie ESC: trzymamy czysty neutral, nic wiecej sie nie dzieje.
  if (_arming) {
    writeThrottle(0);
    if (now - _armStart >= ESC_ARM_MS) {
      _arming   = false;
      _escReady = true;
      Logger::add("Drive: ESC gotowy. Uzbroj naped, zeby ruszyc.");
    }
    return;
  }

  // 2) Failsafe - ktos przestal wysylac komendy, a kola sie kreca.
  if (_failsafeOn && _reqThrottle != 0 && (now - _lastCmd) > FAILSAFE_MS) {
    _reqThrottle = 0;
    if (!_failsafe) {
      _failsafe = true;
      Logger::add("FAILSAFE: brak komend przez %lu ms -> STOP", (unsigned long)(now - _lastCmd));
    }
  }

  const int target = _armed ? _reqThrottle : 0;

  // 3) Bieg wsteczny: dla ESC z double-tap trzeba najpierw "stuknac" wstecz,
  //    wrocic na neutral i dopiero potem dac wsteczny. Robimy to bez delay().
  switch (_rev) {
    case REV_NONE:
      if (ESC_DOUBLE_TAP_REVERSE && target < 0 && !_reverseUnlocked) {
        _rev   = REV_TAP;
        _revT0 = now;
        writeThrottle(target);          // stuknięcie = hamulec
      } else {
        if (target >= 0) _reverseUnlocked = false;
        writeThrottle(target);
      }
      break;

    case REV_TAP:
      if (now - _revT0 >= ESC_REVERSE_TAP_MS) {
        _rev   = REV_GAP;
        _revT0 = now;
        writeThrottle(0);               // przerwa na neutralnym
      }
      break;

    case REV_GAP:
      if (now - _revT0 >= ESC_REVERSE_GAP_MS) {
        _rev = REV_NONE;
        _reverseUnlocked = true;        // teraz ESC przyjmie wsteczny
        writeThrottle(target);
      }
      break;
  }
}

void Drive::writeThrottle(int pct) {
  pct = constrain(pct, -100, 100);
  const int span = (pct >= 0) ? (ESC_MAX_US - ESC_NEUTRAL_US)
                              : (ESC_NEUTRAL_US - ESC_MIN_US);
  int us = ESC_NEUTRAL_US + (pct * span) / 100;
  us = constrain(us, ESC_MIN_US, ESC_MAX_US);

  _appliedThrottle = pct;
  if (us != _escUs) {
    _escUs = us;
    _esc.writeMicroseconds(us);
  }
}

void Drive::applySteer() {
  const int s = constrain(_reqSteer, -100, 100);
  const int span = (s >= 0) ? (SERVO_RIGHT_US - SERVO_CENTER_US)
                            : (SERVO_CENTER_US - SERVO_LEFT_US);
  int us = SERVO_CENTER_US + (s * span) / 100 + _trim;
  us = constrain(us, SERVO_MIN_US, SERVO_MAX_US);

  if (us != _servoUs) {
    _servoUs = us;
    Logger::add("STEER %d%% -> %d us", s, us);
    _servo.writeMicroseconds(us);
  }
}
