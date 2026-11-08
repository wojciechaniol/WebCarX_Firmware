/* =====================================================================
   Tests_ProximityAlarm.cpp - alarm zblizeniowy: 2x VL53L0X + buzzer ST1143.

   JAK WLACZYC:
     1. wrzuc ten plik do folderu WebCarTest,
     2. w WebCarTest.ino odkomentuj linie  registerProximityAlarmTests();
        (jesli masz juz osobno Tests_Sensors.cpp / Tests_Buzzer.cpp z tymi
        samymi pinami, mozesz je wtedy wywalic albo zostawic - kolizji nie
        bedzie, bo ten plik ma wlasne, niezalezne obiekty).
     3. wgraj - w przegladarce pojawi sie nowy test "Alarm zblizeniowy".

   BIBLIOTEKA: "Adafruit_VL53L0X" (Menedzer bibliotek; pociagnie tez
               Adafruit BusIO).
   POLACZENIE: SDA->GPIO8, SCL->GPIO9, XSHUT#1->GPIO10, XSHUT#2->GPIO11,
               buzzer->GPIO7, zasilanie czujnikow 5 V, GND wspolna.

   DZIALANIE: test sam inicjalizuje oba czujniki (jak Vl53InitTest), a
   nastepnie co ~120 ms sprawdza odczyt z obu. Jesli KTORYKOLWIEK czujnik
   pokazuje dystans <= PROG_CM, buzzer piszczy krotkimi impulsami (im
   blizej, tym szybciej pika). Poza progiem - cisza.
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
static constexpr int PIN_BUZZER = 7;

static constexpr uint8_t ADDR1 = 0x30;   // czujnik przedni
static constexpr uint8_t ADDR2 = 0x31;   // czujnik drugi

static constexpr int      PROG_CM      = 30;    // prog alarmu
static constexpr uint32_t SAMPLE_MS    = 120;    // co ile odpytujemy czujniki
static constexpr uint32_t TEST_DUR_MS  = 30000;  // dlugosc testu

// --------------------------------------------------------------------
// Wspolna para czujnikow (osobne obiekty, zeby nie kolidowac z
// Tests_Sensors.cpp, gdyby oba pliki byly w projekcie naraz).
// --------------------------------------------------------------------
static Adafruit_VL53L0X paLox1;
static Adafruit_VL53L0X paLox2;
static bool paS1Ok = false;
static bool paS2Ok = false;

static int paReadCm(Adafruit_VL53L0X& lox, bool ok) {
  if (!ok) return -1;
  VL53L0X_RangingMeasurementData_t m;
  lox.rangingTest(&m, false);
  if (m.RangeStatus == 4) return -1;   // poza zakresem / brak echa
  return m.RangeMilliMeter / 10;
}

// Dobiera okres piku (on+off, ms) w zaleznosci od dystansu - im blizej,
// tym szybszy alarm. cm musi byc >=0 i <= PROG_CM przy wywolaniu.
static uint32_t paBeepPeriodMs(int cm) {
  if (cm <= 10) return 120;   // bardzo blisko - prawie ciagly pisk
  if (cm <= 20) return 250;
  return 400;                 // 21..30 cm - wolne piknięcia
}

class ProximityAlarmTest : public TestCase {
public:
  const char* id()   const override { return "proximity_alarm"; }
  const char* name() const override { return "Alarm zblizeniowy: czujniki + buzzer"; }
  const char* info() const override {
    return "Piknięcie gdy dystans <= 30 cm na ktoryms z czujnikow. Im blizej, tym szybciej.";
  }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    // --- inicjalizacja czujnikow (jak w Vl53InitTest) ---
    Wire.begin(PIN_SDA, PIN_SCL);

    pinMode(PIN_XSHUT1, OUTPUT);
    pinMode(PIN_XSHUT2, OUTPUT);
    digitalWrite(PIN_XSHUT1, LOW);
    digitalWrite(PIN_XSHUT2, LOW);
    delay(20);

    digitalWrite(PIN_XSHUT1, HIGH);
    delay(30);
    paS1Ok = paLox1.begin(ADDR1, false, &Wire);
    Logger::add("  VL53 #1 (przedni): %s", paS1Ok ? "OK, adres 0x30" : "BRAK");

    digitalWrite(PIN_XSHUT2, HIGH);
    delay(30);
    paS2Ok = paLox2.begin(ADDR2, false, &Wire);
    Logger::add("  VL53 #2: %s", paS2Ok ? "OK, adres 0x31" : "BRAK");

    if (!paS1Ok && !paS2Ok)
      Logger::add("  Sprawdz: zasilanie, SDA/SCL, przewody XSHUT.");

    // --- buzzer ---
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);

    _nextSample  = 0;
    _buzzerOn    = false;
    _nextToggle  = 0;
    Logger::add("  Prog alarmu: %d cm. Zblizaj/oddalaj reke od czujnikow.", PROG_CM);
  }

  bool onTick(TestContext& ctx) override {
    const uint32_t now = millis();

    if (now - ctx.testStart >= TEST_DUR_MS) {
      return true;   // koniec testu, onFinish wylaczy buzzer
    }

    // --- odczyt czujnikow co SAMPLE_MS ---
    if (now >= _nextSample) {
      _nextSample = now + SAMPLE_MS;

      const int a = paReadCm(paLox1, paS1Ok);
      const int b = paReadCm(paLox2, paS2Ok);

      int best = -1;
      if (a >= 0) best = a;
      if (b >= 0 && (best < 0 || b < best)) best = b;

      _minCm = best;

      char bufA[12], bufB[12];
      snprintf(bufA, sizeof(bufA), (a < 0) ? "---" : "%d cm", a);
      snprintf(bufB, sizeof(bufB), (b < 0) ? "---" : "%d cm", b);

      const bool alarmNow = (best >= 0 && best <= PROG_CM);
      Logger::add("  #1: %s   #2: %s   %s", bufA, bufB, alarmNow ? "ALARM!" : "-");
    }

    // --- sterowanie buzzerem ---
    const bool shouldAlarm = (_minCm >= 0 && _minCm <= PROG_CM);

    if (!shouldAlarm) {
      if (_buzzerOn) {
        digitalWrite(PIN_BUZZER, LOW);
        _buzzerOn = false;
      }
    } else {
      const uint32_t period = paBeepPeriodMs(_minCm);
      const uint32_t half    = period / 2;
      if (now >= _nextToggle) {
        _buzzerOn = !_buzzerOn;
        digitalWrite(PIN_BUZZER, _buzzerOn ? HIGH : LOW);
        _nextToggle = now + half;
      }
    }

    return false;
  }

  void onFinish(TestContext&, bool) override {
    digitalWrite(PIN_BUZZER, LOW);
    Logger::add("  test zakonczony, buzzer wylaczony");
  }

private:
  uint32_t _nextSample = 0;
  uint32_t _nextToggle = 0;
  bool     _buzzerOn   = false;
  int      _minCm      = -1;
};
static ProximityAlarmTest T_PROX_ALARM;

// -------------------------- REJESTRACJA ------------------------------
void registerProximityAlarmTests() {
  TestRegistry::add(&T_PROX_ALARM);
}