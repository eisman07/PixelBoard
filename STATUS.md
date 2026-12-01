# SPL – Status

Stand: 2026-11-24 (Details in `KANBAN.md` und `docs/`)

## Aktueller Stand

- **2026-11-24, LED-07 DisplayTask (Noah, Branch `noah-dev1-displaytask`):** `Software/LedMatrix/DisplayTask.h/.cpp` + `DisplayBild.h`; Module zeichnen nur über `DisplayTask::zeichne()` in ein gemeinsames Bild (Mutex), der DisplayTask wartet per Task-Notification und ist der einzige FastLED-Nutzer. Demo `Software/DisplayTaskDemo/` (Zähler oben, Laufschrift unten). Host-Test `test_displaybild` und alle 9 alten Host-Tests bestanden, beide Sketches bauen. **Hardwaretest bestanden → LED-07 DONE:** Zähler und Laufschrift ohne Flackern (Nutzer), `show()` ca. 10 ms, Stack konstant 2788 B frei. Grün mit `GRB` bestätigt (Rot/Blau offen). Offen: Dauerlauf (INT-06). Details `docs/ARCHITECTURE.md`, `docs/TESTS.md`.
- **2026-11-24, LED-02 DONE (Noah, Branch `noah-dev1-led02-eckpixel`, von `main`):** `Software/LedEckenTest/` zeigt Ecken, Zeile 7/8, Spalte 15 und Diagonale; auf der Matrix laut Nutzer alles richtig, Host-Test `test_ledmatrix` unverändert grün. LED-07 liegt separat auf `noah-dev1-displaytask` (beide noch nicht gepusht).
- **2026-11-24, Koray, INT-05 (Branch `koray-int05-moduswechsel`):** Moduswechsel per Joystick als Zustandsautomat `Software/Modus/ModusWechsel.h` (35 Host-Tests) und FreeRTOS-Test `Software/ModusTest/` auf dem ESP32 bestanden (alle Modi erreichbar, kurz/lang, Anzeige-Tasks per Event-Group pausiert). Bedienung ist ein Vorschlag für INT-01 (`docs/ARCHITECTURE.md`) → im Team bestätigen; Einbau wartet auf INT-04. Ticket bleibt IN PROGRESS. Aufbau-Befund: ESP32 steckte gedreht im Adapter (`docs/HARDWARE.md`).
- **2026-11-24, NET-03 DONE:** gemeinsamer WlanTask `Software/WlanTask/WlanTask.h` (`wlanVerbunden()`, `wlanWarten()`, `wlanStatusLesen()`, Trenngrund-Ausgabe), mit PR #16 in main. Auf dem Projekt-ESP32 bestanden: Hotspot aus/an, spontaner Abriss, falsches Passwort (Grund 15); alle Host-Tests (9 C++ + 28 Python) grün (`docs/TESTS.md`). Lehre: Hotspot „ClePhone“ nach „Kompatibilität erweitern“ neu starten, sonst nur 5 GHz (Grund 201).

- **2026-11-24, Ticketverteilung angeglichen (`KANBAN.md` → Fairness):** Clemens 13 (neu NET-03, NET-04, WEATHER-06, INT-04), Noah 10 (neu TIME-03, WEATHER-05, NET-05), Koray 11 (neu INT-05); gemeinsam INT-06 und DOC-01. Die neuen Tickets kamen mit PR #14 nach main, die Umverteilung auf Branch `clemens-ticketverteilung`. Deadlines noch im Team festlegen; Team-Board „SPL_4b_Erbas“ nachziehen.

- **2026-11-17 abends, CLOUD-02 DONE (Branch `koray-dev3-hardwaretests`, Folge-PR):** `Software/SensorSheets/` sendet DHT22-Werte alle 10 min ins Blatt `dht22` (2 Sendungen „OK“, Abstand 10 min, WLAN-Ausfälle überstanden). WLAN-Lehre: ESP32 nur 2,4 GHz (Pixel: „Kompatibilität erweitern“), Reason 15 = falsches Passwort (`docs/HARDWARE.md`). `secrets.h` nur lokal. GAME-04/05 bleiben offen (Panels auf Wunsch übersprungen).
- **2026-11-17 nachmittags, Hardwaretests (Branch `koray-dev3-hardwaretests`; PR #11 war schon vorher nur mit dem ersten Commit `25175c9` gemergt):** SENSOR-01/02 und JOY-01/02 auf dem ESP32 DONE (DHT22 an GPIO 13, 24,9 °C/39 %; Joystick 0–4095, Achsen bestätigt). JOY-02-Fehler beim Losschnappen (falsche Gegenrichtung) mit 250-ms-Sperre behoben. Beim ersten Anschluss steckte DHT22-GND auf Flash-Pin `SD3` → ESP32 bootete nicht, nach Umstecken ok (`docs/HARDWARE.md`). Offen: CLOUD-02 (`secrets.h` liegt bei eisman), GAME-04/05 (Panels nicht angeschlossen).
- **2026-11-17, Koray (Dev 3), PR #11 in main gemergt (Review-Pflicht vom Nutzer umgangen; danach alle 9 C++-Host-Tests + `scripts/tests` auf dem Gesamtstand bestanden):** Alle 10 Dev-3-Tickets programmiert. GAME-01–03 DONE (Host-Test `test_snake`, 67 Tests). SENSOR-01/02, JOY-01/02, GAME-04/05, CLOUD-02 IN PROGRESS: Code fertig, alle vier Sketches (`Software/Joystick/`, `DHT22_Test/`, `SensorSheets/`, `SnakeTask/`) kompilieren mit `CPUFreq=160`, Hardwaretests offen (kein ESP32 angeschlossen). 4 neue Host-Tests bestanden, alle alten weiter grün (`docs/TESTS.md`). FastLED 3.10.9 lokal per `arduino-cli` installiert.
- 2026-11-17: Branching-Strategie aus der Teamdiskussion vom 2026-11-16 (Wispr-Flow-Diktat) als Vorschlag in `docs/BRANCHING.md` festgehalten, in `AGENTS.md` verlinkt; über PR #12 in main (Review-Pflicht vom Nutzer umgangen). Bewährung offen; Schritte 1/2 = Standalone ohne/mit FreeRTOS (bestätigt 2026-11-17).
- Neu auf `origin/koray`: `ce635dd` (2026-11-10, `esp-borad.prt.5` im Repo-Root, Branch auf altem Stand `83ada20`) – kein PR, nicht in main.
- Vorheriger main-Stand `8d36daf` (2026-11-03, PR #7, Noahs Baugruppe).
- PR #6 mit Kommentar geschlossen (Root-Kopie und 8 Löschungen nicht übernommen); PR #5 war bereits geschlossen (GitHub-PR-Liste, 2026-11-03).
- Clemens (Dev 2): alle 9 Einzeltickets DONE (NET-01/02, TIME-01/02, WEATHER-01–04, CLOUD-01). CLOUD-01-Zuständigkeit noch mit Koray abstimmen (`KANBAN.md` vs. Team-Board). Offen nur Team-Tickets INT-01–03. (`KANBAN.md`, 2026-11-10). Alle Tickets von Noah und Koray laut `KANBAN.md` weiter TODO.
- 2026-11-10: Team-Board „SPL_4b_Erbas“ (Screenshot vom Nutzer): alle sichtbaren Karten in „offen“, „in Bearbeitung“/„Debuggen“ leer. Kürzel EC = Clemens (WLAN-, NTP-, Wetter-Standalone-Test), BN = Noah, EK = Koray.
- NET-01 erledigt (2026-11-10): `Software/WLAN_Test/` auf ESP32 (`/dev/cu.usbserial-0001`) getestet, verbunden mit Handy-Hotspot, IP ausgegeben (`docs/TESTS.md`). Brownout-Neustarts lagen am USB-Kabel. Zugangsdaten nur in lokaler `secrets.h` (ignoriert).
- TIME-01 erledigt (2026-11-10): `Software/NTP_Test/` zeigt korrekte lokale Zeit (CET) auf dem ESP32, Abgleich mit Mac-Uhr (`docs/TESTS.md`).
- WEATHER-01/02 erledigt (2026-11-10): Open-Meteo ohne API-Schlüssel (`docs/WEATHER_API.md`); `Software/Weather_Test/` gibt auf dem ESP32 die Außentemperatur aus (`docs/TESTS.md`).
- **main = `6fbfd04`** (2026-11-10, Merge PR #9 mit Bypass der Review-Pflicht, vom Nutzer selbst ausgelöst). Enthält alle Dev-2-Tickets und Noahs PR #8 (LED-01, LED-03–06; über `f02ec02` in #9 gemergt, Doku-Konflikte durch Übernahme beider Teile gelöst). GitHub: #8 und #9 „merged“, 0 offene PRs. Nach dem Merge alle 5 Host-Tests auf main bestanden.
- Deadlines Phase 1–3 (02.10./06.10./09.10.2026) sind vorbei; Phase 4 (Integration, Gesamtsystemtest) endet am 13.10.2026.

## Erledigt (laut `KANBAN.md` → Done)

| Schritt | Zweck | Nachweis |
|---|---|---|
| Joystick-Klasse (Taster kurz/lang, X/Y roh) | Eingabe | `Software/class.cpp`, `docs/TESTS.md` |
| FreeRTOS-Test A/B/C auf ESP32 | Grundlage Task-Architektur | `Software/FreeRTOS_ABC/` |
| XY→LED-Mapping mit Platzhalter für LED 0 | zentrale Rendering-Grundlage | `Software/LedMatrix/LedMatrix.h` |
| Repository + Kontextdokumentation | Teamarbeit | `AGENTS.md`, `docs/`, `KANBAN.md` |
| NET-01 WLAN-Test | Grundlage aller Netzwerkfunktionen | `Software/WLAN_Test/`, `docs/TESTS.md` |
| TIME-01 NTP-Test | lokale Uhrzeit inkl. Sommerzeit | `Software/NTP_Test/`, `docs/TESTS.md` |
| WEATHER-01/02 Wetter-API + Test | Außentemperatur | `docs/WEATHER_API.md`, `Software/Weather_Test/` |
| WEATHER-03 robuster Parser | Fehler ohne Absturz | `Software/Weather_Test/WetterParser.h`, 24 Host-Tests |
| NET-02 WLAN-Reconnect | Verbindung nach Verlust zurück, nicht blockierend | `Software/WLAN_Reconnect/`, 17 Host-Tests + ESP32 |
| WEATHER-04 WeatherTask | periodisches Wetter als FreeRTOS-Task | `Software/WeatherTask/`, ESP32-Mitschnitte |
| TIME-02 TimeTask | Uhrzeit als FreeRTOS-Task, NTP nur alle 60 min | `Software/TimeTask/`, ESP32-Mitschnitte |
| Branching-Strategie dokumentiert (2026-11-17, PR #12) | Merge-Konflikte beim parallelen Arbeiten vermeiden | `docs/BRANCHING.md` |
| CLOUD-01 Google Sheets | Testwerte ins Sheet, Sende-Funktion für CLOUD-02 | `Software/Sheets_Test/`, `docs/SHEETS.md` |

## Verifizierte Ergebnisse

- 2026-11-10: CLOUD-01: 5 Sendungen vom ESP32 mit „OK (HTTP 200)“ (Skript bestätigt `appendRow`); Sichtprüfung im Sheet durch Nutzer ausstehend (`docs/TESTS.md`).
- 2026-11-10: TimeTask auf ESP32: korrekte Zeit (CET), 1 NTP-Abgleich im Testzeitraum, Anzeige lückenlos (`docs/TESTS.md`).
- 2026-11-10: WeatherTask auf ESP32 (160 MHz): Anzeige lückenlos 1/s, Abruf alle 60 s, Hotspot-Ausfall ohne Blockade überstanden (`docs/TESTS.md`).
- 2026-11-10: Board-Befund: bei Einstellung 240 MHz läuft die CPU real mit 80 MHz, FreeRTOS-Zeiten 3× zu lang → 160 MHz verwenden (`docs/HARDWARE.md`).
- 2026-11-10: Host-Test `test_wlanreconnect` – „Alle 17 Tests bestanden“; ESP32 nach Hotspot aus/an zweimal in ca. 16 s wieder verbunden.
- 2026-11-10: Host-Test `test_wetterparser` – „Alle 24 Tests bestanden“.
- 2026-11-10: Host-Test `test_ledmatrix` – „Alle Tests bestanden“; `python3 -m unittest discover -s scripts/tests` – 28 Tests OK.
- 2026-10-11: Host-Test `Software/tests/test_ledmatrix.cpp` erneut ausgeführt – „Alle Tests bestanden“ (gilt nur für die Platzhalter-Lage von LED 0).
- Weitere Prüfungen siehe `docs/TESTS.md`.

## Relevante Dateien

`KANBAN.md` · `docs/BRANCHING.md` · `docs/HARDWARE.md` · `docs/TESTS.md` · `docs/ARCHITECTURE.md` · `docs/WEATHER_API.md` · `docs/SHEETS.md` · `Software/`

## Offene Probleme

- Uncommittete Änderung an `Software/Mitschrift.docx` (`git status`, 2026-10-11).
- Offene Hardwarefragen (LED 0, Panel-Drehung, DHT22-Pin): siehe `docs/HARDWARE.md`.
- Team informieren: CPU-Takt 160 MHz einstellen (betrifft alle FreeRTOS-Tasks), `docs/HARDWARE.md`.

## Nächste Schritte

- Koray: Zeilen im Blatt `dht22` ansehen; LED-Panels anschließen und `Software/SnakeTask/` testen (GAME-04/05); Ergebnisse in `docs/TESTS.md`/`docs/HARDWARE.md`, Tickets in `KANBAN.md` auf DONE. Danach INT-01–03 im Team (Snake auf DisplayTask LED-07 umstellen).
- Nächste Schritte: Team über CPU-Takt 160 MHz informieren; Zuständigkeit CLOUD-01 mit Koray klären (`KANBAN.md` vs. Team-Board); Sichtprüfung der Testzeilen im Sheet; danach INT-01–03 im Team (Schnittstellen `wetterLesen()`/`uhrzeitLesen()` für DisplayTask). Branches `clemens-dev2-netzwerk`, `noah-asm-integration` können gelöscht werden. Team-Board: NET-02 ggf. nachtragen. Standort fürs Wetter im Team klären (`VERMUTUNG` Innsbruck). Team-Board: Karte „NTP-Uhrzeit“ verschieben. Team-Board-Karte „WLAN-Verbindung“ auf erledigt schieben (manuell).

- Korays `esp-borad.prt.5` (Tippfehler „borad“?) unter `Hardware/Pixelboard/` mit festem Namen übernehmen – Name/Inhalt mit Koray klären (`VERMUTUNG`: ESP32-Board-Modell).

0. Baugruppe in Creo öffnen und Bauteilreferenzen prüfen (nicht ausgeführt). Lokal liegt Noahs Stand als `Hardware/Pixelboard/pixelboard.asm.7` (ignoriert), damit der Hook ihn nicht überschreibt. Branch `noah-asm-integration` kann gelöscht werden.

1. Tatsächlichen Stand von NET-01, TIME-01, WEATHER-01/02 und CLOUD-01 klären und in `KANBAN.md` nachtragen.
2. Fehlende Standalone-Tests (WLAN, NTP, Wetter, Sheets) vor der Integration am 13.10.2026 erledigen.
