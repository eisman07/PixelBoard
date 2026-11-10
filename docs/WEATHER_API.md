# Wetter-API (WEATHER-01)

Stand: 2026-11-10. Festgelegt von Clemens (Dev 2).

## Auswahl: Open-Meteo

| Kriterium | Open-Meteo |
|---|---|
| Liefert Außentemperatur | Ja (`temperature_2m`, °C, 2 m über Boden) |
| API-Schlüssel | **Keiner nötig** → nichts Geheimes im Code oder Repo |
| Kosten / Limit | Kostenlos für nicht-kommerzielle Nutzung, laut Anbieter bis 10 000 Aufrufe/Tag |
| Protokoll | HTTPS (HTTP funktioniert auch, Test 2026-11-10: Status 200) |
| Format | JSON, kleine Antwort (~330 Byte bei nur einem Wert) |

Begründung: Kein Schlüssel und keine Registrierung, daher keine Zugangsdaten zu verwalten. Die Antwort ist klein genug für den ESP32.

## Endpoint

```
GET https://api.open-meteo.com/v1/forecast?latitude=47.27&longitude=11.39&current=temperature_2m&timezone=Europe%2FVienna
```

| Parameter | Bedeutung |
|---|---|
| `latitude`, `longitude` | Standort. `VERMUTUNG`: Innsbruck (47.27 N, 11.39 E), Standort des PixelBoards ist nicht festgelegt → `TODO` im Team klären |
| `current=temperature_2m` | Nur die aktuelle Außentemperatur anfordern (weitere Werte kommagetrennt möglich, z. B. `weather_code`) |
| `timezone=Europe/Vienna` | Zeitstempel in lokaler Zeit |

## Erwartetes Datenformat

Beispielantwort (abgerufen 2026-11-10 mit `curl`):

```json
{"latitude":47.26144,"longitude":11.382597,"generationtime_ms":0.018,
 "utc_offset_seconds":3600,"timezone":"Europe/Vienna","timezone_abbreviation":"GMT+1",
 "elevation":590.0,
 "current_units":{"time":"iso8601","interval":"seconds","temperature_2m":"°C"},
 "current":{"time":"2026-11-10T13:30","interval":900,"temperature_2m":12.0}}
```

- Gesuchter Wert: `current.temperature_2m` (Zahl, °C).
- Achtung: Der Schlüssel `temperature_2m` kommt **zweimal** vor – zuerst in `current_units` (Einheit als Text), dann in `current` (Zahl). Beim Auslesen muss im Objekt `current` gesucht werden.
- `current.interval` = 900 s: Der Wert wird nur alle 15 min aktualisiert. Häufigeres Abfragen bringt nichts (relevant für WEATHER-04).
- Fehlerfall laut Anbieter: HTTP 400 mit `{"error":true,"reason":"..."}`.

## Umsetzung

- WEATHER-02 (Standalone-Test): `Software/Weather_Test/Weather_Test.ino`.
- WEATHER-03 (robustes Parsen): `Software/Weather_Test/WetterParser.h`, bewusst ohne ArduinoJson (keine zusätzliche Library nötig, auf dem Mac testbar). Fehlercodes: `LEER`, `API_FEHLER`, `KEIN_CURRENT`, `KEINE_TEMPERATUR`, `KEINE_ZAHL`, `UNPLAUSIBEL`.
- WEATHER-04 (WeatherTask): `Software/WeatherTask/` – periodischer Abruf in eigenem FreeRTOS-Task, Daten per Mutex für andere Tasks (Beschreibung in `docs/ARCHITECTURE.md`).
