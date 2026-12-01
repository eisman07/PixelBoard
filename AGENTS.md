# Projektanweisungen

## Projektüberblick

Dieses Projekt enthält eine Arduino-nahe C++-Klasse für einen ESP32-Joystick mit entprelltem Taster sowie zwei analog eingelesenen Achsen.

## Projektstruktur

- Bestehender Quellcode und Testprogramm: `Software/class.cpp`
- Unterrichtsmitschrift und Aufgabenbeschreibung: `Software/Mitschrift.docx`
- Verifizierbare Anforderungen: `docs/REQUIREMENTS.md`
- Bekannte und noch offene Hardwareangaben: `docs/HARDWARE.md`
- Aktueller Architekturstand: `docs/ARCHITECTURE.md`
- Testplanung und ausgeführte Prüfungen: `docs/TESTS.md`
- Projektplanung und offene Aufgaben: `KANBAN.md`
- FreeRTOS-Grundprogramm: `Software/FreeRTOS_ABC/FreeRTOS_ABC.ino`
- WLAN-Standalone-Test (NET-01): `Software/WLAN_Test/WLAN_Test.ino` (Zugangsdaten in lokaler, ignorierter `secrets.h`; Vorlage `secrets.example.h`)
- WLAN-Reconnect (NET-02): `Software/WLAN_Reconnect/` mit Logik `WlanReconnect.h` (Host-Test: `Software/tests/test_wlanreconnect.cpp`)
- Gemeinsamer WlanTask (NET-03): `Software/WlanTask/` mit `WlanTask.h` (Schnittstelle `wlanVerbunden()`, `wlanWarten()`, `wlanStatusLesen()`) und Test-Sketch `WlanTask.ino`
- WeatherTask (WEATHER-04): `Software/WeatherTask/WeatherTask.ino` (FreeRTOS: WlanTask, WeatherTask, AnzeigeTask; Header-Kopien von `WlanReconnect.h`/`WetterParser.h`)
- TimeTask (TIME-02): `Software/TimeTask/TimeTask.ino` (FreeRTOS: WlanTask, TimeTask, AnzeigeTask; Schnittstelle `uhrzeitLesen()`)
- Google-Sheets-Anbindung (CLOUD-01): `Software/Sheets_Test/` (Sende-Funktion `SheetsClient.h`, Empfänger `apps_script.gs`); Einrichtung: `docs/SHEETS.md`
- NTP-Standalone-Test (TIME-01): `Software/NTP_Test/NTP_Test.ino` (Zeitzone CET/CEST, eigene ignorierte `secrets.h`)
- Wetter-Standalone-Test (WEATHER-02): `Software/Weather_Test/Weather_Test.ino`; robuster Parser (WEATHER-03): `Software/Weather_Test/WetterParser.h` (Host-Test: `Software/tests/test_wetterparser.cpp`); API-Festlegung (WEATHER-01): `docs/WEATHER_API.md`
- Zentrales LED-XY-Mapping: `Software/LedMatrix/LedMatrix.h` (Host-Test: `Software/tests/test_ledmatrix.cpp`); Hardwaretest Ecken/Panelübergang (LED-02): `Software/LedEckenTest/`
- DisplayTask (LED-07): `Software/LedMatrix/DisplayTask.h/.cpp` mit Bild `DisplayBild.h` (Host-Test: `Software/tests/test_displaybild.cpp`); Standalone-Test mit FreeRTOS: `Software/DisplayTaskDemo/`
- Joystick-Hardwaretest und Richtungen (JOY-01/02): `Software/Joystick/` mit `Joystick.h` (Klasse aus `class.cpp`) und `JoystickRichtung.h` (Host-Tests: `Software/tests/test_joystick.cpp`, `test_joystickrichtung.cpp`)
- DHT22-Pinsuche und Standalone-Test (SENSOR-01/02): `Software/DHT22_Test/` mit `DhtMesswert.h` (Host-Test: `Software/tests/test_dhtmesswert.cpp`)
- DHT22 → Google Sheets (CLOUD-02): `Software/SensorSheets/` (FreeRTOS: WlanTask, SensorTask, SheetsTask; Schnittstelle `sensorLesen()`)
- Snake-Modell und Steuerung (GAME-01–04): `Software/Snake/SnakeSpiel.h`, `SnakeSteuerung.h` (Host-Test: `Software/tests/test_snake.cpp`); SnakeTask (GAME-05): `Software/SnakeTask/`
- Moduswechsel per Joystick (INT-05, Vorschlag für INT-01): `Software/Modus/ModusWechsel.h` (Host-Test: `Software/tests/test_moduswechsel.cpp`), FreeRTOS-Test `Software/ModusTest/`
- CAD-Vorbereitung, Hook-Einrichtung und PR-Prüfung: `docs/CAD_WORKFLOW.md` (Skript: `scripts/prepare_cad.py`, Tests: `scripts/tests/`)
- Geprüfte Kollegenstände und offene CAD-Integrationsentscheidungen (Momentaufnahme): `docs/INTEGRATION_REVIEW.md`
- Branching-Strategie (Vorschlag, Schritte Standalone → FreeRTOS → Gesamtprogramm): `docs/BRANCHING.md`

## Arbeitsregeln

- Vor Änderungen zuerst die relevanten Dateien unter `docs/` und den bestehenden Quellcode lesen.
- ESP32 mit „CPU Frequency: 160 MHz“ kompilieren; bei 240 MHz sind auf dem Projektboard alle FreeRTOS-Zeiten 3× zu lang (`docs/HARDWARE.md`).
- Keine Pins, ADC-Auflösung, Zielplattform oder elektrischen Eigenschaften annehmen. Unbekannte Angaben als `UNKNOWN` oder `TODO` dokumentieren.
- Die vorhandene Unterscheidung zwischen kurzem und langem Tastendruck erhalten, sofern bestätigte Anforderungen nichts anderes verlangen.
- Änderungen klein halten und bestehende Arduino-Konventionen des Projekts berücksichtigen.
- Tests eindeutig als geplant, ausgeführt, bestanden oder fehlgeschlagen kennzeichnen.
- Nach bedeutenden Änderungen prüfen, ob die Kontextdateien aktualisiert werden müssen.
- CAD-Originale `*.prt.N` und `*.asm.N` lokal bewahren; feste `.prt`-/`.asm`-Namen mit dem Vorbereitungsskript erzeugen. Bereits getrackte Versionen nicht ohne gesonderte Freigabe entfernen.
