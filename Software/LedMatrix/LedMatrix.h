#ifndef LED_MATRIX_H
#define LED_MATRIX_H

// Zentrale Umrechnung von logischen (x, y)-Koordinaten in LED-Indizes.
// Nur diese Datei kennt die physische Verkabelung der beiden 8x32-WS2812-Panels.
// Sie ist absichtlich unabhängig von FastLED, damit sie auch am PC getestet werden kann.
//
// Logisches Koordinatensystem: (0, 0) = links oben, x nach rechts, y nach unten.
// LED-Puffer: Index 0..255 = oberes Panel (GPIO 25), 256..511 = unteres Panel (GPIO 26).
// Mit FastLED z. B.:
//   CRGB leds[LedMatrix::ANZAHL_LEDS];
//   FastLED.addLeds<WS2812, 25, GRB>(leds, 0, LedMatrix::LEDS_PRO_PANEL);
//   FastLED.addLeds<WS2812, 26, GRB>(leds, LedMatrix::LEDS_PRO_PANEL, LedMatrix::LEDS_PRO_PANEL);
//   leds[LedMatrix::xyZuIndex(x, y)] = farbe;   // entspricht setPixel(x, y, farbe)

namespace LedMatrix {

  // TODO: Bestätigen, dass die Panels mit der langen Seite (32 LEDs) waagrecht montiert sind.
  const int PANEL_BREITE = 32;
  const int PANEL_HOEHE = 8;
  const int ANZAHL_PANELS = 2;   // übereinander: oben GPIO 25, unten GPIO 26

  const int BREITE = PANEL_BREITE;
  const int HOEHE = PANEL_HOEHE * ANZAHL_PANELS;
  const int LEDS_PRO_PANEL = PANEL_BREITE * PANEL_HOEHE;
  const int ANZAHL_LEDS = LEDS_PRO_PANEL * ANZAHL_PANELS;
  const int UNGUELTIG = -1;

  // TODO: Physische Position von LED 0 am OBEREN Panel bestätigen (Blick auf die LED-Seite).
  // Die Werte sind Platzhalter, NICHT an der Hardware geprüft.
  // Das untere Panel ist um 180° gedreht, seine Lage folgt daraus automatisch.
  const bool LED0_RECHTS = false;  // false: LED 0 in der linken Spalte
  const bool LED0_UNTEN = false;   // false: LED 0 in der oberen Zeile, erste Spalte läuft nach unten

  // Index innerhalb eines Panels für panel-lokale Koordinaten in der Orientierung des oberen Panels.
  inline int panelIndex(int px, int py) {
    int spalte = LED0_RECHTS ? (PANEL_BREITE - 1 - px) : px;
    int zeile = LED0_UNTEN ? (PANEL_HOEHE - 1 - py) : py;
    // Vertikales Zickzack: gerade Spalten laufen von LED 0 weg, ungerade zurück.
    if (spalte % 2 == 1) {
      zeile = PANEL_HOEHE - 1 - zeile;
    }
    return spalte * PANEL_HOEHE + zeile;
  }

  // Liefert den Index im gemeinsamen LED-Puffer oder UNGUELTIG außerhalb der Matrix.
  inline int xyZuIndex(int x, int y) {
    if (x < 0 || x >= BREITE || y < 0 || y >= HOEHE) {
      return UNGUELTIG;
    }

    int panel = y / PANEL_HOEHE;
    int px = x;
    int py = y % PANEL_HOEHE;

    // TODO: Bestätigen, dass das UNTERE Panel das um 180° gedrehte ist.
    if (panel == 1) {
      px = PANEL_BREITE - 1 - px;
      py = PANEL_HOEHE - 1 - py;
    }

    return panel * LEDS_PRO_PANEL + panelIndex(px, py);
  }

}

#endif
