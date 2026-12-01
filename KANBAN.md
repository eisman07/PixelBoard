# PixelBoard Kanban

Stand: 24.11.2026 (Koray: SENSOR-01/02, JOY-01/02, GAME-01–03, CLOUD-02 erledigt; INT-05 Logik und Hardwaretest fertig, wartet auf INT-01/INT-04; GAME-04/05 Test auf der Matrix offen). Grundlage: `AGENTS.md` und `docs/`. Offene Hardwarefragen stehen in `docs/HARDWARE.md`.

## Team

| Entwickler | Rolle |
|---|---|
| Noah (Dev 1) | LED / Display / Rendering |
| Clemens (Dev 2) | Network / Time / Weather |
| Koray (Dev 3) | Sensor / Sheets / Joystick / Snake |

## Entwicklungsworkflow

Jedes neue Hardware-/Software-Feature wird grundsätzlich in dieser Reihenfolge entwickelt:

1. Standalone-Version ohne FreeRTOS entwickeln
2. isoliert testen
3. Funktion/Klasse/Modul sauber kapseln
4. Schnittstelle festlegen
5. anschließend als FreeRTOS-Task integrieren
6. Zusammenspiel mit anderen Tasks testen
7. Context-Dokumentation aktualisieren
8. Commit + Push

**Grund:** So lassen sich Fehler der eigentlichen Feature-Implementierung klar von Fehlern der FreeRTOS-Integration unterscheiden.

Zusätzliche Regeln:

- Die LED-Mapping-Logik bleibt ausschließlich in `Software/LedMatrix/LedMatrix.h`. Alle Module (Text, Snake, Uhr, Wetter, Sensor) zeichnen nur über Noahs Rendering-Schnittstelle.
- Hardwarewerte erst nach Test als bestätigt in `docs/HARDWARE.md` eintragen.
- Testergebnisse in `docs/TESTS.md` als geplant / ausgeführt / bestanden / fehlgeschlagen kennzeichnen.

## Aktueller Stand

Joystick-Klasse, FreeRTOS-Grundprogramm (auf echter Hardware getestet), XY→LED-Mapping mit bestandenem Host-Test, FastLED-Adapter, zentrale `setPixel`-Schnittstelle, 3×5-Schrift und nicht-blockierende Laufschrift sind vorhanden. Am 10.11.2026 wurden auf beiden 8×32-Panels LED 0 oben links und LED 1 darunter bestätigt; beide Panels sind gleich ausgerichtet. Die korrigierte Laufschrift läuft aufrecht über den Übergang der 32×16-Matrix. Seit 24.11.2026 ist auch der systematische XY-Eckpixeltest (LED-02) bestanden. Netzwerk, Zeit, Wetter und CLOUD-01 sind erledigt (Clemens). Seit 17.11.2026 liegen Korays Sensor-, Joystick-, Sheets- und Snake-Programme vor; DHT22 (GPIO 13) und Joystick sind auf dem ESP32 bestätigt, das Snake-Modell (GAME-01–03) per Host-Test abgeschlossen. Die DHT22-Werte gehen alle 10 min ins Google Sheet (CLOUD-02). Offen: Snake auf der Matrix (GAME-04/05).

### Phasen

| Phase | Deadline | Schwerpunkt |
|---|---|---|
| 1 | 02.10.2026 | Hardware verifizieren, erste Standalone-Tests |
| 2 | 06.10.2026 | Kernfunktionen standalone (FastLED, setPixel, Reconnect, Wetter, Richtungen, Sheets, Snake-Modell) |
| 3 | 09.10.2026 | Text/Laufschrift, Parsing, Sensor→Sheets, Snake-Logik, Betriebszustände |
| 4 | 13.10.2026 | FreeRTOS-Tasks, Integration, Gesamtsystemtest |

## To Do

| ID | Aufgabe | Entwickler | Deadline | Abhängigkeiten | Status |
|---|---|---|---|---|---|
| LED-01 | Physische LED-Matrix verifizieren | Noah | 02.10.2026 | – | DONE (2026-11-10) |
| LED-02 | XY-Mapping auf Hardware verifizieren | Noah | 02.10.2026 | LED-01 | DONE (2026-11-24) |
| LED-03 | FastLED integrieren | Noah | 06.10.2026 | LED-02 | DONE (2026-11-10) |
| LED-04 | setPixel implementieren | Noah | 06.10.2026 | LED-03 | DONE (2026-11-10) |
| LED-05 | Kleine Schrift darstellen | Noah | 09.10.2026 | LED-04 | DONE (2026-11-10) |
| LED-06 | Laufschrift | Noah | 09.10.2026 | LED-05 | DONE (2026-11-10) |
| LED-07 | DisplayTask | Noah | 13.10.2026 | LED-04 | DONE (2026-11-24) |
| NET-01 | WLAN Standalone-Test | Clemens | 02.10.2026 | – | DONE (2026-11-10) |
| TIME-01 | NTP Standalone-Test | Clemens | 02.10.2026 | NET-01 | DONE (2026-11-10) |
| NET-02 | WLAN-Reconnect | Clemens | 06.10.2026 | NET-01 | DONE (2026-11-10) |
| WEATHER-01 | Wetter-API festlegen | Clemens | 06.10.2026 | – | DONE (2026-11-10) |
| WEATHER-02 | Wetter Standalone-Test | Clemens | 06.10.2026 | NET-01, WEATHER-01 | DONE (2026-11-10) |
| CLOUD-01 | Google-Sheets-Anbindung testen | Clemens | 06.10.2026 | NET-01 | DONE (2026-11-10) |
| WEATHER-03 | Wetterdaten sauber parsen | Clemens | 09.10.2026 | WEATHER-02 | DONE (2026-11-10) |
| TIME-02 | TimeTask | Clemens | 13.10.2026 | TIME-01, NET-02 | DONE (2026-11-10) |
| WEATHER-04 | WeatherTask | Clemens | 13.10.2026 | WEATHER-03, NET-02 | DONE (2026-11-10) |
| SENSOR-01 | DHT22 Datenpin bestätigen | Koray | 02.10.2026 | – | DONE (2026-11-17) |
| SENSOR-02 | DHT22 Standalone-Test | Koray | 02.10.2026 | SENSOR-01 | DONE (2026-11-17) |
| JOY-01 | Joystick auf echter Hardware testen | Koray | 02.10.2026 | – | DONE (2026-11-17) |
| JOY-02 | Joystick-Richtungen ableiten | Koray | 06.10.2026 | JOY-01 | DONE (2026-11-17) |
| GAME-01 | Snake-Datenmodell | Koray | 06.10.2026 | – | DONE (2026-11-17) |
| CLOUD-02 | DHT22-Daten in Google Sheets | Koray | 09.10.2026 | SENSOR-02, CLOUD-01 | DONE (2026-11-17) |
| GAME-02 | Futter und Wachstum | Koray | 09.10.2026 | GAME-01 | DONE (2026-11-17) |
| GAME-03 | Kollision / Game Over | Koray | 09.10.2026 | GAME-01 | DONE (2026-11-17) |
| GAME-04 | Joystick mit Snake verbinden | Koray | 09.10.2026 | GAME-01, JOY-02 | IN PROGRESS (Host-Tests bestanden, Hardwaretest ausstehend) |
| GAME-05 | SnakeTask / Rendering integrieren | Koray | 13.10.2026 | GAME-01, GAME-02, GAME-03, GAME-04, LED-04 | IN PROGRESS (Code fertig, Hardwaretest ausstehend) |
| INT-01 | Betriebszustände definieren | Alle | 09.10.2026 | – | TODO |
| INT-02 | Tasks zusammenführen | Alle | 13.10.2026 | INT-01, LED-07, TIME-02, WEATHER-04, CLOUD-02, GAME-05 | TODO |
| INT-03 | Gesamtsystemtest | Alle | 13.10.2026 | INT-02 | TODO |
| NET-03 | Gemeinsamer WlanTask für das Gesamtprogramm | Clemens | TODO (im Team festlegen) | NET-02 | DONE (2026-11-24) |
| NET-04 | Gemeinsame Header und zentrale `secrets.h` | Clemens | TODO (im Team festlegen) | NET-03 | TODO |
| TIME-03 | Uhrzeit auf der LED-Matrix (Modus CLOCK) | Noah | TODO (im Team festlegen) | TIME-02, LED-07 | TODO |
| WEATHER-05 | Temperatur auf der LED-Matrix (Modus WEATHER) | Noah | TODO (im Team festlegen) | WEATHER-04, LED-07 | TODO |
| WEATHER-06 | Abruf alle 15 min, veraltete Daten kennzeichnen | Clemens | TODO (im Team festlegen) | WEATHER-04 | TODO |
| NET-05 | WLAN-Status auf der Anzeige | Noah | TODO (im Team festlegen) | NET-03, LED-07 | TODO |
| INT-04 | Gerüst für das Gesamtprogramm | Clemens | TODO (im Team festlegen) | INT-01, NET-03 | TODO |
| INT-05 | Modus-Wechsel per Joystick | Koray | TODO (im Team festlegen) | INT-01, JOY-02, INT-04 | IN PROGRESS (Logik + Hardwaretest fertig, wartet auf INT-01/INT-04) |
| INT-06 | Dauertest Gesamtprogramm (≥ 1 h) | Alle | TODO (im Team festlegen) | INT-02 | TODO |
| DOC-01 | Endbericht / Präsentation vorbereiten | Alle | TODO (im Team festlegen) | INT-03 | TODO |

---

## Noah – LED / Display

### LED-01 – Physische LED-Matrix verifizieren

**Verantwortlich:** Noah  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** Keine  
**Status:** DONE – Nutzer bestätigte LED 0 links oben und LED 1 darunter auf beiden Panels; beide sind gleich ausgerichtet, und die 32×16-Laufschrift läuft aufrecht über den Panelübergang. Die frühere Angabe einer 180°-Drehung des unteren Panels war falsch.

#### Beschreibung

Beide 8×32-WS2812-Panels (oben GPIO 25, unten GPIO 26) an echter Hardware testen. Folgendes feststellen: die Position von LED 0, die Orientierung des oberen und des unteren Panels, ob ein Panel um 180° gedreht ist und ob die logische Gesamtmatrix 32×16 beträgt.

#### Definition of Done

- Hardwareorientierung eindeutig bekannt
- offene TODOs in `LedMatrix.h` (`LED0_RECHTS`, `LED0_UNTEN`, gedrehtes Panel, Montagerichtung) können durch bestätigte Werte ersetzt werden
- Ergebnisse in `docs/HARDWARE.md` dokumentiert

### LED-02 – XY-Mapping auf Hardware verifizieren

**Verantwortlich:** Noah  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** LED-01  
**Status:** DONE – `Software/LedEckenTest/` auf der Matrix (2026-11-24): vier Eckpixel, Zeile 7/8 am Panelübergang, Spalte 15 über beide Panels und Diagonale laut Nutzer richtig; Host-Test `test_ledmatrix` unverändert bestanden (`docs/TESTS.md`).

#### Beschreibung

Testpixel an (0,0), (31,0), (0,15) und (31,15) anzeigen. Zusätzlich den Übergang zwischen den beiden Panels (Zeilen 7 und 8) testen.

#### Definition of Done

- jede getestete Koordinate landet am erwarteten physischen Pixel
- Mapping stimmt mit echter Hardware überein
- Host-Test `Software/tests/test_ledmatrix.cpp` läuft weiterhin erfolgreich; Erwartungswerte bei Bedarf an die bestätigte Geometrie angepasst

### LED-03 – FastLED integrieren

**Verantwortlich:** Noah  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** LED-02  
**Status:** DONE – Ausgabe auf beiden separat angeschlossenen Panels an GPIO 25 und GPIO 26 in Betrieb.

#### Beschreibung

FastLED installieren und einbinden. Beide Panels über die bestätigten Pins mit dem zentralen LED-Puffer (512 LEDs, zwei `addLeds`-Aufrufe) ansteuern.

#### Definition of Done

- beide Panels können gleichzeitig angesteuert werden
- Testfarbe kann ausgegeben werden
- Projekt kompiliert erfolgreich

### LED-04 – setPixel implementieren

**Verantwortlich:** Noah  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** LED-03  
**Status:** DONE – zentrale Schnittstelle implementiert, host-getestet und bei den Hardwaretests verwendet.

#### Beschreibung

Eine zentrale Schnittstelle `setPixel(x, y, color)` bereitstellen, die intern `LedMatrix::xyZuIndex()` nutzt. Sie ist die Rendering-Schnittstelle für alle anderen Module.

#### Definition of Done

- beliebige gültige XY-Koordinate kann gesetzt werden
- ungültige Koordinaten verursachen keinen fehlerhaften Speicherzugriff
- gesamte Mapping-Logik bleibt zentral
- Schnittstelle in `docs/ARCHITECTURE.md` dokumentiert, damit Koray und Clemens sie verwenden können

### LED-05 – Kleine Schrift darstellen

**Verantwortlich:** Noah  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** LED-04  
**Status:** DONE – 3×5-Schrift und „PIXEL“ auf einem Panel getestet; eigene Schrift dokumentiert.

#### Beschreibung

Kleine Zeichen und Zahlen über das zentrale XY-System darstellen. Vorher entscheiden, ob eine eigene kleine Schrift oder eine Library (z. B. LEDText von Aaron Liddiment) verwendet wird. Dabei Kompatibilität mit ESP32, FastLED und dem zentralen Mapping prüfen.

#### Definition of Done

- mehrere Buchstaben und Zahlen korrekt darstellbar
- keine direkte physische LED-Index-Berechnung außerhalb der Mapping-Schicht
- Entscheidung eigene Schrift / Library dokumentiert

### LED-06 – Laufschrift

**Verantwortlich:** Noah  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** LED-05  
**Status:** DONE – nicht-blockierende, einstellbare Laufschrift; Host-Tests bestanden und auf beiden Panels laut Nutzer getestet.

#### Beschreibung

Text horizontal über die Matrix laufen lassen, aufbauend auf LED-05.

#### Definition of Done

- frei wählbarer Text läuft über die komplette Matrix
- Geschwindigkeit einfach einstellbar

### LED-07 – DisplayTask

**Verantwortlich:** Noah  
**Deadline:** 13.10.2026  
**Abhängigkeiten:** LED-04  
**Status:** DONE – `Software/LedMatrix/DisplayTask.h/.cpp` + `DisplayBild.h`, Demo `Software/DisplayTaskDemo/` (2026-11-24). Schnittstelle `DisplayTask::zeichne([](DisplayBild::Bild &bild) { … })`: gemeinsames Bild unter Mutex, DisplayTask wartet per Task-Notification (kein Busy-Loop), nur er ruft FastLED auf. Host-Test `test_displaybild` bestanden; auf der Matrix getestet (2026-11-24): zwei Tasks zeichnen gleichzeitig ohne Flackern, `show()` ca. 10 ms, Stack konstant (`docs/TESTS.md`).

#### Beschreibung

Die Display-Ausgabe in die FreeRTOS-Architektur integrieren. Festlegen, wie andere Tasks Inhalte an die Anzeige übergeben, und den dafür nötigen Schutz gemeinsamer Daten (z. B. Mutex oder Queue) gezielt wählen.

#### Definition of Done

- Display-Task läuft ohne Busy-Loop
- andere Module müssen FastLED nicht direkt verwenden
- Zugriff mehrerer Tasks auf die Anzeige ist bewusst synchronisiert

### TIME-03 – Uhrzeit auf der LED-Matrix (Modus CLOCK)

**Verantwortlich:** Noah (Daten-Schnittstelle von Clemens)  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** TIME-02, LED-07  
**Status:** TODO

#### Beschreibung

Die Uhrzeit aus `uhrzeitLesen()` (TIME-02, Clemens) über den DisplayTask (LED-07) auf der Matrix darstellen. Kein direkter Zugriff auf FastLED oder das LED-Mapping.

#### Definition of Done

- Stunden und Minuten gut lesbar auf der Matrix
- Anzeige aktualisiert sich beim Minutenwechsel
- auf echter Hardware geprüft (`docs/TESTS.md`)

### WEATHER-05 – Temperatur auf der LED-Matrix (Modus WEATHER)

**Verantwortlich:** Noah (Daten-Schnittstelle von Clemens)  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** WEATHER-04, LED-07  
**Status:** TODO

#### Beschreibung

Die Außentemperatur aus `wetterLesen()` (WEATHER-04, Clemens) über den DisplayTask (LED-07) anzeigen, optional mit einfachem Wetter-Symbol.

#### Definition of Done

- Temperatur (inkl. negativer Werte) korrekt dargestellt
- fehlende Wetterdaten führen zu einer erkennbaren Ersatzanzeige statt falscher Werte
- auf echter Hardware geprüft (`docs/TESTS.md`)

### NET-05 – WLAN-Status auf der Anzeige

**Verantwortlich:** Noah (Daten-Schnittstelle von Clemens)  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** NET-03, LED-07  
**Status:** TODO

#### Beschreibung

Ohne Serial-Monitor ist nicht erkennbar, warum Uhr oder Wetter nicht aktuell sind. Den WLAN-Status unauffällig auf der Anzeige darstellen (z. B. ein Pixel in einer Ecke).

#### Definition of Done

- Status „verbunden“ / „getrennt“ auf der Matrix erkennbar
- Status-Schnittstelle (`wlanVerbunden()`, NET-03) mit Clemens abgestimmt
- auf echter Hardware mit WLAN aus/an geprüft

---

## Clemens – Network / Time / Weather

### NET-01 – WLAN Standalone-Test

**Verantwortlich:** Clemens  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** Keine  
**Status:** DONE – `Software/WLAN_Test/`, auf ESP32 verbunden (2026-11-10, `docs/TESTS.md`)

#### Beschreibung

Ein Standalone-ESP32-Programm ohne eigenen FreeRTOS-Task erstellen, das sich mit dem WLAN verbindet. Zugangsdaten nicht ins Repository committen.

#### Definition of Done

- ESP32 verbindet sich mit WLAN
- Status und IP-Adresse werden über Serial ausgegeben
- Verbindungsfehler sind erkennbar

### TIME-01 – NTP Standalone-Test

**Verantwortlich:** Clemens  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** NET-01  
**Status:** DONE – `Software/NTP_Test/`, auf ESP32 getestet (2026-11-10, `docs/TESTS.md`)

#### Beschreibung

Die aktuelle Uhrzeit über einen NTP-Server abrufen, inklusive Zeitzone und Sommerzeit.

#### Definition of Done

- korrekte lokale Uhrzeit wird über Serial ausgegeben
- keine fest kodierte Beispielzeit

### NET-02 – WLAN-Reconnect

**Verantwortlich:** Clemens  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** NET-01  
**Status:** DONE – `Software/WLAN_Reconnect/`, Host-Test `Software/tests/test_wlanreconnect.cpp`, auf ESP32 getestet (2026-11-10)

#### Beschreibung

Einen Verbindungsverlust erkennen und sinnvoll darauf reagieren.

#### Definition of Done

- ESP32 kann nach Verbindungsverlust wieder verbinden
- kein endlos blockierender Code

### WEATHER-01 – Wetter-API festlegen

**Verantwortlich:** Clemens  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** Keine  
**Status:** DONE – Open-Meteo, dokumentiert in `docs/WEATHER_API.md` (2026-11-10)

#### Beschreibung

Eine geeignete Wetter-API auswählen, die mindestens die Außentemperatur liefert.

#### Definition of Done

- dokumentiert: verwendeter Endpoint, benötigte Werte, eventuelle API-Schlüssel (nicht im Repository), erwartetes Datenformat

### WEATHER-02 – Wetter Standalone-Test

**Verantwortlich:** Clemens  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** NET-01, WEATHER-01  
**Status:** DONE – `Software/Weather_Test/`, auf ESP32 getestet (2026-11-10, `docs/TESTS.md`)

#### Beschreibung

Wetterdaten vom ESP32 aus mit einem Standalone-Programm abrufen.

#### Definition of Done

- aktuelle Außentemperatur wird vom ESP32 aus dem Internet abgerufen
- Wert wird über Serial ausgegeben

### CLOUD-01 – Google-Sheets-Anbindung testen

**Verantwortlich:** Clemens (umverteilt von Koray, siehe Fairness)  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** NET-01  
**Status:** DONE – `Software/Sheets_Test/`, Einrichtung und Schnittstelle in `docs/SHEETS.md` (2026-11-10). Zuständigkeit laut Team-Board noch mit Koray abzustimmen.

#### Beschreibung

Zunächst Testdaten vom ESP32 in eine Google-Tabelle übertragen. Das ist eine HTTP-Anbindung und passt technisch zur WLAN-/API-Arbeit. Das Ergebnis ist eine einfache Sende-Funktion, die Koray in CLOUD-02 verwendet.

#### Definition of Done

- mindestens ein Testwert erscheint automatisch im Sheet
- Sende-Schnittstelle und Einrichtung (Sheet, Skript/Endpoint, ohne Geheimnisse) dokumentiert

### WEATHER-03 – Wetterdaten sauber parsen

**Verantwortlich:** Clemens  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** WEATHER-02  
**Status:** DONE – `Software/Weather_Test/WetterParser.h`, Host-Test `Software/tests/test_wetterparser.cpp` (2026-11-10)

#### Beschreibung

Die Serverantwort robust auswerten.

#### Definition of Done

- Außentemperatur wird aus der Serverantwort extrahiert
- fehlerhafte/fehlende Antworten führen nicht zum Absturz

### TIME-02 – TimeTask

**Verantwortlich:** Clemens  
**Deadline:** 13.10.2026  
**Abhängigkeiten:** TIME-01, NET-02  
**Status:** DONE – `Software/TimeTask/`, auf ESP32 getestet (2026-11-10, `docs/TESTS.md`)

#### Beschreibung

Die Uhrzeit in einen FreeRTOS-Task integrieren. Die Anzeige erfolgt über Noahs Display-Schnittstelle.

#### Definition of Done

- Uhrzeit wird über einen geeigneten FreeRTOS-Task aktualisiert
- kein unnötig häufiges NTP-Polling

### WEATHER-04 – WeatherTask

**Verantwortlich:** Clemens  
**Deadline:** 13.10.2026  
**Abhängigkeiten:** WEATHER-03, NET-02  
**Status:** DONE – `Software/WeatherTask/`, auf ESP32 getestet (2026-11-10, `docs/TESTS.md`). Board auf CPU 160 MHz stellen (`docs/HARDWARE.md`)

#### Beschreibung

Den Wetterabruf in einen periodischen FreeRTOS-Task integrieren.

#### Definition of Done

- Wetterdaten werden periodisch aktualisiert
- Netzwerkfehler blockieren andere Tasks nicht

### NET-03 – Gemeinsamer WlanTask

**Verantwortlich:** Clemens  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** NET-02  
**Status:** DONE – `Software/WlanTask/`, WLAN aus/an und falsches Passwort auf dem Projekt-ESP32 bestanden (2026-11-24, `docs/TESTS.md`)

#### Beschreibung

`Software/WeatherTask/`, `Software/TimeTask/` und `Software/SensorSheets/` haben jeweils einen eigenen WlanTask. Für das Gesamtprogramm einen einzigen WlanTask bereitstellen, den alle Netzwerk-Tasks (Wetter, NTP, Sheets) gemeinsam nutzen, mit einer Abfrage wie `wlanVerbunden()`.

#### Definition of Done

- genau ein WlanTask verwaltet Verbindung und Reconnect
- Wetter-, Zeit- und Sheets-Task fragen nur den Verbindungsstatus ab
- auf dem ESP32 getestet: WLAN aus/an, alle Netzwerk-Tasks arbeiten danach weiter (`docs/TESTS.md`)

### NET-04 – Gemeinsame Header und zentrale `secrets.h`

**Verantwortlich:** Clemens  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** NET-03  
**Status:** TODO

#### Beschreibung

`WlanReconnect.h`, `WetterParser.h` und `SheetsClient.h` liegen als Kopien in mehreren Sketch-Ordnern. Für das Gesamtprogramm eine gemeinsame Ablage festlegen und eine einzige, ignorierte `secrets.h` (WLAN, Sheets-URL) mit Vorlage `secrets.example.h` verwenden.

#### Definition of Done

- jeder Header existiert im Gesamtprogramm nur einmal
- Host-Tests laufen weiter gegen dieselben Header
- `secrets.h` bleibt außerhalb des Repositorys, Vorlage ist eingecheckt

### WEATHER-06 – Abruf alle 15 min, veraltete Daten kennzeichnen

**Verantwortlich:** Clemens  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** WEATHER-04  
**Status:** TODO

#### Beschreibung

Das Testintervall von 60 s auf 15 min umstellen (`docs/ARCHITECTURE.md`). Zu den Wetterdaten den Zeitpunkt des letzten erfolgreichen Abrufs mitliefern, damit die Anzeige veraltete Werte kennzeichnen kann.

#### Definition of Done

- Abruf alle 15 min
- Alter der Daten über die Schnittstelle abfragbar
- Grenze für „veraltet“ festgelegt und dokumentiert

---

## Koray – Sensor / Joystick / Snake / Sheets

### SENSOR-01 – DHT22 Datenpin bestätigen

**Verantwortlich:** Koray  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** Keine  
**Status:** DONE – Datenpin **GPIO 13**, per Pinsuche (`Software/DHT22_Test/`) auf dem ESP32 bestätigt; Verdrahtung und Hinweis zu den Flash-Pins in `docs/HARDWARE.md` (2026-11-17).

#### Beschreibung

Den tatsächlich verwendeten GPIO feststellen. GPIO 13 ist nur ein möglicher Kandidat und gilt ohne Hardwaretest nicht als bestätigt.

#### Definition of Done

- Datenpin eindeutig bekannt
- `docs/HARDWARE.md` aktualisiert

### SENSOR-02 – DHT22 Standalone-Test

**Verantwortlich:** Koray  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** SENSOR-01  
**Status:** DONE – `Software/DHT22_Test/` auf dem ESP32: 24,9 °C / 39 %, 11 Messungen ohne Fehler, plausibel (`docs/TESTS.md`, 2026-11-17).

#### Beschreibung

Den DHT22 mit einem Standalone-Programm ohne FreeRTOS-Task auslesen.

#### Definition of Done

- Temperatur wird seriell ausgegeben
- Luftfeuchtigkeit wird seriell ausgegeben
- Werte sind plausibel

### JOY-01 – Joystick auf echter Hardware testen

**Verantwortlich:** Koray  
**Deadline:** 02.10.2026  
**Abhängigkeiten:** Keine  
**Status:** DONE – auf dem ESP32: X/Y je 0–4095, Ruhelage ca. 1989/2049, Achsenrichtung wie Matrix, kurzer und langer Druck je genau einmal (`docs/TESTS.md`, `docs/HARDWARE.md`, 2026-11-17).

#### Beschreibung

Die bestehende Joystick-Klasse (`Software/class.cpp`) mit GPIO 14 = Button, GPIO 34 = X und GPIO 35 = Y testen. Dabei auch den ADC-Wertebereich und die Achsenrichtung notieren (in `docs/HARDWARE.md` derzeit `UNKNOWN`).

#### Definition of Done

- X-Werte verändern sich korrekt
- Y-Werte verändern sich korrekt
- kurzer Tastendruck funktioniert
- langer Tastendruck funktioniert
- Ergebnisse in `docs/TESTS.md` dokumentiert

### JOY-02 – Joystick-Richtungen ableiten

**Verantwortlich:** Koray  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** JOY-01  
**Status:** DONE – `Software/Joystick/JoystickRichtung.h`; Hardwaretest fand falsche Gegenrichtung beim Losschnappen des Hebels → 250-ms-Rückfeder-Sperre; danach 12 von 12 Richtungen korrekt, keine Fehlerkennung; 39 Host-Tests (2026-11-17).

#### Beschreibung

Aus den rohen X-/Y-Werten die Zustände UP, DOWN, LEFT, RIGHT und NEUTRAL ableiten. Die bestehende Tasterfunktion bleibt dabei erhalten.

#### Definition of Done

- Richtungen werden zuverlässig erkannt
- Ausgabe zunächst über Serial testbar

### GAME-01 – Snake-Datenmodell

**Verantwortlich:** Koray  
**Deadline:** 06.10.2026  
**Abhängigkeiten:** Keine  
**Status:** DONE – `Software/Snake/SnakeSpiel.h`: 32×16-Feld, Schlange als Ringpuffer, Richtung mit Umkehrsperre, Bewegung; Host-Test `Software/tests/test_snake.cpp` (u. a. 1500+ Schritte über das ganze Feld) bestanden (2026-11-17).

#### Beschreibung

Snake zunächst unabhängig von echter LED-Hardware entwickeln: Spielfeld, Schlange, Position, Richtung und Bewegung.

#### Definition of Done

- Schlange kann logisch über ein 32×16-Spielfeld bewegt werden

### CLOUD-02 – DHT22-Daten in Google Sheets

**Verantwortlich:** Koray  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** SENSOR-02, CLOUD-01  
**Status:** DONE – `Software/SensorSheets/` auf dem ESP32: Sendungen ins Blatt `dht22` mit „OK (HTTP 200)“, Abstand genau 10 min, WLAN-Ausfälle ohne Absturz überstanden, 132 Messungen ohne Fehler (`docs/TESTS.md`, 2026-11-17). Sichtprüfung im Sheet durch Nutzer offen.

#### Beschreibung

Die DHT22-Messwerte mit Clemens' Sende-Funktion aus CLOUD-01 regelmäßig übertragen.

#### Definition of Done

- Temperatur wird übertragen
- Luftfeuchtigkeit wird übertragen
- Übertragung erfolgt in sinnvollen Intervallen

### GAME-02 – Futter und Wachstum

**Verantwortlich:** Koray  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** GAME-01  
**Status:** DONE – Futter nur auf freien Feldern (gleichverteilt, terminiert immer), Fressen erkannt, Schlange wächst; „gewonnen“ bei vollem Feld. Host-Tests bestanden (2026-11-17).

#### Beschreibung

Futterlogik im Snake-Modell ergänzen.

#### Definition of Done

- Futter wird erzeugt
- Schlange erkennt Futter
- Schlange wächst

### GAME-03 – Kollision / Game Over

**Verantwortlich:** Koray  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** GAME-01  
**Status:** DONE – Wandkollision (alle vier Ränder), Selbstkollision (Schwanzfeld korrekt behandelt), Zustand `GAME_OVER`; Host-Tests bestanden (2026-11-17).

#### Beschreibung

Kollisionen und Spielende im Snake-Modell ergänzen.

#### Definition of Done

- Wandkollision erkannt
- Selbstkollision erkannt
- Game-Over-Zustand vorhanden

### GAME-04 – Joystick mit Snake verbinden

**Verantwortlich:** Koray  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** GAME-01, JOY-02  
**Status:** IN PROGRESS – `Software/Snake/SnakeSteuerung.h` übergibt JOY-02-Richtungen an das Modell (NEUTRAL = geradeaus, 180°-Umkehr abgelehnt), Host-Tests bestanden; im SnakeTask mit Eingabe-Queue verbunden (2026-11-17). Offen: Steuerung mit echtem Joystick.

#### Beschreibung

Die Richtungen aus JOY-02 als Steuerung an das Snake-Modell übergeben.

#### Definition of Done

- Snake lässt sich mit dem Joystick steuern

### GAME-05 – SnakeTask / Rendering integrieren

**Verantwortlich:** Koray  
**Deadline:** 13.10.2026  
**Abhängigkeiten:** GAME-01, GAME-02, GAME-03, GAME-04, LED-04  
**Status:** IN PROGRESS – `Software/SnakeTask/` (FreeRTOS: EingabeTask 10 ms, SnakeTask 250→100 ms), zeichnet nur über `LedDisplay::setPixel()`; kompiliert mit FastLED 3.10.9 (2026-11-17). Offen: auf der echten Matrix testen; für INT-02 auf den DisplayTask (LED-07) umstellen.

#### Beschreibung

Snake als FreeRTOS-Task integrieren und auf der Matrix darstellen. **Wichtig:** Dafür wird ausschließlich Noahs Rendering-Schnittstelle (`setPixel`) verwendet, keine eigene LED-Mapping- oder Rendering-Implementierung.

#### Definition of Done

- Snake läuft auf der echten Matrix
- Joystick steuert Snake
- Spiellogik läuft als geeigneter FreeRTOS-Task

---

## Integration

### INT-01 – Betriebszustände definieren

**Verantwortlich:** Alle  
**Deadline:** 09.10.2026  
**Abhängigkeiten:** Keine  
**Status:** TODO

#### Beschreibung

Gemeinsam die Betriebszustände festlegen (mögliche Modi: CLOCK, WEATHER, SENSOR, SNAKE). Für jeden Modus bestimmen, welche Tasks aktiv, pausiert oder deaktiviert sind und wie mit dem Joystick gewechselt wird.

#### Definition of Done

- eindeutige Betriebszustände festgelegt
- klar definiert, welche Tasks pro Modus benötigt werden
- Ergebnis in `docs/ARCHITECTURE.md` dokumentiert

### INT-02 – Tasks zusammenführen

**Verantwortlich:** Alle (jeder integriert seinen eigenen Bereich)  
**Deadline:** 13.10.2026  
**Abhängigkeiten:** INT-01, LED-07, TIME-02, WEATHER-04, CLOUD-02, GAME-05  
**Status:** TODO

#### Beschreibung

Alle Tasks in ein gemeinsames Programm zusammenführen, gesteuert über die Betriebszustände aus INT-01.

#### Definition of Done

- gemeinsames Programm kompiliert
- alle Bereiche laufen als eigene Tasks im gemeinsamen Programm
- Modus-Wechsel aktiviert/pausiert die passenden Tasks

### INT-03 – Gesamtsystemtest

**Verantwortlich:** Alle  
**Deadline:** 13.10.2026  
**Abhängigkeiten:** INT-02  
**Status:** TODO

#### Beschreibung

Das Gesamtsystem auf echter Hardware testen: Uhr, Wetter, Sensor, Google Sheets, Snake, Joystick, LED-Anzeige, den Wechsel zwischen Betriebszuständen und die Stabilität mehrerer FreeRTOS-Tasks.

#### Definition of Done

- alle genannten Punkte getestet
- Ergebnisse als bestanden/fehlgeschlagen in `docs/TESTS.md` dokumentiert
- gefundene Fehler als neue Kanban-Aufgaben erfasst

### INT-04 – Gerüst für das Gesamtprogramm

**Verantwortlich:** Clemens  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** INT-01, NET-03  
**Status:** TODO

#### Beschreibung

Einen gemeinsamen Sketch anlegen, in den alle Bereiche ihre Tasks einhängen (Grundlage für INT-02). Task-Liste mit Prioritäten und Stack-Größen festlegen.

#### Definition of Done

- Sketch kompiliert mit `CPUFreq=160`
- Task-Tabelle (Name, Priorität, Stack, Verantwortlicher) in `docs/ARCHITECTURE.md`
- jeder Bereich weiß, wo er seinen Task einträgt

### INT-05 – Modus-Wechsel per Joystick

**Verantwortlich:** Koray  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** INT-01, JOY-02, INT-04  
**Status:** IN PROGRESS – Zustandsautomat `Software/Modus/ModusWechsel.h` (35 Host-Tests) und FreeRTOS-Test `Software/ModusTest/` auf dem ESP32 bestanden: alle 4 Modi per Joystick erreichbar, kurz/lang unterscheidbar, nicht aktive Anzeige-Tasks pausiert (`docs/TESTS.md`, 2026-11-24). Offen: Bedienung als INT-01 im Team bestätigen (Vorschlag in `docs/ARCHITECTURE.md`), danach ins Gerüst aus INT-04 einhängen.

#### Beschreibung

Den Zustandsautomaten aus INT-01 umsetzen: Joystick-Eingaben wechseln zwischen den Betriebszuständen (z. B. CLOCK, WEATHER, SENSOR, SNAKE) und aktivieren bzw. pausieren die passenden Tasks.

#### Definition of Done

- alle Modi per Joystick erreichbar
- kurzer und langer Tastendruck bleiben unterscheidbar
- auf echter Hardware geprüft (`docs/TESTS.md`)

### INT-06 – Dauertest Gesamtprogramm

**Verantwortlich:** Alle  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** INT-02  
**Status:** TODO

#### Beschreibung

Das Gesamtprogramm mindestens 1 h laufen lassen und freien Heap sowie Stack-Reserven (`uxTaskGetStackHighWaterMark`) regelmäßig ausgeben.

#### Definition of Done

- mindestens 1 h ohne Neustart
- Heap sinkt nicht stetig
- Stack-Reserven je Task in `docs/TESTS.md` dokumentiert

### DOC-01 – Endbericht / Präsentation vorbereiten

**Verantwortlich:** Alle  
**Deadline:** TODO (im Team festlegen)  
**Abhängigkeiten:** INT-03  
**Status:** TODO

#### Beschreibung

Architekturbild, Aufgabenverteilung und Testergebnisse für die Abgabe zusammenstellen.

#### Definition of Done

- Bericht bzw. Präsentation fertig und im Team abgestimmt

---

## Fairness

- **Noah:** 7 Aufgaben. Wenige, aber aufwendige Tickets: Hardware-Verifikation, FastLED, Schrift/Laufschrift und der DisplayTask mit Synchronisation. Außerdem stellt er die Schnittstelle bereit, von der alle abhängen. Ab 2026-11-24 zusätzlich TIME-03, WEATHER-05, NET-05 (Anzeige im Rendering-Bereich) → **10**.
- **Clemens:** 9 Aufgaben. Externe APIs (Wetter, NTP, Google Sheets), Fehlerbehandlung und zwei Tasks. Ab 2026-11-24 zusätzlich NET-03, NET-04, WEATHER-06 und INT-04 (Netzwerk-Grundlage und Gerüst des Gesamtprogramms, weil er die meisten FreeRTOS-Tasks gebaut hat) → **13**.
- **Koray:** 10 Aufgaben. Ursprünglich 11 inklusive CLOUD-01. CLOUD-01 wurde zu Clemens verschoben, weil es reine Netzwerk-/HTTP-Arbeit ist und Koray mit Sensor, Joystick und dem kompletten Snake-Spiel sonst deutlich mehr Aufwand hätte. Die Snake-Tickets sind einzeln klein. Die Hauptverantwortung für Sheets (CLOUD-02) bleibt bei Koray. Ab 2026-11-24 zusätzlich INT-05 (Modus-Wechsel per Joystick) → **11**.
- **Verteilung 2026-11-24:** Ziel ist ungefähr gleich viele Tickets pro Person (±2) bei vergleichbarem Restaufwand. Noah hat mit LED-07 das größte offene Ticket, daher bekommt er weniger neue; Koray hat den kleinsten Restaufwand (GAME-04/05 nur Hardwaretest) und könnte bei Bedarf zusätzlich eine Sensor-Anzeige übernehmen. INT-01–03, INT-06 und DOC-01 gehören allen und zählen nicht pro Person. Deadlines der neuen Tickets im Team festlegen, die Phasen 1–4 sind vorbei.

## Done

| Punkt | Nachweis |
|---|---|
| Joystick-Klasse implementiert (Taster kurz/lang, X/Y-Rohwerte) | `Software/class.cpp` |
| FreeRTOS-Test mit drei Tasks (A 2 s, B 3 s, C 5 s), erfolgreich auf echter ESP32-Hardware ausgeführt | `Software/FreeRTOS_ABC/FreeRTOS_ABC.ino` |
| Erstes XY→LED-Mapping implementiert (Platzhalter für LED 0, siehe LED-01) | `Software/LedMatrix/LedMatrix.h` |
| Host-Test für XY-Mapping erfolgreich | `Software/tests/test_ledmatrix.cpp` |
| GitHub-Repository eingerichtet | `eisman07/PixelBoard` |
| Context-Engineering-Struktur vorhanden | `AGENTS.md`, `docs/` |
| NET-01: WLAN-Standalone-Test auf ESP32 bestanden (10.11.2026) | `Software/WLAN_Test/`, `docs/TESTS.md` |
| TIME-01: NTP-Uhrzeit mit CET/CEST auf ESP32 bestanden (10.11.2026) | `Software/NTP_Test/`, `docs/TESTS.md` |
| WEATHER-01: Wetter-API Open-Meteo festgelegt (10.11.2026) | `docs/WEATHER_API.md` |
| WEATHER-02: Außentemperatur vom ESP32 abgerufen (10.11.2026) | `Software/Weather_Test/`, `docs/TESTS.md` |
| WEATHER-03: Robuster Wetter-Parser, 24 Host-Tests bestanden (10.11.2026) | `Software/Weather_Test/WetterParser.h`, `Software/tests/test_wetterparser.cpp` |
| NET-02: Nicht blockierender WLAN-Reconnect mit wachsender Wartezeit, 17 Host-Tests + Hardwaretest (10.11.2026) | `Software/WLAN_Reconnect/`, `docs/TESTS.md` |
| WEATHER-04: WeatherTask (FreeRTOS) mit Mutex-geschützten Wetterdaten, Ausfall blockiert Anzeige nicht (10.11.2026) | `Software/WeatherTask/`, `docs/TESTS.md` |
| TIME-02: TimeTask (FreeRTOS), Uhrzeit per Mutex für andere Tasks, NTP-Abgleich nur alle 60 min (10.11.2026) | `Software/TimeTask/`, `docs/TESTS.md` |
| CLOUD-01: Testwerte vom ESP32 per Apps-Script-Web-App ins Google Sheet, Sende-Funktion für CLOUD-02 (10.11.2026) | `Software/Sheets_Test/`, `docs/SHEETS.md` |
| SENSOR-01/02: DHT22 an GPIO 13 bestätigt, Temperatur/Feuchte plausibel (17.11.2026) | `Software/DHT22_Test/`, `docs/HARDWARE.md`, `docs/TESTS.md` |
| JOY-01/02: Joystick 0–4095, Achsen, kurz/lang, Richtungen mit Rückfeder-Sperre auf Hardware (17.11.2026) | `Software/Joystick/`, `docs/HARDWARE.md`, `docs/TESTS.md` |
| CLOUD-02: DHT22-Werte alle 10 min ins Blatt `dht22`, auf ESP32 bestätigt (17.11.2026) | `Software/SensorSheets/`, `docs/SHEETS.md`, `docs/TESTS.md` |
| GAME-01: Snake-Datenmodell (32×16, Ringpuffer, Bewegung, Umkehrsperre), Host-Tests bestanden (17.11.2026) | `Software/Snake/SnakeSpiel.h`, `Software/tests/test_snake.cpp` |
| GAME-02: Futter auf freien Feldern, Fressen, Wachstum (17.11.2026) | `Software/Snake/SnakeSpiel.h`, `Software/tests/test_snake.cpp` |
| GAME-03: Wand-/Selbstkollision, Game Over (17.11.2026) | `Software/Snake/SnakeSpiel.h`, `Software/tests/test_snake.cpp` |
| LED-07: DisplayTask (FreeRTOS), Module zeichnen über `DisplayTask::zeichne()` in ein Mutex-geschütztes Bild, kein Busy-Loop, auf der Matrix getestet (24.11.2026) | `Software/LedMatrix/DisplayTask.h/.cpp`, `Software/DisplayTaskDemo/`, `docs/TESTS.md` |
| LED-02: XY-Mapping auf der Matrix bestätigt – Ecken, Panelübergang Zeile 7/8, Spalte, Diagonale (24.11.2026) | `Software/LedEckenTest/`, `docs/TESTS.md` |
