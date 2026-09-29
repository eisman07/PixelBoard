# Tests

## Vorhandenes Testprogramm

`Software/class.cpp` enthält ein einfaches Arduino-Testprogramm. Es ruft `aktualisiere()` in `loop()` auf, gibt erkannte kurze beziehungsweise lange Tastendrücke sofort aus und meldet die gespeicherten X- und Y-Werte alle 500 ms über `Serial`.

## Ausgeführte Prüfungen

- **Ausgeführt:** Projektstruktur und vorhandene Dateien statisch untersucht.
- **Ausgeführt:** `Software/class.cpp` vollständig gelesen und die Zustandslogik nachvollzogen.
- **Ausgeführt:** `Software/Mitschrift.docx` textuell ausgewertet.
- **Bestanden:** Die erweiterte Datei wurde mit `g++ -std=c++11 -Wall -Wextra -Wpedantic -fsyntax-only` und minimalen Arduino-Schnittstellen-Stubs ohne Warnungen syntaktisch geprüft.
- **Bestanden:** Ein Host-seitiger Verhaltenstest mit simulierten Arduino-Funktionen prüfte GPIO 14 und `INPUT_PULLUP`, das Einlesen und Speichern der X-/Y-Rohwerte über GPIO 34/35, ein einmaliges Kurz-Ereignis sowie ein einmaliges Lang-Ereignis ab 1000 ms.
- **Bestanden:** Statischer Anforderungsabgleich für Konstruktorpins, Update-Reihenfolge, `analogRead()`, gespeicherte Rohwerte, Getter, Tasterzeiten und Testpins.
- **Nicht ausgeführt:** Kompilierung mit einer ESP32-Arduino-Toolchain, da im Projekt weder Boarddefinition und Build-Konfiguration noch `arduino-cli` oder PlatformIO vorhanden sind.
- **Nicht ausgeführt:** Hardwaretest am ESP32.

## FreeRTOS und LED-Mapping (2026-09-29)

- **Bestanden:** `FreeRTOS_ABC` mit `arduino-cli compile --fqbn esp32:esp32:esp32` (ESP32-Core 3.3.8, generisches Board, da Boardvariante `UNKNOWN`) ohne Fehler gebaut.
- **Nicht ausgeführt:** A/B/C-Ausgabe auf echter Hardware.
- **Bestanden:** Host-Test `Software/tests/test_ledmatrix.cpp` (Ecken, Zickzack-Übergang, Panelübergang, Grenzen, Eindeutigkeit aller 512 Indizes). Gilt nur für die Platzhalter-Lage von LED 0.
- **Nicht ausgeführt:** Mapping-Test an den echten Panels.
- **Geplant:** Einzelne Pixel (0,0), (31,0), (0,15), (31,15) an der Hardware leuchten lassen, um LED 0 und Drehung zu bestätigen.

## Geplante Tests für die spätere Erweiterung

- **Geplant:** Taster im Ruhezustand liefert kein Ereignis.
- **Geplant:** Kurzer Tastendruck liefert genau ein Kurz-Ereignis.
- **Geplant:** Langer Tastendruck liefert genau ein Lang-Ereignis und anschließend kein Kurz-Ereignis.
- **Geplant:** Kontaktprellen erzeugt keine zusätzlichen Druckereignisse im Rahmen der bestehenden Entprelllogik.
- **Geplant:** Verhalten exakt an der Langdruck-Zeitgrenze prüfen.
- **Geplant:** Überlauf von `millis()` berücksichtigen beziehungsweise testen.
- **Geplant:** X- und Y-ADC-Werte unabhängig voneinander einlesen.
- **Geplant:** Rohe X- und Y-Werte an verschiedenen Joystickstellungen seriell beobachten.
- **Geplant:** Pinbelegung GPIO 14, 34 und 35 am realen ESP32 prüfen.
