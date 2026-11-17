// JOY-02: Richtungen UP / DOWN / LEFT / RIGHT / NEUTRAL aus den rohen Joystick-Werten ableiten.
//
// Ohne Arduino-Abhaengigkeit, damit es am PC getestet werden kann
// (Software/tests/test_joystickrichtung.cpp). Die Joystick-Klasse bleibt unveraendert und
// liefert weiter Rohwerte (REQ-010); erst diese Schicht wertet sie aus.
//
// Hardware (JOY-01, 2026-11-17, docs/HARDWARE.md):
//   - ADC 12 Bit, beide Achsen 0..4095, Ruhelage ca. X 1989 / Y 2049. Die Mitte wird beim
//     Start gemessen (setzeMitte), damit ein schiefer Nullpunkt nicht als Richtung erkannt wird.
//   - Groesseres X = RIGHT, groesseres Y = DOWN (wie Bildschirmkoordinaten der Matrix),
//     bestaetigt; invertiereX/invertiereY/tauscheAchsen bleiben fuer andere Einbaulagen.
//
// Verhalten:
//   - Totzone: Ausschlag unter `schwelle` auf beiden Achsen -> NEUTRAL.
//   - Sonst gewinnt die Achse mit dem groesseren Ausschlag (keine Diagonalen).
//   - Hysterese: Eine erkannte Richtung bleibt, bis ihr Ausschlag unter
//     `schwelle - hysterese` faellt oder die andere Achse um mehr als `hysterese` staerker
//     ausgelenkt ist. Das verhindert Flattern an der Totzonengrenze und in der Diagonale.
//   - Rueckfeder-Sperre: Laesst man den Hebel los, federt er ueber die Mitte hinaus
//     (Hardwaretest: nach RIGHT kurz X = 838 -> falsches LEFT). Deshalb wird nach dem Verlassen
//     einer Richtung die Gegenrichtung fuer `rueckfederSperreMs` ignoriert (NEUTRAL).
#ifndef JOYSTICK_RICHTUNG_H
#define JOYSTICK_RICHTUNG_H

#include <stdint.h>

namespace JoystickRichtung {

enum class Richtung { NEUTRAL, UP, DOWN, LEFT, RIGHT };

inline const char *text(Richtung r) {
  switch (r) {
    case Richtung::NEUTRAL: return "NEUTRAL";
    case Richtung::UP:      return "UP";
    case Richtung::DOWN:    return "DOWN";
    case Richtung::LEFT:    return "LEFT";
    case Richtung::RIGHT:   return "RIGHT";
  }
  return "?";
}

struct Einstellungen {
  int mitteX;
  int mitteY;
  int schwelle;        // Mindestausschlag (ADC-Schritte) fuer eine Richtung
  int hysterese;       // < schwelle
  bool invertiereX;
  bool invertiereY;
  bool tauscheAchsen;  // X-Poti steuert UP/DOWN, Y-Poti LEFT/RIGHT
  uint32_t rueckfederSperreMs;  // Gegenrichtung nach dem Loslassen so lange ignorieren

  // Werte fuer den 12-Bit-ADC des Projektboards (JOY-01); Mitte wird beim Start gemessen.
  Einstellungen()
      : mitteX(2048), mitteY(2048), schwelle(1000), hysterese(200),
        invertiereX(false), invertiereY(false), tauscheAchsen(false), rueckfederSperreMs(250) {}
};

class Erkennung {
 public:
  explicit Erkennung(const Einstellungen &e = Einstellungen())
      : e_(e), aktuell_(Richtung::NEUTRAL), gesperrt_(Richtung::NEUTRAL), sperrBeginnMs_(0) {}

  // Ruhelage uebernehmen (Joystick beim Aufruf nicht beruehren).
  void setzeMitte(int x, int y) {
    e_.mitteX = x;
    e_.mitteY = y;
  }

  const Einstellungen &einstellungen() const { return e_; }
  Richtung aktuell() const { return aktuell_; }

  // Neue Rohwerte auswerten; liefert die (ggf. beibehaltene) Richtung.
  // zeitMs: aktuelle Zeit (millis()), fuer die Rueckfeder-Sperre; Ueberlauf ist unkritisch.
  Richtung auswerten(int rohX, int rohY, uint32_t zeitMs) {
    int dx = rohX - e_.mitteX;  // > 0: RIGHT
    int dy = rohY - e_.mitteY;  // > 0: DOWN
    if (e_.tauscheAchsen) {
      int t = dx;
      dx = dy;
      dy = t;
    }
    if (e_.invertiereX) dx = -dx;
    if (e_.invertiereY) dy = -dy;

    // Bisherige Richtung halten, solange sie noch deutlich genug ist.
    if (aktuell_ != Richtung::NEUTRAL) {
      const int eigener = ausschlagIn(aktuell_, dx, dy);
      const int andere = istWaagrecht(aktuell_) ? betrag(dy) : betrag(dx);
      if (eigener >= e_.schwelle - e_.hysterese && andere <= eigener + e_.hysterese) {
        return aktuell_;
      }
    }

    const int ax = betrag(dx);
    const int ay = betrag(dy);
    Richtung neu;
    if (ax < e_.schwelle && ay < e_.schwelle) {
      neu = Richtung::NEUTRAL;
    } else if (ax >= ay) {
      neu = dx > 0 ? Richtung::RIGHT : Richtung::LEFT;
    } else {
      neu = dy > 0 ? Richtung::DOWN : Richtung::UP;
    }

    // Richtung wird verlassen -> Gegenrichtung kurz sperren (Rueckfedern des Hebels).
    if (aktuell_ != Richtung::NEUTRAL && neu != aktuell_) {
      gesperrt_ = gegenteil(aktuell_);
      sperrBeginnMs_ = zeitMs;
    }
    if (neu != Richtung::NEUTRAL && neu == gesperrt_) {
      if (zeitMs - sperrBeginnMs_ < e_.rueckfederSperreMs) {
        neu = Richtung::NEUTRAL;
      } else {
        gesperrt_ = Richtung::NEUTRAL;
      }
    }
    aktuell_ = neu;
    return aktuell_;
  }

 private:
  static int betrag(int v) { return v < 0 ? -v : v; }
  static bool istWaagrecht(Richtung r) { return r == Richtung::LEFT || r == Richtung::RIGHT; }

  static Richtung gegenteil(Richtung r) {
    switch (r) {
      case Richtung::UP:    return Richtung::DOWN;
      case Richtung::DOWN:  return Richtung::UP;
      case Richtung::LEFT:  return Richtung::RIGHT;
      case Richtung::RIGHT: return Richtung::LEFT;
      case Richtung::NEUTRAL: break;
    }
    return Richtung::NEUTRAL;
  }

  // Ausschlag in Richtung r (negativ, wenn der Hebel in die Gegenrichtung zeigt).
  static int ausschlagIn(Richtung r, int dx, int dy) {
    switch (r) {
      case Richtung::RIGHT: return dx;
      case Richtung::LEFT:  return -dx;
      case Richtung::DOWN:  return dy;
      case Richtung::UP:    return -dy;
      case Richtung::NEUTRAL: break;
    }
    return 0;
  }

  Einstellungen e_;
  Richtung aktuell_;
  Richtung gesperrt_;       // Gegenrichtung der zuletzt verlassenen Richtung
  uint32_t sperrBeginnMs_;  // Zeitpunkt des Verlassens
};

}  // namespace JoystickRichtung

#endif
