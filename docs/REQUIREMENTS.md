# Anforderungen

## Bestätigte Anforderungen

- **REQ-001:** Die bestehende Tasterfunktion muss erhalten bleiben.
- **REQ-002:** Die Klasse muss keinen, einen kurzen und einen langen Tastendruck unterscheiden können.
- **REQ-003:** Der Joystick besteht aus einem Taster sowie je einem Potentiometer für die X- und Y-Achse.
- **REQ-004:** Die X-Achse muss über einen ADC-Kanal eingelesen und als X-Wert bereitgestellt werden.
- **REQ-005:** Die Y-Achse muss über einen zweiten ADC-Kanal eingelesen und als Y-Wert bereitgestellt werden.
- **REQ-006:** Taster und beide Achsen sollen in einer gemeinsamen, sauberen Joystick-Klasse zusammengefasst werden.
- **REQ-007:** Taster-, X- und Y-Pin müssen der Klasse über den Konstruktor übergeben werden.
- **REQ-008:** `aktualisiere()` muss zuerst den Taster und danach X und Y mit `analogRead()` einlesen und die Achsenwerte intern speichern.
- **REQ-009:** `getX()` und `getY()` müssen die zuletzt gespeicherten rohen ADC-Werte zurückgeben.
- **REQ-010:** Die Achsenwerte dürfen zunächst nicht kalibriert, normalisiert, um eine Totzone ergänzt, am Mittelpunkt korrigiert oder invertiert werden.
- **REQ-011:** Die vorhandenen Zeitwerte von 50 ms für die Entprellung und 1000 ms bis zum langen Tastendruck müssen erhalten bleiben.
- **REQ-012:** Das Testprogramm muss für den eingebauten Joystick GPIO 14 als Taster, GPIO 34 als X-Achse und GPIO 35 als Y-Achse verwenden.
- **REQ-013:** Das Testprogramm muss X, Y, kurze Tastendrücke und lange Tastendrücke seriell überprüfbar machen, ohne die Achsenwerte unnötig häufig auszugeben.

## Festgelegte Schnittstelle

- Die Klasse heißt `Joystick`.
- Die bestehenden deutschen Tastermethoden `istGedrueckt()`, `wurdeGedrueckt()` und `wurdeLangeGedrueckt()` bleiben erhalten.
- Die Achsenzugriffe heißen `getX()` und `getY()`.
- Die bestehende Kurz-/Langdruck-Semantik bleibt einschließlich ihrer dokumentierten Einschränkungen unverändert.

## CAD-Workflow (Nutzerauftrag vom 2026-10-20)

- **CAD-001:** Je Verzeichnis und Basisname muss die höchste numerische zulässige `*.prt.N`-Version auf den festen `.prt`-Namen kopiert werden; Originale bleiben erhalten. Schutz bereits ausgewählter Stände: siehe CAD-007.
- **CAD-002:** Unveränderte Zieldateien dürfen nicht neu geschrieben werden. Fehlende Quellen dürfen keine bestehenden Ziele löschen.
- **CAD-003:** `--stage` und der Pre-Commit-Hook dürfen ausschließlich vorbereitete CAD-Ziele zusätzlich stagen; Fehler müssen den Commit abbrechen.
- **CAD-004:** Nummerierte Creo-Dateien müssen für neue Git-Aufnahmen ignoriert werden. Bereits getrackte Dateien dürfen ohne gesonderte Freigabe nicht entfernt werden.
- **CAD-005:** Eine PR-Prüfung muss automatisierte CAD-Tests ausführen und neue bzw. geänderte nummerierte Dateien zurückweisen; unveränderte Altbestände bleiben erlaubt.
- **CAD-006:** Die einmalige Hook-Einrichtung muss für macOS und Windows dokumentiert sein. Es erfolgen keine automatischen Pushes.
- **CAD-007:** Ein ausdrücklich ausgewählter gemeinsamer `.prt`-Stand darf nicht durch unveränderte getrackte Altversionen zurückgesetzt werden. Bei einer bereits in `HEAD` enthaltenen festen Datei gelten unveränderte, in `HEAD` enthaltene nummerierte Dateien als Archiv. Neue oder bearbeitete Quellen bleiben zulässig. Hintergrund und Auswahl: `INTEGRATION_REVIEW.md`.
- **CAD-008:** Beim Hochladen lokaler Creo-Baugruppen gelten CAD-001 bis CAD-007 entsprechend für `*.asm.N` und feste `.asm`-Namen. Nummerierte Baugruppen bleiben lokal, werden ignoriert und dürfen nicht neu in PRs aufgenommen werden.

## Quelle

Die bestätigten Anforderungen stammen aus den aktuellen Aufgabenstellungen und aus `Software/Mitschrift.docx`.
