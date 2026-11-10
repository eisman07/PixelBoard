#include "LedDisplay.h"
#include "LedMatrix.h"
#include "LedText.h"

void setup() {
  // Einzelpanel-Test: ein 8x32-Panel mit DIN an GPIO 25.
  LedDisplay::beginSinglePanel();
  LedDisplay::clear();

  const char *text = "PIXEL";
  const int textBreite = 5 * LedText::ZEICHEN_BREITE + 4 * LedText::ZEICHEN_ABSTAND;
  const int x = (LedMatrix::BREITE - textBreite) / 2;
  const int y = (LedMatrix::PANEL_HOEHE - LedText::ZEICHEN_HOEHE) / 2;

  LedText::zeichneText(x, y, text, [](int px, int py, bool an) {
    LedDisplay::setPixel(px, py, an ? CRGB::White : CRGB::Black);
  });

  LedDisplay::show();
}

void loop() {
  delay(1000);
}
