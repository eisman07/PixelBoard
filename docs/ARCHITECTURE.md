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

`Software/LedMatrix/LedMatrix.h` ist die einzige Stelle, die die LED-Verkabelung kennt. `LedMatrix::xyZuIndex(x, y)` rechnet logische Koordinaten ((0,0) links oben, 32 × 16) in einen Index eines gemeinsamen Puffers um (0–255 oberes Panel, 256–511 unteres Panel) und berücksichtigt das vertikale Zickzack. Hardwaretest am 10.11.2026 bestätigte für beide gleich ausgerichteten Panels LED 0 oben links und LED 1 darunter; für das untere Panel wird daher keine 180°-Drehung angewendet. `Software/LedMatrix/LedDisplay.cpp` bindet FastLED an die bestätigten Datenpins GPIO 25 und GPIO 26 an; `LedDisplay::setPixel(x, y, farbe)` nutzt ausschließlich `xyZuIndex()` und ignoriert ungültige Koordinaten. Die WS2812-Farbreihenfolge ist noch UNKNOWN; sie kann über `PIXELBOARD_LED_COLOR_ORDER` überschrieben werden. Der Demo-Text ist weiss und damit von der Kanalreihenfolge unabhängig.

## LED-Schrift

`Software/LedMatrix/LedText.h` enthält eine eigene 3×5-Bitmap-Schrift für A–Z, 0–9 und die Zeichen Leerzeichen, Bindestrich, Unterstrich, Punkt, Doppelpunkt, Ausrufezeichen und Fragezeichen. Kleinbuchstaben werden als Großbuchstaben dargestellt; unbekannte Zeichen erscheinen als Fragezeichen. Ein Zeichen belegt drei Spalten und fünf Zeilen; zwischen Zeichen liegt eine leere Spalte.

`LedText::zeichneZeichen(x, y, zeichen, pixelWriter)` und `LedText::zeichneText(x, y, text, pixelWriter)` schreiben jeden logischen Pixel über den bereitgestellten Writer mit den Argumenten `(x, y, an)`. Der Aufrufer verbindet diesen Writer mit der zentralen Rendering-Schnittstelle bzw. `LedMatrix::xyZuIndex()`; `LedText` berechnet selbst keine physischen LED-Indizes und benötigt keine FastLED-Abhängigkeit. `zeichneText` gibt die X-Koordinate direkt hinter dem letzten Zeichen zurück (bei leerem/null Text die Start-X-Koordinate).

`Software/LedMatrix/LedScroller.h` kapselt eine nicht-blockierende horizontale Laufschrift in `LedScroller::Laufschrift`. `starte(text, displayHoehe, y, schrittIntervallMs)` setzt einen dauerhaft gültigen Text, die sichtbare Panelhöhe und das Intervall pro horizontalem Pixel; `aktualisiere(millis(), pixelWriter)` zeichnet nur dann einen neuen Frame, wenn das Intervall abgelaufen ist. Der Writer löscht zuerst den sichtbaren Bereich und zeichnet danach den Text, sodass er über die Ränder ein- und ausläuft. Der Aufrufer muss bei `true` den LED-Puffer ausgeben. Die Klasse kennt weder FastLED noch physische LED-Indizes. Der Sketch nutzt den 32×16-Modus mit beiden separat angesteuerten Panels; der Nutzer bestätigte die Laufschrift auf beiden Panels.

Entscheidung: eigene Bitmap-Schrift statt externer LED-Textbibliothek. Das hält den Renderer klein und host-testbar. Die Schrift zeichnet monochrom über boolesche Pixelzustände; der Aufrufer bestimmt die Farbe über `LedDisplay::setPixel()`.

`Software/LedMatrix/LedMatrix.ino` ist ein Arduino-Sketch und zeigt „PIXELBOARD“ als Laufschrift auf der 32×16-Matrix. `LedDisplay::begin()` initialisiert dafür GPIO 25 und GPIO 26 als getrennte Datenleitungen für die beiden Panels. Die Laufschrift wurde am 10.11.2026 für ESP32 Dev Module und FastLED gebaut und laut Nutzer auf beiden Panels erfolgreich angezeigt. LED 0 und die Ausrichtung beider Panels wurden an der Hardware verifiziert; der systematische Eckpixeltest (LED-02, `Software/LedEckenTest/`) wurde am 24.11.2026 bestanden.

## DisplayTask (LED-07)

`Software/LedMatrix/DisplayTask.h/.cpp` macht die Anzeige zu einem FreeRTOS-Task. Er ist der einzige Task, der `LedDisplay`/FastLED verwendet; alle anderen Module zeichnen über

```cpp
DisplayTask::zeichne([](DisplayBild::Bild &bild) {
  bild.fuelleRechteck(0, 0, 32, 8, DisplayBild::SCHWARZ);   // nur den eigenen Bereich löschen
  LedText::zeichneText(1, 1, "12:34", DisplayBild::TextStift(bild, DisplayBild::WEISS));
});
```

- `DisplayBild.h` (ohne Arduino, host-getestet): `Bild` mit 32×16 `Farbe`-Werten (r, g, b; ca. 1,5 KB), `setPixel`/`pixel` mit Abschneiden außerhalb, `fuellen`, `leeren`, `fuelleRechteck` und `ausgeben(writer)`. `TextStift` verbindet `LedText`/`LedScroller` mit dem Bild, optional mit Versatz (z. B. `dy = 8` fürs untere Panel) und Hintergrundfarbe. Die physische Verkabelung kennt weiterhin nur `LedMatrix.h`.
- Übergabe: **ein gemeinsames Bild unter Mutex + Task-Notification.** `zeichne()` nimmt den Mutex, ruft den Zeichner auf, gibt den Mutex frei und weckt den DisplayTask mit `xTaskNotifyGive()`. Der DisplayTask blockiert in `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)` (kein Busy-Loop), kopiert das Bild unter Mutex in eine eigene Kopie, gibt den Mutex frei und gibt die Kopie außerhalb des Mutex über `LedDisplay::setPixel()` und `show()` aus. Danach wartet er 20 ms; Meldungen in dieser Zeit ergeben einen gemeinsamen Frame (max. 50 Frames/s).
- Entscheidung Mutex statt Queue: Module ändern oft nur einen Teil der Anzeige (z. B. WLAN-Status-Pixel über der Uhr, NET-05). Mit einem gemeinsamen Bild geht das direkt; eine Queue müsste ganze Frames (je 1,5 KB) oder eigene Zeichenbefehle transportieren. Der Mutex verhindert, dass ein halb gezeichnetes Bild ausgegeben wird; `show()` läuft ohne Mutex, damit Module währenddessen weiterzeichnen können.
- Regeln: Zeichner kurz halten, darin nicht blockieren und `zeichne()` nicht verschachteln (Mutex nicht rekursiv). Vor `DisplayTask::starte()` liefert `zeichne()` `false` und zeichnet nichts. `DisplayTask::statistik()` liefert Frames, `zeichne()`-Aufrufe, `show()`-Dauer und freien Stack.

| Task | Priorität | Stack | Aufgabe |
|---|---|---|---|
| `DisplayTask` | 3 (Standard) | 4096 | wartet auf Notification, kopiert Bild unter Mutex, `LedDisplay::show()`, danach 20 ms Pause |

`Software/DisplayTaskDemo/DisplayTaskDemo.ino` (Standalone mit FreeRTOS): ZaehlerTask (1 s, Laufzeit „MM:SS“ weiß oben), LauftextTask (80 ms, grüne Laufschrift unten), StatistikTask (5 s, seriell). Beide Zeichner arbeiten unabhängig im selben Bild. Header-Kopien im Sketch-Ordner (Gleichheit per `cmp`). Für INT-02: `SnakeTask`, die Uhr (TIME-03), das Wetter (WEATHER-05) und den WLAN-Status (NET-05) auf `DisplayTask::zeichne()` umstellen.

## Netzwerk-Standalone-Tests (Dev 2)

Drei eigenständige Sketches, jeweils ohne eigenen FreeRTOS-Task (laut Tickets), mit lokaler, per `.gitignore` ausgeschlossener `secrets.h` (WLAN-SSID/Passwort; Vorlage `secrets.example.h`). Jeder Sketch-Ordner braucht eine eigene `secrets.h`, weil die Arduino-Toolchain nur den Sketch-Ordner kompiliert.

- `Software/WLAN_Test/`: `WiFi.mode(WIFI_STA)`, Netz-Scan, Verbindungsversuch mit 15-s-Timeout, Statustext für `wl_status_t`; im `loop()` alle 5 s Status, bei Trennung einfacher Neuversuch (echtes Reconnect = NET-02).
- `Software/WLAN_Reconnect/` (NET-02): Zustandsautomat `WlanReconnect.h` ohne Arduino-Abhängigkeit (GETRENNT → VERBINDET → VERBUNDEN; bei Fehlschlag WARTET). `aktualisiere(verbunden, millis())` kehrt sofort zurück und liefert nur eine Aktion (`VERBINDEN`/`ABBRECHEN`), die der Sketch mit `WiFi.begin()`/`WiFi.disconnect()` ausführt. Versuch-Timeout 10 s, Wartezeit 2 s verdoppelt bis max. 30 s, nach Erfolg zurückgesetzt. Eingebautes `setAutoReconnect` ist aus, damit nur diese Logik verbindet. Vorlage für TimeTask/WeatherTask.
- `Software/NTP_Test/`: `configTzTime()` mit POSIX-Zeitzone `CET-1CEST,M3.5.0,M10.5.0/3` und zwei NTP-Servern; `getLocalTime()` mit 30-s-Timeout erkennt fehlende Synchronisation; Ausgabe jede Sekunde.
- `Software/Weather_Test/`: HTTPS-GET (`WiFiClientSecure` + `HTTPClient`, ohne Zertifikatsprüfung) an Open-Meteo (`docs/WEATHER_API.md`); Temperatur über `WetterParser.h` ausgelesen (WEATHER-03: ohne Arduino-Abhängigkeit und ohne JSON-Library; sucht `temperature_2m` nur innerhalb des Objekts `current`, prüft Zahl mit `strtof` und Plausibilität −60…60 °C, liefert bei jedem Fehler einen `Ergebnis`-Code statt eines Werts); Abfrage beim Start und danach alle 60 s.

Für die spätere Integration (TIME-02, WEATHER-04) werden diese Teile in TimeTask und WeatherTask überführt.

## WeatherTask (WEATHER-04)

`Software/WeatherTask/WeatherTask.ino` – erster Sketch mit mehreren FreeRTOS-Tasks im Netzwerkbereich:

| Task | Priorität | Stack | Aufgabe |
|---|---|---|---|
| `WlanTask` | 1 | 4096 | ruft alle 100 ms `WlanReconnect::aktualisiere()` auf; einziger Task, der `WiFi.begin()`/`disconnect()` aufruft |
| `WeatherTask` | 1 | 8192 (TLS) | HTTPS-Abruf, Auswertung mit `WetterParser`; danach `vTaskDelay` (Test: 60 s, Endstand: 15 min; nach Fehler 20 s) |
| `AnzeigeTask` | 2 | 4096 | Platzhalter für DisplayTask: liest jede Sekunde die Wetterdaten (`vTaskDelayUntil`) |

- Gemeinsame Daten: `struct WetterDaten` (gültig, Temperatur, Zeitpunkt, Erfolge/Fehler, letzter Fehlergrund), geschützt durch einen FreeRTOS-Mutex. Leser bekommen eine Kopie (`wetterLesen()`), der Mutex wird nur kurz gehalten. Bei Fehlern bleibt der letzte gültige Wert erhalten, das Alter ist aus `zeitpunktMs` ablesbar.
- Ein Abruf blockiert nur den WeatherTask, höchstens ca. 10 s (HTTP-Connect-, Lese- und TLS-Handshake-Timeout je 10 s; Handshake-Standard des Cores wären 120 s).
- `WlanReconnect.h` und `WetterParser.h` liegen als Kopie im Sketch-Ordner (Arduino kompiliert nur den Sketch-Ordner). Gleichheit mit den Originalen per `cmp` prüfen.
- Für INT-02: Intervall auf 15 min setzen, AnzeigeTask durch Noahs DisplayTask ersetzen, `wetterLesen()` als Schnittstelle verwenden.

## Gemeinsamer WlanTask (NET-03)

`Software/WlanTask/WlanTask.h` ersetzt im Gesamtprogramm die drei gleichen WlanTasks aus WeatherTask, TimeTask und SensorSheets. Nur dieser Task ruft `WiFi.begin()`/`disconnect()` auf (Logik weiter `WlanReconnect.h`, NET-02, Task-Takt 100 ms, Priorität 1, Stack 4096).

| Funktion | Verhalten |
|---|---|
| `wlanTaskStarten(ssid, passwort)` | einmal in `setup()`, vor allen Netzwerk-Tasks |
| `wlanVerbunden()` | kehrt sofort zurück (Bit in einer FreeRTOS-Event-Group) |
| `wlanWarten(timeoutMs)` | blockiert nur den Aufrufer, bis WLAN da ist oder der Timeout abläuft (`portMAX_DELAY` = unbegrenzt) |
| `wlanStatusLesen(WlanStatus&)` | Kopie mit Zustand, Versuchen, Verbindungen und Zeitpunkt des letzten Wechsels (Mutex nur kurz gehalten), z. B. für NET-05 |

- Trennungen werden mit dem Grund ausgegeben (`[WLAN] getrennt, Grund N`; 201 = Netz nicht gefunden, z. B. nur 5 GHz; 15 = falsches Passwort).
- Netzwerk-Tasks prüfen vor jedem Abruf `wlanVerbunden()` oder warten mit `wlanWarten()`, statt selbst `WiFi.status()` abzufragen.
- `Software/WlanTask/WlanTask.ino` ist der Test mit drei Stellvertreter-Tasks (Wetter, Zeit, Sheets) und einem AnzeigeTask.
- Für INT-04/INT-02: in WeatherTask, TimeTask und SheetsTask den eigenen `wlanTask` entfernen und auf diese Schnittstelle umstellen; die Header-Ablage regelt NET-04.

## TimeTask (TIME-02)

`Software/TimeTask/TimeTask.ino`, aufgebaut wie der WeatherTask (WlanTask, TimeTask, AnzeigeTask; gleiche Prioritäten).

- Der TimeTask wartet, bis das WLAN einmal verbunden ist, startet dann einmalig SNTP mit `configTzTime()` (CET/CEST wie TIME-01) und setzt das Abgleichintervall mit `sntp_set_sync_interval()` auf 60 min (Core-Standard `CONFIG_LWIP_SNTP_UPDATE_DELAY` = 3 h). SNTP gleicht im Hintergrund ab; jeder Abgleich wird über `sntp_set_time_sync_notification_cb()` gezählt.
- Danach liest er alle 250 ms nur die interne Uhr (`getLocalTime(&t, 0)`, kein Netzwerk, wartet nie) und schreibt `struct UhrzeitDaten` (gültig, `struct tm` inkl. Sommerzeit-Flag, Anzahl Abgleiche, Zeitpunkt des letzten Abgleichs) unter Mutex.
- Schnittstelle für Noahs DisplayTask: `uhrzeitLesen(UhrzeitDaten&)` liefert eine Kopie. Fällt das WLAN aus, läuft die Uhr intern weiter; der nächste Abgleich erfolgt automatisch.

## Google-Sheets-Anbindung (CLOUD-01)

Details und Einrichtung: `docs/SHEETS.md`. ESP32 → HTTPS-POST (JSON `{"typ":…,"werte":[…]}`) → Google-Apps-Script-Web-App (`Software/Sheets_Test/apps_script.gs`, an das Sheet gebunden, `@OnlyCurrentDoc`) → `appendRow` im Tabellenblatt `<typ>`. `SheetsClient.h` (`Sheets::senden()`) prüft Eingaben, baut das JSON, sendet den POST ohne automatischen Redirect und holt die Skript-Antwort per eigener GET-Anfrage von der `Location`-Adresse. Web-App-URL nur in lokaler `secrets.h`. Blockiert den Aufrufer ca. 5–6 s → in FreeRTOS in eigenem Task verwenden (CLOUD-02).

## Joystick-Richtungen (JOY-01/02)

`Software/Joystick/Joystick.h` ist die unveränderte Klasse aus `Software/class.cpp` als einbindbarer Header (Rohwerte, REQ-010). `Software/Joystick/JoystickRichtung.h` leitet daraus ohne Arduino-Abhängigkeit `UP`/`DOWN`/`LEFT`/`RIGHT`/`NEUTRAL` ab: Abstand zur beim Start gemessenen Ruhelage, Totzone `schwelle` (Start 1000 bei angenommenen 12 Bit), dominante Achse statt Diagonalen und `hysterese` gegen Flattern. Größeres X = RIGHT, größeres Y = DOWN (auf Hardware bestätigt, `docs/HARDWARE.md`); für andere Einbaulagen gibt es `invertiereX`/`invertiereY`/`tauscheAchsen`. Rückfeder-Sperre: Nach dem Verlassen einer Richtung wird deren Gegenrichtung `rueckfederSperreMs` (250 ms) lang ignoriert, weil der Hebel beim Loslassen über die Mitte schwingt. `auswerten(x, y, millis())` bekommt dafür die Zeit. `Software/Joystick/Joystick.ino` ist der Hardwaretest (Serial).

## DHT22 (SENSOR-01/02)

`Software/DHT22_Test/DHT22_Test.ino` (Adafruit „DHT sensor library“) liest GPIO 13 (bestätigt); mit `PIN_SUCHE = true` sucht er beim Start den Datenpin: GPIO 13 und weitere freie GPIOs werden einmal abgefragt; belegte (Joystick, Panels, externer Joystick), Boot-Strapping-, Flash- und reine Eingangspins werden ausgelassen. Danach liest er alle 2,5 s Temperatur und Luftfeuchtigkeit. `DhtMesswert.h` (ohne Arduino) prüft jeden Wert (NaN → keine Antwort, Grenzen laut Datenblatt −40…80 °C, 0…100 %).

## DHT22 → Google Sheets (CLOUD-02)

`Software/SensorSheets/SensorSheets.ino`, aufgebaut wie WeatherTask/TimeTask:

| Task | Priorität | Stack | Aufgabe |
|---|---|---|---|
| `WlanTask` | 1 | 4096 | WLAN mit `WlanReconnect.h` (NET-02) |
| `SensorTask` | 2 | 4096 | DHT22 alle 5 s (`vTaskDelayUntil`), Prüfung mit `DhtMesswert.h`, schreibt `struct SensorDaten` unter Mutex; bei Fehler bleibt der letzte gültige Wert |
| `SheetsTask` | 1 | 8192 (TLS) | erste Sendung sobald WLAN + Messwert da sind, danach alle 10 min `Sheets::senden(SHEETS_URL, "dht22", {°C, %})`; Wert älter als 60 s wird nicht gesendet; bei `VERBINDUNG`/`KEIN_WLAN` ein zweiter Versuch nach 5 s |

- Schnittstelle für die Anzeige (Modus SENSOR, INT-01): `sensorLesen(SensorDaten&)` liefert eine Kopie.
- Intervall 10 min: Raumklima ändert sich langsam, 144 Zeilen/Tag, weit unter den Apps-Script-Grenzen (`docs/SHEETS.md`).
- `DHT_PIN` = GPIO 13 (SENSOR-01 bestätigt).

## Snake (GAME-01 bis GAME-05)

- `Software/Snake/SnakeSpiel.h` (ohne Arduino, host-getestet): Spielfeld 32×16 wie `LedMatrix`, Schlange als Ringpuffer (`Punkt` mit `int8_t`, max. 512) plus Belegungsraster für Kollision und Futtersuche in O(1). `richtungSetzen()` merkt eine Richtung für den nächsten Schritt vor und lehnt eine 180°-Umkehr gegen die zuletzt gelaufene Richtung ab. `schritt()` liefert ein `Ereignis` (`NICHTS`, `GEFRESSEN`, `WANDKOLLISION`, `SELBSTKOLLISION`, `GEWONNEN`, `SPIEL_VORBEI`). Futter wird gleichverteilt auf ein freies Feld gelegt (k-tes freies Feld, xorshift32 mit Seed; auf dem ESP32 `esp_random()`), daher keine Endlosschleife. Wände sind tödlich, kein Durchlaufen. Der Kopf darf ins Schwanzfeld, weil der Schwanz im selben Schritt nachrückt (außer beim Wachsen). `zeichne(writer)` meldet nur Futter, Körper und Kopf; das Modell kennt keine LEDs.
- `Software/Snake/SnakeSteuerung.h` (GAME-04): `steuere(spiel, joystickRichtung)`; NEUTRAL ändert nichts (Schlange läuft geradeaus).
- `Software/SnakeTask/SnakeTask.ino` (GAME-05):

| Task | Priorität | Stack | Aufgabe |
|---|---|---|---|
| `EingabeTask` | 2 | 4096 | alle 10 ms Joystick lesen; Richtungswechsel (ohne NEUTRAL) in `richtungQueue` (Länge 4), Taster kurz/lang in `tasteQueue`; nie blockierend (`xQueueSend(…, 0)`) |
| `SnakeTask` | 1 | 4096 | Spieltakt 250 ms, pro Futter 5 ms schneller bis 100 ms (`vTaskDelayUntil`); pro Takt genau eine angenommene Richtung aus der Queue, damit schnelle Doppel-Eingaben (z. B. UP, LEFT) nicht verloren gehen; zeichnet nur über `LedDisplay::setPixel()` und `LedText` |

- Modi: START („SNAKE“/„GO!“) → LAEUFT ↔ PAUSE (Taster kurz) → ENDE („OVER“ bzw. „WIN!“ und Punkte); Taster lang = Neustart. Farben: Kopf weiß, Körper grün, Futter rot (bei unbekannter Farbreihenfolge trotzdem unterscheidbar).
- Nur der SnakeTask greift auf die Anzeige zu, daher kein Mutex. Für INT-02 die direkten `LedDisplay`-Aufrufe durch die Schnittstelle des DisplayTasks (LED-07) ersetzen und den Task je nach Betriebszustand (INT-01) pausieren.
- Header-Kopien im Sketch-Ordner wie bei WeatherTask (Gleichheit per `cmp`, `docs/TESTS.md`).

## Betriebszustände und Moduswechsel (INT-05, Vorschlag für INT-01)

> **Status:** Vorschlag von Koray (2026-11-24), im Team als INT-01 zu bestätigen. Umgesetzt und auf dem ESP32 getestet als Standalone mit FreeRTOS (`Software/ModusTest/`), noch nicht im Gesamtprogramm (INT-04).

**Modi:** `CLOCK` → `WEATHER` → `SENSOR` → `SNAKE` → wieder `CLOCK` (im Kreis). Start in `CLOCK`.

| Eingabe | außerhalb des Spiels | im laufenden Snake-Spiel |
|---|---|---|
| Hebel RIGHT / LEFT | nächster / vorheriger Modus | Snake-Richtung |
| Hebel UP / DOWN | keine Wirkung | Snake-Richtung |
| kurz | nur im SNAKE-Startbild: Spiel starten | Pause / weiter |
| lang | keine Wirkung | Spiel beenden → SNAKE-Startbild |

Das Spiel fängt den Hebel nie ungefragt ein: Wer mit RIGHT blättert, landet im SNAKE-Startbild und blättert mit dem nächsten RIGHT weiter. Nach Game Over (Meldung des Spiels) gilt wieder die linke Spalte. Für das Gesamtprogramm bedeutet das: Im bisherigen GAME-05-Sketch war lang = Neustart; im Gesamtprogramm entscheidet der Moduswechsel (lang = beenden, kurz im Startbild = neues Spiel).

**Welche Tasks laufen (Vorschlag):**

| Task | CLOCK | WEATHER | SENSOR | SNAKE |
|---|---|---|---|---|
| WlanTask, TimeTask, WeatherTask (Abruf), SensorTask + SheetsTask (Logging), DisplayTask, Eingabe/Modus | läuft | läuft | läuft | läuft |
| Uhr-Anzeige (TIME-03) | läuft | pausiert | pausiert | pausiert |
| Wetter-Anzeige (WEATHER-05) | pausiert | läuft | pausiert | pausiert |
| Sensor-Anzeige | pausiert | pausiert | läuft | pausiert |
| SnakeTask (Spieltakt) | – | – | – | nur bei laufendem Spiel |

Datenquellen laufen immer weiter (Uhrzeit, Wetter, Sheets-Logging alle 10 min), nur die Anzeigen wechseln.

**Umsetzung:**
- `Software/Modus/ModusWechsel.h` (ohne Arduino, Host-Test `Software/tests/test_moduswechsel.cpp`): `Modus::Wechsel` mit `richtung(r)`, `kurz()`, `lang()`, `spielEnde()`; jede Methode liefert ein `Ergebnis` (Modus gewechselt? vorher/nachher, `SnakeBefehl` STARTEN/RICHTUNG/PAUSE/BEENDEN).
- `Software/ModusTest/ModusTest.ino`:

| Task | Priorität | Stack | Aufgabe |
|---|---|---|---|
| `EingabeTask` | 3 | 4096 | Joystick alle 10 ms, Richtungswechsel und kurz/lang in `eingabeQueue` |
| `ModusTask` | 2 | 4096 | wartet blockierend auf `eingabeQueue`, führt `Modus::Wechsel` aus, setzt genau ein Modus-Bit in einer Event-Group, Snake-Befehle in `snakeQueue` |
| `ClockTask`, `WeatherTask`, `SensorTask` | 1 | 4096 | Platzhalter-Anzeigen: `xEventGroupWaitBits` auf ihr Modus-Bit → pausiert (0 % CPU), solange ein anderer Modus aktiv ist |
| `SnakeTask` | 1 | 4096 | echtes Spielmodell, Takt 500 ms nur bei laufendem Spiel, meldet Game Over an den ModusTask |

- Pausieren über Event-Group-Bits statt `vTaskSuspend`: Ein Task hält dann immer an einer sicheren Stelle an und nie mitten in `Serial.printf` oder mit einem gehaltenen Mutex.
- Für INT-04/INT-02: Platzhalter durch TIME-03, WEATHER-05 und die Sensor-Anzeige ersetzen; diese warten genauso auf ihr Modus-Bit. Der SnakeTask aus GAME-05 bekommt seine Befehle aus `snakeQueue` statt direkt vom Joystick.

