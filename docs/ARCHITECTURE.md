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

`Software/LedMatrix/LedMatrix.h` ist die einzige Stelle, die die LED-Verkabelung kennt. `LedMatrix::xyZuIndex(x, y)` rechnet logische Koordinaten ((0,0) links oben, 32 × 16) in einen Index eines gemeinsamen Puffers um (0–255 oberes Panel, 256–511 unteres Panel) und berücksichtigt Zickzack und 180°-Drehung. `Software/LedMatrix/LedDisplay.cpp` bindet FastLED an die bestätigten Datenpins GPIO 25 und GPIO 26 an; `LedDisplay::setPixel(x, y, farbe)` nutzt ausschließlich `xyZuIndex()` und ignoriert ungültige Koordinaten. Die WS2812-Farbreihenfolge ist noch UNKNOWN; sie kann über `PIXELBOARD_LED_COLOR_ORDER` überschrieben werden. Der Demo-Text ist weiss und damit von der Kanalreihenfolge unabhängig.

## LED-Schrift

`Software/LedMatrix/LedText.h` enthält eine eigene 3×5-Bitmap-Schrift für A–Z, 0–9 und die Zeichen Leerzeichen, Bindestrich, Unterstrich, Punkt, Doppelpunkt, Ausrufezeichen und Fragezeichen. Kleinbuchstaben werden als Großbuchstaben dargestellt; unbekannte Zeichen erscheinen als Fragezeichen. Ein Zeichen belegt drei Spalten und fünf Zeilen; zwischen Zeichen liegt eine leere Spalte.

`LedText::zeichneZeichen(x, y, zeichen, pixelWriter)` und `LedText::zeichneText(x, y, text, pixelWriter)` schreiben jeden logischen Pixel über den bereitgestellten Writer mit den Argumenten `(x, y, an)`. Der Aufrufer verbindet diesen Writer mit der zentralen Rendering-Schnittstelle bzw. `LedMatrix::xyZuIndex()`; `LedText` berechnet selbst keine physischen LED-Indizes und benötigt keine FastLED-Abhängigkeit. `zeichneText` gibt die X-Koordinate direkt hinter dem letzten Zeichen zurück (bei leerem/null Text die Start-X-Koordinate).

Entscheidung: eigene Bitmap-Schrift statt externer LED-Textbibliothek. Das hält den Renderer klein und host-testbar. Die Schrift zeichnet monochrom über boolesche Pixelzustände; der Aufrufer bestimmt die Farbe über `LedDisplay::setPixel()`.

`Software/LedMatrix/LedMatrix.ino` ist ein Arduino-Sketch und zeigt „PIXEL“ weiss zentriert auf einem einzelnen 8×32-Panel an GPIO 25. `LedDisplay::beginSinglePanel()` initialisiert nur dieses Panel. Für den Betrieb mit beiden Panels wird `LedDisplay::begin()` verwendet; es initialisiert GPIO 25 und GPIO 26 für die gesamte 32×16-Matrix. Am 10.11.2026 wurde der Sketch mit ESP32 Dev Module und FastLED 3.10.9 gebaut und hochgeladen; der Nutzer bestätigte die Anzeige auf einem Panel. Das zweite Panel und die vollständige 32×16-Geometrie sind noch nicht an Hardware geprüft.
