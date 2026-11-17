# Google-Sheets-Anbindung (CLOUD-01)

Stand: 2026-11-10. Umgesetzt von Clemens (Dev 2). Grundlage für CLOUD-02 (Koray, DHT22-Werte).

## Prinzip

```
ESP32 --HTTPS POST (JSON)--> Apps-Script-Web-App --appendRow--> Google Sheet
```

Google Sheets hat keine einfache Schnittstelle für Mikrocontroller. Deshalb nimmt ein kleines **Google Apps Script** (an das Sheet gebunden, als Web-App bereitgestellt) die Daten an und hängt sie als Zeile an. Vorteile: kein API-Schlüssel und keine Google-Zugangsdaten auf dem ESP32, keine zusätzliche Arduino-Library.

## Einrichtung (einmalig, im eigenen Google-Konto)

1. **Sheet anlegen:** <https://sheets.new> öffnen, Namen vergeben (z. B. „PixelBoard Daten“).
2. **Skript einfügen:** Im Sheet *Erweiterungen → Apps Script*. Den Inhalt von `Code.gs` vollständig durch `Software/Sheets_Test/apps_script.gs` ersetzen, speichern.
3. **Als Web-App bereitstellen:** *Bereitstellen → Neue Bereitstellung* → Zahnrad → *Web-App*.
   - *Ausführen als:* **Ich**
   - *Zugriff:* **Jeder** (der ESP32 kann sich nicht bei Google anmelden)
   - *Bereitstellen* → Zugriff autorisieren. Google warnt „Google hasn’t verified this app“ – als Entwickler steht die eigene E-Mail-Adresse, es ist also das eigene Skript: *Advanced/Erweitert → Go to … (unsafe)*. Dank `@OnlyCurrentDoc` im Skript wird nur Zugriff auf **dieses** Sheet angefragt, nicht auf alle Tabellen im Konto.
4. **Web-App-URL kopieren** (endet auf `/exec`).
5. **Prüfen:** URL im Browser öffnen → `{"ok":true,"text":"PixelBoard-Empfaenger bereit"}`.
6. **Am ESP32:** `Software/Sheets_Test/secrets.example.h` nach `secrets.h` kopieren, WLAN-Daten und `SHEETS_URL` eintragen.

**Die Web-App-URL ist geheim zu halten:** Wer sie kennt, kann ins Sheet schreiben. Sie gehört nur in die lokale `secrets.h` (per `.gitignore` ausgeschlossen), nie ins Repository.

Nach einer Änderung am Skript: *Bereitstellen → Bereitstellungen verwalten → Bearbeiten → Version: Neue Version*. Sonst läuft weiter die alte Version (die URL bleibt gleich).

## Datenformat

Anfrage (POST, `Content-Type: application/json`):

```json
{"typ":"test","werte":[1.00,-45.00,12.00]}
```

| Feld | Regel |
|---|---|
| `typ` | 1–20 Zeichen `a–z`, `0–9`, `_`. Wird der Name des Tabellenblatts (wird bei Bedarf angelegt), z. B. `test`, `dht22` |
| `werte` | Liste aus höchstens 10 Zahlen |

Ergebnis im Tabellenblatt `<typ>`: eine Zeile `Zeitstempel | typ | wert1 | wert2 | …` (Zeitstempel vom Google-Server, Zeitzone des Skript-Projekts).

Antwort: `{"ok":true,"text":"gespeichert"}` bzw. `{"ok":false,"text":"<Grund>"}`. Google antwortet auf den POST zuerst mit HTTP 302; die Zeile ist dann schon gespeichert, die Antwort des Skripts liegt unter der `Location`-Adresse. `SheetsClient.h` holt sie mit einer **eigenen** GET-Anfrage ab – der automatische Redirect des ESP32-`HTTPClient` bekam dort HTTP 400 (Test 2026-11-10).

## Sende-Schnittstelle für den ESP32

`Software/Sheets_Test/SheetsClient.h` (in den eigenen Sketch-Ordner kopieren):

```cpp
#include "SheetsClient.h"
float werte[] = {21.5, 48.0};
int http;
Sheets::Ergebnis e = Sheets::senden(SHEETS_URL, "dht22", werte, 2, http);
if (e != Sheets::OK) Serial.println(Sheets::text(e));
```

- Rückgabe: `OK`, `KEIN_WLAN`, `UNGUELTIG`, `VERBINDUNG`, `HTTP_FEHLER`, `ABGELEHNT`; `http` enthält den letzten HTTP-Status (negativ = Verbindungsfehler).
- Prüft `typ`/`werte` mit denselben Regeln wie das Skript (NaN/inf → `UNGUELTIG`).
- Blockiert den aufrufenden Task für die Dauer der Anfrage (Timeouts je 10 s inkl. TLS-Handshake). In FreeRTOS in einem eigenen Task aufrufen, nicht im DisplayTask.
- Direkt nach dem ersten WLAN-Verbinden schlug die erste Sendung im Test regelmäßig fehl (DNS); der Test-Sketch wiederholt Verbindungsfehler einmal nach 5 s. Für CLOUD-02 ähnlich vorsehen.
- Sendehäufigkeit: Google begrenzt Apps-Script-Aufrufe pro Tag; für Messwerte reicht z. B. alle 5–15 min (Festlegung in CLOUD-02).
- TLS ohne Zertifikatsprüfung (`setInsecure()`), wie beim Wetter.

## Standalone-Test

`Software/Sheets_Test/Sheets_Test.ino` sendet nach dem WLAN-Verbinden sofort und dann jede Minute eine Zeile in das Blatt `test` (laufende Nummer, WLAN-Signalstärke in dBm, Laufzeit in s), insgesamt 5 Zeilen. Kein DHT22 nötig. Ergebnisse: `docs/TESTS.md`.

## CLOUD-02: DHT22-Werte (Koray, 2026-11-17)

`Software/SensorSheets/` sendet mit `Sheets::senden(SHEETS_URL, "dht22", {Temperatur, Luftfeuchtigkeit}, 2, http)` ins Tabellenblatt **`dht22`**: `Zeitstempel | dht22 | °C | %`. Erste Zeile, sobald WLAN und eine gültige Messung da sind, danach alle **10 min** (144 Zeilen pro Tag). Ein Messwert älter als 60 s wird nicht gesendet; bei `VERBINDUNG`/`KEIN_WLAN` gibt es einen zweiten Versuch nach 5 s. Eigene `secrets.h` im Sketch-Ordner (Vorlage `secrets.example.h`), WLAN muss 2,4 GHz sein (`docs/HARDWARE.md`). Testergebnisse: `docs/TESTS.md`.
