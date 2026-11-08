/* =====================================================================
   Tests_Leds.cpp - testy LED-ow: swiatla przednie/tylne + kierunkowskazy.

   JAK WLACZYC:
     1. wrzuc ten plik do folderu WebCarTest,
     2. w WebCarTest.ino odkomentuj linie  registerLedTests();
     3. wgraj - w przegladarce pojawia sie nowe testy LED.

   POLACZENIE: przednie->GPIO17, tylne->GPIO18,
               kierunkowskaz lewy->GPIO15, kierunkowskaz prawy->GPIO16.
   (Zakladam, ze kazdy pin steruje jedna "para" LED-ow zwartych razem
   na plytce/w oprawce - jesli masz je osobno, dodaj kolejne piny
   analogicznie.)

   TESTY:
     - "Lampki: wszystkie razem" - glowny test z zadania: co INTERVAL_MS
       wlacza WSZYSTKIE cztery kanaly naraz, po INTERVAL_MS wylacza
       wszystkie naraz, i tak w kolko przez czas trwania testu.
     - 4x test pojedynczego kanalu - do izolowania zlego przewodu/LED-a,
       jesli w tescie zbiorczym cos nie swieci.
   ===================================================================== */
#include "TestFramework.h"
#include "Tests.h"
#include "Logger.h"

static constexpr int PIN_FRONT    = 17;  // swiatla przednie
static constexpr int PIN_REAR     = 18;  // swiatla tylne
static constexpr int PIN_TURN_L   = 15;  // kierunkowskaz lewy
static constexpr int PIN_TURN_R   = 16;  // kierunkowskaz prawy

static constexpr uint32_t INTERVAL_MS   = 500;   // co ile przelaczamy stan
static constexpr uint32_t ALL_TEST_MS   = 10000; // dlugosc testu zbiorczego
static constexpr uint32_t SINGLE_TEST_MS = 4000; // dlugosc testu pojedynczego kanalu

static void ledsInitPins() {
  pinMode(PIN_FRONT, OUTPUT);
  pinMode(PIN_REAR, OUTPUT);
  pinMode(PIN_TURN_L, OUTPUT);
  pinMode(PIN_TURN_R, OUTPUT);
  digitalWrite(PIN_FRONT, LOW);
  digitalWrite(PIN_REAR, LOW);
  digitalWrite(PIN_TURN_L, LOW);
  digitalWrite(PIN_TURN_R, LOW);
}

// --------------------------------------------------------------------
// Test glowny: wszystkie 4 kanaly migaja razem co INTERVAL_MS.
// --------------------------------------------------------------------
class LedsAllTest : public TestCase {
public:
  const char* id()   const override { return "leds_all"; }
  const char* name() const override { return "Lampki: wszystkie razem"; }
  const char* info() const override {
    return "Wszystkie 4 kanaly (przod/tyl/kierunkowskazy) migaja naraz co 500 ms.";
  }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    ledsInitPins();
    _on = false;
    _next = millis();
    Logger::add("  start: przod=GPIO%d tyl=GPIO%d kier.L=GPIO%d kier.P=GPIO%d, interwal %u ms",
                PIN_FRONT, PIN_REAR, PIN_TURN_L, PIN_TURN_R, (unsigned)INTERVAL_MS);
  }

  bool onTick(TestContext& ctx) override {
    const uint32_t now = millis();

    if (now - ctx.testStart >= ALL_TEST_MS) {
      return true;
    }

    if (now >= _next) {
      _on = !_on;
      const int lvl = _on ? HIGH : LOW;
      digitalWrite(PIN_FRONT, lvl);
      digitalWrite(PIN_REAR, lvl);
      digitalWrite(PIN_TURN_L, lvl);
      digitalWrite(PIN_TURN_R, lvl);
      _next = now + INTERVAL_MS;
      Logger::add("  wszystkie: %s", _on ? "WLACZONE" : "wylaczone");
    }
    return false;
  }

  void onFinish(TestContext&, bool) override {
    digitalWrite(PIN_FRONT, LOW);
    digitalWrite(PIN_REAR, LOW);
    digitalWrite(PIN_TURN_L, LOW);
    digitalWrite(PIN_TURN_R, LOW);
    Logger::add("  test zakonczony, wszystkie lampki wylaczone");
  }

private:
  bool     _on   = false;
  uint32_t _next = 0;
};
static LedsAllTest T_LEDS_ALL;

// --------------------------------------------------------------------
// Test pojedynczego kanalu: miga wybrany pin co INTERVAL_MS, reszta LOW.
// --------------------------------------------------------------------
class LedsSingleTest : public TestCase {
public:
  LedsSingleTest(const char* id, const char* name, const char* info, int pin)
    : _id(id), _name(name), _info(info), _pin(pin) {}

  const char* id()   const override { return _id; }
  const char* name() const override { return _name; }
  const char* info() const override { return _info; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    ledsInitPins();
    _on = false;
    _next = millis();
  }

  bool onTick(TestContext& ctx) override {
    const uint32_t now = millis();

    if (now - ctx.testStart >= SINGLE_TEST_MS) {
      return true;
    }

    if (now >= _next) {
      _on = !_on;
      digitalWrite(_pin, _on ? HIGH : LOW);
      _next = now + INTERVAL_MS;
      Logger::add("  GPIO%d: %s", _pin, _on ? "WLACZONY" : "wylaczony");
    }
    return false;
  }

  void onFinish(TestContext&, bool) override {
    digitalWrite(_pin, LOW);
  }

private:
  const char* _id;
  const char* _name;
  const char* _info;
  int _pin;
  bool _on = false;
  uint32_t _next = 0;
};

static LedsSingleTest T_LED_FRONT("leds_front", "Lampki: przednie (solo)",
  "Miga sam kanal przedni, GPIO17.", PIN_FRONT);

static LedsSingleTest T_LED_REAR("leds_rear", "Lampki: tylne (solo)",
  "Miga sam kanal tylny, GPIO18.", PIN_REAR);

static LedsSingleTest T_LED_TURN_L("leds_turn_l", "Lampki: kierunkowskaz lewy (solo)",
  "Miga sam lewy kierunkowskaz, GPIO15.", PIN_TURN_L);

static LedsSingleTest T_LED_TURN_R("leds_turn_r", "Lampki: kierunkowskaz prawy (solo)",
  "Miga sam prawy kierunkowskaz, GPIO16.", PIN_TURN_R);

// --------------------------------------------------------------------
// Test "trzymaj": wlacza wszystkie 4 kanaly na stale i NIE konczy sie
// sam - siedzi tak, dopoki w UI nie klikniesz stop/zatrzymaj. Przydatne,
// zeby np. spokojnie obejrzec/sfotografowac swiecace lampki bez presji
// odliczajacego timera.
// --------------------------------------------------------------------
class LedsHoldTest : public TestCase {
public:
  const char* id()   const override { return "leds_hold"; }
  const char* name() const override { return "Lampki: trzymaj do kliknięcia"; }
  const char* info() const override {
    return "Wlacza wszystkie 4 kanaly na stale. Test NIE konczy sie sam - zatrzymaj go recznie w UI.";
  }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    ledsInitPins();
    digitalWrite(PIN_FRONT, HIGH);
    digitalWrite(PIN_REAR, HIGH);
    digitalWrite(PIN_TURN_L, HIGH);
    digitalWrite(PIN_TURN_R, HIGH);
    Logger::add("  wszystkie lampki WLACZONE - kliknij stop, zeby zakonczyc");
  }

  bool onTick(TestContext&) override {
    return false;   // celowo nigdy nie konczy sie samo
  }

  void onFinish(TestContext&, bool) override {
    digitalWrite(PIN_FRONT, LOW);
    digitalWrite(PIN_REAR, LOW);
    digitalWrite(PIN_TURN_L, LOW);
    digitalWrite(PIN_TURN_R, LOW);
    Logger::add("  zatrzymano, wszystkie lampki wylaczone");
  }
};
static LedsHoldTest T_LEDS_HOLD;

// -------------------------- REJESTRACJA ------------------------------
void registerLedTests() {
  TestRegistry::add(&T_LEDS_ALL);
  TestRegistry::add(&T_LED_FRONT);
  TestRegistry::add(&T_LED_REAR);
  TestRegistry::add(&T_LED_TURN_L);
  TestRegistry::add(&T_LED_TURN_R);
  TestRegistry::add(&T_LEDS_HOLD);
}