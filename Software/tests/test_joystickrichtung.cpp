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

// Simulierte Zeit: Standard 300 ms je Aufruf (bewusste, langsame Bewegung, laenger als die
// Rueckfeder-Sperre von 250 ms). Die Sperre selbst wird unten mit kleinen Schritten geprueft.
static uint32_t jetzt = 0;
static R aus(Erkennung &e, int x, int y, uint32_t schrittMs = 300) {
  jetzt += schrittMs;
  return e.auswerten(x, y, jetzt);
}

int main() {
  const int M = 2048;  // Standard-Mitte

  // 1) Grundrichtungen und Totzone (Standard: Schwelle 1000, Hysterese 200)
  {
    Erkennung e;
    pruefe("Mitte -> NEUTRAL", aus(e, M, M) == R::NEUTRAL);
    pruefe("knapp unter Schwelle -> NEUTRAL", aus(e, M + 999, M - 999) == R::NEUTRAL);
    pruefe("X max -> RIGHT", aus(e, 4095, M) == R::RIGHT);
    pruefe("zurueck Mitte -> NEUTRAL", aus(e, M, M) == R::NEUTRAL);
    pruefe("X min -> LEFT", aus(e, 0, M) == R::LEFT);
    aus(e, M, M);
    pruefe("Y max -> DOWN", aus(e, M, 4095) == R::DOWN);
    aus(e, M, M);
    pruefe("Y min -> UP", aus(e, M, 0) == R::UP);
    aus(e, M, M);
    pruefe("genau Schwelle -> Richtung", aus(e, M + 1000, M) == R::RIGHT);
  }

  // 2) Dominante Achse entscheidet (keine Diagonalen)
  {
    Erkennung e;
    pruefe("Diagonal, X staerker -> RIGHT", aus(e, M + 1800, M + 1200) == R::RIGHT);
    aus(e, M, M);
    pruefe("Diagonal, Y staerker -> UP", aus(e, M + 1200, M - 1800) == R::UP);
  }

  // 3) Hysterese an der Totzonengrenze: kein Flattern
  {
    Erkennung e;
    pruefe("Start RIGHT", aus(e, M + 1100, M) == R::RIGHT);
    pruefe("leicht unter Schwelle bleibt RIGHT", aus(e, M + 900, M) == R::RIGHT);
    pruefe("Schwelle - Hysterese bleibt RIGHT", aus(e, M + 800, M) == R::RIGHT);
    pruefe("darunter -> NEUTRAL", aus(e, M + 799, M) == R::NEUTRAL);
    pruefe("900 aus NEUTRAL reicht nicht", aus(e, M + 900, M) == R::NEUTRAL);
  }

  // 4) Hysterese in der Diagonale
  {
    Erkennung e;
    aus(e, M + 1500, M);                                     // RIGHT
    pruefe("Diagonal knapp: bleibt RIGHT", aus(e, M + 1500, M + 1600) == R::RIGHT);
    pruefe("andere Achse deutlich staerker -> DOWN", aus(e, M + 1500, M + 1800) == R::DOWN);
    pruefe("Rueckweg diagonal: bleibt DOWN", aus(e, M + 1650, M + 1600) == R::DOWN);
  }

  // 5) Direkter Wechsel: in die Gegenrichtung erst nach der Rueckfeder-Sperre, sonst sofort
  {
    Erkennung e;
    aus(e, 4095, M);
    pruefe("RIGHT -> LEFT direkt: zuerst gesperrt", aus(e, 0, M, 10) == R::NEUTRAL);
    pruefe("LEFT nach Ablauf der Sperre", aus(e, 0, M, 250) == R::LEFT);
    pruefe("LEFT -> UP direkt (keine Gegenrichtung)", aus(e, M, 0, 10) == R::UP);
  }

  // 5b) Rueckfedern wie im Hardwaretest (2026-11-17): RIGHT loslassen -> X schwingt auf 838
  {
    Erkennung e;
    e.setzeMitte(1989, 2049);
    pruefe("Hardware: RIGHT", aus(e, 3248, 2042) == R::RIGHT);
    pruefe("Hardware: Loslassen -> NEUTRAL", aus(e, 1870, 2061, 5) == R::NEUTRAL);
    bool keinLeft = true;
    for (int i = 0; i < 20; i++) {  // 100 ms Ueberschwinger
      if (aus(e, 838, 2043, 5) != R::NEUTRAL) keinLeft = false;
    }
    pruefe("Hardware: Ueberschwinger erzeugt kein LEFT", keinLeft);
    pruefe("Hardware: danach Ruhe", aus(e, 1951, 2028, 5) == R::NEUTRAL);
    pruefe("Hardware: bewusstes LEFT spaeter erkannt", aus(e, 727, 2047, 300) == R::LEFT);
  }
  {
    Erkennung e;
    aus(e, 4095, M);
    aus(e, M, M, 5);
    pruefe("Sperre betrifft nur die Gegenrichtung (UP sofort)", aus(e, M, 0, 5) == R::UP);
  }
  {
    Einstellungen s;
    s.rueckfederSperreMs = 0;
    Erkennung e(s);
    aus(e, 4095, M);
    pruefe("Sperre 0 ms: Gegenrichtung sofort", aus(e, 0, M, 1) == R::LEFT);
  }
  {
    // millis()-Ueberlauf waehrend der Sperre
    Erkennung e;
    jetzt = 0xFFFFFFFFu - 50;
    aus(e, 4095, M, 0);
    aus(e, M, M, 10);                                  // Sperre beginnt kurz vor dem Ueberlauf
    pruefe("Ueberlauf: noch gesperrt", aus(e, 0, M, 100) == R::NEUTRAL);
    pruefe("Ueberlauf: nach 250 ms frei", aus(e, 0, M, 200) == R::LEFT);
  }

  // 6) Gemessene Ruhelage (schiefer Nullpunkt) wird beruecksichtigt
  {
    Erkennung e;
    pruefe("ohne Kalibrierung: 3100 -> RIGHT", aus(e, 3100, M) == R::RIGHT);
    e.setzeMitte(3100, 1900);
    pruefe("mit Mitte 3100/1900: Ruhelage NEUTRAL", aus(e, 3100, 1900) == R::NEUTRAL);
    pruefe("mit Mitte: 4095 ist nur 995 -> NEUTRAL", aus(e, 4095, 1900) == R::NEUTRAL);
    pruefe("mit Mitte: 2000 -> LEFT", aus(e, 2000, 1900) == R::LEFT);
  }

  // 7) Einbaulage: Invertieren und Achsentausch
  {
    Einstellungen s;
    s.invertiereX = true;
    s.invertiereY = true;
    Erkennung e(s);
    pruefe("invertiert: X max -> LEFT", aus(e, 4095, M) == R::LEFT);
    aus(e, M, M);
    pruefe("invertiert: Y max -> UP", aus(e, M, 4095) == R::UP);
  }
  {
    Einstellungen s;
    s.tauscheAchsen = true;
    Erkennung e(s);
    pruefe("getauscht: X-Poti max -> DOWN", aus(e, 4095, M) == R::DOWN);
    aus(e, M, M);
    pruefe("getauscht: Y-Poti min -> LEFT", aus(e, M, 0) == R::LEFT);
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
