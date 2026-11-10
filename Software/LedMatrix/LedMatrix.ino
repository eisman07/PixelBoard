#include "LedDisplay.h"
#include "LedMatrix.h"
#include "LedScroller.h"
#include "LedText.h"

// Auf true lassen, solange nur ein Panel angeschlossen ist. Fuer die
// vollstaendige 32x16-Matrix auf false setzen und beide Panels verbinden.
static const bool EINZELPANEL_TEST = false;
static const char LAUFTEXT[] = "PIXELBOARD";
static const unsigned long SCHRITT_INTERVALL_MS = 100;
static LedScroller::Laufschrift lauftext;

void setup() {
  const int displayHoehe = EINZELPANEL_TEST ? LedMatrix::PANEL_HOEHE : LedMatrix::HOEHE;
  const int textY = (displayHoehe - LedText::ZEICHEN_HOEHE) / 2;

  if (EINZELPANEL_TEST) {
    LedDisplay::beginSinglePanel();
  } else {
    LedDisplay::begin();
  }

  lauftext.starte(LAUFTEXT, displayHoehe, textY, SCHRITT_INTERVALL_MS);
}

void loop() {
  const bool neuerFrame = lauftext.aktualisiere(millis(), [](int x, int y, bool an) {
    LedDisplay::setPixel(x, y, an ? CRGB::White : CRGB::Black);
  });
  if (neuerFrame) LedDisplay::show();
  delay(1);
}
