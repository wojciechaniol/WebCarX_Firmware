/* =====================================================================
   Tests_Audio.cpp - testy DFPlayer Mini + glosnik Adafruit 4227.

   JAK WLACZYC:
     1. wrzuc ten plik do folderu WebCarTest,
     2. w WebCarTest.ino odkomentuj linie  registerAudioTests();
     3. wgraj - w przegladarce pojawiaja sie trzy nowe testy.

   BIBLIOTEKA: "DFRobotDFPlayerMini" (Menedzer bibliotek).
   POLACZENIE: GPIO17 (TX ESP) -> DFPlayer RX przez rezystor 1 kOhm,
               DFPlayer TX -> GPIO18 (RX ESP), zasilanie 5 V, GND wspolna,
               glosnik na SPK+ / SPK-.
   KARTA microSD: FAT32, w glownym katalogu plik 0001.mp3 (i 0002.mp3,
               jesli chcesz przetestowac przelaczanie utworow).

   KOLEJNOSC: najpierw "Audio: inicjalizacja".
   ===================================================================== */
#include "TestFramework.h"
#include "Tests.h"
#include "Logger.h"
#include <DFRobotDFPlayerMini.h>

static constexpr int PIN_DF_TX = 12;   // ESP TX -> DFPlayer RX (przez 1k)
static constexpr int PIN_DF_RX = 14;   // ESP RX <- DFPlayer TX
static constexpr int DF_VOLUME = 30;   // 0..30

static DFRobotDFPlayerMini df;
static bool dfOk = false;

// --------------------------------------------------------------------
// Test 1: inicjalizacja modulu i odczyt liczby plikow z karty
// --------------------------------------------------------------------
class DfInitTest : public TestCase {
public:
  const char* id()   const override { return "df_init"; }
  const char* name() const override { return "Audio: inicjalizacja"; }
  const char* info() const override { return "UART 9600 + reset modulu. Uruchom jako pierwszy."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    Logger::add("  start UART (moze potrwac ok. 2 s)...");
    Serial1.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
    dfOk = df.begin(Serial1, /*ack=*/true, /*reset=*/true);

    if (!dfOk) {
      Logger::add("  DFPlayer: BRAK ODPOWIEDZI");
      Logger::add("  Sprawdz: TX/RX nie zamienione, rezystor 1k, karta w slocie.");
      return;
    }
    df.volume(DF_VOLUME);
    Logger::add("  DFPlayer: OK, glosnosc %d/30", DF_VOLUME);

    const int files = df.readFileCounts();
    if (files > 0) Logger::add("  plikow na karcie: %d", files);
    else           Logger::add("  nie udalo sie odczytac liczby plikow (karta? format FAT32?)");
  }

  bool onTick(TestContext&) override { return true; }
};
static DfInitTest T_DF_INIT;

// --------------------------------------------------------------------
// Test 2: odtworzenie utworu 0001.mp3
// --------------------------------------------------------------------
class DfPlayTest : public TestCase {
public:
  const char* id()   const override { return "df_play"; }
  const char* name() const override { return "Audio: odtworz 0001.mp3"; }
  const char* info() const override { return "6 s odtwarzania. Slychac dzwiek z glosnika?"; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    if (!dfOk) { Logger::add("  najpierw uruchom 'Audio: inicjalizacja'"); return; }
    df.volume(DF_VOLUME);
    df.play(1);
    Logger::add("  gram utwor 0001");
  }

  bool onTick(TestContext& ctx) override {
    if (!dfOk) return true;
    if (df.available()) {                       // modul zglasza zdarzenie
      const uint8_t type = df.readType();
      if (type == DFPlayerError) Logger::add("  blad DFPlayer, kod %d", df.read());
      else if (type == DFPlayerPlayFinished) { Logger::add("  utwor zakonczony"); return true; }
    }
    return false;
  }

  void onFinish(TestContext&, bool) override { if (dfOk) df.stop(); }
};
static DfPlayTest T_DF_PLAY;

// --------------------------------------------------------------------
// Test 3: rampa glosnosci - slychac roznice miedzy poziomami?
// --------------------------------------------------------------------
class DfVolumeTest : public TestCase {
public:
  const char* id()   const override { return "df_volume"; }
  const char* name() const override { return "Audio: rampa glosnosci"; }
  const char* info() const override { return "Glosnosc 5 -> 30 co 1,2 s przy graniu 0001.mp3."; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    if (!dfOk) { Logger::add("  najpierw uruchom 'Audio: inicjalizacja'"); return; }
    _vol  = 5;
    _next = millis();
    df.volume(_vol);
    df.play(1);
  }

  bool onTick(TestContext&) override {
    if (!dfOk) return true;
    if (millis() < _next) return false;
    _next = millis() + 1200;

    df.volume(_vol);
    Logger::add("  glosnosc %d/30", _vol);
    _vol += 5;
    return (_vol > 30);
  }

  void onFinish(TestContext&, bool) override {
    if (!dfOk) return;
    df.stop();
    df.volume(DF_VOLUME);
  }

private:
  int      _vol  = 5;
  uint32_t _next = 0;
};
static DfVolumeTest T_DF_VOL;

// --------------------------------------------------------------------
// Testy 4-6: odtworzenie pojedynczych utworow 0001 / 0002 / 0003.mp3
// --------------------------------------------------------------------
class DfPlayTrackTest : public TestCase {
public:
  DfPlayTrackTest(int track, const char* id, const char* name)
    : _track(track), _id(id), _name(name) {}

  const char* id()   const override { return _id; }
  const char* name() const override { return _name; }
  const char* info() const override { return "6 s odtwarzania. Slychac wlasciwy utwor z glosnika?"; }
  bool needsMotor()  const override { return false; }

  void onStart(TestContext&) override {
    if (!dfOk) { Logger::add("  najpierw uruchom 'Audio: inicjalizacja'"); return; }
    df.volume(DF_VOLUME);
    df.play(_track);
    Logger::add("  gram utwor %04d", _track);
  }

  bool onTick(TestContext& ctx) override {
    if (!dfOk) return true;
    if (df.available()) {
      const uint8_t type = df.readType();
      if (type == DFPlayerError) {
        Logger::add("  blad DFPlayer, kod %d", df.read());
        return true;
      } 
      else if (type == DFPlayerPlayFinished) { Logger::add("  utwor zakonczony"); return true; }
    }
    // return (millis() - ctx.testStart >= 6000);
    return false;
  }

  void onFinish(TestContext&, bool) override { if (dfOk) df.stop(); }

private:
  int         _track;
  const char* _id;
  const char* _name;
};

static DfPlayTrackTest T_DF_TRACK1(1, "df_play_1", "Audio: odtworz 0001.mp3");
static DfPlayTrackTest T_DF_TRACK2(2, "df_play_2", "Audio: odtworz 0002.mp3");
static DfPlayTrackTest T_DF_TRACK3(3, "df_play_3", "Audio: odtworz 0003.mp3");
static DfPlayTrackTest T_DF_TRACK4(4, "df_play_4", "Audio: odtworz 0004.mp3");
static DfPlayTrackTest T_DF_TRACK5(5, "df_play_5", "Audio: odtworz 0005.mp3");
static DfPlayTrackTest T_DF_TRACK6(6, "df_play_6", "Audio: odtworz 0006.mp3");
static DfPlayTrackTest T_DF_TRACK7(7, "df_play_7", "Audio: odtworz 0007.mp3");

// -------------------------- REJESTRACJA ------------------------------
void registerAudioTests() {
  TestRegistry::add(&T_DF_INIT);
  TestRegistry::add(&T_DF_PLAY);
  TestRegistry::add(&T_DF_TRACK1);
  TestRegistry::add(&T_DF_TRACK2);
  TestRegistry::add(&T_DF_TRACK3);
  TestRegistry::add(&T_DF_TRACK4);
  TestRegistry::add(&T_DF_TRACK5);
  TestRegistry::add(&T_DF_TRACK6);
  TestRegistry::add(&T_DF_TRACK7);
  TestRegistry::add(&T_DF_VOL);
}
