// INT-05: Moduswechsel per Joystick (Zustandsautomat, ohne Arduino-Abhaengigkeit).
//
// Host-Test: Software/tests/test_moduswechsel.cpp. Die Eingaben kommen aus JOY-02
// (JoystickRichtung.h: nur Richtungs-WECHSEL melden, nicht Halten) und aus der
// Joystick-Klasse (kurzer / langer Tastendruck).
//
// Bedienung (Vorschlag fuer INT-01, im Team bestaetigen; docs/ARCHITECTURE.md):
//   Hebel LEFT / RIGHT  -> vorheriger / naechster Modus, im Kreis:
//                          CLOCK -> WEATHER -> SENSOR -> SNAKE -> CLOCK
//   Hebel UP / DOWN     -> keine Wirkung (ausser im laufenden Spiel)
//   Im Modus SNAKE (Startbild):  kurz = Spiel starten
//   Im laufenden Spiel:  Joystick gehoert dem Spiel (Richtungen), kurz = Pause/Weiter,
//                        lang = Spiel beenden -> zurueck zum Startbild, dann wieder Modus-
//                        wechsel mit LEFT / RIGHT
//   Ausserhalb des Spiels haben kurz/lang (noch) keine Wirkung.
//
// Dadurch faengt das Spiel den Hebel nie ungefragt ein: Wer mit RIGHT durch die Modi blaettert,
// landet im SNAKE-Startbild und kann mit dem naechsten RIGHT weiterblaettern.
//
// Kopien liegen in den Sketch-Ordnern, die sie brauchen (Gleichheit per cmp, docs/TESTS.md).
#ifndef MODUS_WECHSEL_H
#define MODUS_WECHSEL_H

#include <stdint.h>
#include "JoystickRichtung.h"

namespace Modus {

enum class Betrieb : uint8_t { CLOCK, WEATHER, SENSOR, SNAKE };
const int ANZAHL = 4;

inline const char *text(Betrieb b) {
  switch (b) {
    case Betrieb::CLOCK:   return "CLOCK";
    case Betrieb::WEATHER: return "WEATHER";
    case Betrieb::SENSOR:  return "SENSOR";
    case Betrieb::SNAKE:   return "SNAKE";
  }
  return "?";
}

// Was das Snake-Spiel tun soll (nur im Modus SNAKE).
enum class SnakeBefehl : uint8_t { KEINER, STARTEN, RICHTUNG, PAUSE, BEENDEN };

inline const char *text(SnakeBefehl s) {
  switch (s) {
    case SnakeBefehl::KEINER:   return "KEINER";
    case SnakeBefehl::STARTEN:  return "STARTEN";
    case SnakeBefehl::RICHTUNG: return "RICHTUNG";
    case SnakeBefehl::PAUSE:    return "PAUSE";
    case SnakeBefehl::BEENDEN:  return "BEENDEN";
  }
  return "?";
}

struct Ergebnis {
  bool modusGewechselt;
  Betrieb vorher;
  Betrieb nachher;
  SnakeBefehl snake;
  JoystickRichtung::Richtung richtung;  // nur bei SnakeBefehl::RICHTUNG gesetzt
};

class Wechsel {
 public:
  explicit Wechsel(Betrieb start = Betrieb::CLOCK) : modus_(start), spielAktiv_(false) {}

  Betrieb modus() const { return modus_; }
  // true: Snake laeuft (oder ist pausiert) und bekommt alle Joystick-Eingaben.
  bool spielAktiv() const { return spielAktiv_; }

  // Neue Joystick-Richtung (Wechsel von JoystickRichtung::Erkennung). NEUTRAL bewirkt nichts.
  Ergebnis richtung(JoystickRichtung::Richtung r) {
    Ergebnis e = leer();
    if (r == JoystickRichtung::Richtung::NEUTRAL) return e;
    if (spielAktiv_) {
      e.snake = SnakeBefehl::RICHTUNG;
      e.richtung = r;
      return e;
    }
    if (r == JoystickRichtung::Richtung::RIGHT) return wechsle(+1);
    if (r == JoystickRichtung::Richtung::LEFT) return wechsle(-1);
    return e;  // UP / DOWN ausserhalb des Spiels: keine Wirkung
  }

  // Kurzer Tastendruck.
  Ergebnis kurz() {
    Ergebnis e = leer();
    if (modus_ != Betrieb::SNAKE) return e;
    if (!spielAktiv_) {
      spielAktiv_ = true;
      e.snake = SnakeBefehl::STARTEN;
    } else {
      e.snake = SnakeBefehl::PAUSE;  // Pause/Weiter schaltet das Spiel selbst um
    }
    return e;
  }

  // Langer Tastendruck.
  Ergebnis lang() {
    Ergebnis e = leer();
    if (!spielAktiv_) return e;
    spielAktiv_ = false;
    e.snake = SnakeBefehl::BEENDEN;
    return e;
  }

  // Das Spiel meldet Game Over bzw. gewonnen: Joystick gehoert wieder dem Moduswechsel.
  Ergebnis spielEnde() {
    spielAktiv_ = false;
    return leer();
  }

 private:
  Ergebnis leer() const {
    Ergebnis e;
    e.modusGewechselt = false;
    e.vorher = modus_;
    e.nachher = modus_;
    e.snake = SnakeBefehl::KEINER;
    e.richtung = JoystickRichtung::Richtung::NEUTRAL;
    return e;
  }

  Ergebnis wechsle(int schritt) {
    Ergebnis e = leer();
    const int neu = (static_cast<int>(modus_) + schritt + ANZAHL) % ANZAHL;
    modus_ = static_cast<Betrieb>(neu);
    e.modusGewechselt = true;
    e.nachher = modus_;
    return e;
  }

  Betrieb modus_;
  bool spielAktiv_;
};

}  // namespace Modus

#endif
