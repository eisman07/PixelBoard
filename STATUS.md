# SPL – Status

Stand: 2026-10-11 (Erstanalyse; Details in `KANBAN.md` und `docs/`)

## Aktueller Stand

- Letzter Commit: `83ada20` (2026-09-29, „Add PixelBoard team kanban“). Seitdem keine Commits.
- Laut `KANBAN.md` (Stand 2026-09-29) stehen alle Tickets auf TODO, auch Clemens' Tickets NET-01, TIME-01, NET-02, WEATHER-01–04, CLOUD-01, TIME-02.
- Ob seither Tickets bearbeitet wurden: `UNBEKANNT` (im Ordner kein Code für WLAN/NTP/Wetter/Sheets).
- Deadlines Phase 1–3 (02.10./06.10./09.10.2026) sind vorbei; Phase 4 (Integration, Gesamtsystemtest) endet am 13.10.2026.

## Erledigt (laut `KANBAN.md` → Done)

| Schritt | Zweck | Nachweis |
|---|---|---|
| Joystick-Klasse (Taster kurz/lang, X/Y roh) | Eingabe | `Software/class.cpp`, `docs/TESTS.md` |
| FreeRTOS-Test A/B/C auf ESP32 | Grundlage Task-Architektur | `Software/FreeRTOS_ABC/` |
| XY→LED-Mapping mit Platzhalter für LED 0 | zentrale Rendering-Grundlage | `Software/LedMatrix/LedMatrix.h` |
| Repository + Kontextdokumentation | Teamarbeit | `AGENTS.md`, `docs/`, `KANBAN.md` |

## Verifizierte Ergebnisse

- 2026-10-11: Host-Test `Software/tests/test_ledmatrix.cpp` erneut ausgeführt – „Alle Tests bestanden“ (gilt nur für die Platzhalter-Lage von LED 0).
- Weitere Prüfungen siehe `docs/TESTS.md`.

## Relevante Dateien

`KANBAN.md` · `docs/HARDWARE.md` · `docs/TESTS.md` · `docs/ARCHITECTURE.md` · `Software/`

## Offene Probleme

- Uncommittete Änderung an `Software/Mitschrift.docx` (`git status`, 2026-10-11).
- `CLAUDE.md` und `STATUS.md` sind nicht in Git; ob sie ins Team-Repo gehören, ist offen.
- Offene Hardwarefragen (LED 0, Panel-Drehung, DHT22-Pin): siehe `docs/HARDWARE.md`.

## Nächste Schritte

1. Tatsächlichen Stand von NET-01, TIME-01, WEATHER-01/02 und CLOUD-01 klären und in `KANBAN.md` nachtragen.
2. Fehlende Standalone-Tests (WLAN, NTP, Wetter, Sheets) vor der Integration am 13.10.2026 erledigen.
