// Joystick-Klasse (Taster kurz/lang, X/Y roh), unveraendert aus Software/class.cpp uebernommen,
// damit Sketches sie per #include nutzen koennen (JOY-01, JOY-02, GAME-04/05).
// Semantik und Zeitwerte (50 ms Entprellung, 1000 ms langer Druck) bleiben laut REQ-001/REQ-011
// erhalten; die Achsen bleiben laut REQ-010 roh. Richtungen leitet JoystickRichtung.h ab.
//
// Kopien liegen in den Sketch-Ordnern, die sie brauchen (Arduino kompiliert nur den
// Sketch-Ordner). Gleichheit wird in docs/TESTS.md mit cmp geprueft.
#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <Arduino.h>

class Joystick {
  private:
    int tasterPin;
    int xPin;
    int yPin;
    int xWert;
    int yWert;
    bool entprellterZustand;
    unsigned long letzteAenderung;
    unsigned long druckBeginn;
    bool gedruecktGemeldet;
    static const unsigned long entprellZeit = 50; // 50 ms Entprellzeit
    static const unsigned long langeDruckZeit = 1000; // 1 Sekunde für langen Druck

  public:
    Joystick(int tasterPin, int xPin, int yPin)
      : tasterPin(tasterPin), xPin(xPin), yPin(yPin), xWert(0), yWert(0),
        entprellterZustand(false), letzteAenderung(0), druckBeginn(0), gedruecktGemeldet(true) {
      pinMode(tasterPin, INPUT_PULLUP);
    }

    void aktualisiere() {		// entspricht der Methode check()
      bool aktuellerZustand = !digitalRead(tasterPin); // Negation für negative Logik
      unsigned long aktuelleZeit = millis();

      if (aktuellerZustand != entprellterZustand && (aktuelleZeit - letzteAenderung) > entprellZeit) {
        entprellterZustand = aktuellerZustand;
        letzteAenderung = aktuelleZeit;

        if (entprellterZustand) {
          druckBeginn = aktuelleZeit;
          gedruecktGemeldet = false;
        }
      }

      xWert = analogRead(xPin);
      yWert = analogRead(yPin);
    }

    bool istGedrueckt() {
      return entprellterZustand;
    }

    int getX() {
      return xWert;
    }

    int getY() {
      return yWert;
    }

    bool wurdeGedrueckt() {     // entspricht wurdeKurzGedrueckt
      if (!entprellterZustand && !gedruecktGemeldet) {
        if (millis() - druckBeginn < langeDruckZeit) {
          gedruecktGemeldet = true;
          return true;
        }
      }
      return false;
    }

    bool wurdeLangeGedrueckt() {
      if (entprellterZustand && !gedruecktGemeldet) {
        if (millis() - druckBeginn >= langeDruckZeit) {
          gedruecktGemeldet = true;
          return true;
        }
      }
      return false;
    }
};

#endif
