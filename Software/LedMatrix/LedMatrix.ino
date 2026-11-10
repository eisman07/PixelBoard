#include "LedDisplay.h"
#include "LedMatrix.h"
#include "LedScroller.h"
#include "LedText.h"

// Beide Panels sind einzeln an GPIO 25 und GPIO 26 angeschlossen.
static const char LAUFTEXT[] = "PIXELBOARD";
static const unsigned long SCHRITT_INTERVALL_MS = 100;
static LedScroller::Laufschrift lauftext;

void setup() {
  LedDisplay::begin();
  const int displayHoehe = LedMatrix::HOEHE;
  const int textY = (displayHoehe - LedText::ZEICHEN_HOEHE) / 2;
  lauftext.starte(LAUFTEXT, displayHoehe, textY, SCHRITT_INTERVALL_MS);
}

void loop() {
  const bool neuerFrame = lauftext.aktualisiere(millis(), [](int x, int y, bool an) {
    LedDisplay::setPixel(x, y, an ? CRGB::White : CRGB::Black);
  });
  if (neuerFrame) LedDisplay::show();
  delay(1);
}
