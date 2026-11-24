#ifndef DISPLAY_BILD_H
#define DISPLAY_BILD_H

// LED-07: logisches 32x16-Bild, in das alle Module ueber den DisplayTask zeichnen.
// Bewusst ohne FastLED und ohne FreeRTOS, damit es am PC getestet werden kann.
// Koordinaten wie LedMatrix: (0, 0) = links oben, x nach rechts, y nach unten.
// Die physische LED-Verkabelung kennt weiterhin nur LedMatrix.h.

#include <stdint.h>
#include "LedMatrix.h"

namespace DisplayBild {

  struct Farbe {
    uint8_t r;
    uint8_t g;
    uint8_t b;
  };

  inline bool operator==(const Farbe &a, const Farbe &b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
  }

  inline bool operator!=(const Farbe &a, const Farbe &b) {
    return !(a == b);
  }

  // Die WS2812-Farbreihenfolge ist noch UNKNOWN (docs/HARDWARE.md). SCHWARZ und WEISS
  // sind davon unabhaengig; ROT/GRUEN/BLAU koennen bei falscher Reihenfolge vertauscht sein.
  const Farbe SCHWARZ = {0, 0, 0};
  const Farbe WEISS = {255, 255, 255};
  const Farbe ROT = {255, 0, 0};
  const Farbe GRUEN = {0, 255, 0};
  const Farbe BLAU = {0, 0, 255};

  class Bild {
  private:
    Farbe pixel_[LedMatrix::HOEHE][LedMatrix::BREITE];

  public:
    static const int BREITE = LedMatrix::BREITE;
    static const int HOEHE = LedMatrix::HOEHE;

    Bild() {
      leeren();
    }

    static bool imBild(int x, int y) {
      return x >= 0 && x < BREITE && y >= 0 && y < HOEHE;
    }

    void fuellen(const Farbe &farbe) {
      for (int y = 0; y < HOEHE; ++y) {
        for (int x = 0; x < BREITE; ++x) {
          pixel_[y][x] = farbe;
        }
      }
    }

    void leeren() {
      fuellen(SCHWARZ);
    }

    // Fuellt ein Rechteck; Teile ausserhalb des Bilds werden ignoriert.
    // Damit kann ein Modul nur seinen eigenen Bereich loeschen (z. B. ein Panel).
    void fuelleRechteck(int x, int y, int breite, int hoehe, const Farbe &farbe) {
      for (int py = y; py < y + hoehe; ++py) {
        for (int px = x; px < x + breite; ++px) {
          setPixel(px, py, farbe);
        }
      }
    }

    // Liefert false (und aendert nichts), wenn (x, y) ausserhalb liegt.
    bool setPixel(int x, int y, const Farbe &farbe) {
      if (!imBild(x, y)) return false;
      pixel_[y][x] = farbe;
      return true;
    }

    // Ausserhalb des Bilds: SCHWARZ.
    Farbe pixel(int x, int y) const {
      if (!imBild(x, y)) return SCHWARZ;
      return pixel_[y][x];
    }

    // Gibt jeden Pixel genau einmal an writer(x, y, farbe) weiter (zeilenweise).
    // Der DisplayTask verbindet den Writer mit LedDisplay::setPixel().
    template <typename PixelWriter>
    void ausgeben(PixelWriter writer) const {
      for (int y = 0; y < HOEHE; ++y) {
        for (int x = 0; x < BREITE; ++x) {
          writer(x, y, pixel_[y][x]);
        }
      }
    }
  };

  // Pixel-Writer fuer LedText und LedScroller: (x, y, an) -> Pixel im Bild.
  // Der Versatz (dx, dy) verschiebt die Ausgabe, z. B. dy = 8 fuer das untere Panel.
  // mitHintergrund = true schreibt "aus"-Pixel als hintergrund, sonst bleiben sie unveraendert.
  class TextStift {
  private:
    Bild *bild_;
    Farbe farbe_;
    Farbe hintergrund_;
    int dx_;
    int dy_;
    bool mitHintergrund_;

  public:
    TextStift(Bild &bild, const Farbe &farbe, int dx = 0, int dy = 0,
              bool mitHintergrund = false, const Farbe &hintergrund = SCHWARZ)
      : bild_(&bild), farbe_(farbe), hintergrund_(hintergrund), dx_(dx), dy_(dy),
        mitHintergrund_(mitHintergrund) {}

    void operator()(int x, int y, bool an) const {
      if (an) {
        bild_->setPixel(x + dx_, y + dy_, farbe_);
      } else if (mitHintergrund_) {
        bild_->setPixel(x + dx_, y + dy_, hintergrund_);
      }
    }
  };

}

#endif
