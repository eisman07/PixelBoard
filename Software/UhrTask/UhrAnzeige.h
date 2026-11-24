#ifndef UHR_ANZEIGE_H
#define UHR_ANZEIGE_H

// TIME-03: Uhrzeit "HH:MM" fuer den Modus CLOCK.
// Ohne Arduino und FreeRTOS, damit Layout und Aenderungserkennung am PC getestet werden koennen.
// Gezeichnet wird ausschliesslich in ein DisplayBild::Bild (Ausgabe ueber den DisplayTask, LED-07).
//
// Layout (32x16): Die 3x5-Schrift aus LedText.h doppelt gross (6x10 je Ziffer), 1 Spalte Abstand,
// Doppelpunkt 2 Spalten breit:  6+1+6+1+2+1+6+1+6 = 30 Spalten, also x = 1..30, y = 3..12.
// Die Ziffern liegen damit ueber dem Paneluebergang (Zeile 7/8, in LED-02 geprueft).
// Ohne gueltige Zeit erscheint "--:--".

#include "DisplayBild.h"
#include "LedMatrix.h"
#include "LedText.h"

namespace UhrAnzeige {

  const int SKALIERUNG = 2;
  const int ZIFFER_BREITE = LedText::ZEICHEN_BREITE * SKALIERUNG;   // 6
  const int ZIFFER_HOEHE = LedText::ZEICHEN_HOEHE * SKALIERUNG;     // 10
  const int ABSTAND = 1;
  const int DOPPELPUNKT_BREITE = SKALIERUNG;                         // 2
  const int GESAMT_BREITE = 4 * ZIFFER_BREITE + DOPPELPUNKT_BREITE + 4 * ABSTAND;  // 30
  const int START_X = (LedMatrix::BREITE - GESAMT_BREITE) / 2;      // 1
  const int START_Y = (LedMatrix::HOEHE - ZIFFER_HOEHE) / 2;        // 3

  // Was angezeigt werden soll. Nur bei einer Aenderung muss neu gezeichnet werden.
  struct Stand {
    bool gueltig;
    int stunde;        // 0..23
    int minute;        // 0..59
    bool doppelpunkt;  // Doppelpunkt sichtbar (blinkt im Sekundentakt)
  };

  inline bool operator==(const Stand &a, const Stand &b) {
    if (a.gueltig != b.gueltig || a.doppelpunkt != b.doppelpunkt) return false;
    if (!a.gueltig) return true;  // "--:--": Stunde/Minute spielen keine Rolle
    return a.stunde == b.stunde && a.minute == b.minute;
  }

  inline bool operator!=(const Stand &a, const Stand &b) {
    return !(a == b);
  }

  // Baut den Stand aus den Werten von uhrzeitLesen() (TIME-02: gueltig, tm_hour, tm_min, tm_sec).
  // Werte ausserhalb des Bereichs gelten als ungueltig. Der Doppelpunkt ist in geraden Sekunden an;
  // ohne gueltige Zeit blinkt er nicht (immer an), damit "--:--" ruhig steht.
  inline Stand standAus(bool gueltig, int stunde, int minute, int sekunde) {
    Stand s;
    s.gueltig = gueltig && stunde >= 0 && stunde <= 23 && minute >= 0 && minute <= 59 &&
                sekunde >= 0 && sekunde <= 60;  // 60 = Schaltsekunde laut struct tm
    s.stunde = s.gueltig ? stunde : 0;
    s.minute = s.gueltig ? minute : 0;
    s.doppelpunkt = s.gueltig ? (sekunde % 2 == 0) : true;
    return s;
  }

  // Ein Zeichen der 3x5-Schrift SKALIERUNG-fach vergroessert.
  inline void zeichneGross(DisplayBild::Bild &bild, int x, int y, char zeichen,
                           const DisplayBild::Farbe &farbe) {
    for (int zeile = 0; zeile < LedText::ZEICHEN_HOEHE; ++zeile) {
      const unsigned char maske = LedText::zeilenmaske(zeichen, zeile);
      for (int spalte = 0; spalte < LedText::ZEICHEN_BREITE; ++spalte) {
        if ((maske & (1 << (LedText::ZEICHEN_BREITE - 1 - spalte))) == 0) continue;
        bild.fuelleRechteck(x + spalte * SKALIERUNG, y + zeile * SKALIERUNG,
                            SKALIERUNG, SKALIERUNG, farbe);
      }
    }
  }

  // Zeichnet die ganze Uhr; loescht vorher die komplette Matrix (Modus CLOCK belegt sie allein).
  inline void zeichne(DisplayBild::Bild &bild, const Stand &stand, const DisplayBild::Farbe &farbe) {
    bild.leeren();

    char ziffern[4];
    if (stand.gueltig) {
      ziffern[0] = (char)('0' + stand.stunde / 10);
      ziffern[1] = (char)('0' + stand.stunde % 10);
      ziffern[2] = (char)('0' + stand.minute / 10);
      ziffern[3] = (char)('0' + stand.minute % 10);
    } else {
      ziffern[0] = ziffern[1] = ziffern[2] = ziffern[3] = '-';
    }

    int x = START_X;
    for (int i = 0; i < 4; ++i) {
      zeichneGross(bild, x, START_Y, ziffern[i], farbe);
      x += ZIFFER_BREITE + ABSTAND;
      if (i == 1) {
        if (stand.doppelpunkt) {
          // Punkte des ':' aus LedText (Zeile 1 und 3, mittlere Spalte), hier 2x2 gross.
          bild.fuelleRechteck(x, START_Y + 1 * SKALIERUNG, DOPPELPUNKT_BREITE, SKALIERUNG, farbe);
          bild.fuelleRechteck(x, START_Y + 3 * SKALIERUNG, DOPPELPUNKT_BREITE, SKALIERUNG, farbe);
        }
        x += DOPPELPUNKT_BREITE + ABSTAND;
      }
    }
  }

}

#endif
