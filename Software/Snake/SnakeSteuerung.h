// GAME-04: Joystick-Richtungen (JOY-02) als Steuerung an das Snake-Modell uebergeben.
//
// NEUTRAL aendert nichts: Die Schlange laeuft in ihrer Richtung weiter, auch wenn der Hebel
// zurueckfedert. Eine Umkehr um 180° lehnt das Modell selbst ab (Spiel::richtungSetzen).
// Ohne Arduino-Abhaengigkeit; Host-Test in Software/tests/test_snake.cpp.
#ifndef SNAKE_STEUERUNG_H
#define SNAKE_STEUERUNG_H

#include "JoystickRichtung.h"
#include "SnakeSpiel.h"

namespace SnakeSteuerung {

// Wandelt eine Joystick-Richtung um; false bei NEUTRAL (keine Snake-Richtung).
inline bool umwandeln(JoystickRichtung::Richtung j, Snake::Richtung &s) {
  switch (j) {
    case JoystickRichtung::Richtung::UP:    s = Snake::Richtung::UP;    return true;
    case JoystickRichtung::Richtung::DOWN:  s = Snake::Richtung::DOWN;  return true;
    case JoystickRichtung::Richtung::LEFT:  s = Snake::Richtung::LEFT;  return true;
    case JoystickRichtung::Richtung::RIGHT: s = Snake::Richtung::RIGHT; return true;
    case JoystickRichtung::Richtung::NEUTRAL: break;
  }
  return false;
}

// Gibt die Joystick-Richtung an das Spiel weiter. true, wenn sie fuer den naechsten
// Schritt uebernommen wurde.
inline bool steuere(Snake::Spiel &spiel, JoystickRichtung::Richtung j) {
  Snake::Richtung s;
  return umwandeln(j, s) && spiel.richtungSetzen(s);
}

}  // namespace SnakeSteuerung

#endif
