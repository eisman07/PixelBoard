# Architektur

## Aktueller Stand

`Software/class.cpp` enthält die Klasse `Joystick` und direkt darunter ein Arduino-Testprogramm mit `setup()` und `loop()`.

Die Klasse kapselt:

- die über den Konstruktor übergebenen Pins für Taster, X und Y,
- den entprellten aktuellen Zustand,
- Zeitpunkte für Zustandsänderung und Druckbeginn,
- eine Markierung, ob der aktuelle Tastendruck bereits gemeldet wurde,
- feste Zeitgrenzen für Entprellung und langen Tastendruck,
- die zuletzt mit `analogRead()` eingelesenen rohen X- und Y-Werte.

Die öffentliche Schnittstelle besteht aus:

- `aktualisiere()` zum periodischen Aktualisieren des Tasters und anschließenden Einlesen beider Achsen,
- `istGedrueckt()` für den aktuellen Zustand,
- `wurdeGedrueckt()` für ein einmaliges Kurz-Ereignis,
- `wurdeLangeGedrueckt()` für ein einmaliges Lang-Ereignis,
- `getX()` und `getY()` für die zuletzt gespeicherten rohen Achsenwerte.

## Testprogramm

Das Testprogramm erzeugt einen `Joystick` für GPIO 14, 34 und 35. Tasterereignisse werden sofort seriell gemeldet. Die aktuellen X- und Y-Werte werden gemeinsam alle 500 ms ausgegeben, um die serielle Ausgabe lesbar zu halten.

## Bestehende technische Einschränkungen

- Der Code hängt direkt von Arduino-Funktionen wie `pinMode`, `digitalRead`, `millis` und `Serial` ab.
- Klasse und Testprogramm sind derzeit nicht in getrennte Dateien aufgeteilt.
- Die aktuelle Entprellung sperrt weitere Zustandswechsel für 50 ms nach einer akzeptierten Änderung; sie prüft nicht, ob ein Rohzustand 50 ms lang ununterbrochen stabil war.
- Ein kurzer Druck wird erst nach dem Loslassen gemeldet.
- Ein langer Druck wird während des Gedrückthaltens gemeldet und nur dann erkannt, wenn die Langdruck-Abfrage rechtzeitig erfolgt.
- Die Achsenwerte werden absichtlich weder kalibriert noch normalisiert oder anderweitig aufbereitet.

## FreeRTOS-Grundprogramm

`Software/FreeRTOS_ABC/FreeRTOS_ABC.ino` nutzt das im ESP32-Arduino-Core integrierte FreeRTOS. Eine gemeinsame Task-Funktion wird dreimal mit `xTaskCreate()` und unterschiedlichen Parametern gestartet (A/2 s, B/3 s, C/5 s). Das Timing erfolgt mit `vTaskDelayUntil()`; der ungenutzte `loop()`-Task löscht sich selbst. Keine gemeinsamen Daten, daher keine Synchronisation.

## LED-Matrix-Mapping

`Software/LedMatrix/LedMatrix.h` ist die einzige Stelle, die die LED-Verkabelung kennt. `LedMatrix::xyZuIndex(x, y)` rechnet logische Koordinaten ((0,0) links oben, 32 × 16) in einen Index eines gemeinsamen Puffers um (0–255 oberes Panel, 256–511 unteres Panel) und berücksichtigt Zickzack und 180°-Drehung. Die Datei ist unabhängig von FastLED; ein späteres `setPixel(x, y, farbe)` schreibt `leds[xyZuIndex(x, y)]`. FastLED ist noch nicht installiert bzw. eingebunden.

## Netzwerk-Standalone-Tests (Dev 2)

Drei eigenständige Sketches, jeweils ohne eigenen FreeRTOS-Task (laut Tickets), mit lokaler, per `.gitignore` ausgeschlossener `secrets.h` (WLAN-SSID/Passwort; Vorlage `secrets.example.h`). Jeder Sketch-Ordner braucht eine eigene `secrets.h`, weil die Arduino-Toolchain nur den Sketch-Ordner kompiliert.

- `Software/WLAN_Test/`: `WiFi.mode(WIFI_STA)`, Netz-Scan, Verbindungsversuch mit 15-s-Timeout, Statustext für `wl_status_t`; im `loop()` alle 5 s Status, bei Trennung einfacher Neuversuch (echtes Reconnect = NET-02).
- `Software/NTP_Test/`: `configTzTime()` mit POSIX-Zeitzone `CET-1CEST,M3.5.0,M10.5.0/3` und zwei NTP-Servern; `getLocalTime()` mit 30-s-Timeout erkennt fehlende Synchronisation; Ausgabe jede Sekunde.
- `Software/Weather_Test/`: HTTPS-GET (`WiFiClientSecure` + `HTTPClient`, ohne Zertifikatsprüfung) an Open-Meteo (`docs/WEATHER_API.md`); Temperatur per Textsuche im Objekt `current` ausgelesen (ohne JSON-Library, robustes Parsen = WEATHER-03); Abfrage beim Start und danach alle 60 s.

Für die spätere Integration (TIME-02, WEATHER-04) werden diese Teile in TimeTask und WeatherTask überführt.
