/* =====================================================================
   Drive.h - jedyny modul, ktory dotyka ESC i serwa.
   Wszystko inne (web, przycisk, testy) rozmawia z pojazdem tylko przez
   ten interfejs: gaz w procentach (-100..100), skret w procentach
   (-100 = maks. lewo, +100 = maks. prawo).

   Wbudowane zabezpieczenia:
     * uzbrojenie ESC (neutral przez ESC_ARM_MS po starcie),
     * blokada "armed" - bez niej gaz zawsze idzie na neutral,
     * failsafe - brak feed() przez FAILSAFE_MS zeruje gaz,
     * limit mocy,
     * nieblokujaca sekwencja double-tap dla biegu wstecznego.

   PWM: generowany przez LEDC z rdzenia Arduino-ESP32 3.x (ledcAttach /
   ledcWrite). Biblioteka ESP32Servo NIE jest uzywana, bo korzysta ze
   starego drivera MCPWM, ktory konfliktuje z FastLED.
   ===================================================================== */
#pragma once
#include <Arduino.h>
#include "Config.h"

// ---------------------------------------------------------------------
// Minimalny zamiennik klasy Servo oparty o LEDC (rdzen 3.x).
// Interfejs: attach(pin, minUs, maxUs, hz) + writeMicroseconds(us).
// ---------------------------------------------------------------------
class LedcServo {
public:
  // ESP32-S3 ma maks. 14 bitow rozdzielczosci LEDC.
  // 14 bitow przy 50 Hz => ok. 1.2 us na krok, wystarczy dla serwa i ESC.
  static constexpr uint8_t BITS = 14;

  bool attach(int pin, int minUs, int maxUs, int hz = 50) {
    _pin      = pin;
    _minUs    = minUs;
    _maxUs    = maxUs;
    _periodUs = 1000000UL / (uint32_t)hz;
    _ok       = ledcAttach(pin, hz, BITS);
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
  int      _pin      = -1;
  int      _minUs    = 1000;
  int      _maxUs    = 2000;
  uint32_t _periodUs = 20000;
  bool     _ok       = false;
};

class Drive {
public:
  void begin();
  void update();                 // wolane w kazdej iteracji loop()

  // --- stan bezpieczenstwa ---
  bool arm();                    // odblokowanie napedu (false, gdy ESC jeszcze nie gotowy)
  void disarm();
  bool armed()    const { return _armed; }
  bool arming()   const { return _arming; }
  bool escReady() const { return _escReady; }

  // --- komendy ---
  void setThrottle(int pct);
  void setSteer(int pct);
  void command(int throttlePct, int steerPct) { setThrottle(throttlePct); setSteer(steerPct); }
  void stop();                   // gaz 0 + kola prosto

  void feed() { _lastCmd = millis(); _failsafe = false; }
  void setFailsafeEnabled(bool on) { _failsafeOn = on; }
  bool failsafeTripped() const { return _failsafe; }

  // --- podglad ---
  int throttle()        const { return _reqThrottle; }
  int steer()           const { return _reqSteer; }
  int throttleApplied() const { return _appliedThrottle; }
  int escUs()           const { return _escUs; }
  int servoUs()         const { return _servoUs; }
  bool moving()         const { return _appliedThrottle != 0; }

  // --- kalibracja w locie (z przegladarki) ---
  void setTrim(int us)         { _trim = constrain(us, -200, 200); applySteer(); }
  int  trim()            const { return _trim; }
  void setThrottleLimit(int p) { _limit = constrain(p, 0, THROTTLE_LIMIT_PCT); }
  int  throttleLimit()   const { return _limit; }

private:
  enum RevPhase : uint8_t { REV_NONE, REV_TAP, REV_GAP };

  void writeThrottle(int pct);
  void applySteer();

  LedcServo _esc, _servo;

  bool _armed    = false;
  bool _arming   = true;
  bool _escReady = false;
  bool _failsafeOn = true;
  bool _failsafe   = false;

  int _reqThrottle = 0, _reqSteer = 0;
  int _appliedThrottle = 0;
  int _escUs = ESC_NEUTRAL_US, _servoUs = SERVO_CENTER_US;
  int _trim  = 0;
  int _limit = THROTTLE_LIMIT_PCT;

  uint32_t _armStart = 0, _lastCmd = 0, _revT0 = 0;
  RevPhase _rev = REV_NONE;
  bool     _reverseUnlocked = false;
};
