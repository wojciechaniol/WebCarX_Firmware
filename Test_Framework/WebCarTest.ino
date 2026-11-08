/* =====================================================================
   WebCar - KOD TESTOWY NAPEDU (serwo + ESC)
   Plytka: ESP32-S3-DevKitC-1 N8R8
   Biblioteka: ESP32Servo

   DWA SPOSOBY UZYCIA
   ------------------
   1) PRZEGLADARKA (telefon/laptop, bez routera):
      ESP stawia wlasny hotspot "WebCar-Test" (haslo w Config.h).
      Po polaczeniu wejdz na http://192.168.4.1
      Masz tam: uzbrojenie, STOP, sterowanie reczne (przod/tyl/boki),
      liste testow automatycznych i log na zywo.

   2) BEZ KOMPUTERA (sam ESP + zasilanie):
      Przycisk BOOT (GPIO0):
        dlugie przytrzymanie (>1,5 s) - uzbroj / rozbroj naped
        krotkie wcisniecie            - start pelnej sekwencji testowej
        krotkie w trakcie testu       - STOP AWARYJNY
      Dioda RGB pokazuje stan (opis w LocalUI.h).

   BEZPIECZENSTWO
   --------------
   - naped nie ruszy bez jawnego UZBROJENIA,
   - twardy limit mocy (THROTTLE_LIMIT_PCT w Config.h),
   - failsafe: brak komend przez FAILSAFE_MS -> gaz na zero,
   - STOP dostepny zawsze: przycisk, przycisk w przegladarce, spacja.
   PIERWSZA PROBA ZAWSZE Z KOLAMI W POWIETRZU.

   ROZBUDOWA
   ---------
   Nowe testy (czujniki, DFPlayer, buzzer) dopisujesz jako osobne pliki
   i rejestrujesz jedna linijka - patrz Tests_Template.h i README.md.
   ===================================================================== */

#include "Config.h"
#include "Logger.h"
#include "Drive.h"
#include "TestFramework.h"
#include "Tests.h"
// #include "LocalUI.h"
#include "WebUI.h"

Drive      drive;
TestRunner runner;
// LocalUI    localUI;
WebUI      webUI;

void setup() {
  Serial.begin(115200);
  delay(300);

  Logger::begin();
  Logger::add("=== WebCar: test napedu ===");

  // localUI.begin(&drive, &runner);     // przycisk + dioda (krotki test diody)
  drive.begin();                      // ESC + serwo, start uzbrajania
  runner.begin(&drive);

  // --- rejestracja zestawow testow ---
  // Wlaczaj po jednym zestawie naraz - kazdy to osobny plik .cpp.
  // Odkomentuj linie DOPIERO, gdy wrzucisz plik do folderu szkicu
  // i doinstalujesz jego biblioteke (spis w Tests.h).
  registerDriveTests();               // Tests_Drive.cpp   - serwo + ESC
  registerBuzzerTests();           // Tests_Buzzer.cpp  - buzzer ST1143
  registerSensorTests();           // Tests_Sensors.cpp - 2x VL53L0X
  registerProximityAlarmTests();
  registerAudioTests();            // Tests_Audio.cpp   - DFPlayer Mini
  registerLedTests();              // Tests_Leds.cpp    - WS2813 + diody LED
  registerLedStripeTests();

  Logger::add("Testow w rejestrze: %u", (unsigned)TestRegistry::count());

  webUI.begin(&drive, &runner);       // hotspot + serwer WWW

  Logger::add("BOOT: krotko = start/STOP, dlugo = uzbroj/rozbroj");
}

void loop() {
  drive.update();     // failsafe, sekwencja wstecznego, wyjscia PWM
  runner.update();    // nieblokujacy krok biezacego testu
  // localUI.update();   // przycisk + dioda
  webUI.update();     // obsluga zadan HTTP
}
