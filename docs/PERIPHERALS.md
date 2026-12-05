# Peryferia — jak je podłączyć

Moduły: `Sensors`, `Lights`, `Buzzer` (zadanie MAIN) oraz `Underglow`, `Audio`, `Storage` (zadanie PERIPH, startowane przez `Periph::begin()`). Zachowanie zgodne z `WebCar_kontekst.md` (sekcje 2, 4, 6, 7, 12) i protokołem v1.0.

## setup() i loop()

```cpp
void setup() {
  Serial.begin(115200);
  Logger::begin();
  Shared::begin();
  Storage::load();      // ustawienia z NVS, zanim ktokolwiek je przeczyta
  Sensors::begin();
  Lights::begin();      // reflektory zapalają się od razu
  Buzzer::begin();
  Periph::begin();      // taśma, DFPlayer, zapis NVS
  // Drive, Control, Link...
}

void loop() {
  Link::update();
  Sensors::update();    // nie blokuje: tylko odbiera gotowy pomiar
  // Control / Drive...
  Lights::update();     // po Drive, żeby widziały aktualne throttlePct i steer
  Buzzer::update();
}
```

## Czego peryferia oczekują od Control

| Zdarzenie | Control robi |
|---|---|
| `act led` | `Shared::underglowOn = on` |
| `act horn` | `Shared::pushAudio({AudioCmdType::HORN, 0})` |
| `act radio n` | `Shared::pushAudio({AudioCmdType::RADIO, n})` |
| `cfg` | scala przysłane pola z `Shared::settings()` i woła `Shared::setSettings()`. Głośność, kolor i jasność Audio/Underglow podchwytują same (licznik `Shared::settingsVersion()`), a Storage zapisze NVS po 2 s bez zmian. `AudioCmdType::VOLUME` jest opcjonalny |
| każda wiadomość od aplikacji | `Shared::appAlive = true`; po `APP_ALIVE_MS` ciszy `false` — taśma gaśnie |
| zamknięcie połączenia WS | `Shared::underglowOn = false`, `Shared::appAlive = false` |
| `Drive` | trzyma w `Shared::vehicle` aktualne `throttlePct` (światła tylne, pikanie) i `steer` (kierunkowskazy); przy failsafe `steer = 0` |

Auto-stop (Control) czyta `Shared::sensors.front` — pomiar jest świeży, gdy `millis() - atMs <= SENSOR_STALE_MS` i `status == SensorStatus::OK`.

## Biblioteki

FastLED, Adafruit_VL53L0X (z Adafruit BusIO), DFRobotDFPlayerMini; `Preferences` i `Wire` są w rdzeniu ESP32.

## Do sprawdzenia na sprzęcie

- czy klakson w trybie advert przy grającym radiu nie zatrzymuje muzyki;
- `readState()` DFPlayera: czy przy grającym utworze zwraca `1` w młodszym bajcie (od tego zależy `r` w telemetrii i zapętlanie radia);
- tempo pikania (`BEEP_*`) i miganie kierunkowskazów (`BLINK_HALF_PERIOD_MS`) w `Config.h`.
