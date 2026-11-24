#ifndef LED_TEXT_H
#define LED_TEXT_H

// Kleine 3x5-Bitmap-Schrift fuer die logische LED-Matrix.
// Die Ausgabe erfolgt ausschliesslich ueber einen vom Aufrufer bereitgestellten
// Pixel-Writer: writer(x, y, an). Dadurch kennt dieses Modul weder FastLED
// noch die physische Verdrahtung; der Writer kann zentral setPixel verwenden.

namespace LedText {

  const int ZEICHEN_BREITE = 3;
  const int ZEICHEN_HOEHE = 5;
  const int ZEICHEN_ABSTAND = 1;
  const int SCHRITTWEITE = ZEICHEN_BREITE + ZEICHEN_ABSTAND;

  // Je Bitmaske stehen die drei niederwertigen Bits fuer eine Pixelzeile
  // (Bit 2 links, Bit 0 rechts), von oben nach unten.
  inline unsigned char zeilenmaske(char zeichen, int zeile) {
    if (zeile < 0 || zeile >= ZEICHEN_HOEHE) return 0;

    if (zeichen >= 'a' && zeichen <= 'z') zeichen -= ('a' - 'A');

    static const unsigned char buchstaben[26][5] = {
      {7,5,7,5,5}, {6,5,6,5,6}, {7,4,4,4,7}, {6,5,5,5,6},
      {7,4,6,4,7}, {7,4,6,4,4}, {7,4,5,5,7}, {5,5,7,5,5},
      {7,2,2,2,7}, {1,1,1,5,7}, {5,5,6,5,5}, {4,4,4,4,7},
      {5,7,7,5,5}, {5,7,7,7,5}, {7,5,5,5,7}, {7,5,7,4,4},
      {7,5,5,7,1}, {7,5,7,6,5}, {7,4,7,1,7}, {7,2,2,2,2},
      {5,5,5,5,7}, {5,5,5,5,2}, {5,5,7,7,5}, {5,5,2,5,5},
      {5,5,2,2,2}, {7,1,2,4,7}
    };
    static const unsigned char ziffern[10][5] = {
      {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7},
      {5,5,7,1,1}, {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1},
      {7,5,7,5,7}, {7,5,7,1,7}
    };

    if (zeichen >= 'A' && zeichen <= 'Z') return buchstaben[zeichen - 'A'][zeile];
    if (zeichen >= '0' && zeichen <= '9') return ziffern[zeichen - '0'][zeile];

    switch (zeichen) {
      case ' ': return 0;
      case '-': return zeile == 2 ? 7 : 0;
      case '_': return zeile == 4 ? 7 : 0;
      case '.': return zeile == 4 ? 2 : 0;
      case ':': return (zeile == 1 || zeile == 3) ? 2 : 0;
      case '!': return zeile < 4 ? 2 : 0;
      case '?': {
        static const unsigned char muster[5] = {7,1,3,0,2};
        return muster[zeile];
      }
      default: {
        // Unbekannte Zeichen sichtbar als Fragezeichen ausgeben.
        static const unsigned char muster[5] = {7,1,3,0,2};
        return muster[zeile];
      }
    }
  }

  template <typename PixelWriter>
  inline void zeichneZeichen(int x, int y, char zeichen, PixelWriter pixel) {
    for (int dy = 0; dy < ZEICHEN_HOEHE; ++dy) {
      const unsigned char maske = zeilenmaske(zeichen, dy);
      for (int dx = 0; dx < ZEICHEN_BREITE; ++dx) {
        const bool an = (maske & (1 << (ZEICHEN_BREITE - 1 - dx))) != 0;
        pixel(x + dx, y + dy, an);
      }
    }
  }

  template <typename PixelWriter>
  inline int zeichneText(int x, int y, const char *text, PixelWriter pixel) {
    if (text == 0) return x;
    const int startX = x;
    while (*text != '\0') {
      zeichneZeichen(x, y, *text, pixel);
      x += SCHRITTWEITE;
      ++text;
    }
    return x == startX ? startX : x - ZEICHEN_ABSTAND;
  }

}

#endif
