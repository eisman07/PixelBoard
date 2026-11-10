# SPL – Status

Stand: 2026-11-10 (Details in `KANBAN.md` und `docs/`)

## Aktueller Stand

- 2026-11-10: `git pull --ff-only origin main` → „Bereits aktuell“; main weiterhin `8d36daf`. Neu nur auf `origin/koray`: `ce635dd` (2026-11-10, `esp-borad.prt.5` im Repo-Root, Branch basiert noch auf `83ada20` ohne CAD-Workflow) – kein PR, nicht in main.
- main: `8d36daf` (2026-11-03, Merge PR #7 mit Regel-Umgehung der Review-Pflicht auf Nutzerauftrag). `Hardware/Pixelboard/pixelboard.asm` = Noahs Stand aus `0351b67` (10 Bauteile; `git rev-parse` verglichen). GitHub-Check „CAD checks“ für #7 bestanden.
- PR #6 mit Kommentar geschlossen (Root-Kopie und 8 Löschungen nicht übernommen); PR #5 war bereits geschlossen (GitHub-PR-Liste, 2026-11-03).
- Clemens (Dev 2): NET-01, TIME-01, WEATHER-01/02 DONE; offen NET-02, WEATHER-03/04, CLOUD-01, TIME-02 (`KANBAN.md`, 2026-11-10). Alle Tickets von Noah und Koray laut `KANBAN.md` weiter TODO.
- 2026-11-10: Team-Board „SPL_4b_Erbas“ (Screenshot vom Nutzer): alle sichtbaren Karten in „offen“, „in Bearbeitung“/„Debuggen“ leer. Kürzel EC = Clemens (WLAN-, NTP-, Wetter-Standalone-Test), BN = Noah, EK = Koray.
- NET-01 erledigt (2026-11-10): `Software/WLAN_Test/` auf ESP32 (`/dev/cu.usbserial-0001`) getestet, verbunden mit Handy-Hotspot, IP ausgegeben (`docs/TESTS.md`). Brownout-Neustarts lagen am USB-Kabel. Zugangsdaten nur in lokaler `secrets.h` (ignoriert).
- TIME-01 erledigt (2026-11-10): `Software/NTP_Test/` zeigt korrekte lokale Zeit (CET) auf dem ESP32, Abgleich mit Mac-Uhr (`docs/TESTS.md`).
- WEATHER-01/02 erledigt (2026-11-10): Open-Meteo ohne API-Schlüssel (`docs/WEATHER_API.md`); `Software/Weather_Test/` gibt auf dem ESP32 die Außentemperatur aus (`docs/TESTS.md`).
- Commit `0061adb` (NET-01, TIME-01) auf lokalem Branch `clemens/net01-time01`, nicht gepusht. Wetter-Änderungen noch uncommittet.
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

## Verifizierte Ergebnisse

- 2026-11-10: Host-Test `test_ledmatrix` – „Alle Tests bestanden“; `python3 -m unittest discover -s scripts/tests` – 28 Tests OK.
- 2026-10-11: Host-Test `Software/tests/test_ledmatrix.cpp` erneut ausgeführt – „Alle Tests bestanden“ (gilt nur für die Platzhalter-Lage von LED 0).
- Weitere Prüfungen siehe `docs/TESTS.md`.

## Relevante Dateien

`KANBAN.md` · `docs/HARDWARE.md` · `docs/TESTS.md` · `docs/ARCHITECTURE.md` · `docs/WEATHER_API.md` · `Software/`

## Offene Probleme

- Uncommittete Änderung an `Software/Mitschrift.docx` (`git status`, 2026-10-11).
- Offene Hardwarefragen (LED 0, Panel-Drehung, DHT22-Pin): siehe `docs/HARDWARE.md`.

## Nächste Schritte

- Nächste eigene Tickets: WEATHER-03 (robustes Parsen, ggf. ArduinoJson), NET-02 (Reconnect), CLOUD-01. Standort fürs Wetter im Team klären (`VERMUTUNG` Innsbruck). Team-Board: Karte „NTP-Uhrzeit“ verschieben. Team-Board-Karte „WLAN-Verbindung“ auf erledigt schieben (manuell).

- Korays `esp-borad.prt.5` (Tippfehler „borad“?) unter `Hardware/Pixelboard/` mit festem Namen übernehmen – Name/Inhalt mit Koray klären (`VERMUTUNG`: ESP32-Board-Modell).

0. Baugruppe in Creo öffnen und Bauteilreferenzen prüfen (nicht ausgeführt). Lokal liegt Noahs Stand als `Hardware/Pixelboard/pixelboard.asm.7` (ignoriert), damit der Hook ihn nicht überschreibt. Branch `noah-asm-integration` kann gelöscht werden.

1. Tatsächlichen Stand von NET-01, TIME-01, WEATHER-01/02 und CLOUD-01 klären und in `KANBAN.md` nachtragen.
2. Fehlende Standalone-Tests (WLAN, NTP, Wetter, Sheets) vor der Integration am 13.10.2026 erledigen.
