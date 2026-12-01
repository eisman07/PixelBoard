# Tests

## LED-07 DisplayTask (2026-11-24)

Host-Tests auf macOS (Apple clang, `-std=c++11 -Wall -Wextra -Wpedantic`), Builds mit `arduino-cli` (ESP32-Core 3.3.7, `esp32:esp32:esp32:CPUFreq=160`, `--warnings all`, FastLED 3.10.9).

- **Ausgeführt und bestanden:** `test_displaybild` – „Alle DisplayBild-Tests bestanden“ (Bildgröße 32×16 und schwarzer Start; `setPixel` an allen Rändern, Ablehnen außerhalb; `fuellen`/`leeren`; `fuelleRechteck` löscht nur das obere Panel und schneidet am Rand ab; `ausgeben` meldet jeden Pixel genau einmal und landet über `xyZuIndex` am richtigen Index; `TextStift` mit/ohne Hintergrund und Versatz; Laufschrift mit `dy = 8` löscht das obere Panel nicht).
- **Ausgeführt und bestanden:** Alle bisherigen Host-Tests weiter grün (`test_ledmatrix`, `test_ledtext`, `test_ledscroller`, `test_wlanreconnect` 17, `test_wetterparser` 24, `test_snake` 67, `test_joystickrichtung` 39, `test_joystick` 12, `test_dhtmesswert` 12).
- **Ausgeführt und bestanden:** Builds ohne Warnungen im eigenen Code: `Software/DisplayTaskDemo/` (363763 Bytes = 27 % Flash, 28424 Bytes globale Variablen) und `Software/LedMatrix/` (347807 Bytes = 26 %; der Ordner enthält jetzt auch `DisplayTask.cpp`). Einzige Warnung stammt aus FastLED/ESP-IDF (`periph_ctrl.h` veraltet).
- **Ausgeführt und bestanden:** `cmp` aller Kopien in `Software/DisplayTaskDemo/` gegen `Software/LedMatrix/`: identisch.
- **Nicht host-getestet:** Mutex, Notification und `show()` laufen nur auf dem ESP32. Sie sind im folgenden Hardwaretest geprüft.
- **Ausgeführt und bestanden (Hardware, 2026-11-24):** `Software/DisplayTaskDemo/` mit `CPUFreq=160` an `/dev/cu.usbserial-0001` hochgeladen, beide Panels angeschlossen (oben GPIO 25, unten GPIO 26). Laut Nutzer: oben zählt „MM:SS“ jede Sekunde weiter, unten läuft „DISPLAYTASK LED-07“ gleichmäßig, kein Flackern oder Zerreißen. Seriell (9600 Baud) alle 5 s gleichbleibend: +67/+68 `zeichne()` und ebenso viele Frames (jeder Aufruf wird ausgegeben, 12,5/s Laufschrift + 1/s Zähler), `show` 9988–9990 µs (max. 10319 µs, beide Panels zusammen), freier Stack des DisplayTasks konstant 2788 B. Bis ca. 110 s Laufzeit (1485 Frames) keine Neustarts.
- **Bestanden laut Nutzer:** Die Laufschrift (`CRGB(0, 255, 0)`, Einstellung `GRB`) ist grün. Rot/Blau damit noch nicht unterschieden (`docs/HARDWARE.md`).
- **Nicht ausgeführt:** Dauerlauf ≥ 10 min (folgt mit INT-06).

## LED-02 XY-Mapping auf der Matrix (2026-11-24)

- **Ausgeführt und bestanden:** Host-Test `test_ledmatrix` – „Alle Tests bestanden“ (Erwartungswerte unverändert: Ecken 0/255/263/504, Übergang (0,8) = 256, (31,8) = 511).
- **Ausgeführt und bestanden:** Build `Software/LedEckenTest/` mit `arduino-cli` (ESP32-Core 3.3.7, `CPUFreq=160`, `--warnings all`): 361899 Bytes = 27 % Flash, keine Warnung im eigenen Code; `cmp` der Kopien `LedDisplay.h/.cpp`, `LedMatrix.h` gegen `Software/LedMatrix/`: identisch.
- **Ausgeführt und bestanden (Hardware):** Upload an `/dev/cu.usbserial-0001`, beide Panels (oben GPIO 25, unten GPIO 26). Seriell erscheinen die 5 Phasen im 4-s-Takt. Laut Nutzer alle richtig: (1) je ein Pixel exakt in den vier äußeren Ecken, (2) Zeile 7 = unterste Zeile des oberen Panels, (3) Zeile 8 = oberste Zeile des unteren Panels, jeweils 32 Pixel durchgehend, (4) Spalte 15 über beide Panels ohne Lücke oder Versatz, (5) Diagonale (2y, y) von links oben nach rechts unten.

## INT-05 Moduswechsel per Joystick (2026-11-24, Koray)

- **Ausgeführt und bestanden:** `test_moduswechsel` – „Alle 35 Tests bestanden“ (Blättern RIGHT/LEFT im Kreis, alle 4 Modi aus jedem Start in beide Richtungen erreichbar, UP/DOWN/kurz/lang außerhalb des Spiels ohne Wirkung, SNAKE-Startbild: Weiterblättern möglich, kurz = Start, im Spiel alle Richtungen an Snake und kein Moduswechsel, kurz = Pause, lang = Beenden, Game Over gibt den Joystick zurück). Alle anderen Host-Tests und `scripts/tests` auf dem Branch weiter grün.
- **Ausgeführt und bestanden:** `Software/ModusTest/` kompiliert ohne Warnungen im eigenen Code (`CPUFreq=160`, 294891 Bytes = 22 % Flash); `cmp` der 5 Header-Kopien gegen die Originale: identisch.
- **Ausgeführt und bestanden (ESP32, Joystick an GPIO 34/35/14):** Start in CLOCK. RIGHT ×4: CLOCK → WEATHER → SENSOR → SNAKE → CLOCK; LEFT: CLOCK → SNAKE. Nur die Anzeige des aktiven Modus gab Lebenszeichen aus; die CLOCK-Anzeige zählte nach der Rückkehr bei #8 weiter (vorher #7) → pausiert, nicht neu gestartet. Im SNAKE-Startbild kurz → „Spiel gestartet“; im Spiel UP/LEFT/DOWN als Snake-Richtung übernommen, LEFT wechselte **nicht** den Modus; kurz → Pause, kurz → weiter (2×); eine Richtung während der Pause wurde ignoriert; lang → „Spiel beendet“, danach RIGHT → CLOCK. Kurz und lang wurden jedes Mal richtig unterschieden.
- **Nicht ausgeführt:** Game Over durch Wand-/Selbstkollision auf der Hardware (nur Host-Test), Einbau ins Gesamtprogramm (INT-04 fehlt), Anzeige auf der LED-Matrix.
- **Befund Aufbau (vor dem Test):** ESP32 steckte um 180° gedreht im Klemmen-Adapter → jede Klemme an einem anderen Pin, Upload scheiterte mit „Wrong boot mode detected (0xb)“ (GPIO 2 durch den Joystick auf high). Nach dem Drehen normal. Außerdem kurze USB-Abbrüche („Device not configured“); verwendetes Board diesmal MAC `b8:d6:1a:b8:51:08` (nicht das vom 2026-11-17).

## NET-03 Gemeinsamer WlanTask (2026-11-24)

- **Ausgeführt und bestanden:** `Software/WlanTask/` kompiliert ohne Warnungen für das Projekt-Board (`esp32:esp32:esp32:CPUFreq=160`, 899592 Bytes = 68 % Flash) und für ESP32-S3 (`esp32:esp32:esp32s3`, 65 %). `cmp` der Kopie `WlanReconnect.h` gegen `Software/WLAN_Reconnect/`: identisch. Host-Test `test_wlanreconnect`: „Alle 17 Tests bestanden“.
- **Ausgeführt und bestanden (Projekt-ESP32, ohne erreichbares WLAN):** WlanTask versucht es mit 2/4/8/16/30 s Wartezeit; WetterTest überspringt, ZeitTest wartet, SheetsTest bricht nach 5 s ab; Anzeige lückenlos (#1–#215).
- **Ausgeführt, Befund:** Lange keine Verbindung, Trenngrund 201 (Netz nicht gefunden). WLAN-Scan auf dem Board zeigte den Hotspot nicht; Ursache: Hotspot sendete nur auf 5 GHz. Danach Trenngrund-Ausgabe dauerhaft in `WlanTask.h` eingebaut.
- **Ausgeführt und bestanden (ESP32-S3-Testboard statt Projekt-ESP32, da dieses nicht mehr erkannt wurde):** Hotspot auf 2,4 GHz (Kanal 6) → Verbindung beim 1. Versuch. Alle drei Netzwerk-Tasks lösten ihren Server per DNS auf (nach 70 s: Wetter 6, Zeit 5, Sheets 4 erfolgreich, 0 Fehler). Hotspot ca. 30 s aus → Verlust bei ca. 101 s erkannt (Grund 200), Wetter 4× übersprungen, Zeit wartete, Sheets 2× verschoben, Versuche 2–5 mit 2/4/8 s Pause; wieder verbunden bei ca. 146 s, danach arbeiteten alle drei Tasks weiter. Anzeige #9–#230 lückenlos.
- **Ausgeführt und bestanden (Projekt-ESP32, `CPUFreq=160`, 2026-11-24):** Verbindung mit „ClePhone“; ein spontaner Abriss nach ca. 18 s (Grund 200, Beacon-Timeout) wurde ohne Eingriff nach ca. 13 s behoben. Danach 97 s stabil, alle drei Tasks erfolgreich. Hotspot ca. 30 s aus → Verlust bei ca. 202 s erkannt, Wetter übersprang, Zeit wartete, Sheets verschob, Wartezeiten 2/4/8/16 s; wieder verbunden bei ca. 273 s, danach alle drei Tasks weiter erfolgreich (Stand 328 s: Wetter 22 ok/1 Fehler, Zeit 18/0, Sheets 12/0). Anzeige #1–#327 lückenlos, kein Neustart. Der eine DNS-Fehler fiel in den spontanen Abriss.
- **Ausgeführt und bestanden (falsches Passwort, Kopie des Sketches im Scratchpad, echte `secrets.h` unverändert):** Trenngrund 15 wird ausgegeben, WlanTask wartet 2/4/8 s zwischen Versuchen, Wetter-/Zeit-/Sheets-Test und Anzeige laufen weiter. Damit ist auch der offene NET-01-Fall „sichtbares Netz, falsches Passwort“ geprüft. Danach wieder der echte Sketch aufgespielt.

## Host-Tests Gesamtlauf (2026-11-24)

- **Ausgeführt und bestanden (0 Compiler-Warnungen):** `test_wlanreconnect` 17/17, `test_wetterparser` 24/24, `test_ledmatrix`, `test_ledscroller`, `test_ledtext` (jeweils „bestanden“), `test_snake` 67/67, `test_joystickrichtung` 39/39, `test_joystick` 12/12, `test_dhtmesswert` 12/12; `python3 -m unittest discover -s scripts/tests`: 28 Tests OK.
- **Weiter offen (nicht ausführbar ohne Panels/Joystick bzw. Sichtprüfung):** GAME-04/05 Hardwaretest, LED-02, Sichtprüfungen in Google Sheets und Creo.

## Koray (Dev 3): Hardwaretests am ESP32 (2026-11-17, Nachmittag)

ESP32 an `/dev/cu.usbserial-0001`, Sketches mit `CPUFreq=160` hochgeladen, seriell mit 9600 Baud mitgeschnitten (Mac-Zeitstempel).

- **Ausgeführt, fehlgeschlagen → behoben (SENSOR-01):** Erster Lauf ohne angeschlossenen DHT22: kein Pin antwortet (erwartet). Zweiter Lauf: ESP32 bootete nicht (`invalid header: 0xffffffff`, Flash-ID `ff`/`ffff`), Ursache DHT22-GND auf Flash-Pin `SD3` (Foto). Ohne DHT22 sofort wieder normal; nach Umstecken (GND → `GND`, DATA → `P13`) Flash-ID `5e`/`4016`. Details `docs/HARDWARE.md`.
- **Ausgeführt und bestanden (SENSOR-01):** Pinsuche: „GPIO 13: ANTWORT 24.9 °C 39.6 %“, alle anderen 10 Kandidaten ohne Antwort.
- **Ausgeführt und bestanden (SENSOR-02):** 11 Messungen im 2,5-s-Takt, 0 Fehler, 24,9 → 24,8 °C und 39,6 → 38,9 % (langsam, plausibel für einen beheizten Raum im November). Nicht ausgeführt: Vergleich mit einem Referenzthermometer.
- **Ausgeführt und bestanden (JOY-01):** Ruhelage X = 1989, Y = 2049; nach allen vier Endlagen Min/Max X 0..4095, Y 0..4095. Oben → Y 553, unten → Y 3248, links → X 727, rechts → X 3248 (je beim Überschreiten der Schwelle). Kurz gedrückt → genau ein „kurz“ (59,3 s), lang gedrückt → genau ein „lang“ (63,8 s), kein zusätzliches „kurz“.
- **Ausgeführt, fehlgeschlagen → behoben (JOY-02):** UP/DOWN/LEFT/RIGHT richtig erkannt, aber beim Loslassen von RIGHT kurz falsches **LEFT** (X = 838) durch Überschwingen des Hebels. Behoben mit 250-ms-Sperre der Gegenrichtung (`JoystickRichtung.h`, 10 neue Host-Tests, u. a. mit den gemessenen Werten).
- **Ausgeführt und bestanden (JOY-02, nach Fix):** Je 3× kräftig nach rechts/links/oben/unten gedrückt und losschnappen lassen: 12 Ereignisse, genau 3× RIGHT, LEFT, UP, DOWN, jeweils gefolgt von NEUTRAL, keine Gegenrichtung.
- **Ausgeführt und bestanden (CLOUD-02, Empfänger):** `curl` (GET) an die Web-App von eisman: `{"ok":true,"text":"PixelBoard-Empfaenger bereit"}`. `secrets.h` nur lokal in `Software/SensorSheets/` (`git status --ignored`: `!!`).
- **Ausgeführt, fehlgeschlagen → behoben (CLOUD-02, WLAN):** (1) Hotspot „ClePhone“ und (2) „Pixel_9671“ im Scan nicht sichtbar (Status 1), weil die Handys nur auf 5 GHz sendeten; der ESP32 kann nur 2,4 GHz. Am Pixel „Kompatibilität erweitern“ eingeschaltet → sichtbar auf Kanal 11. (3) Danach Status 4/6, Debug-Ausgabe (`DebugLevel=debug`): `Reason: 15 - 4WAY_HANDSHAKE_TIMEOUT` = falsches Passwort (Punkt am Ende fehlte). Nach Korrektur verbunden. Der SensorTask lief während aller WLAN-Fehlversuche ungestört alle 5 s weiter, die WLAN-Wartezeiten 2/4/8/16 s wie bei NET-02.
- **Ausgeführt und bestanden (CLOUD-02, Sendung):** Erste Sendung 14,7 s nach dem Start: „[SHEETS] 24.1 °C, 40.3 % -> OK (HTTP 200, 9238 ms, Versuch 1)“. „OK“ heißt: das Skript hat nach `appendRow` `{"ok":true}` geantwortet. Messungen während der 9 s Sendedauer weiter pünktlich (13,4 s → 18,4 s).
- **Ausgeführt und bestanden (CLOUD-02, Intervall, 11-min-Mitschnitt):** Sendung 1 bei 15,5 s (Ende 22,9 s, 24,2 °C / 39,3 %, OK, 7,5 s), Sendung 2 bei 615,5 s (Ende 625,3 s, 23,9 °C / 39,8 %, OK, 9,8 s) → Abstand genau 10 min (`vTaskDelayUntil`). Dazwischen fiel der Hotspot zweimal weg (Versuche 3–5 ab 51 s, 6–14 ab 283 s, Wartezeiten bis 30 s); WLAN kam jeweils von selbst zurück, die 2. Sendung lief danach ohne Wiederholung durch. 132 Sensor-Messungen, 0 Fehler.
- **Nicht ausgeführt:** Sichtprüfung der Zeilen im Blatt `dht22` (Nutzer); Sendung genau während eines WLAN-Ausfalls (Wiederholung nach 5 s) nicht beobachtet.
- **Nicht ausgeführt (GAME-04/05):** LED-Panels auf Wunsch übersprungen.

## Koray (Dev 3): Joystick, DHT22, Sheets, Snake (2026-11-17)

Host-Tests und Builds (vor den Hardwaretests oben). Host-Tests auf macOS (Apple clang, `-std=c++11 -Wall -Wextra -Wpedantic`), Builds mit `arduino-cli` (ESP32-Core 3.3.5, `esp32:esp32:esp32:CPUFreq=160`, `--warnings all`).

- **Ausgeführt und bestanden:** `test_snake` – „Alle 67 Tests bestanden“ (GAME-01: Start, Bewegung in alle Richtungen, Umkehrsperre, 1500+ Schritte über das ganze 32×16-Feld mit Ringpuffer-Überlauf; GAME-02: Fressen, Wachstum, Futter nie auf der Schlange bei 200 Seeds, letztes freies Feld → „gewonnen“; GAME-03: Wand an allen vier Rändern, Selbstkollision, Kopf ins nachrückende Schwanzfeld erlaubt, `SPIEL_VORBEI` nach Spielende; GAME-04: Joystick-Richtung → Snake, NEUTRAL = geradeaus; `zeichne()` nur über den Writer).
- **Ausgeführt und bestanden:** `test_joystickrichtung` – „Alle 39 Tests bestanden“ (JOY-02: vier Richtungen, Totzone, dominante Achse, Hysterese an der Schwelle und in der Diagonale, gemessene Ruhelage, Invertieren/Achsentausch; seit dem Hardwaretest auch Rückfeder-Sperre mit Messwerten, Sperre nur für die Gegenrichtung, `millis()`-Überlauf).
- **Ausgeführt und bestanden:** `test_joystick` – „Alle 12 Tests bestanden“ (Joystick-Klasse mit simulierten Pins: `INPUT_PULLUP`, X/Y roh und unabhängig, Ruhe ohne Ereignis, kurz genau einmal nach dem Loslassen, lang genau einmal beim Halten und danach kein Kurz-Ereignis, Prellen 30 ms, Grenze 999/1000 ms). Damit sind die bisher „geplanten“ Tastertests unten auf dem Host erledigt.
- **Nicht ausgeführt:** `millis()`-Überlauf der Joystick-Klasse – auf dem Mac ist `unsigned long` 64 Bit, auf dem ESP32 32 Bit; ein Host-Test wäre nicht aussagekräftig.
- **Ausgeführt und bestanden:** `test_dhtmesswert` – „Alle 12 Tests bestanden“ (Grenzen −40…80 °C / 0…100 %, NaN/unendlich, Reihenfolge der Fehler).
- **Ausgeführt und bestanden:** Alle bisherigen Host-Tests auf dem Branch weiter grün (`test_wlanreconnect` 17, `test_wetterparser` 24, `test_ledmatrix`, `test_ledtext`, `test_ledscroller`) und `python3 -m unittest discover -s scripts/tests` OK.
- **Ausgeführt und bestanden:** Builds ohne Warnungen im eigenen Code: `Software/Joystick/` (289607 Bytes = 22 % Flash), `Software/DHT22_Test/` (285151 Bytes = 21 %, DHT sensor library 1.4.7), `Software/SensorSheets/` (1034139 Bytes = 78 %, mit Platzhalter-`secrets.h` aus der Vorlage, danach gelöscht), `Software/SnakeTask/` (371435 Bytes = 28 %, FastLED 3.10.9). Einzige Warnung beim SnakeTask stammt aus FastLED/ESP-IDF (`periph_ctrl.h` veraltet).
- **Ausgeführt und bestanden:** `cmp` aller Header-Kopien in `Software/SnakeTask/` und `Software/SensorSheets/` gegen die Originale: identisch. `Software/Joystick/Joystick.h` entspricht der Klasse in `Software/class.cpp` (einziger Unterschied: ein leerer Kommentar `//` entfernt).
- **Geplant (Hardware, CLOUD-02):** DHT22 abziehen → „Messwert … alt“, keine Sendung.
- **Geplant (Hardware, GAME-04/05):** `Software/SnakeTask/` hochladen; Startbild, Steuerung in alle Richtungen, Futter/Wachstum/Tempo, Game Over an Wand und am eigenen Körper, Pause (kurz), Neustart (lang), Darstellung über den Panelübergang (Zeile 7/8).

## CLOUD-01 Google-Sheets-Anbindung (2026-11-10)

- **Ausgeführt und bestanden:** Web-App (Einrichtung `docs/SHEETS.md`) per `curl` (GET) vom Mac: `{"ok":true,"text":"PixelBoard-Empfaenger bereit"}`.
- **Ausgeführt und bestanden:** `Software/Sheets_Test/` kompiliert ohne Warnungen (`CPUFreq=160`, 1033728 Bytes = 78 % Flash). Testwerte ohne DHT22: laufende Nummer, WLAN-RSSI, Laufzeit.
- **Ausgeführt, fehlgeschlagen → behoben:** Automatischer Redirect des `HTTPClient` (POST → 302 → GET an `script.googleusercontent.com`) lieferte HTTP 400 (Debug-Ausgabe `DebugLevel=debug`). Jetzt eigene GET-Anfrage an die `Location`-Adresse. VERMUTUNG: Die zwei Sendungen mit HTTP 400 (ca. 17:38 und 17:41) wurden trotzdem gespeichert, da das Skript beim 302 bereits gelaufen ist.
- **Ausgeführt, Befund → behoben:** Erste Sendung direkt nach dem WLAN-Verbinden scheiterte in 3 von 3 Läufen („DNS Failed“, WLAN riss kurz ab, HTTP −1). Sketch wiederholt bei Verbindungsfehler einmal nach 5 s → danach „2. Versuch: OK (HTTP 200)“.
- **Ausgeführt und bestanden:** Sendungen Nr. 2–5 (17:44–17:47) und Nr. 1 im letzten Lauf (18:03): jeweils „OK (HTTP 200)“, d. h. das Skript hat nach `appendRow` `{"ok":true}` gemeldet; Dauer je Sendung ca. 5–6 s.
- **Ausstehend:** Sichtprüfung der Zeilen im Tabellenblatt `test` durch den Nutzer.

## TIME-02 TimeTask (2026-11-10)

- **Ausgeführt und bestanden:** `Software/TimeTask/` kompiliert ohne Warnungen (`esp32:esp32:esp32:CPUFreq=160`, 924041 Bytes = 70 % Flash); `cmp` der Kopie `WlanReconnect.h` gegen `Software/WLAN_Reconnect/`: identisch.
- **Ausgeführt und bestanden:** Ohne erreichbaren Hotspot lief die Anzeige lückenlos jede Sekunde mit „--:--:-- (noch keine Zeit)“ (59 bzw. 141 Zeilen, laufende Nummer ohne Lücke), WLAN-Wartezeiten 2/4/8/16/30 s.
- **Ausgeführt und bestanden:** Nach Einschalten des Hotspots: „SNTP gestartet, Abgleich alle 60 min“, 4 s später „NTP-Abgleich Nr. 1“, danach korrekte Zeit „10.11.2026 14:50:09 CET“. In 61 s (Lauf 1) bzw. 16 s (Lauf 2) genau **ein** NTP-Abgleich → kein unnötiges Polling; die Zeit läuft aus der internen Uhr weiter.
- **Ausgeführt, Befund → angepasst:** Anzeige lag gegenüber der Mac-Uhr (Empfangszeit der Zeile) ca. 1 s zurück, weil der TimeTask nur 1×/s schrieb. TimeTask-Takt auf 250 ms erhöht; danach Abweichung weiter unter 1 s (Anzeige liest kurz nach dem Sekundenwechsel, Wert bis 250 ms alt + ca. 90 ms Übertragung bei 9600 Baud). Für eine Anzeige mit Sekunden ausreichend.
- **Nicht ausgeführt:** Zweiter NTP-Abgleich nach 60 min, Verhalten über einen Sommerzeit-Wechsel (Regel nur am Mac geprüft, siehe TIME-01).

## WEATHER-04 WeatherTask (2026-11-10)

- **Ausgeführt und bestanden:** `Software/WeatherTask/` kompiliert ohne Warnungen (`esp32:esp32:esp32:CPUFreq=160`, 1038612 Bytes = 79 % Flash). `cmp` der kopierten Header gegen `Software/WLAN_Reconnect/WlanReconnect.h` und `Software/Weather_Test/WetterParser.h`: identisch.
- **Ausgeführt, fehlgeschlagen → behoben (Lauf 1, 240 MHz):** (a) AnzeigeTask lief nur alle 3 s statt 1 s, laufende Nummer ohne Lücken → Task wirklich zu langsam, Ursache siehe `docs/HARDWARE.md` (CPU real 80 MHz bei Einstellung 240 MHz). (b) Ein Abruf hing ca. 2 min, als der Hotspot wegfiel; Ursache: TLS-Handshake-Timeout im Core 3.3.8 standardmäßig 120 s (`NetworkClientSecure.cpp`). Behoben mit `setHandshakeTimeout(10)`. Auch in Lauf 1 lief die Anzeige während des hängenden Abrufs weiter.
- **Ausgeführt und bestanden (Lauf 2/3, 160 MHz, Mac-Zeitstempel je Zeile):** Anzeige exakt jede Sekunde (202 Zeilen, laufende Nummer lückenlos); periodischer Abruf im 60-s-Takt (Abrufe bei 305 s und 366 s Laufzeit); Hotspot aus → WLAN-Verlust bei ca. 111 s erkannt, Abruf meldet sofort „kein WLAN“ und versucht es alle 20 s, WLAN-Wartezeiten 2/4/8/16/30 s auf Hardware beobachtet; Hotspot an → wieder verbunden, neuer Wert 11,2 °C nach ca. 85 s Ausfall. Alter Wert blieb während des Ausfalls in der Anzeige (mit wachsendem Alter).
- **Nicht ausgeführt:** Ausfall genau während eines laufenden HTTPS-Abrufs mit dem neuen 10-s-Handshake-Timeout (in Lauf 3 war der Verlust vor dem Abruf schon erkannt). Abrufintervall im Test 60 s statt der für den Endstand vorgesehenen 15 min.

## NET-02 WLAN-Reconnect (2026-11-10)

- **Ausgeführt und bestanden:** Host-Test `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../WLAN_Reconnect test_wlanreconnect.cpp -o test_wlanreconnect && ./test_wlanreconnect` → „Alle 17 Tests bestanden“. Abgedeckt: Start ohne Netz, Verlust → sofortiger Versuch, Timeout 10 s, Wartezeiten 2/4/8/16/30/30 s, Rücksetzen nach Erfolg, Rückkehr während Wartezeit, `millis()`-Überlauf.
- **Ausgeführt und bestanden:** `Software/WLAN_Reconnect/` kompiliert ohne Warnungen (889416 Bytes = 67 % Flash), auf ESP32 mit Handy-Hotspot, 4-min-Mitschnitt. Zwei Unterbrechungen (Hotspot aus/an): Verlust bei 18,4 s bzw. 125,5 s erkannt, erster Versuch nach 10 s abgebrochen (Status 1), zweiter Versuch nach 2 s Pause erfolgreich – wieder verbunden nach 15,9 s bzw. 15,6 s (gleiche IP). Herzschlag lief durchgehend alle 2 s mit ca. 460 000–485 000 loop-Durchläufen je Intervall, auch ohne WLAN → kein blockierender Code.
- **Nicht auf Hardware beobachtet:** Wartezeiten > 2 s (Unterbrechungen waren kürzer; nur im Host-Test geprüft). Danach nur Reihenfolge der seriellen Meldungen geändert („Verbindung verloren!“ vor „Versuch …“), neu kompiliert und hochgeladen, nicht erneut mitgeschnitten.

## WEATHER-03 Robustes Parsen (2026-11-10)

- **Ausgeführt und bestanden:** Host-Test `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../Weather_Test test_wetterparser.cpp -o test_wetterparser && ./test_wetterparser` → „Alle 24 Tests bestanden“, ohne Compiler-Warnungen. Abgedeckt: echte Antwort, negative/ganze Zahlen, Leerzeichen, `nullptr`/leer, HTML statt JSON, API-Fehler `{"error":true}`, fehlendes/abgeschnittenes `current`, Temperatur nur in `current_units`/anderem Objekt, `null`/Text/Zahl mit Müll, unplausible Werte (999, −273,15, 1e999). Bei Fehlern bleibt der Ausgabewert unverändert.
- **Ausgeführt und bestanden:** `Software/Weather_Test/` mit `WetterParser.h` kompiliert ohne Warnungen (1038920 Bytes = 79 % Flash), auf ESP32: „Aussentemperatur: 11.8 °C“.
- **Nicht ausgeführt:** Fehlerfälle auf dem ESP32 selbst (nur im Host-Test geprüft).

## WEATHER-01/02 Wetter-API und Standalone-Test (2026-11-10)

- **Ausgeführt und bestanden:** `curl` auf den Open-Meteo-Endpoint (siehe `docs/WEATHER_API.md`) vom Mac: JSON mit `current.temperature_2m` = 12.0 °C; HTTP-Variante liefert ebenfalls Status 200.
- **Ausgeführt und bestanden:** `Software/Weather_Test/Weather_Test.ino` kompiliert ohne Warnungen (`--warnings all`, ESP32-Core 3.3.8, 1037304 Bytes = 79 % Flash), Upload auf ESP32.
- **Ausgeführt und bestanden:** Serieller Monitor: vollständige JSON-Antwort und „Aussentemperatur: 12.0 °C“ (Messzeit 13:45), deckungsgleich mit dem `curl`-Wert.
- **Nicht ausgeführt:** Fehlerfälle (kein WLAN, HTTP-Fehler, Antwort ohne `temperature_2m`) – Fehlerausgaben sind im Code vorhanden, robustes Parsen ist WEATHER-03. Startmeldungen nach dem Upload nicht mitgeschnitten (Monitor erst nach dem Start geöffnet).
- Einschränkungen: TLS ohne Zertifikatsprüfung (`setInsecure()`); Standort Innsbruck ist `VERMUTUNG`.

## TIME-01 NTP-Standalone-Test (2026-11-10)

- **Ausgeführt und bestanden:** `Software/NTP_Test/NTP_Test.ino` kompiliert ohne Warnungen (`--warnings all`, ESP32-Core 3.3.8), Upload auf ESP32.
- **Ausgeführt und bestanden:** Serieller Monitor: „Tuesday, 10.11.2026 13:37:49 CET (Sommerzeit: nein)“ jede Sekunde; Mac-Uhr zur selben Zeit 13:37:51 CET (Differenz = Auslese-Verzögerung). Zeit kommt per NTP (`pool.ntp.org`), keine fest kodierte Zeit.
- **Ausgeführt, fehlgeschlagen → behoben:** Erster Lauf meldete „FEHLER: Keine Zeit vom NTP-Server erhalten“ nach 10 s, Zeit kam kurz danach. Timeout auf 30 s erhöht; Startmeldungen des zweiten Laufs nicht mitgeschnitten, Zeitausgabe korrekt.
- **Ausgeführt und bestanden (Host):** POSIX-Regel `CET-1CEST,M3.5.0,M10.5.0/3` mit macOS `date` an den Umstellzeitpunkten 2026 geprüft (29.03. 01:59:59 CET → 03:00:00 CEST, 25.10. 02:59:59 CEST → 02:00:00 CET, 01.07. CEST). Auf dem ESP32 nur Winterzeit beobachtet.
- Annahme: Zeitzone Österreich (CET/CEST) – nicht in den Anforderungen festgelegt.

## NET-01 WLAN-Standalone-Test (2026-11-10)

- **Ausgeführt und bestanden:** `arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all` (CLI aus Arduino IDE, ESP32-Core 3.3.8) für `Software/WLAN_Test/WLAN_Test.ino` mit Platzhalter-`secrets.h` aus der Vorlage: keine Warnungen, 890628 Bytes (67 %) Flash.
- **Ausgeführt und bestanden:** `git check-ignore Software/WLAN_Test/secrets.h` → ignoriert durch `.gitignore`.
- **Ausgeführt und bestanden:** Upload auf ESP32 über `/dev/cu.usbserial-0001` (Hash verifiziert).
- **Ausgeführt, fehlgeschlagen:** Verbindung mit Hotspot (erste, nicht existierende SSID) – wiederholt „FEHLER nach 15000 ms: Getrennt (Status 6)“; Fehlererkennung funktioniert, Ursache `UNBEKANNT` (VERMUTUNG: Hotspot nicht aktiv/sichtbar oder nicht 2,4 GHz).
- **Ausgeführt, fehlgeschlagen (2026-11-10, Handy-Hotspot):** ESP32 startet in Schleife neu, „E BOD: Brownout detector was triggered“ direkt nach „NET-01 WLAN-Test gestartet“ (beim Einschalten des Funkmoduls). VERMUTUNG: USB-Stromversorgung (Kabel/Port/Hub) zu schwach.
- **Ausgeführt, fehlgeschlagen:** Erneuter Versuch sowie Versuch mit `WiFi.setTxPower(WIFI_POWER_8_5dBm)` – Brownout bleibt (danach wieder entfernt). Beim ersten Lauf (nicht existierende SSID) trat kein Brownout auf; Unterschied `UNBEKANNT`.
- **Ausgeführt, bestanden:** Mit neuem USB-Kabel direkt am Mac kein Brownout mehr (Ursache war Kabel/Versorgung). Netz-Scan liefert 10 Netze (2,4 GHz).
- **Ausgeführt, fehlgeschlagen:** Hotspot nicht in der Scan-Liste → „Getrennt (Status 6)“. VERMUTUNG: Hotspot nicht aktiv oder nicht im 2,4-GHz-Band.
- **Ausgeführt und bestanden (2026-11-10):** Nach Aktivieren des Handy-Hotspots (2,4 GHz) Serieller Monitor: „Status: VERBUNDEN, IP 172.20.10.2, -44 dBm“ alle 5 s, stabil. Fehlerfall (Netz nicht verfügbar) zuvor erkannt und gemeldet („FEHLER … Getrennt (Status 6)“, neuer Versuch).
- **Nachgeholt 2026-11-24 (siehe NET-03, Trenngrund 15):** Fehlerfall mit sichtbarem Netz und falschem Passwort. Ursprünglich nicht ausgeführt. Hinweis: ESP32-Core 3.3.8 meldet nicht gefundene SSID als Status 6 „Getrennt“, nicht als „SSID nicht gefunden“.

## Laufschrift (2026-11-10)

- **Ausgeführt und bestanden:** Host-Test `g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledscroller.cpp -o /tmp/pixelboard_test_ledscroller && /tmp/pixelboard_test_ledscroller` im Verzeichnis `Software/tests`. Prüft Start/Stop, Eintritt am Rand, Pixelintervall, Weiterscrollen und ungültige Eingaben.
- **Ausgeführt und bestanden:** Regressionstests `test_ledtext.cpp` und `test_ledmatrix.cpp` mit denselben Compileroptionen.
- **Ausgeführt und bestanden:** Arduino-IDE-Build für ESP32 Dev Module; die Laufschrift wurde auf den ESP32 geladen.
- **Bestanden laut Nutzer:** „PIXELBOARD“ läuft auf beiden separat angeschlossenen 8×32-Panels (GPIO 25 und GPIO 26).
- **Noch nicht ausgeführt:** Systematischer Test der Matrixecken (LED-02); Panelübergang und physische LED-Orientierung sind im folgenden LED-01-Test bestätigt.

## Physische LED-Matrix (LED-01, 2026-11-10)

- **Ausgeführt:** Hardwarediagnose leuchtete LED 0 rot und LED 1 grün auf jedem Panel.
- **Bestanden laut Nutzer:** Auf beiden Panels liegt LED 0 oben links und LED 1 direkt darunter. Beide Panels sind gleich ausgerichtet; die frühere Annahme einer 180°-Drehung des unteren Panels wurde verworfen.
- **Bestanden laut Nutzer:** Nach Anpassung von `LedMatrix::xyZuIndex()` läuft „PIXELBOARD“ aufrecht über beide Panels; die zusammengesetzte Anordnung ist 32×16.
- **Ausgeführt und bestanden:** Host-Tests `test_ledmatrix.cpp` und `test_ledscroller.cpp` nach der Mappingkorrektur.
- **Noch offen (LED-02):** Einzelne Eckpixel und die XY-Zuordnung am Panelübergang systematisch prüfen.

## LED-Schrift (2026-11-10)

- **Ausgeführt und bestanden:** Host-Test `g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledtext.cpp -o /tmp/pixelboard_test_ledtext && /tmp/pixelboard_test_ledtext` im Verzeichnis `Software/tests`. Prüft das 3×5-Muster für `A`, Kleinbuchstaben-Umwandlung, Ziffern, Textposition, leeren/null Text und Ausgabe über `LedMatrix::xyZuIndex()`.
- **Ausgeführt und bestanden:** Bestehender Host-Test `g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledmatrix.cpp -o /tmp/pixelboard_test_ledmatrix && /tmp/pixelboard_test_ledmatrix`.
- **Ausgeführt und bestanden:** Arduino-IDE-Build mit ESP32 Dev Module und FastLED 3.10.9. Die Arduino-IDE meldete 346391 Byte Flash und 25264 Byte RAM.
- **Ausgeführt und bestanden:** Upload auf `/dev/cu.usbserial-0001`; 346544 Byte geschrieben, Hash verifiziert.
- **Ausgeführt und bestanden:** Nutzer bestätigte, dass „PIXEL“ auf einem einzelnen 8×32-Panel an GPIO 25 angezeigt wird.
- **Bei diesem früheren Texttest nicht ausgeführt:** Test des zweiten Panels und der vollständigen Geometrie; dies wurde später im LED-01-Hardwaretest nachgeholt. Der systematische Eckpixel-/Mappingtest bleibt LED-02.

## LED-Hardwareadapter und Demo (2026-11-10)

- `Software/LedMatrix/LedDisplay.cpp` bindet FastLED an GPIO 25/26 an und stellt `setPixel(x, y, farbe)` über `LedMatrix::xyZuIndex()` bereit. `Software/LedMatrix/LedMatrix.ino` verwendet für den Einzelpanel-Test nur GPIO 25 und zeichnet „PIXEL“ weiss zentriert auf 8×32 Pixel.
- **Fehlgeschlagene Vorversuche:** Mehrere Uploads brachen zunächst mit `Packet content transfer stopped` bzw. `exit status 2` ab. Der erfolgreiche Upload gelang bei 115200 Baud, nachdem BOOT während der IDE-Anzeige „Connecting…“ gedrückt gehalten wurde.

## Baugruppe aus PR #6 (2026-11-03)

- **Ausgeführt und bestanden:** `Hardware/Pixelboard/pixelboard.asm` byteweise identisch mit `origin/pr/6:Hardware/Pixelboard/pixelboard.asm` aus `0351b67` (SHA-256 `c2059feb…`). Diff gegen main: nur diese CAD-Datei geändert. Alle 10 enthaltenen Bauteilnamen als `.prt` in `Hardware/Pixelboard/` getrackt.
- **Ausgeführt und bestanden:** `python3 -m unittest discover -s scripts/tests`, 28 Tests auf macOS; `scripts/check_cad.py --base d32bfa3` auf einem Testcommit des Stands.
- **Ausgeführt und bestanden:** Simulation von `prepare_cad.py` (Hook) auf Clemens' Rechner: Ziel bleibt unverändert, weil Noahs Stand lokal als `pixelboard.asm.7` abgelegt wurde (sonst hätte eine ältere lokale Revision das Ziel überschrieben).
- **Nicht ausgeführt:** Öffnen der Baugruppe in Creo und Prüfung ihrer Bauteilreferenzen.

## Creo-Baugruppen (2026-10-20)

- **Ausgeführt und bestanden:** `python3 -m unittest discover -s scripts/tests -v`, 28 Tests auf macOS. Vier neue Tests prüfen `.asm.9` gegen `.asm.10`, `.ASM`, gezieltes Staging, echten Hook-Commit, Archivschutz sowie Ablehnung nummerierter/Annahme fester Baugruppen in der PR-Prüfung. Der vorhandene Ignore-Test prüft zusätzlich `.asm.N`.
- **Ausgeführt und bestanden:** `pixelboard.asm` byteweise identisch mit der höchsten vorhandenen lokalen Quelle `pixelboard.asm.5`. SHA-256 und Änderungszeiten aller 39 nummerierten CAD-Originale unverändert; keine vorhandene getrackte CAD-Datei verändert. Ein weiterer Vorbereitungslauf schreibt das Baugruppenziel nicht neu.
- **Nicht ausgeführt:** Öffnen der Baugruppe in Creo und Prüfung ihrer Bauteilreferenzen sowie lokale Tests unter Windows/Linux.

Betroffene Anforderungen: CAD-001 bis CAD-008. Regeln: `CAD_WORKFLOW.md`.

## CAD-Integration und Archivschutz (2026-10-20)

- **Ausgeführt und bestanden:** Alle 24 Tests mit `python3 -m unittest discover -s scripts/tests -v` auf macOS. Enthält die ursprünglichen 19 Tests sowie fünf neue Regressionstests.
- **Bestanden:** Unveränderte getrackte Quellen setzen einen ausgewählten festen Stand nicht zurück; neue lokale Versionen mit kleinerer Nummer als ein Archiv bleiben verarbeitbar; bearbeitete und gestagte alte Quellen bleiben zulässig.
- **Bestanden:** Echter Software-Commit mit installiertem Hook lässt einen ausgewählten CAD-Stand trotz vorhandener archivierter Quelle unverändert.
- **Ausgeführt und bestanden:** Zehn importierte feste CAD-Dateien byteweise mit den ausgewählten Dateien aus `noah:0306626` und `koray:fbed383` verglichen; `gitter.prt` byteweise unverändert gegenüber `main:442518f`.
- **Ausgeführt und bestanden:** `python3 scripts/check_cad.py --base origin/main` auf dem Integrationscommit. Anschließend frischer temporärer Clone dieses Commits: `prepare_cad.py --stage` lässt Arbeitsbaum und Index vollständig unverändert.
- **Nicht ausgeführt:** Fachliche Prüfung der Modelle in Creo und Tests der neuen Archivregel unter Windows/Linux. GitHub-PR-Prüfung steht beim Vorbereiten dieses Nachweises noch aus.

Auswahl und Herkunft aller Bauteile: `INTEGRATION_REVIEW.md`. Betroffene Anforderungen: CAD-001 bis CAD-007.

## CAD-Workflow (2026-10-20)

- **Ausgeführt und bestanden:** `python3 -m unittest discover -s scripts/tests -v` mit Python 3.14.4 und Git 2.45.1 auf macOS: 19 Tests in temporären Verzeichnissen/Git-Repositories.
- **Bestanden:** Numerische Auswahl `.10` vor `.9`, getrennte Bauteile und Verzeichnisse, Großschreibung `.PRT`, fehlende Quellen bzw. Verzeichnisse, Inhaltsänderungen gleicher Größe, Erhalt unveränderter Ziel-Zeitstempel.
- **Bestanden:** Verschwundene Quelldatei und simulierter Kopierfehler lassen bestehende Ziele intakt; temporäre Dateien werden aufgeräumt. Symlink-Ziele werden zurückgewiesen.
- **Bestanden:** Ohne `--stage` kein Staging; mit `--stage` ausschließlich vorbereitete CAD-Ziele zusätzlich im Index, auch nach vorheriger Vorbereitung. Unveränderte Indexstände werden nicht neu gestagt.
- **Bestanden:** Echte Commits mit installiertem Hook nehmen CAD-Ziele auf, lassen andere ungestagte Dateien ungestagt und brechen bei Kopier-/Ziel- sowie `git add`-Fehlern ab. Wiederholung nach abgebrochenem Commit erfolgreich.
- **Bestanden:** Git benötigt bei einem anfangs leeren Index besondere Behandlung; CAD-only-Hook-Test mit `--allow-empty`, regulärer Commit mit bereits gestagter Datei separat getestet. Empfohlener CAD-only-Ablauf: zuerst Skript mit `--stage`, siehe `CAD_WORKFLOW.md`.
- **Bestanden:** `.gitignore` erhält getrackte Altdateien. PR-Prüfung erlaubt unveränderte Altbestände und feste `.prt`-Namen, lehnt neue/geänderte nummerierte Dateien ab.
- **Ausgeführt und bestanden:** Vorbereitung im Projekt erzeugte `gitter.prt` aus `.18` sowie `eckteil.prt` aus `.12`; byteweise Zielvergleiche erfolgreich. SHA-256 und Änderungszeit aller 31 vorhandenen Originaldateien unverändert. Zweiter Lauf änderte weder Zielinhalt noch Ziel-Zeitstempel.
- **Ausgeführt:** Lokaler Hook mit `core.hooksPath=.githooks` eingerichtet; keine Projekt-Commits oder Pushes im Rahmen dieser Implementierung.
- **Nicht ausgeführt:** Tests unter Windows/Linux, Ausführung der Action auf GitHub und fachliches Öffnen der CAD-Dateien in Creo. Die Action führt die Tests künftig auf Ubuntu bei Pull Requests aus.

Anforderungen: CAD-001 bis CAD-006 in `REQUIREMENTS.md`. Einrichtung und Grenzen: `CAD_WORKFLOW.md`.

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
