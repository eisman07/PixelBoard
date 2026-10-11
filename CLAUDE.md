# SPL – PixelBoard (Teamprojekt)

**Pflicht:** Zu Beginn `STATUS.md` lesen. `STATUS.md` nach jeder größeren abgeschlossenen Aufgabe und am Sitzungsende aktualisieren (Regeln: `../CLAUDE.md`).

Projektregeln und Struktur stehen in `AGENTS.md` (gemeinsam mit anderen Agenten genutzt, hier nicht duplizieren):

@AGENTS.md

## Ergänzungen

- Git-Repository `eisman07/PixelBoard` (Branch `main`). Commit/Push nur auf ausdrücklichen Auftrag.
- Quelle der Wahrheit: Aufgaben → `KANBAN.md`, Hardware → `docs/HARDWARE.md`, Tests → `docs/TESTS.md`. `STATUS.md` fasst nur den eigenen Stand zusammen und verweist dorthin.
- Clemens ist laut `KANBAN.md` Dev 2: Network / Time / Weather (+ CLOUD-01 Google Sheets).
- WLAN-Zugangsdaten und API-Schlüssel nie ins Repository (laut `KANBAN.md`, NET-01/WEATHER-01).
- Host-Test LED-Mapping: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../LedMatrix test_ledmatrix.cpp -o test_ledmatrix && ./test_ledmatrix`
