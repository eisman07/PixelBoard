#include "LedDisplay.h"
#include "LedMatrix.h"

// GRB ist nur der konfigurierbare Startwert. Die tatsächliche Farbreihenfolge
// der Panels ist laut docs/HARDWARE.md noch nicht bestätigt. Die Demo nutzt
// Weiss, dessen Ausgabe von der Kanalreihenfolge unabhängig ist.
#ifndef PIXELBOARD_LED_COLOR_ORDER
#define PIXELBOARD_LED_COLOR_ORDER GRB
#endif

namespace LedDisplay {

  static CRGB leds[LedMatrix::ANZAHL_LEDS];

  void begin() {
    FastLED.addLeds<WS2812, 25, PIXELBOARD_LED_COLOR_ORDER>(
      leds, 0, LedMatrix::LEDS_PRO_PANEL
    );
    FastLED.addLeds<WS2812, 26, PIXELBOARD_LED_COLOR_ORDER>(
      leds, LedMatrix::LEDS_PRO_PANEL, LedMatrix::LEDS_PRO_PANEL
    );
    FastLED.setBrightness(32);
    clear();
    show();
  }

  // Einzelpanel-Test: oberes 8x32-Panel an GPIO 25.
  void beginSinglePanel() {
    FastLED.addLeds<WS2812, 25, PIXELBOARD_LED_COLOR_ORDER>(
      leds, 0, LedMatrix::LEDS_PRO_PANEL
    );
    FastLED.setBrightness(32);
    clear();
    show();
  }

  void clear() {
    fill_solid(leds, LedMatrix::ANZAHL_LEDS, CRGB::Black);
  }

  void setPixel(int x, int y, const CRGB &farbe) {
    const int index = LedMatrix::xyZuIndex(x, y);
    if (index != LedMatrix::UNGUELTIG) {
      leds[index] = farbe;
    }
  }

  void show() {
    FastLED.show();
  }

}
