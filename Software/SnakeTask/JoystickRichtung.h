// JOY-02: Richtungen UP / DOWN / LEFT / RIGHT / NEUTRAL aus den rohen Joystick-Werten ableiten.
//
// Ohne Arduino-Abhaengigkeit, damit es am PC getestet werden kann
// (Software/tests/test_joystickrichtung.cpp). Die Joystick-Klasse bleibt unveraendert und
// liefert weiter Rohwerte (REQ-010); erst diese Schicht wertet sie aus.
//
// Annahmen (TODO bis JOY-01 auf Hardware bestaetigt, docs/HARDWARE.md):
//   - ADC 12 Bit (0..4095), Ruhelage ca. in der Mitte. Die Mitte wird beim Start gemessen
//     (setzeMitte), damit ein schiefer Nullpunkt nicht als Richtung erkannt wird.
//   - Groesseres X = RIGHT, groesseres Y = DOWN (wie Bildschirmkoordinaten der Matrix).
//     Stimmt das nicht, invertiereX/invertiereY oder tauscheAchsen setzen.
//
// Verhalten:
//   - Totzone: Ausschlag unter `schwelle` auf beiden Achsen -> NEUTRAL.
//   - Sonst gewinnt die Achse mit dem groesseren Ausschlag (keine Diagonalen).
//   - Hysterese: Eine erkannte Richtung bleibt, bis ihr Ausschlag unter
//     `schwelle - hysterese` faellt oder die andere Achse um mehr als `hysterese` staerker
//     ausgelenkt ist. Das verhindert Flattern an der Totzonengrenze und in der Diagonale.
#ifndef JOYSTICK_RICHTUNG_H
#define JOYSTICK_RICHTUNG_H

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

  // Startwerte fuer 12-Bit-ADC; nach JOY-01 mit den gemessenen Werten anpassen.
  Einstellungen()
      : mitteX(2048), mitteY(2048), schwelle(1000), hysterese(200),
        invertiereX(false), invertiereY(false), tauscheAchsen(false) {}
};

class Erkennung {
 public:
  explicit Erkennung(const Einstellungen &e = Einstellungen()) : e_(e), aktuell_(Richtung::NEUTRAL) {}

  // Ruhelage uebernehmen (Joystick beim Aufruf nicht beruehren).
  void setzeMitte(int x, int y) {
    e_.mitteX = x;
    e_.mitteY = y;
  }

  const Einstellungen &einstellungen() const { return e_; }
  Richtung aktuell() const { return aktuell_; }

  // Neue Rohwerte auswerten; liefert die (ggf. beibehaltene) Richtung.
  Richtung auswerten(int rohX, int rohY) {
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
    if (ax < e_.schwelle && ay < e_.schwelle) {
      aktuell_ = Richtung::NEUTRAL;
    } else if (ax >= ay) {
      aktuell_ = dx > 0 ? Richtung::RIGHT : Richtung::LEFT;
    } else {
      aktuell_ = dy > 0 ? Richtung::DOWN : Richtung::UP;
    }
    return aktuell_;
  }

 private:
  static int betrag(int v) { return v < 0 ? -v : v; }
  static bool istWaagrecht(Richtung r) { return r == Richtung::LEFT || r == Richtung::RIGHT; }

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
};

}  // namespace JoystickRichtung

#endif
