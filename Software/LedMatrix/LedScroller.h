#ifndef LED_SCROLLER_H
#define LED_SCROLLER_H

#include "LedMatrix.h"
#include "LedText.h"

namespace LedScroller {

  // Nicht-blockierende horizontale Laufschrift. Der Aufrufer bestimmt mit
  // pixel(x, y, an) die Farbe und die zentrale Rendering-Schnittstelle.
  class Laufschrift {
  private:
    const char *text_;
    int textBreite_;
    int displayHoehe_;
    int y_;
    int x_;
    unsigned long schrittIntervallMs_;
    unsigned long letzterFrameMs_;
    bool aktiv_;
    bool frameVorhanden_;

    static int berechneTextBreite(const char *text) {
      int zeichen = 0;
      while (text[zeichen] != '\0') ++zeichen;
      if (zeichen == 0) return 0;
      return zeichen * LedText::SCHRITTWEITE - LedText::ZEICHEN_ABSTAND;
    }

  public:
    Laufschrift()
      : text_(0), textBreite_(0), displayHoehe_(0), y_(0), x_(0),
        schrittIntervallMs_(100), letzterFrameMs_(0), aktiv_(false),
        frameVorhanden_(false) {}

    // text muss waehrend des Scrollens gueltig bleiben. Das Intervall gibt
    // die Zeit pro horizontalem Pixel an; 0 wird auf 1 ms begrenzt.
    bool starte(const char *text, int displayHoehe, int y,
                unsigned long schrittIntervallMs) {
      if (text == 0 || text[0] == '\0' ||
          displayHoehe <= 0 || displayHoehe > LedMatrix::HOEHE ||
          y < 0 || y + LedText::ZEICHEN_HOEHE > displayHoehe) {
        stoppe();
        return false;
      }

      text_ = text;
      textBreite_ = berechneTextBreite(text);
      displayHoehe_ = displayHoehe;
      y_ = y;
      x_ = LedMatrix::BREITE;
      schrittIntervallMs_ = schrittIntervallMs == 0 ? 1 : schrittIntervallMs;
      letzterFrameMs_ = 0;
      aktiv_ = true;
      frameVorhanden_ = false;
      return true;
    }

    void stoppe() {
      aktiv_ = false;
      frameVorhanden_ = false;
    }

    bool istAktiv() const {
      return aktiv_;
    }

    template <typename PixelWriter>
    bool aktualisiere(unsigned long jetztMs, PixelWriter pixel) {
      if (!aktiv_) return false;
      if (frameVorhanden_ &&
          (unsigned long)(jetztMs - letzterFrameMs_) < schrittIntervallMs_) {
        return false;
      }

      for (int y = 0; y < displayHoehe_; ++y) {
        for (int x = 0; x < LedMatrix::BREITE; ++x) {
          pixel(x, y, false);
        }
      }

      LedText::zeichneText(x_, y_, text_, pixel);
      letzterFrameMs_ = jetztMs;
      frameVorhanden_ = true;

      --x_;
      if (x_ < -textBreite_) x_ = LedMatrix::BREITE;
      return true;
    }
  };

}

#endif
