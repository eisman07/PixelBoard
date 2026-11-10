# Tests

## Laufschrift (2026-11-10)

- **Ausgeführt und bestanden:** Host-Test `g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledscroller.cpp -o /tmp/pixelboard_test_ledscroller && /tmp/pixelboard_test_ledscroller` im Verzeichnis `Software/tests`. Prüft Start/Stop, Eintritt am Rand, Pixelintervall, Weiterscrollen und ungültige Eingaben.
- **Ausgeführt und bestanden:** Regressionstests `test_ledtext.cpp` und `test_ledmatrix.cpp` mit denselben Compileroptionen.
- **Ausgeführt und bestanden:** Arduino-IDE-Build für ESP32 Dev Module; die Laufschrift wurde auf den ESP32 geladen.
- **Bestanden laut Nutzer:** „PIXELBOARD“ läuft auf beiden separat angeschlossenen 8×32-Panels (GPIO 25 und GPIO 26).
- **Noch nicht ausgeführt:** Systematischer Test der Matrixecken (LED-02); Panelübergang und physische LED-Orientierung sind im folgenden LED-01-Test bestätigt.

## Physische LED-Matrix (LED-01, 2026-11-10)

- **Ausgeführt:** Hardwarediagnose leuchtete LED 0 rot und LED 1 grün auf jedem Panel.
- **Bestanden laut Nutzer:** Auf beiden Panels liegt LED 0 oben links und LED 1 direkt darunter. Beide Panels sind gleich ausgerichtet; die frühere Annahme einer 180°-Drehung des unteren Panels wurde verworfen.
- **Bestanden laut Nutzer:** Nach Anpassung von `LedMatrix::xyZuIndex()` läuft „PIXELBOARD“ aufrecht über beide Panels; die zusammengesetzte Anordnung ist 32×16.
- **Ausgeführt und bestanden:** Host-Tests `test_ledmatrix.cpp` und `test_ledscroller.cpp` nach der Mappingkorrektur.
- **Noch offen (LED-02):** Einzelne Eckpixel und die XY-Zuordnung am Panelübergang systematisch prüfen.

## LED-Schrift (2026-11-10)

- **Ausgeführt und bestanden:** Host-Test `g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledtext.cpp -o /tmp/pixelboard_test_ledtext && /tmp/pixelboard_test_ledtext` im Verzeichnis `Software/tests`. Prüft das 3×5-Muster für `A`, Kleinbuchstaben-Umwandlung, Ziffern, Textposition, leeren/null Text und Ausgabe über `LedMatrix::xyZuIndex()`.
- **Ausgeführt und bestanden:** Bestehender Host-Test `g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledmatrix.cpp -o /tmp/pixelboard_test_ledmatrix && /tmp/pixelboard_test_ledmatrix`.
- **Ausgeführt und bestanden:** Arduino-IDE-Build mit ESP32 Dev Module und FastLED 3.10.9. Die Arduino-IDE meldete 346391 Byte Flash und 25264 Byte RAM.
- **Ausgeführt und bestanden:** Upload auf `/dev/cu.usbserial-0001`; 346544 Byte geschrieben, Hash verifiziert.
- **Ausgeführt und bestanden:** Nutzer bestätigte, dass „PIXEL“ auf einem einzelnen 8×32-Panel an GPIO 25 angezeigt wird.
- **Bei diesem früheren Texttest nicht ausgeführt:** Test des zweiten Panels und der vollständigen Geometrie; dies wurde später im LED-01-Hardwaretest nachgeholt. Der systematische Eckpixel-/Mappingtest bleibt LED-02.

## LED-Hardwareadapter und Demo (2026-11-10)

- `Software/LedMatrix/LedDisplay.cpp` bindet FastLED an GPIO 25/26 an und stellt `setPixel(x, y, farbe)` über `LedMatrix::xyZuIndex()` bereit. `Software/LedMatrix/LedMatrix.ino` verwendet für den Einzelpanel-Test nur GPIO 25 und zeichnet „PIXEL“ weiss zentriert auf 8×32 Pixel.
- **Fehlgeschlagene Vorversuche:** Mehrere Uploads brachen zunächst mit `Packet content transfer stopped` bzw. `exit status 2` ab. Der erfolgreiche Upload gelang bei 115200 Baud, nachdem BOOT während der IDE-Anzeige „Connecting…“ gedrückt gehalten wurde.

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
