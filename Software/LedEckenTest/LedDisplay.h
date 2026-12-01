#ifndef LED_DISPLAY_H
#define LED_DISPLAY_H

#include <FastLED.h>

namespace LedDisplay {

  void begin();
  void beginSinglePanel();
  void clear();
  void setPixel(int x, int y, const CRGB &farbe);
  void show();

}

#endif
