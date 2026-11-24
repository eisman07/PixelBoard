// Host-Test fuer ModusWechsel.h (INT-05), ohne Hardware:
//   g++ -std=c++11 -Wall -Wextra -I../Modus -I../Joystick test_moduswechsel.cpp -o test_moduswechsel && ./test_moduswechsel
#include <stdio.h>
#include "ModusWechsel.h"

static int fehler = 0;
static int anzahl = 0;

static void pruefe(const char *name, bool ok) {
  anzahl++;
  if (!ok) {
    printf("FEHLER: %s\n", name);
    fehler++;
  }
}

using Modus::Betrieb;
using Modus::Ergebnis;
using Modus::SnakeBefehl;
using Modus::Wechsel;
using R = JoystickRichtung::Richtung;

static bool nichtsPassiert(const Ergebnis &e) {
  return !e.modusGewechselt && e.snake == SnakeBefehl::KEINER && e.vorher == e.nachher;
}

int main() {
  // 1) Start und Blaettern nach rechts im Kreis
  {
    Wechsel w;
    pruefe("Start CLOCK", w.modus() == Betrieb::CLOCK && !w.spielAktiv());
    Ergebnis e = w.richtung(R::RIGHT);
    pruefe("RIGHT: CLOCK -> WEATHER", e.modusGewechselt && e.vorher == Betrieb::CLOCK &&
                                          e.nachher == Betrieb::WEATHER && w.modus() == Betrieb::WEATHER);
    pruefe("RIGHT: -> SENSOR", w.richtung(R::RIGHT).nachher == Betrieb::SENSOR);
    pruefe("RIGHT: -> SNAKE", w.richtung(R::RIGHT).nachher == Betrieb::SNAKE);
    pruefe("RIGHT: SNAKE -> CLOCK (Kreis)", w.richtung(R::RIGHT).nachher == Betrieb::CLOCK);
  }

  // 2) Blaettern nach links, auch ueber den Anfang hinweg
  {
    Wechsel w;
    pruefe("LEFT: CLOCK -> SNAKE (Kreis)", w.richtung(R::LEFT).nachher == Betrieb::SNAKE);
    pruefe("LEFT: -> SENSOR", w.richtung(R::LEFT).nachher == Betrieb::SENSOR);
    pruefe("LEFT: -> WEATHER", w.richtung(R::LEFT).nachher == Betrieb::WEATHER);
    pruefe("LEFT: -> CLOCK", w.richtung(R::LEFT).nachher == Betrieb::CLOCK);
  }

  // 3) Alle Modi erreichbar (DoD), aus jedem Start in beide Richtungen
  {
    bool ok = true;
    for (int start = 0; start < Modus::ANZAHL; start++) {
      for (int s = 0; s < 2; s++) {
        Wechsel w(static_cast<Betrieb>(start));
        bool gesehen[Modus::ANZAHL] = {false};
        gesehen[start] = true;
        for (int i = 0; i < Modus::ANZAHL; i++) {
          gesehen[static_cast<int>(w.richtung(s == 0 ? R::RIGHT : R::LEFT).nachher)] = true;
        }
        for (int m = 0; m < Modus::ANZAHL; m++) ok = ok && gesehen[m];
        ok = ok && w.modus() == static_cast<Betrieb>(start);  // nach 4 Schritten wieder am Start
      }
    }
    pruefe("alle 4 Modi aus jedem Start in beide Richtungen erreichbar", ok);
  }

  // 4) Ausserhalb des Spiels: UP/DOWN/NEUTRAL, kurz und lang ohne Wirkung
  {
    Wechsel w(Betrieb::WEATHER);
    pruefe("UP ohne Wirkung", nichtsPassiert(w.richtung(R::UP)));
    pruefe("DOWN ohne Wirkung", nichtsPassiert(w.richtung(R::DOWN)));
    pruefe("NEUTRAL ohne Wirkung", nichtsPassiert(w.richtung(R::NEUTRAL)));
    pruefe("kurz in WEATHER ohne Wirkung", nichtsPassiert(w.kurz()));
    pruefe("lang in WEATHER ohne Wirkung", nichtsPassiert(w.lang()));
    pruefe("Modus bleibt WEATHER", w.modus() == Betrieb::WEATHER && !w.spielAktiv());
  }

  // 5) SNAKE-Startbild: Blaettern geht weiter, Spiel startet nur mit kurz
  {
    Wechsel w(Betrieb::SNAKE);
    pruefe("Startbild: lang ohne Wirkung", nichtsPassiert(w.lang()));
    pruefe("Startbild: UP startet kein Spiel", nichtsPassiert(w.richtung(R::UP)) && !w.spielAktiv());
    Ergebnis e = w.kurz();
    pruefe("Startbild: kurz -> STARTEN", e.snake == SnakeBefehl::STARTEN && !e.modusGewechselt &&
                                             w.spielAktiv());
  }
  {
    Wechsel w(Betrieb::SENSOR);
    w.richtung(R::RIGHT);  // -> SNAKE (Startbild)
    pruefe("Durchblaettern: RIGHT im Startbild -> CLOCK", w.richtung(R::RIGHT).nachher == Betrieb::CLOCK);
  }

  // 6) Laufendes Spiel: Joystick gehoert dem Spiel, kein Moduswechsel
  {
    Wechsel w(Betrieb::SNAKE);
    w.kurz();  // STARTEN
    Ergebnis e = w.richtung(R::LEFT);
    pruefe("Spiel: LEFT -> Snake-Richtung, kein Moduswechsel",
           !e.modusGewechselt && e.snake == SnakeBefehl::RICHTUNG && e.richtung == R::LEFT &&
               w.modus() == Betrieb::SNAKE);
    pruefe("Spiel: RIGHT -> Snake-Richtung", w.richtung(R::RIGHT).richtung == R::RIGHT);
    pruefe("Spiel: UP -> Snake-Richtung", w.richtung(R::UP).snake == SnakeBefehl::RICHTUNG);
    pruefe("Spiel: DOWN -> Snake-Richtung", w.richtung(R::DOWN).richtung == R::DOWN);
    pruefe("Spiel: NEUTRAL -> nichts", nichtsPassiert(w.richtung(R::NEUTRAL)));
    pruefe("Spiel: kurz -> PAUSE", w.kurz().snake == SnakeBefehl::PAUSE && w.spielAktiv());
    pruefe("Spiel: kurz nochmal -> PAUSE (Weiter)", w.kurz().snake == SnakeBefehl::PAUSE && w.spielAktiv());

    // kurz und lang bleiben unterscheidbar (DoD)
    Ergebnis l = w.lang();
    pruefe("Spiel: lang -> BEENDEN", l.snake == SnakeBefehl::BEENDEN && !w.spielAktiv() &&
                                         w.modus() == Betrieb::SNAKE);
    pruefe("nach BEENDEN: RIGHT wechselt wieder den Modus", w.richtung(R::RIGHT).nachher == Betrieb::CLOCK);
  }

  // 7) Game Over: Spiel meldet Ende -> Startbild, kurz startet neues Spiel
  {
    Wechsel w(Betrieb::SNAKE);
    w.kurz();
    pruefe("spielEnde ohne Moduswechsel", nichtsPassiert(w.spielEnde()) && !w.spielAktiv() &&
                                             w.modus() == Betrieb::SNAKE);
    pruefe("nach Game Over: lang ohne Wirkung", nichtsPassiert(w.lang()));
    pruefe("nach Game Over: kurz -> neues Spiel", w.kurz().snake == SnakeBefehl::STARTEN && w.spielAktiv());
    w.spielEnde();
    pruefe("nach Game Over: LEFT -> SENSOR", w.richtung(R::LEFT).nachher == Betrieb::SENSOR);
  }

  // 8) Texte
  pruefe("text(Betrieb)", Modus::text(Betrieb::SNAKE)[1] == 'N' && Modus::text(Betrieb::CLOCK)[0] == 'C');
  pruefe("text(SnakeBefehl)", Modus::text(SnakeBefehl::BEENDEN)[0] == 'B');

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
