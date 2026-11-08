/* =====================================================================
   Config.h - wszystkie piny i parametry w jednym miejscu.
   Plytka: ESP32-S3-DevKitC-1 N8R8
   ===================================================================== */
#pragma once
#include <Arduino.h>

// ---------------------------- PINY ----------------------------------
constexpr int PIN_ESC    = 4;    // sygnal ESC (naped)
constexpr int PIN_SERVO  = 5;    // sygnal serwa (skret)
constexpr int PIN_BUTTON = 0;    // przycisk BOOT (start / stop / uzbrojenie)
constexpr int PIN_RGB    = 38;   // wbudowana dioda RGB

// ---------------------------- ESC -----------------------------------
constexpr int  ESC_MIN_US     = 1000;
constexpr int  ESC_NEUTRAL_US = 1500;
constexpr int  ESC_MAX_US     = 2000;

// WP-1060 i pokrewne: 1. impuls wstecz = hamulec, dopiero 2. = bieg wsteczny
constexpr bool     ESC_DOUBLE_TAP_REVERSE = true;
constexpr uint32_t ESC_REVERSE_TAP_MS     = 120;   // dlugosc "stuknięcia"
constexpr uint32_t ESC_REVERSE_GAP_MS     = 140;   // przerwa na neutralnym
constexpr uint32_t ESC_ARM_MS             = 4000;  // neutral po starcie = uzbrojenie ESC

// --------------------------- SERWO ----------------------------------
constexpr int SERVO_CENTER_US = 1450;
constexpr int SERVO_LEFT_US   = 1250;   // skret -100%
constexpr int SERVO_RIGHT_US  = 1700;   // skret +100%
constexpr int SERVO_MIN_US    = 1000;   // twarde ograniczniki (ochrona serwa)
constexpr int SERVO_MAX_US    = 2000;

// ----------------------- BEZPIECZENSTWO -----------------------------
// Twardy limit mocy - zaden test ani suwak nie przekroczy tej wartosci.
constexpr int      THROTTLE_LIMIT_PCT = 30;
// Brak komendy przez tyle ms (zerwane WiFi, zamknieta karta) -> gaz na zero.
constexpr uint32_t FAILSAFE_MS        = 700;
// Bezpiecznik na zawieszony test.
constexpr uint32_t TEST_TIMEOUT_MS    = 120000;

// ---------------------------- WIFI AP -------------------------------
constexpr char AP_SSID[]  = "WebCar-Test";
constexpr char AP_PASS[]  = "webcar1234";   // min. 8 znakow, "" = siec otwarta
constexpr int  AP_CHANNEL = 6;
constexpr char MDNS_NAME[] = "webcar";      // http://webcar.local

// ------------------------- TRYB OFFLINE -----------------------------
// Test uruchamiany krotkim wcisnieciem przycisku BOOT (bez komputera).
constexpr char OFFLINE_TEST_ID[] = "seq_pelna";
constexpr uint32_t BTN_LONG_MS   = 1500;    // dlugie przytrzymanie = uzbroj/rozbroj

// ------------------------- KALIBRACJA -------------------------------
// Zmierzona predkosc przy mocy TEST_POWER_PCT. Po pomiarze popraw:
//   nowa = stara * (zmierzony_dystans / zadany_dystans)
constexpr float PREDKOSC_MS     = 0.80f;   // m/s
constexpr int   TEST_POWER_PCT  = 25;      // moc uzywana w testach sekwencyjnych
