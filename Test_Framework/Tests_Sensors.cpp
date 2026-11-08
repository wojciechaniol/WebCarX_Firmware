/* =====================================================================
   Tests_Sensors.cpp - testy dwoch dalmierzy VL53L0X (Pololu 2490).

   JAK WLACZYC:
     1. wrzuc ten plik do folderu WebCarTest,
     2. w WebCarTest.ino odkomentuj linie  registerSensorTests();
     3. wgraj - w przegladarce pojawiaja sie cztery nowe testy.

   BIBLIOTEKA: "Adafruit_VL53L0X" (Menedzer bibliotek; pociagnie tez
               Adafruit BusIO).
   POLACZENIE: SDA->GPIO8, SCL->GPIO9, XSHUT#1->GPIO10, XSHUT#2->GPIO11,
               zasilanie 5 V (Pololu ma wlasny regulator), GND wspolna.

   KOLEJNOSC TESTOW: najpierw "Czujniki: inicjalizacja" - dopiero po niej
   odczyty maja sens. Oba czujniki startuja z tym samym adresem 0x29,
   wiec trzeba je budzic po kolei linia XSHUT i nadawac nowe adresy.
   ===================================================================== */
#include "TestFramework.h"
#include "Tests.h"
#include "Logger.h"
#include <Wire.h>
#include <Adafruit_VL53L0X.h>

static constexpr int PIN_SDA    = 8;
static constexpr int PIN_SCL    = 9;
static constexpr int PIN_XSHUT1 = 10;
static constexpr int PIN_XSHUT2 = 11;

static constexpr uint8_t ADDR1 = 0x30;   // czujnik przedni
static constexpr uint8_t ADDR2 = 0x31;   // czujnik drugi

static Adafruit_VL53L0X lox1;
static Adafruit_VL53L0X lox2;
static bool s1Ok = false;
static bool s2Ok = false;

// Odczyt w cm; -1 = brak czujnika lub poza zakresem.
static int readCm(Adafruit_VL53L0X& lox, bool ok) {
  if (!ok) return -1;
  VL53L0X_RangingMeasurementData_t m;
  lox.rangingTest(&m, false);
  if (m.RangeStatus == 4) return -1;
  return m.RangeMilliMeter / 10;
}

// --------------------------------------------------------------------
// Test 1: inicjalizacja obu czujnikow i nadanie adresow
// --------------------------------------------------------------------
class Vl53InitTest : public TestCase {
public:
  const char* id()   const override { return "vl53_init"; }
  const char* name() const override { return "Czujniki: inicjalizacja"; }
  const char* info() const override { return "XSHUT + nadanie adresow 0x30 / 0x31. Uruchom jako pierwszy."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    Wire.begin(PIN_SDA, PIN_SCL);

    pinMode(PIN_XSHUT1, OUTPUT);
    pinMode(PIN_XSHUT2, OUTPUT);
    digitalWrite(PIN_XSHUT1, LOW);          // oba w reset
    digitalWrite(PIN_XSHUT2, LOW);
    delay(20);

    digitalWrite(PIN_XSHUT1, HIGH);         // budzimy #1
    delay(30);
    s1Ok = lox1.begin(ADDR1, false, &Wire);
    Logger::add("  VL53 #1 (przedni): %s", s1Ok ? "OK, adres 0x30" : "BRAK");

    digitalWrite(PIN_XSHUT2, HIGH);         // budzimy #2
    delay(30);
    s2Ok = lox2.begin(ADDR2, false, &Wire);
    Logger::add("  VL53 #2: %s", s2Ok ? "OK, adres 0x31" : "BRAK");

    if (!s1Ok && !s2Ok)
      Logger::add("  Sprawdz: zasilanie, SDA/SCL, przewody XSHUT.");
  }

  bool onTick(TestContext&) override { return true; }
};
static Vl53InitTest T_VL_INIT;

// --------------------------------------------------------------------
// Test 2/3/4: odczyty. which: 1 = #1, 2 = #2, 3 = oba naraz.
// --------------------------------------------------------------------
class Vl53ReadTest : public TestCase {
public:
  Vl53ReadTest(const char* id, const char* name, const char* info,
               uint8_t which, uint32_t durationMs)
    : _id(id), _name(name), _info(info), _which(which), _dur(durationMs) {}

  const char* id()   const override { return _id; }
  const char* name() const override { return _name; }
  const char* info() const override { return _info; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    _next = 0; _min = 9999; _max = -1; _n = 0;
    if ((_which & 1) && !s1Ok) Logger::add("  UWAGA: czujnik #1 niezainicjalizowany");
    if ((_which & 2) && !s2Ok) Logger::add("  UWAGA: czujnik #2 niezainicjalizowany");
  }

  bool onTick(TestContext& ctx) override {
    const uint32_t now = millis();

    if (now - ctx.testStart >= _dur) {
      if (_max >= 0) Logger::add("  podsumowanie: %d probek, zakres %d..%d cm", _n, _min, _max);
      else           Logger::add("  podsumowanie: brak poprawnych odczytow");
      return true;
    }

    if (now < _next) return false;
    _next = now + 250;

    if (_which == 3) {
      const int a = readCm(lox1, s1Ok);
      const int b = readCm(lox2, s2Ok);
      Logger::add("  #1: %s   #2: %s", txt(a, _bufA), txt(b, _bufB));
      note(a); note(b);
    } else {
      const int c = (_which == 2) ? readCm(lox2, s2Ok) : readCm(lox1, s1Ok);
      Logger::add("  dystans: %s", txt(c, _bufA));
      note(c);
    }
    return false;
  }

private:
  void note(int cm) {
    if (cm < 0) return;
    _n++;
    if (cm < _min) _min = cm;
    if (cm > _max) _max = cm;
  }
  static const char* txt(int cm, char* buf) {
    if (cm < 0) snprintf(buf, 12, "---");
    else        snprintf(buf, 12, "%d cm", cm);
    return buf;
  }

  const char* _id;
  const char* _name;
  const char* _info;
  uint8_t     _which;
  uint32_t    _dur;

  uint32_t _next = 0;
  int _min = 9999, _max = -1, _n = 0;
  char _bufA[12], _bufB[12];
};

static Vl53ReadTest T_VL1("vl53_1", "Czujnik #1 (przedni): odczyt 8 s",
  "Probka co 250 ms. Pomachaj reka przed czujnikiem.", 1, 8000);

static Vl53ReadTest T_VL2("vl53_2", "Czujnik #2: odczyt 8 s",
  "Probka co 250 ms.", 2, 8000);

static Vl53ReadTest T_VLB("vl53_oba", "Czujniki: oba naraz 15 s",
  "Sprawdza, czy nie przeszkadzaja sobie na wspolnej magistrali I2C.", 3, 15000);

// -------------------------- REJESTRACJA ------------------------------
void registerSensorTests() {
  TestRegistry::add(&T_VL_INIT);
  TestRegistry::add(&T_VL1);
  TestRegistry::add(&T_VL2);
  TestRegistry::add(&T_VLB);
}
