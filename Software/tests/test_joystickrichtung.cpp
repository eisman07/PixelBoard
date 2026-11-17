// Host-Test fuer JoystickRichtung.h (JOY-02), ohne Hardware:
//   g++ -std=c++11 -Wall -Wextra -I../Joystick test_joystickrichtung.cpp -o test_joystickrichtung && ./test_joystickrichtung
#include <stdio.h>
#include "JoystickRichtung.h"

static int fehler = 0;
static int anzahl = 0;

static void pruefe(const char *name, bool ok) {
  anzahl++;
  if (!ok) {
    printf("FEHLER: %s\n", name);
    fehler++;
  }
}

using JoystickRichtung::Einstellungen;
using JoystickRichtung::Erkennung;
using R = JoystickRichtung::Richtung;

int main() {
  const int M = 2048;  // Standard-Mitte

  // 1) Grundrichtungen und Totzone (Standard: Schwelle 1000, Hysterese 200)
  {
    Erkennung e;
    pruefe("Mitte -> NEUTRAL", e.auswerten(M, M) == R::NEUTRAL);
    pruefe("knapp unter Schwelle -> NEUTRAL", e.auswerten(M + 999, M - 999) == R::NEUTRAL);
    pruefe("X max -> RIGHT", e.auswerten(4095, M) == R::RIGHT);
    pruefe("zurueck Mitte -> NEUTRAL", e.auswerten(M, M) == R::NEUTRAL);
    pruefe("X min -> LEFT", e.auswerten(0, M) == R::LEFT);
    e.auswerten(M, M);
    pruefe("Y max -> DOWN", e.auswerten(M, 4095) == R::DOWN);
    e.auswerten(M, M);
    pruefe("Y min -> UP", e.auswerten(M, 0) == R::UP);
    e.auswerten(M, M);
    pruefe("genau Schwelle -> Richtung", e.auswerten(M + 1000, M) == R::RIGHT);
  }

  // 2) Dominante Achse entscheidet (keine Diagonalen)
  {
    Erkennung e;
    pruefe("Diagonal, X staerker -> RIGHT", e.auswerten(M + 1800, M + 1200) == R::RIGHT);
    e.auswerten(M, M);
    pruefe("Diagonal, Y staerker -> UP", e.auswerten(M + 1200, M - 1800) == R::UP);
  }

  // 3) Hysterese an der Totzonengrenze: kein Flattern
  {
    Erkennung e;
    pruefe("Start RIGHT", e.auswerten(M + 1100, M) == R::RIGHT);
    pruefe("leicht unter Schwelle bleibt RIGHT", e.auswerten(M + 900, M) == R::RIGHT);
    pruefe("Schwelle - Hysterese bleibt RIGHT", e.auswerten(M + 800, M) == R::RIGHT);
    pruefe("darunter -> NEUTRAL", e.auswerten(M + 799, M) == R::NEUTRAL);
    pruefe("900 aus NEUTRAL reicht nicht", e.auswerten(M + 900, M) == R::NEUTRAL);
  }

  // 4) Hysterese in der Diagonale
  {
    Erkennung e;
    e.auswerten(M + 1500, M);                                     // RIGHT
    pruefe("Diagonal knapp: bleibt RIGHT", e.auswerten(M + 1500, M + 1600) == R::RIGHT);
    pruefe("andere Achse deutlich staerker -> DOWN", e.auswerten(M + 1500, M + 1800) == R::DOWN);
    pruefe("Rueckweg diagonal: bleibt DOWN", e.auswerten(M + 1650, M + 1600) == R::DOWN);
  }

  // 5) Direkter Wechsel in die Gegenrichtung ohne NEUTRAL dazwischen
  {
    Erkennung e;
    e.auswerten(4095, M);
    pruefe("RIGHT -> LEFT direkt", e.auswerten(0, M) == R::LEFT);
    pruefe("LEFT -> UP direkt", e.auswerten(M, 0) == R::UP);
  }

  // 6) Gemessene Ruhelage (schiefer Nullpunkt) wird beruecksichtigt
  {
    Erkennung e;
    pruefe("ohne Kalibrierung: 3100 -> RIGHT", e.auswerten(3100, M) == R::RIGHT);
    e.setzeMitte(3100, 1900);
    pruefe("mit Mitte 3100/1900: Ruhelage NEUTRAL", e.auswerten(3100, 1900) == R::NEUTRAL);
    pruefe("mit Mitte: 4095 ist nur 995 -> NEUTRAL", e.auswerten(4095, 1900) == R::NEUTRAL);
    pruefe("mit Mitte: 2000 -> LEFT", e.auswerten(2000, 1900) == R::LEFT);
  }

  // 7) Einbaulage: Invertieren und Achsentausch
  {
    Einstellungen s;
    s.invertiereX = true;
    s.invertiereY = true;
    Erkennung e(s);
    pruefe("invertiert: X max -> LEFT", e.auswerten(4095, M) == R::LEFT);
    e.auswerten(M, M);
    pruefe("invertiert: Y max -> UP", e.auswerten(M, 4095) == R::UP);
  }
  {
    Einstellungen s;
    s.tauscheAchsen = true;
    Erkennung e(s);
    pruefe("getauscht: X-Poti max -> DOWN", e.auswerten(4095, M) == R::DOWN);
    e.auswerten(M, M);
    pruefe("getauscht: Y-Poti min -> LEFT", e.auswerten(M, 0) == R::LEFT);
  }

  // 8) Texte fuer die serielle Ausgabe
  pruefe("text()", JoystickRichtung::text(R::UP)[0] == 'U' && JoystickRichtung::text(R::NEUTRAL)[0] == 'N');

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
