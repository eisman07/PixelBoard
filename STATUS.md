# SPL – Status

Stand: 2026-11-03 (Details in `KANBAN.md` und `docs/`)

## Aktueller Stand

- main: `d32bfa3` (2026-10-20, Merge PR #4 CAD-Baugruppe), `git fetch` 2026-11-03.
- PR #6 (Noah, `2b74a1c`, 2026-11-03, `git fetch refs/pull/*`): fügt neue `pixelboard.asm` im **Repo-Root** hinzu und löscht 8 Dateien, u. a. `Hardware/Pixelboard/eckteil.prt`, `displayplatte.prt`, `baumann_eckteil.prt`, `.github/workflows/check-cad.yml`, `.githooks/pre-commit`, `.gitattributes`, `CLAUDE.md` (`git diff --name-status main...origin/pr/6`). Neue asm referenziert `eckteil.prt` (`strings`). `scripts/check_cad.py --base d32bfa3`: bestanden (prüft nur nummerierte Dateien). Nicht gemergt; Ersatz vorbereitet (siehe Nächste Schritte). PR #5 (`0306626`, nur `*.prt.N`) ist überholt.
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
- Offene Hardwarefragen (LED 0, Panel-Drehung, DHT22-Pin): siehe `docs/HARDWARE.md`.

## Nächste Schritte

0. Branch `noah-asm-integration` (lokal, uncommittet): nur Noahs `pixelboard.asm` nach `Hardware/Pixelboard/` übernommen, Doku angepasst (`docs/TESTS.md`). Offen: committen/pushen/PR nach Auftrag, PR #5 und #6 schließen, Baugruppe in Creo öffnen.

1. Tatsächlichen Stand von NET-01, TIME-01, WEATHER-01/02 und CLOUD-01 klären und in `KANBAN.md` nachtragen.
2. Fehlende Standalone-Tests (WLAN, NTP, Wetter, Sheets) vor der Integration am 13.10.2026 erledigen.
