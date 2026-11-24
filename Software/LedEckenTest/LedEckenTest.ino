// LED-02: XY-Mapping auf der echten 32x16-Matrix pruefen (Standalone, ohne FreeRTOS).
//
// Der Sketch zeigt nacheinander je 4 s lang ein Testbild und meldet seriell (9600 Baud),
// was zu sehen sein muss. Alle Pixel sind weiss (unabhaengig von der Farbreihenfolge).
//
//   1 ECKEN      – je 1 Pixel an (0,0), (31,0), (0,15), (31,15): ganz aussen in den 4 Ecken
//   2 ZEILE 7    – unterste Zeile des oberen Panels, durchgehend von links nach rechts
//   3 ZEILE 8    – oberste Zeile des unteren Panels, durchgehend von links nach rechts
//   4 SPALTE 15  – senkrechte Linie ueber beide Panels, ohne Luecke/Versatz am Uebergang
//   5 DIAGONALE  – (2y, y): von links oben nach rechts unten, gleichmaessige Treppe
//
// Gezeichnet wird nur ueber LedDisplay::setPixel() (zentrales Mapping in LedMatrix.h).
// Kopien (Arduino kompiliert nur den Sketch-Ordner; Gleichheit per cmp, docs/TESTS.md):
//   LedDisplay.h/.cpp, LedMatrix.h <- Software/LedMatrix/
//
// Bibliothek: FastLED. Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include "LedDisplay.h"
#include "LedMatrix.h"

const unsigned long PHASE_DAUER_MS = 4000;
const int ANZAHL_PHASEN = 5;

static const char *const PHASEN_NAME[ANZAHL_PHASEN] = {
  "ECKEN", "ZEILE 7", "ZEILE 8", "SPALTE 15", "DIAGONALE"
};
static const char *const PHASEN_ERWARTUNG[ANZAHL_PHASEN] = {
  "je 1 Pixel ganz aussen links oben, rechts oben, links unten, rechts unten",
  "unterste Zeile des OBEREN Panels komplett, 32 Pixel",
  "oberste Zeile des UNTEREN Panels komplett, 32 Pixel",
  "senkrechte Linie etwa in der Mitte ueber beide Panels, 16 Pixel ohne Luecke",
  "Treppe von ganz links oben nach rechts unten (endet bei x=30, y=15)"
};

void zeichnePhase(int phase) {
  const CRGB an = CRGB::White;
  LedDisplay::clear();
  switch (phase) {
    case 0:
      LedDisplay::setPixel(0, 0, an);
      LedDisplay::setPixel(LedMatrix::BREITE - 1, 0, an);
      LedDisplay::setPixel(0, LedMatrix::HOEHE - 1, an);
      LedDisplay::setPixel(LedMatrix::BREITE - 1, LedMatrix::HOEHE - 1, an);
      break;
    case 1:
    case 2: {
      const int y = (phase == 1) ? LedMatrix::PANEL_HOEHE - 1 : LedMatrix::PANEL_HOEHE;
      for (int x = 0; x < LedMatrix::BREITE; ++x) LedDisplay::setPixel(x, y, an);
      break;
    }
    case 3:
      for (int y = 0; y < LedMatrix::HOEHE; ++y) LedDisplay::setPixel(15, y, an);
      break;
    case 4:
      for (int y = 0; y < LedMatrix::HOEHE; ++y) LedDisplay::setPixel(2 * y, y, an);
      break;
  }
  LedDisplay::show();
}

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println();
  Serial.println("LED-02 Eckpixel-Test gestartet (Phasen je 4 s, wiederholt)");
  LedDisplay::begin();
}

void loop() {
  static int phase = -1;
  static unsigned long phaseStart = 0;
  const unsigned long jetzt = millis();

  if (phase < 0 || jetzt - phaseStart >= PHASE_DAUER_MS) {
    phase = (phase + 1) % ANZAHL_PHASEN;
    phaseStart = jetzt;
    zeichnePhase(phase);
    Serial.printf("[LED-02] Phase %d/%d %s: %s\n", phase + 1, ANZAHL_PHASEN,
                  PHASEN_NAME[phase], PHASEN_ERWARTUNG[phase]);
  }
  delay(10);
}
