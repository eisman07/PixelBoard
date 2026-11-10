# Tests

## WEATHER-01/02 Wetter-API und Standalone-Test (2026-11-10)

- **Ausgeführt und bestanden:** `curl` auf den Open-Meteo-Endpoint (siehe `docs/WEATHER_API.md`) vom Mac: JSON mit `current.temperature_2m` = 12.0 °C; HTTP-Variante liefert ebenfalls Status 200.
- **Ausgeführt und bestanden:** `Software/Weather_Test/Weather_Test.ino` kompiliert ohne Warnungen (`--warnings all`, ESP32-Core 3.3.8, 1037304 Bytes = 79 % Flash), Upload auf ESP32.
- **Ausgeführt und bestanden:** Serieller Monitor: vollständige JSON-Antwort und „Aussentemperatur: 12.0 °C“ (Messzeit 13:45), deckungsgleich mit dem `curl`-Wert.
- **Nicht ausgeführt:** Fehlerfälle (kein WLAN, HTTP-Fehler, Antwort ohne `temperature_2m`) – Fehlerausgaben sind im Code vorhanden, robustes Parsen ist WEATHER-03. Startmeldungen nach dem Upload nicht mitgeschnitten (Monitor erst nach dem Start geöffnet).
- Einschränkungen: TLS ohne Zertifikatsprüfung (`setInsecure()`); Standort Innsbruck ist `VERMUTUNG`.

## TIME-01 NTP-Standalone-Test (2026-11-10)

- **Ausgeführt und bestanden:** `Software/NTP_Test/NTP_Test.ino` kompiliert ohne Warnungen (`--warnings all`, ESP32-Core 3.3.8), Upload auf ESP32.
- **Ausgeführt und bestanden:** Serieller Monitor: „Tuesday, 10.11.2026 13:37:49 CET (Sommerzeit: nein)“ jede Sekunde; Mac-Uhr zur selben Zeit 13:37:51 CET (Differenz = Auslese-Verzögerung). Zeit kommt per NTP (`pool.ntp.org`), keine fest kodierte Zeit.
- **Ausgeführt, fehlgeschlagen → behoben:** Erster Lauf meldete „FEHLER: Keine Zeit vom NTP-Server erhalten“ nach 10 s, Zeit kam kurz danach. Timeout auf 30 s erhöht; Startmeldungen des zweiten Laufs nicht mitgeschnitten, Zeitausgabe korrekt.
- **Ausgeführt und bestanden (Host):** POSIX-Regel `CET-1CEST,M3.5.0,M10.5.0/3` mit macOS `date` an den Umstellzeitpunkten 2026 geprüft (29.03. 01:59:59 CET → 03:00:00 CEST, 25.10. 02:59:59 CEST → 02:00:00 CET, 01.07. CEST). Auf dem ESP32 nur Winterzeit beobachtet.
- Annahme: Zeitzone Österreich (CET/CEST) – nicht in den Anforderungen festgelegt.

## NET-01 WLAN-Standalone-Test (2026-11-10)

- **Ausgeführt und bestanden:** `arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all` (CLI aus Arduino IDE, ESP32-Core 3.3.8) für `Software/WLAN_Test/WLAN_Test.ino` mit Platzhalter-`secrets.h` aus der Vorlage: keine Warnungen, 890628 Bytes (67 %) Flash.
- **Ausgeführt und bestanden:** `git check-ignore Software/WLAN_Test/secrets.h` → ignoriert durch `.gitignore`.
- **Ausgeführt und bestanden:** Upload auf ESP32 über `/dev/cu.usbserial-0001` (Hash verifiziert).
- **Ausgeführt, fehlgeschlagen:** Verbindung mit Hotspot (erste, nicht existierende SSID) – wiederholt „FEHLER nach 15000 ms: Getrennt (Status 6)“; Fehlererkennung funktioniert, Ursache `UNBEKANNT` (VERMUTUNG: Hotspot nicht aktiv/sichtbar oder nicht 2,4 GHz).
- **Ausgeführt, fehlgeschlagen (2026-11-10, Handy-Hotspot):** ESP32 startet in Schleife neu, „E BOD: Brownout detector was triggered“ direkt nach „NET-01 WLAN-Test gestartet“ (beim Einschalten des Funkmoduls). VERMUTUNG: USB-Stromversorgung (Kabel/Port/Hub) zu schwach.
- **Ausgeführt, fehlgeschlagen:** Erneuter Versuch sowie Versuch mit `WiFi.setTxPower(WIFI_POWER_8_5dBm)` – Brownout bleibt (danach wieder entfernt). Beim ersten Lauf (nicht existierende SSID) trat kein Brownout auf; Unterschied `UNBEKANNT`.
- **Ausgeführt, bestanden:** Mit neuem USB-Kabel direkt am Mac kein Brownout mehr (Ursache war Kabel/Versorgung). Netz-Scan liefert 10 Netze (2,4 GHz).
- **Ausgeführt, fehlgeschlagen:** Hotspot nicht in der Scan-Liste → „Getrennt (Status 6)“. VERMUTUNG: Hotspot nicht aktiv oder nicht im 2,4-GHz-Band.
- **Ausgeführt und bestanden (2026-11-10):** Nach Aktivieren des Handy-Hotspots (2,4 GHz) Serieller Monitor: „Status: VERBUNDEN, IP 172.20.10.2, -44 dBm“ alle 5 s, stabil. Fehlerfall (Netz nicht verfügbar) zuvor erkannt und gemeldet („FEHLER … Getrennt (Status 6)“, neuer Versuch).
- **Nicht ausgeführt:** Fehlerfall mit sichtbarem Netz und falschem Passwort. Hinweis: ESP32-Core 3.3.8 meldet nicht gefundene SSID als Status 6 „Getrennt“, nicht als „SSID nicht gefunden“.

## Baugruppe aus PR #6 (2026-11-03)

- **Ausgeführt und bestanden:** `Hardware/Pixelboard/pixelboard.asm` byteweise identisch mit `origin/pr/6:Hardware/Pixelboard/pixelboard.asm` aus `0351b67` (SHA-256 `c2059feb…`). Diff gegen main: nur diese CAD-Datei geändert. Alle 10 enthaltenen Bauteilnamen als `.prt` in `Hardware/Pixelboard/` getrackt.
- **Ausgeführt und bestanden:** `python3 -m unittest discover -s scripts/tests`, 28 Tests auf macOS; `scripts/check_cad.py --base d32bfa3` auf einem Testcommit des Stands.
- **Ausgeführt und bestanden:** Simulation von `prepare_cad.py` (Hook) auf Clemens' Rechner: Ziel bleibt unverändert, weil Noahs Stand lokal als `pixelboard.asm.7` abgelegt wurde (sonst hätte eine ältere lokale Revision das Ziel überschrieben).
- **Nicht ausgeführt:** Öffnen der Baugruppe in Creo und Prüfung ihrer Bauteilreferenzen.

## Creo-Baugruppen (2026-10-20)

- **Ausgeführt und bestanden:** `python3 -m unittest discover -s scripts/tests -v`, 28 Tests auf macOS. Vier neue Tests prüfen `.asm.9` gegen `.asm.10`, `.ASM`, gezieltes Staging, echten Hook-Commit, Archivschutz sowie Ablehnung nummerierter/Annahme fester Baugruppen in der PR-Prüfung. Der vorhandene Ignore-Test prüft zusätzlich `.asm.N`.
- **Ausgeführt und bestanden:** `pixelboard.asm` byteweise identisch mit der höchsten vorhandenen lokalen Quelle `pixelboard.asm.5`. SHA-256 und Änderungszeiten aller 39 nummerierten CAD-Originale unverändert; keine vorhandene getrackte CAD-Datei verändert. Ein weiterer Vorbereitungslauf schreibt das Baugruppenziel nicht neu.
- **Nicht ausgeführt:** Öffnen der Baugruppe in Creo und Prüfung ihrer Bauteilreferenzen sowie lokale Tests unter Windows/Linux.

Betroffene Anforderungen: CAD-001 bis CAD-008. Regeln: `CAD_WORKFLOW.md`.

## CAD-Integration und Archivschutz (2026-10-20)

- **Ausgeführt und bestanden:** Alle 24 Tests mit `python3 -m unittest discover -s scripts/tests -v` auf macOS. Enthält die ursprünglichen 19 Tests sowie fünf neue Regressionstests.
- **Bestanden:** Unveränderte getrackte Quellen setzen einen ausgewählten festen Stand nicht zurück; neue lokale Versionen mit kleinerer Nummer als ein Archiv bleiben verarbeitbar; bearbeitete und gestagte alte Quellen bleiben zulässig.
- **Bestanden:** Echter Software-Commit mit installiertem Hook lässt einen ausgewählten CAD-Stand trotz vorhandener archivierter Quelle unverändert.
- **Ausgeführt und bestanden:** Zehn importierte feste CAD-Dateien byteweise mit den ausgewählten Dateien aus `noah:0306626` und `koray:fbed383` verglichen; `gitter.prt` byteweise unverändert gegenüber `main:442518f`.
- **Ausgeführt und bestanden:** `python3 scripts/check_cad.py --base origin/main` auf dem Integrationscommit. Anschließend frischer temporärer Clone dieses Commits: `prepare_cad.py --stage` lässt Arbeitsbaum und Index vollständig unverändert.
- **Nicht ausgeführt:** Fachliche Prüfung der Modelle in Creo und Tests der neuen Archivregel unter Windows/Linux. GitHub-PR-Prüfung steht beim Vorbereiten dieses Nachweises noch aus.

Auswahl und Herkunft aller Bauteile: `INTEGRATION_REVIEW.md`. Betroffene Anforderungen: CAD-001 bis CAD-007.

## CAD-Workflow (2026-10-20)

- **Ausgeführt und bestanden:** `python3 -m unittest discover -s scripts/tests -v` mit Python 3.14.4 und Git 2.45.1 auf macOS: 19 Tests in temporären Verzeichnissen/Git-Repositories.
- **Bestanden:** Numerische Auswahl `.10` vor `.9`, getrennte Bauteile und Verzeichnisse, Großschreibung `.PRT`, fehlende Quellen bzw. Verzeichnisse, Inhaltsänderungen gleicher Größe, Erhalt unveränderter Ziel-Zeitstempel.
- **Bestanden:** Verschwundene Quelldatei und simulierter Kopierfehler lassen bestehende Ziele intakt; temporäre Dateien werden aufgeräumt. Symlink-Ziele werden zurückgewiesen.
- **Bestanden:** Ohne `--stage` kein Staging; mit `--stage` ausschließlich vorbereitete CAD-Ziele zusätzlich im Index, auch nach vorheriger Vorbereitung. Unveränderte Indexstände werden nicht neu gestagt.
- **Bestanden:** Echte Commits mit installiertem Hook nehmen CAD-Ziele auf, lassen andere ungestagte Dateien ungestagt und brechen bei Kopier-/Ziel- sowie `git add`-Fehlern ab. Wiederholung nach abgebrochenem Commit erfolgreich.
- **Bestanden:** Git benötigt bei einem anfangs leeren Index besondere Behandlung; CAD-only-Hook-Test mit `--allow-empty`, regulärer Commit mit bereits gestagter Datei separat getestet. Empfohlener CAD-only-Ablauf: zuerst Skript mit `--stage`, siehe `CAD_WORKFLOW.md`.
- **Bestanden:** `.gitignore` erhält getrackte Altdateien. PR-Prüfung erlaubt unveränderte Altbestände und feste `.prt`-Namen, lehnt neue/geänderte nummerierte Dateien ab.
- **Ausgeführt und bestanden:** Vorbereitung im Projekt erzeugte `gitter.prt` aus `.18` sowie `eckteil.prt` aus `.12`; byteweise Zielvergleiche erfolgreich. SHA-256 und Änderungszeit aller 31 vorhandenen Originaldateien unverändert. Zweiter Lauf änderte weder Zielinhalt noch Ziel-Zeitstempel.
- **Ausgeführt:** Lokaler Hook mit `core.hooksPath=.githooks` eingerichtet; keine Projekt-Commits oder Pushes im Rahmen dieser Implementierung.
- **Nicht ausgeführt:** Tests unter Windows/Linux, Ausführung der Action auf GitHub und fachliches Öffnen der CAD-Dateien in Creo. Die Action führt die Tests künftig auf Ubuntu bei Pull Requests aus.

Anforderungen: CAD-001 bis CAD-006 in `REQUIREMENTS.md`. Einrichtung und Grenzen: `CAD_WORKFLOW.md`.

## Vorhandenes Testprogramm

`Software/class.cpp` enthält ein einfaches Arduino-Testprogramm. Es ruft `aktualisiere()` in `loop()` auf, gibt erkannte kurze beziehungsweise lange Tastendrücke sofort aus und meldet die gespeicherten X- und Y-Werte alle 500 ms über `Serial`.

## Ausgeführte Prüfungen

- **Ausgeführt:** Projektstruktur und vorhandene Dateien statisch untersucht.
- **Ausgeführt:** `Software/class.cpp` vollständig gelesen und die Zustandslogik nachvollzogen.
- **Ausgeführt:** `Software/Mitschrift.docx` textuell ausgewertet.
- **Bestanden:** Die erweiterte Datei wurde mit `g++ -std=c++11 -Wall -Wextra -Wpedantic -fsyntax-only` und minimalen Arduino-Schnittstellen-Stubs ohne Warnungen syntaktisch geprüft.
- **Bestanden:** Ein Host-seitiger Verhaltenstest mit simulierten Arduino-Funktionen prüfte GPIO 14 und `INPUT_PULLUP`, das Einlesen und Speichern der X-/Y-Rohwerte über GPIO 34/35, ein einmaliges Kurz-Ereignis sowie ein einmaliges Lang-Ereignis ab 1000 ms.
- **Bestanden:** Statischer Anforderungsabgleich für Konstruktorpins, Update-Reihenfolge, `analogRead()`, gespeicherte Rohwerte, Getter, Tasterzeiten und Testpins.
- **Nicht ausgeführt:** Kompilierung mit einer ESP32-Arduino-Toolchain, da im Projekt weder Boarddefinition und Build-Konfiguration noch `arduino-cli` oder PlatformIO vorhanden sind.
- **Nicht ausgeführt:** Hardwaretest am ESP32.

## FreeRTOS und LED-Mapping (2026-09-29)

- **Bestanden:** `FreeRTOS_ABC` mit `arduino-cli compile --fqbn esp32:esp32:esp32` (ESP32-Core 3.3.8, generisches Board, da Boardvariante `UNKNOWN`) ohne Fehler gebaut.
- **Nicht ausgeführt:** A/B/C-Ausgabe auf echter Hardware.
- **Bestanden:** Host-Test `Software/tests/test_ledmatrix.cpp` (Ecken, Zickzack-Übergang, Panelübergang, Grenzen, Eindeutigkeit aller 512 Indizes). Gilt nur für die Platzhalter-Lage von LED 0.
- **Nicht ausgeführt:** Mapping-Test an den echten Panels.
- **Geplant:** Einzelne Pixel (0,0), (31,0), (0,15), (31,15) an der Hardware leuchten lassen, um LED 0 und Drehung zu bestätigen.

## Geplante Tests für die spätere Erweiterung

- **Geplant:** Taster im Ruhezustand liefert kein Ereignis.
- **Geplant:** Kurzer Tastendruck liefert genau ein Kurz-Ereignis.
- **Geplant:** Langer Tastendruck liefert genau ein Lang-Ereignis und anschließend kein Kurz-Ereignis.
- **Geplant:** Kontaktprellen erzeugt keine zusätzlichen Druckereignisse im Rahmen der bestehenden Entprelllogik.
- **Geplant:** Verhalten exakt an der Langdruck-Zeitgrenze prüfen.
- **Geplant:** Überlauf von `millis()` berücksichtigen beziehungsweise testen.
- **Geplant:** X- und Y-ADC-Werte unabhängig voneinander einlesen.
- **Geplant:** Rohe X- und Y-Werte an verschiedenen Joystickstellungen seriell beobachten.
- **Geplant:** Pinbelegung GPIO 14, 34 und 35 am realen ESP32 prüfen.
