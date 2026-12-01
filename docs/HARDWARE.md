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
| GPIO 13 | DHT22 Daten (seit 2026-11-17 bestätigt) | Ja |

Der Taster des aktuell zu implementierenden Joysticks wird als `INPUT_PULLUP` konfiguriert und mit negativer Logik ausgewertet. Die Pins für Panels und externen Joystick sind bestätigte Projekt-Hardware, werden in der aktuellen Aufgabe aber nicht implementiert.

### LED-Panels

- 2 × WS2812-Panels mit je 8 × 32 LEDs (Quelle: `Software/Mitschrift.docx`).
- LEDs innerhalb eines Panels vertikal im Zickzack-Muster verschaltet.
- **Hardwaretest 2026-11-10:** Beide Panels sind gleich ausgerichtet; bei beiden sitzt LED 0 oben links und LED 1 direkt darunter. Eine frühere Dokumentationsangabe, das untere Panel sei um 180° gedreht, war falsch.
- Jedes Panel hat einen eigenen Datenpin: oberes Panel GPIO 25, unteres Panel GPIO 26.
- DHT22 zur Messung von Temperatur und Luftfeuchtigkeit ist Teil der Projekt-Hardware.

### DHT22 (SENSOR-01/02, 2026-11-17, Koray)

- **Bestätigt:** Datenpin **GPIO 13**. Die Pinsuche in `Software/DHT22_Test/` bekam nur an GPIO 13 eine Antwort (übrige Kandidaten 4, 5, 15–19, 21–23 ohne Antwort).
- Bauform: einzelner DHT22 mit 4 Beinchen (Gitter nach vorn, von links): 1 VCC → **3V3**, 2 DATA → **GPIO 13**, 3 frei, 4 GND → **GND**. Ein externer 10-kΩ-Pull-up war nicht nötig; der interne Pull-up (`INPUT_PULLUP` der Adafruit-Library) reichte bei ca. 20 cm Kabel (0 Fehler in 11 Messungen).
- **Achtung Verdrahtung (Fehler beim ersten Anschluss):** Auf dem Schraubklemmen-Adapter liegen direkt unter `GND` und `P13` die Flash-Pins `SD2`, `SD3` (und `CMD`). Steckte das DHT22-GND-Kabel auf `SD3`, startete der ESP32 nicht mehr (`invalid header: 0xffffffff` in Endlosschleife, `esptool flash-id`: Hersteller `ff`, Gerät `ffff`). Nach Umstecken auf `GND` normal (Flash `5e`/`4016`, 4 MB). Kein Schaden. `SD0`–`SD3`, `CMD`, `CLK` nie belegen.

### Joystick (JOY-01/02, 2026-11-17, Koray)

- Anschluss (5-Pin-Modul): `GND` → GND, `+5V` → **3V3** (nicht 5 V, sonst bis 5 V an GPIO 34/35), `VRx` → GPIO 34, `VRy` → GPIO 35, `SW` → GPIO 14. 3V3 teilt sich die Klemme mit dem DHT22.
- **Bestätigt:** ADC 12 Bit, beide Achsen nutzen **0–4095** (Min/Max in allen vier Endlagen gemessen). Ruhelage X ≈ 1988–1989, Y ≈ 2048–2049, Rauschen in Ruhe ca. ±40.
- **Bestätigt:** Hebel nach oben → Y klein, unten → Y groß, links → X klein, rechts → X groß (Blick wie auf die Matrix). Keine Invertierung nötig.
- **Befund:** Beim Loslassen federt der Hebel über die Mitte hinaus (nach RIGHT kurz X = 838, < 100 ms). Ohne Gegenmaßnahme wird das als Gegenrichtung erkannt; `JoystickRichtung.h` sperrt deshalb die Gegenrichtung 250 ms nach dem Verlassen einer Richtung.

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
- **Teilweise bestätigt laut Nutzer (2026-11-24, LED-07):** Mit der Einstellung `GRB` (`PIXELBOARD_LED_COLOR_ORDER`) erscheint `CRGB(0, 255, 0)` grün (Laufschrift in `Software/DisplayTaskDemo/`). Damit liegt Grün an der richtigen Stelle; ob Rot und Blau vertauscht sind (GRB vs. GBR), ist noch nicht geprüft (z. B. mit rotem Futter in `Software/SnakeTask/`).
- **Bestätigt laut Nutzer (2026-11-10):** Diagnose markiert bei beiden Panels LED 0 oben links und LED 1 darunter. Nach Entfernen der zuvor angenommenen 180°-Drehung läuft „PIXELBOARD“ aufrecht und durchgehend über beide Panels; die logische Anordnung ist 32×16.
- **Bestätigt laut Nutzer (2026-11-24, LED-02):** Mit `Software/LedEckenTest/` liegen (0,0), (31,0), (0,15) und (31,15) exakt in den vier äußeren Ecken; Zeile 7 ist die unterste Zeile des oberen, Zeile 8 die oberste Zeile des unteren Panels; Spalte 15 und die Diagonale (2y, y) laufen ohne Lücke oder Versatz über den Übergang. Das Mapping in `LedMatrix.h` stimmt damit für die ganze 32×16-Matrix.
- **Noch nicht geprüft:** Die genaue Versorgung bleibt UNKNOWN; von der Farbreihenfolge ist nur Grün bestätigt (2026-11-24).

### ESP32 im Klemmen-Adapter (2026-11-24, Koray)

- Das ESP32-Board muss so im Adapter stecken, dass der Aufdruck **3V3** auf dem ESP32 neben der Adapter-Klemme **3V3** liegt (und CLK neben CLK). Um 180° gedreht hängt jede Klemme an einem anderen Pin: Am 2026-11-24 landete der Joystick dadurch u. a. auf GPIO 2, der Upload scheiterte mit „Wrong boot mode detected (0xb)“, die Achsen zeigten Unsinn.
- Erkennungsmerkmal: Startmeldung bei 115200 Baud `boot:0x13` = normal; `0xb`/`0x1b` = GPIO 2 beim Start high.

### WLAN für den ESP32 (2026-11-17, Koray)

- Der ESP32 empfängt nur **2,4 GHz**. Handy-Hotspots senden oft nur auf 5 GHz und sind dann im Scan unsichtbar (Status 1 „SSID nicht gefunden“). Google Pixel: Hotspot-Einstellung „Kompatibilität erweitern“ einschalten; iPhone: „Kompatibilität maximieren“. Nach dem Umschalten den Hotspot aus- und wieder einschalten; am 2026-11-24 blieb er sonst auf 5 GHz. Trenngrund im WlanTask (NET-03): 201 = Netz nicht gefunden. Der WLAN-Name unterscheidet Groß-/Kleinschreibung.
- `Reason: 15 - 4WAY_HANDSHAKE_TIMEOUT` in der Debug-Ausgabe (`DebugLevel=debug`) bedeutet bei WPA2 ein falsches Passwort.

## Unbekannt

- `UNKNOWN`: Konkrete ESP32-Boardvariante (Modul laut Aufdruck ESP-WROOM-32 auf Schraubklemmen-Adapter, Foto 2026-11-17).
- `UNKNOWN`: Weitere elektrische Eigenschaften des Joystick-Moduls und seiner Potentiometer.
- `UNKNOWN`: Stromversorgung der Panels. Farbreihenfolge der WS2812: Grün mit `GRB` bestätigt, Rot/Blau noch offen (siehe LED-Panels).
