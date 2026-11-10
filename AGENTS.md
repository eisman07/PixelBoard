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
- NTP-Standalone-Test (TIME-01): `Software/NTP_Test/NTP_Test.ino` (Zeitzone CET/CEST, eigene ignorierte `secrets.h`)
- Wetter-Standalone-Test (WEATHER-02): `Software/Weather_Test/Weather_Test.ino`; API-Festlegung (WEATHER-01): `docs/WEATHER_API.md`
- Zentrales LED-XY-Mapping: `Software/LedMatrix/LedMatrix.h` (Host-Test: `Software/tests/test_ledmatrix.cpp`)
- CAD-Vorbereitung, Hook-Einrichtung und PR-Prüfung: `docs/CAD_WORKFLOW.md` (Skript: `scripts/prepare_cad.py`, Tests: `scripts/tests/`)
- Geprüfte Kollegenstände und offene CAD-Integrationsentscheidungen (Momentaufnahme): `docs/INTEGRATION_REVIEW.md`

## Arbeitsregeln

- Vor Änderungen zuerst die relevanten Dateien unter `docs/` und den bestehenden Quellcode lesen.
- Keine Pins, ADC-Auflösung, Zielplattform oder elektrischen Eigenschaften annehmen. Unbekannte Angaben als `UNKNOWN` oder `TODO` dokumentieren.
- Die vorhandene Unterscheidung zwischen kurzem und langem Tastendruck erhalten, sofern bestätigte Anforderungen nichts anderes verlangen.
- Änderungen klein halten und bestehende Arduino-Konventionen des Projekts berücksichtigen.
- Tests eindeutig als geplant, ausgeführt, bestanden oder fehlgeschlagen kennzeichnen.
- Nach bedeutenden Änderungen prüfen, ob die Kontextdateien aktualisiert werden müssen.
- CAD-Originale `*.prt.N` und `*.asm.N` lokal bewahren; feste `.prt`-/`.asm`-Namen mit dem Vorbereitungsskript erzeugen. Bereits getrackte Versionen nicht ohne gesonderte Freigabe entfernen.
