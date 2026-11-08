/* =====================================================================
   Tests_Buzzer.cpp - testy buzzera Iduino ST1143 (aktywny, 5 V, GPIO7).

   JAK WLACZYC:
     1. wrzuc ten plik do folderu WebCarTest,
     2. w WebCarTest.ino odkomentuj linie  registerBuzzerTests();
     3. wgraj - w przegladarce pojawia sie dwa nowe testy.

   BIBLIOTEKI: zadne (zwykle digitalWrite).
   POLACZENIE: buzzer +5 V, GND wspolna, wejscie sygnalu -> GPIO7.
   ===================================================================== */
#include "TestFramework.h"
#include "Tests.h"
#include "Logger.h"

static constexpr int PIN_BUZZER = 7;

// --------------------------------------------------------------------
// Test 1: sekwencja piknięc - slychac, czy buzzer reaguje na krotkie
//         i dlugie impulsy (tego uzywamy pozniej jako sygnalizacji).
// --------------------------------------------------------------------
struct Beat { uint16_t onMs; uint16_t offMs; };

static const Beat BUZZ_PATTERN[] = {
  {  80, 220 },   // krotki
  {  80, 220 },   // krotki
  {  80, 500 },   // krotki
  { 600, 400 },   // dlugi = "blad"
  {  80, 120 },   // seria szybka
  {  80, 120 },
  {  80, 300 },
};
static const uint8_t BUZZ_N = sizeof(BUZZ_PATTERN) / sizeof(Beat);

class BuzzerPatternTest : public TestCase {
public:
  const char* id()   const override { return "buzzer"; }
  const char* name() const override { return "Buzzer: sekwencja sygnalow"; }
  const char* info() const override { return "3 krotkie, 1 dlugi, 3 szybkie. GPIO7."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    pinMode(PIN_BUZZER, OUTPUT);
    _i = 0;
    _on = true;
    _t  = millis();
    digitalWrite(PIN_BUZZER, HIGH);
    Logger::add("  pik 1/%u (%u ms)", (unsigned)BUZZ_N, (unsigned)BUZZ_PATTERN[0].onMs);
  }

  bool onTick(TestContext&) override {
    const uint32_t now = millis();
    if (_on) {
      if (now - _t >= BUZZ_PATTERN[_i].onMs) {
        digitalWrite(PIN_BUZZER, LOW);
        _on = false;
        _t  = now;
      }
    } else {
      if (now - _t >= BUZZ_PATTERN[_i].offMs) {
        _i++;
        if (_i >= BUZZ_N) return true;
        digitalWrite(PIN_BUZZER, HIGH);
        _on = true;
        _t  = now;
        Logger::add("  pik %u/%u (%u ms)", (unsigned)(_i + 1), (unsigned)BUZZ_N,
                    (unsigned)BUZZ_PATTERN[_i].onMs);
      }
    }
    return false;
  }

  void onFinish(TestContext&, bool) override { digitalWrite(PIN_BUZZER, LOW); }

private:
  uint8_t  _i = 0;
  bool     _on = false;
  uint32_t _t = 0;
};
static BuzzerPatternTest T_BUZZ;

// --------------------------------------------------------------------
// Test 2: ciagly ton 2 s - do oceny glosnosci i poboru pradu.
// --------------------------------------------------------------------
class BuzzerHoldTest : public TestCase {
public:
  const char* id()   const override { return "buzzer_hold"; }
  const char* name() const override { return "Buzzer: ciagly ton 2 s"; }
  const char* info() const override { return "Do oceny glosnosci i obciazenia zasilania."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, HIGH);
    Logger::add("  buzzer WLACZONY na 2 s");
  }

  bool onTick(TestContext& ctx) override {
    return (millis() - ctx.testStart >= 2000);
  }

  void onFinish(TestContext&, bool) override {
    digitalWrite(PIN_BUZZER, LOW);
    Logger::add("  buzzer wylaczony");
  }
};
static BuzzerHoldTest T_BUZZ_HOLD;

// -------------------------- REJESTRACJA ------------------------------
void registerBuzzerTests() {
  TestRegistry::add(&T_BUZZ);
  TestRegistry::add(&T_BUZZ_HOLD);
}
