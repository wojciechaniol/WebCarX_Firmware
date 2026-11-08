/* =====================================================================
   Tests_Led.cpp - testy paska WS2813 przez level shifter TXS0108E (8-kanal).

   JAK WLACZYC:
     1. wrzuc ten plik do folderu WebCarTest,
     2. w WebCarTest.ino odkomentuj linie  registerLedTests();
     3. wgraj - w przegladarce pojawiaja sie nowe testy.

   BIBLIOTEKA: "FastLED" (Menedzer bibliotek).
   POLACZENIE:
     ESP32-S3 3.3V  -> VCCA (level shifter)
     ESP32-S3 GPIO6 -> A0
     ESP32-S3 GND   -> GND (wspolna masa)
     B0             -> DIN paska WS2813 (przez rezystor 300-470R, zalecane)
     5V (zasilacz)  -> VCCB
     GND zasilacza  -> GND (wspolna masa z ESP i paskiem)

   UWAGA: TXS0108E to uklad z auto-sensingiem kierunku, zaprojektowany
   do wolniejszych magistrali (I2C/SPI). Przy szybkim, jednokierunkowym
   sygnale WS2812/WS2813 moze powodowac znieksztalcenia -> migajace lub
   losowe kolory. Testy ponizej maja to wykryc. Jesli wystapia problemy,
   docelowo zamien na 74AHCT125/74HCT245 (prawdziwy buforowy level shifter).

   KOLEJNOSC: najpierw "LED: inicjalizacja".
   ===================================================================== */
#include "TestFramework.h"
#include "Tests.h"
#include "Logger.h"
#include <FastLED.h>

static constexpr int PIN_LED_DATA   = 6;    // ESP GPIO6 -> A0 -> B0 -> DIN
static constexpr int NUM_LEDS       = 30;   // dopasuj do dlugosci swojego paska
static constexpr int LED_BRIGHTNESS = 80;   // 0..255

static CRGB leds[NUM_LEDS];
static bool ledOk = false;

// --------------------------------------------------------------------
// Test 1: inicjalizacja - wypelnienie paska bialym, niska jasnosc
// --------------------------------------------------------------------
class LedInitTest : public TestCase {
public:
  const char* id()   const override { return "led_init"; }
  const char* name() const override { return "LED: inicjalizacja"; }
  const char* info() const override { return "Pasek zapala sie na bialo. Wszystkie diody swiecia rowno, bez migotania?"; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    FastLED.addLeds<WS2812B, PIN_LED_DATA, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(LED_BRIGHTNESS);
    fill_solid(leds, NUM_LEDS, CRGB::White);
    FastLED.show();
    ledOk = true;
    Logger::add("  pasek zainicjalizowany, %d diod, jasnosc %d/255", NUM_LEDS, LED_BRIGHTNESS);
    Logger::add("  sprawdz: rowne, biale swiatlo na calej dlugosci, brak migotania");
  }

  bool onTick(TestContext&) override { return true; }
};
static LedInitTest T_LED_INIT;

// --------------------------------------------------------------------
// Test 2: cykl kolorow RGB - test poprawnosci kanalow i stabilnosci
// --------------------------------------------------------------------
class LedColorCycleTest : public TestCase {
public:
  const char* id()   const override { return "led_colors"; }
  const char* name() const override { return "LED: cykl kolorow"; }
  const char* info() const override { return "Czerwony -> zielony -> niebieski -> bialy, co 1.5s. Kolory czyste, bez przebarwien?"; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    if (!ledOk) { Logger::add("  najpierw uruchom 'LED: inicjalizacja'"); return; }
    _step = 0;
    _next = millis();
  }

  bool onTick(TestContext&) override {
    if (!ledOk) return true;
    if (millis() < _next) return false;
    _next = millis() + 1500;

    switch (_step) {
      case 0: fill_solid(leds, NUM_LEDS, CRGB::Red);   Logger::add("  CZERWONY");   break;
      case 1: fill_solid(leds, NUM_LEDS, CRGB::Green); Logger::add("  ZIELONY");    break;
      case 2: fill_solid(leds, NUM_LEDS, CRGB::Blue);  Logger::add("  NIEBIESKI");  break;
      case 3: fill_solid(leds, NUM_LEDS, CRGB::White); Logger::add("  BIALY");      break;
      default: return true;
    }
    FastLED.show();
    _step++;
    return false;
  }
private:
  int      _step = 0;
  uint32_t _next = 0;
};
static LedColorCycleTest T_LED_COLORS;

// --------------------------------------------------------------------
// Test 3: animacja "chase" - test integralnosci sygnalu na calej dlugosci
// (kluczowy test pod katem problemow z TXS0108E - szuka martwych/
//  migajacych/losowo kolorowanych diod, co swiadczy o znieksztalceniu
//  sygnalu na level shifterze)
// --------------------------------------------------------------------
class LedChaseTest : public TestCase {
public:
  const char* id()   const override { return "led_chase"; }
  const char* name() const override { return "LED: biegnace swiatlo"; }
  const char* info() const override { return "Pojedyncza dioda przebiega przez caly pasek. Szukaj migotania/losowych kolorow (objaw problemow z level shifterem)."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    if (!ledOk) { Logger::add("  najpierw uruchom 'LED: inicjalizacja'"); return; }
    _pos  = 0;
    _next = millis();
    Logger::add("  start animacji, obserwuj CALY pasek pod katem zaklocen");
  }

  bool onTick(TestContext&) override {
    if (!ledOk) return true;
    if (millis() < _next) return false;
    _next = millis() + 60;

    fill_solid(leds, NUM_LEDS, CRGB::Black);
    leds[_pos] = CRGB::Cyan;
    FastLED.show();

    _pos++;
    if (_pos >= NUM_LEDS) return true;
    return false;
  }

  void onFinish(TestContext&, bool) override {
    if (!ledOk) return;
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
  }
private:
  int      _pos  = 0;
  uint32_t _next = 0;
};
static LedChaseTest T_LED_CHASE;

// --------------------------------------------------------------------
// Test 4: stress test - szybkie odswiezanie, wykrywa problemy sygnalu
// przy wysokiej czestotliwosci aktualizacji (typowe dla TXS0108E)
// --------------------------------------------------------------------
class LedStressTest : public TestCase {
public:
  const char* id()   const override { return "led_stress"; }
  const char* name() const override { return "LED: stress test (szybkie miganie)"; }
  const char* info() const override { return "Losowe kolory co ~30ms przez 10s. Sprawdza stabilnosc sygnalu przy czestych aktualizacjach."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    if (!ledOk) { Logger::add("  najpierw uruchom 'LED: inicjalizacja'"); return; }
    _next = millis();
    _errCount = 0;
    Logger::add("  obserwuj: kazda dioda powinna zmieniac kolor plynnie, bez 'smiecia'");
  }

  bool onTick(TestContext& ctx) override {
    if (!ledOk) return true;
    if (millis() < _next) return false;
    _next = millis() + 30;

    for (int i = 0; i < NUM_LEDS; i++) {
      leds[i] = CHSV(random8(), 255, 255);
    }
    FastLED.show();

    return (millis() - ctx.testStart >= 10000);
  }

  void onFinish(TestContext&, bool) override {
    if (!ledOk) return;
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
    Logger::add("  test zakonczony - jesli widziales migoczace/losowe piksele");
    Logger::add("  niezwiazane z zadanym kolorem, rozwaz zamiane na 74AHCT125");
  }
private:
  uint32_t _next = 0;
  int      _errCount = 0;
};
static LedStressTest T_LED_STRESS;

// -------------------------- REJESTRACJA ------------------------------
void registerLedStripeTests() {
  TestRegistry::add(&T_LED_INIT);
  TestRegistry::add(&T_LED_COLORS);
  TestRegistry::add(&T_LED_CHASE);
  TestRegistry::add(&T_LED_STRESS);
}