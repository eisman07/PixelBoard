# Hardware

## CAD-Dateien

- `Hardware/Pixelboard/` enthält die versionierten CAD-Dateien `eckteil.prt.*` und `gitter.prt.*` sowie die vorhandene Protokolldatei `std.out`.
- Alle vorhandenen Dateiversionen werden aufbewahrt.
- Neue CAD-Stände werden unter festen `.prt`-Namen vorbereitet. Skript, Hook-Einrichtung und PR-Ablauf: `docs/CAD_WORKFLOW.md`. Bereits getrackte nummerierte Dateien bleiben erhalten.
- Gemeinsame CAD-Auswahl vom 2026-10-20: Eckteil von Noah, bisheriges Gitter beibehalten, Korays T1/T2 zusätzlich. Quellen und weitere übernommene Bauteile: `docs/INTEGRATION_REVIEW.md`. Die CAD-Geometrie wurde nicht in Creo geprüft.
- Zusätzlich auf Nutzerauftrag: `rahmen-kurz.prt`, `rahmen-lang.prt` und `rueckplatte.prt` aus den höchsten lokalen Creo-Versionen; Herkunft und Prüfungen ebenfalls in `docs/INTEGRATION_REVIEW.md`.
- Baugruppe: `Hardware/Pixelboard/pixelboard.asm`, seit 2026-11-03 Noahs Stand aus PR #6 (`0351b67`, Datei `Hardware/Pixelboard/pixelboard.asm`). Nur diese Baugruppe übernommen; die abweichende Kopie im Repo-Root und die Löschungen aus `2b74a1c` nicht. Laut enthaltenen Namen referenziert sie 10 Bauteile (`eckteil`, `gitter`, `rahmen-kurz`, `rahmen-lang`, `rueckplatte`, `seitenplatte-1/-2`, `stirnplatte_01/_02`, `waermeleitplatte`), alle in `Hardware/Pixelboard/` vorhanden. Nummerierte Baugruppen bleiben lokal erhalten. Nicht in Creo geöffnet oder auf vollständige Bauteilreferenzen geprüft.

## Bestätigt

- Als Mikrocontroller wird ein ESP32 verwendet.
- Der Joystick besitzt einen Taster.
- Der Joystick besitzt ein Potentiometer für die X-Achse.
- Der Joystick besitzt ein Potentiometer für die Y-Achse.
- Für X und Y werden zwei ADC-Kanäle benötigt.
- Der Joystick wird mit `3,3 V` versorgt und mit `GND` verbunden.

### Bestätigte Pinbelegung

| ESP32-Anschluss | Funktion | Bestandteil der aktuellen Aufgabe |
| --- | --- | --- |
| GPIO 14 | Joystick SW / Taster | Ja |
| GPIO 34 | Joystick X | Ja |
| GPIO 35 | Joystick Y | Ja |
| GPIO 25 | Data Pin oberes Panel | Nein |
| GPIO 26 | Data Pin unteres Panel | Nein |
| GPIO 32 | Externer Joystick X | Nein |
| GPIO 33 | Externer Joystick Y | Nein |
| GPIO 27 | Externer Joystick SW | Nein |

Der Taster des aktuell zu implementierenden Joysticks wird als `INPUT_PULLUP` konfiguriert und mit negativer Logik ausgewertet. Die Pins für Panels und externen Joystick sind bestätigte Projekt-Hardware, werden in der aktuellen Aufgabe aber nicht implementiert.

### LED-Panels

- 2 × WS2812-Panels mit je 8 × 32 LEDs (Quelle: `Software/Mitschrift.docx`).
- LEDs innerhalb eines Panels vertikal im Zickzack-Muster verschaltet.
- **Hardwaretest 2026-11-10:** Beide Panels sind gleich ausgerichtet; bei beiden sitzt LED 0 oben links und LED 1 direkt darunter. Eine frühere Dokumentationsangabe, das untere Panel sei um 180° gedreht, war falsch.
- Jedes Panel hat einen eigenen Datenpin: oberes Panel GPIO 25, unteres Panel GPIO 26.
- DHT22 zur Messung von Temperatur und Luftfeuchtigkeit ist Teil der Projekt-Hardware.

### CPU-Takt des ESP32-Boards (2026-11-10, Clemens)

- Chip laut `esptool`: ESP32-D0WD-V3 (revision v3.1), Quarz 40 MHz.
- **Mit der Standard-Einstellung „CPU Frequency: 240 MHz“ läuft die CPU real nur mit 80 MHz** (gemessen über den CPU-Zykluszähler `CCOUNT` gegen `esp_timer`), `getCpuFrequencyMhz()` meldet trotzdem 240. Folge: Der FreeRTOS-Tick läuft 3× zu langsam – `vTaskDelay`/`vTaskDelayUntil` (und `delay()`) dauern 3× so lang; `millis()` stimmt (mit Mac-Uhr verglichen).
- **Mit 160 MHz und 80 MHz stimmt alles** (CCOUNT = eingestellter Takt, 200 Ticks in 200 ms).
- **Regel: Board immer mit „CPU Frequency: 160 MHz“ kompilieren** (Arduino IDE: Werkzeuge → CPU Frequency; `arduino-cli`: `--fqbn esp32:esp32:esp32:CPUFreq=160`). Betrifft alle FreeRTOS-Tasks im Team (DisplayTask, SnakeTask, …).
- `UNBEKANNT`: Warum 240 MHz nicht greift (Chip-Variante/eFuse oder Board). Ob dasselbe Board beim FreeRTOS-A/B/C-Test verwendet wurde: `UNBEKANNT`.
- USB-Versorgung: Ein ungeeignetes USB-Kabel löste beim Einschalten des WLAN Brownout-Neustarts aus; mit anderem Kabel direkt am Mac behoben (`docs/TESTS.md`, NET-01).

### LED-Anzeigetest (2026-11-10)

- **Bestätigt:** Ein einzelnes 8×32-Panel zeigte den Text „PIXEL“ mit `Software/LedMatrix/LedMatrix.ino`; Dateneingang an GPIO 25. Der Nutzer bestätigte die Anzeige nach erfolgreichem Upload.
- **Bestätigt laut Nutzer (2026-11-10):** Die Laufschrift „PIXELBOARD“ wird mit beiden separat angeschlossenen Panels angezeigt; oberes Panel an GPIO 25, unteres Panel an GPIO 26. Der Test belegt die Ausgabe über beide Kanäle.
- **Bestätigt laut Nutzer (2026-11-10):** Diagnose markiert bei beiden Panels LED 0 oben links und LED 1 darunter. Nach Entfernen der zuvor angenommenen 180°-Drehung läuft „PIXELBOARD“ aufrecht und durchgehend über beide Panels; die logische Anordnung ist 32×16.
- **Noch nicht geprüft:** Systematischer Test der vier Matrixecken. Die genaue Versorgung und die Farbreihenfolge bleiben UNKNOWN.

## Unbekannt

- `UNKNOWN`: ADC-Auflösung und Wertebereich. `Software/Joystick/` gibt Min/Max je Achse aus (JOY-01, noch nicht auf Hardware ausgeführt); `JoystickRichtung.h` nimmt bis dahin 12 Bit (0–4095) an.
- `UNKNOWN`: Konkrete ESP32-Boardvariante.
- `UNKNOWN`: Weitere elektrische Eigenschaften des Joystick-Moduls und seiner Potentiometer.
- `UNKNOWN`: Orientierung und physische Richtung der Achsen. Die aktuelle Aufgabe verlangt keine Achseninvertierung.
- `TODO`: GPIO 13 als Datenpin des DHT22 ist noch nicht bestätigt. `Software/DHT22_Test/` sucht den Pin automatisch (GPIO 13, 4, 5, 15, 16, 17, 18, 19, 21, 22, 23) und meldet ihn seriell; Ergebnis hier eintragen (SENSOR-01, noch nicht auf Hardware ausgeführt).
- `UNKNOWN`: Farbreihenfolge der WS2812 (z. B. GRB) und Stromversorgung der Panels.
