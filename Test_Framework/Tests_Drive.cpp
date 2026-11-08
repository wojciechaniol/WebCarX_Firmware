/* =====================================================================
   Tests_Drive.cpp - testy napedu (serwo + ESC).

   Wiekszosc to zwykle listy krokow (SequenceTest). Na koncu jest jeden
   test napisany "recznie" jako klasa (RampTest) - to wzorzec dla testow
   z wlasna logika, np. czujnikow.
   ===================================================================== */
#include "TestFramework.h"
#include "Tests.h"
#include "Logger.h"

// Czas jazdy na zadany dystans przy TEST_POWER_PCT (kalibracja: Config.h)
static constexpr uint32_t msDist(float meters) {
  return (uint32_t)((meters / PREDKOSC_MS) * 1000.0f);
}

constexpr int P = TEST_POWER_PCT;

// ---------------------- 1. Samo serwo (bez gazu) ---------------------
static const DriveStep STEPS_SERVO[] = {
  { "srodek",      0,    0, 700 },
  { "maks. lewo",  0, -100, 900 },
  { "srodek",      0,    0, 700 },
  { "maks. prawo", 0, +100, 900 },
  { "srodek",      0,    0, 700 },
  { "polowa lewo", 0,  -50, 700 },
  { "polowa prawo",0,  +50, 700 },
  { "srodek",      0,    0, 500 },
};
static SequenceTest T_SERVO("servo", "Serwo: zakres skretu",
  "Bez gazu. Sprawdza srodek i oba skrajne polozenia kol.",
  STEPS_SERVO, sizeof(STEPS_SERVO) / sizeof(DriveStep), /*motor=*/false);

// ---------------------- 2. Prosto do przodu --------------------------
static const DriveStep STEPS_FWD[] = {
  { "prostuj kola", 0, 0, 400 },
  { "jazda w przod", P, 0, msDist(0.50f) },
  { "stop",          0, 0, 400 },
};
static SequenceTest T_FWD("fwd", "Jazda: przod 0,5 m",
  "Kola prosto, gaz do przodu przez czas wyliczony z PREDKOSC_MS.",
  STEPS_FWD, sizeof(STEPS_FWD) / sizeof(DriveStep));

// ---------------------- 3. Prosto do tylu ----------------------------
static const DriveStep STEPS_REV[] = {
  { "prostuj kola", 0, 0, 400 },
  { "jazda w tyl",  -P, 0, msDist(0.50f) },
  { "stop",          0, 0, 400 },
};
static SequenceTest T_REV("rev", "Jazda: tyl 0,5 m",
  "Sprawdza takze sekwencje double-tap biegu wstecznego.",
  STEPS_REV, sizeof(STEPS_REV) / sizeof(DriveStep));

// ---------------------- 4. Luk w lewo --------------------------------
static const DriveStep STEPS_ARC_L[] = {
  { "skrec w lewo", 0, -100, 400 },
  { "jazda po luku", P, -100, 3000 },
  { "prostuj",       0,    0, 500 },
};
static SequenceTest T_ARC_L("arc_l", "Jazda: luk w lewo",
  "Maks. skret w lewo + gaz przez 3 s.",
  STEPS_ARC_L, sizeof(STEPS_ARC_L) / sizeof(DriveStep));

// ---------------------- 5. Luk w prawo -------------------------------
static const DriveStep STEPS_ARC_R[] = {
  { "skrec w prawo", 0, +100, 400 },
  { "jazda po luku",  P, +100, 3000 },
  { "prostuj",        0,    0, 500 },
};
static SequenceTest T_ARC_R("arc_r", "Jazda: luk w prawo",
  "Maks. skret w prawo + gaz przez 3 s.",
  STEPS_ARC_R, sizeof(STEPS_ARC_R) / sizeof(DriveStep));

// ---------------------- 6. Slalom ------------------------------------
static const DriveStep STEPS_SLALOM[] = {
  { "prostuj",   0,    0, 400 },
  { "lewo",      P,  -70, 1200 },
  { "prawo",     P,  +70, 1200 },
  { "lewo",      P,  -70, 1200 },
  { "prawo",     P,  +70, 1200 },
  { "prostuj",   0,    0, 500 },
};
static SequenceTest T_SLALOM("slalom", "Jazda: slalom L-P-L-P",
  "Test wspolpracy skretu z napedem w ruchu.",
  STEPS_SLALOM, sizeof(STEPS_SLALOM) / sizeof(DriveStep));

// ---------------------- 7. Pelna sekwencja (tryb offline) ------------
static const DriveStep STEPS_FULL[] = {
  { "serwo: lewo",   0, -100, 700 },
  { "serwo: prawo",  0, +100, 700 },
  { "serwo: srodek", 0,    0, 700 },
  { "przod",         P,    0, msDist(0.50f) },
  { "pauza",         0,    0, 800 },
  { "tyl",          -P,    0, msDist(0.50f) },
  { "pauza",         0,    0, 800 },
  { "luk w prawo",   P, +100, 2500 },
  { "pauza",         0,    0, 600 },
  { "luk w lewo",    P, -100, 2500 },
  { "stop",          0,    0, 500 },
};
static SequenceTest T_FULL("seq_pelna", "PELNA SEKWENCJA",
  "Serwo + przod + tyl + oba luki. To jest test uruchamiany przyciskiem BOOT.",
  STEPS_FULL, sizeof(STEPS_FULL) / sizeof(DriveStep));

// =====================================================================
// 8. Test napisany jako klasa - wzorzec dla wlasnej logiki.
//    Plynna rampa gazu: 0 -> max -> 0, kola prosto.
// =====================================================================
class RampTest : public TestCase {
public:
  const char* id()   const override { return "esc_ramp"; }
  const char* name() const override { return "ESC: plynna rampa gazu"; }
  const char* info() const override {
    return "0% -> max -> 0% w 6 s. Sprawdza liniowosc reakcji ESC.";
  }

  void onStart(TestContext& ctx) override {
    ctx.drive->setSteer(0);
    _last = 0;
  }

  bool onTick(TestContext& ctx) override {
    const uint32_t t = millis() - ctx.testStart;
    int pct;
    if      (t < 3000) pct = (int)((long)TEST_POWER_PCT * t / 3000);           // narastanie
    else if (t < 4000) pct = TEST_POWER_PCT;                                   // szczyt
    else if (t < 6000) pct = (int)((long)TEST_POWER_PCT * (6000 - t) / 2000);  // opadanie
    else return true;

    ctx.drive->setThrottle(pct);
    if (abs(pct - _last) >= 5) { Logger::add("  gaz %d%%", pct); _last = pct; }
    return false;
  }

  void onFinish(TestContext& ctx, bool) override { ctx.drive->command(0, 0); }

private:
  int _last = 0;
};
static RampTest T_RAMP;

// ---------------------- REJESTRACJA ----------------------------------
void registerDriveTests() {
  TestRegistry::add(&T_SERVO);
  TestRegistry::add(&T_FWD);
  TestRegistry::add(&T_REV);
  TestRegistry::add(&T_ARC_L);
  TestRegistry::add(&T_ARC_R);
  TestRegistry::add(&T_SLALOM);
  TestRegistry::add(&T_RAMP);
  TestRegistry::add(&T_FULL);
}
