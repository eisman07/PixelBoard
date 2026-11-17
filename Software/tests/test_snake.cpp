// Host-Test fuer SnakeSpiel.h (GAME-01..03) und SnakeSteuerung.h (GAME-04), ohne Hardware:
//   g++ -std=c++11 -Wall -Wextra -I../Snake -I../Joystick test_snake.cpp -o test_snake && ./test_snake
#include <stdio.h>
#include "SnakeSpiel.h"
#include "SnakeSteuerung.h"

static int fehler = 0;
static int anzahl = 0;

static void pruefe(const char *name, bool ok) {
  anzahl++;
  if (!ok) {
    printf("FEHLER: %s\n", name);
    fehler++;
  }
}

using Snake::Ereignis;
using Snake::Punkt;
using Snake::Richtung;
using Snake::Spiel;
using Snake::Zustand;

static Punkt P(int x, int y) {
  Punkt p = {static_cast<int8_t>(x), static_cast<int8_t>(y)};
  return p;
}

// Schlange laut Modell konsistent? (zusammenhaengend, im Feld, keine Doppelbelegung)
static bool konsistent(const Spiel &s) {
  bool gesehen[Snake::FELDER] = {false};
  for (int i = 0; i < s.laenge(); i++) {
    Punkt p = s.segment(i);
    if (p.x < 0 || p.x >= Snake::BREITE || p.y < 0 || p.y >= Snake::HOEHE) return false;
    int idx = p.y * Snake::BREITE + p.x;
    if (gesehen[idx]) return false;
    gesehen[idx] = true;
    if (!s.istSchlange(p.x, p.y)) return false;
    if (i > 0) {
      Punkt v = s.segment(i - 1);
      int d = (v.x - p.x) * (v.x - p.x) + (v.y - p.y) * (v.y - p.y);
      if (d != 1) return false;
    }
  }
  int belegt = 0;
  for (int y = 0; y < Snake::HOEHE; y++)
    for (int x = 0; x < Snake::BREITE; x++)
      if (s.istSchlange(x, y)) belegt++;
  return belegt == s.laenge();
}

int main() {
  // ---------- GAME-01: Datenmodell und Bewegung ----------
  {
    Spiel s(42);
    pruefe("Start: Laenge 3", s.laenge() == Snake::START_LAENGE);
    pruefe("Start: laeuft", s.zustand() == Zustand::LAEUFT);
    pruefe("Start: Richtung RIGHT", s.richtung() == Richtung::RIGHT);
    pruefe("Start: Kopf (10,8)", Snake::gleich(s.kopf(), P(10, 8)));
    pruefe("Start: Schwanz (8,8)", Snake::gleich(s.segment(2), P(8, 8)));
    pruefe("Start: konsistent", konsistent(s));
    pruefe("Start: Futter liegt", s.hatFutter());
    pruefe("Start: Futter nicht auf Schlange", !s.istSchlange(s.futter().x, s.futter().y));
  }
  {
    Spiel s(1);
    Punkt teile[] = {P(5, 5), P(4, 5), P(3, 5)};
    s.testSetzeSchlange(teile, 3, Richtung::RIGHT);
    pruefe("Schritt rechts: NICHTS", s.schritt() == Ereignis::NICHTS);
    pruefe("Schritt rechts: Kopf (6,5)", Snake::gleich(s.kopf(), P(6, 5)));
    pruefe("Schritt rechts: Schwanz (4,5)", Snake::gleich(s.segment(2), P(4, 5)));
    pruefe("Schritt rechts: altes Schwanzfeld frei", !s.istSchlange(3, 5));
    pruefe("Schritt rechts: Laenge bleibt 3", s.laenge() == 3);

    pruefe("DOWN annehmen", s.richtungSetzen(Richtung::DOWN));
    s.schritt();
    pruefe("Schritt runter: Kopf (6,6)", Snake::gleich(s.kopf(), P(6, 6)));
    pruefe("LEFT annehmen", s.richtungSetzen(Richtung::LEFT));
    s.schritt();
    pruefe("Schritt links: Kopf (5,6)", Snake::gleich(s.kopf(), P(5, 6)));
    pruefe("UP annehmen", s.richtungSetzen(Richtung::UP));
    s.schritt();
    pruefe("Schritt hoch: Kopf (5,5)", Snake::gleich(s.kopf(), P(5, 5)));
    pruefe("nach Rundgang konsistent", konsistent(s));
  }
  {
    // 180°-Umkehr wird abgelehnt, gilt gegen die zuletzt GELAUFENE Richtung
    Spiel s(1);
    Punkt teile[] = {P(5, 5), P(4, 5), P(3, 5)};
    s.testSetzeSchlange(teile, 3, Richtung::RIGHT);
    pruefe("Umkehr LEFT abgelehnt", !s.richtungSetzen(Richtung::LEFT));
    pruefe("UP vorgemerkt", s.richtungSetzen(Richtung::UP));
    pruefe("danach LEFT (gg. gelaufenes RIGHT) weiter abgelehnt", !s.richtungSetzen(Richtung::LEFT));
    pruefe("DOWN ueberschreibt UP vor dem Schritt", s.richtungSetzen(Richtung::DOWN));
    s.schritt();
    pruefe("es gilt die letzte gueltige Eingabe (DOWN)", Snake::gleich(s.kopf(), P(5, 6)));
  }
  {
    // Lange Fahrt ueber das ganze Feld ohne Futter: kein Fehler, Ringpuffer-Ueberlauf
    Spiel s(7);
    s.testEntferneFutter();
    Punkt teile[] = {P(2, 0), P(1, 0), P(0, 0)};
    s.testSetzeSchlange(teile, 3, Richtung::RIGHT);
    bool ok = true;
    // Schlangenlinie: rechts bis zum Rand, eine Zeile runter, links zurueck, ...
    for (int runde = 0; runde < 3 && ok; runde++) {
      for (int y = 0; y < Snake::HOEHE && ok; y++) {
        Richtung quer = (y % 2 == 0) ? Richtung::RIGHT : Richtung::LEFT;
        s.richtungSetzen(quer);
        int zielX = (y % 2 == 0) ? Snake::BREITE - 1 : 0;
        while (s.kopf().x != zielX && ok) ok = s.schritt() == Ereignis::NICHTS;
        if (y < Snake::HOEHE - 1) {
          s.richtungSetzen(Richtung::DOWN);
          ok = ok && s.schritt() == Ereignis::NICHTS;
        }
      }
      // zurueck nach oben links (Spalte 0 ist frei, Schlange ist nur 3 lang)
      if (ok) {
        s.richtungSetzen(Richtung::UP);
        while (s.kopf().y != 0 && ok) ok = s.schritt() == Ereignis::NICHTS;
        s.richtungSetzen(Richtung::RIGHT);
      }
    }
    pruefe("1500+ Schritte ueber das ganze 32x16-Feld", ok && s.zustand() == Zustand::LAEUFT);
    pruefe("nach langer Fahrt konsistent", konsistent(s) && s.laenge() == 3);
  }

  // ---------- GAME-02: Futter und Wachstum ----------
  {
    Spiel s(3);
    Punkt teile[] = {P(5, 5), P(4, 5), P(3, 5)};
    s.testSetzeSchlange(teile, 3, Richtung::RIGHT);
    s.testSetzeFutter(6, 5);
    pruefe("Futter vor dem Kopf -> GEFRESSEN", s.schritt() == Ereignis::GEFRESSEN);
    pruefe("Laenge 4", s.laenge() == 4);
    pruefe("Punkte 1", s.punkte() == 1);
    pruefe("Schwanz bleibt beim Wachsen liegen", Snake::gleich(s.segment(3), P(3, 5)));
    pruefe("neues Futter liegt", s.hatFutter());
    pruefe("neues Futter nicht auf Schlange", !s.istSchlange(s.futter().x, s.futter().y));
    pruefe("nach Wachstum konsistent", konsistent(s));
    pruefe("naechster Schritt ohne Futter: Laenge bleibt 4",
           (s.testSetzeFutter(0, 15), s.schritt() == Ereignis::NICHTS) && s.laenge() == 4);
  }
  {
    // Futter nie auf der Schlange, ueber viele Seeds und Laengen
    bool ok = true;
    for (uint32_t seed = 1; seed <= 200 && ok; seed++) {
      Spiel s(seed);
      for (int i = 0; i < 40 && ok; i++) {
        // Futter direkt vor den Kopf legen lassen und fressen -> neues Futter wird gezogen
        Punkt k = s.kopf();
        if (k.x + 1 >= Snake::BREITE) break;
        s.testSetzeFutter(k.x + 1, k.y);
        if (s.schritt() != Ereignis::GEFRESSEN) ok = false;
        if (!s.hatFutter() || s.istSchlange(s.futter().x, s.futter().y)) ok = false;
      }
    }
    pruefe("Futter liegt nie auf der Schlange (200 Seeds)", ok);
  }
  {
    // Gleichverteilung grob: verschiedene Seeds liefern verschiedene Futterplaetze
    int verschieden = 0;
    Spiel a(1);
    Punkt erstes = a.futter();
    for (uint32_t seed = 2; seed < 50; seed++) {
      Spiel s(seed);
      if (!Snake::gleich(s.futter(), erstes)) verschieden++;
    }
    pruefe("Futterplatz haengt vom Seed ab", verschieden > 40);
    Spiel n(0);
    pruefe("Seed 0 erzeugt trotzdem Futter", n.hatFutter());
  }
  {
    // Futter, wenn nur noch ein Feld frei ist: genau dieses Feld
    Spiel s(9);
    static Punkt teile[Snake::FELDER];
    int n = 0;
    // Schlangenlinie ueber alle Felder ausser (0,15): Kopf am Ende der Linie
    Punkt weg[Snake::FELDER];
    int w = 0;
    for (int y = 0; y < Snake::HOEHE; y++) {
      for (int i = 0; i < Snake::BREITE; i++) {
        int x = (y % 2 == 0) ? i : Snake::BREITE - 1 - i;
        weg[w++] = P(x, y);
      }
    }
    // weg[FELDER-1] = (0,15) bleibt frei; Kopf ist weg[FELDER-2] = (1,15)
    for (int i = Snake::FELDER - 2; i >= 0; i--) teile[n++] = weg[i];
    s.testSetzeSchlange(teile, n, Richtung::LEFT);
    pruefe("Schlange fuellt 511 Felder", s.laenge() == Snake::FELDER - 1 && konsistent(s));
    s.testSetzeFutter(0, 15);
    pruefe("letztes Futter -> GEWONNEN", s.schritt() == Ereignis::GEWONNEN);
    pruefe("Zustand GEWONNEN", s.zustand() == Zustand::GEWONNEN);
    pruefe("volles Feld: kein Futter mehr", !s.hatFutter());
    pruefe("nach Sieg: SPIEL_VORBEI", s.schritt() == Ereignis::SPIEL_VORBEI);
  }

  // ---------- GAME-03: Kollision / Game Over ----------
  {
    struct Fall {
      const char *name;
      Punkt kopf;
      Richtung r;
    } faelle[] = {
        {"Wand rechts", P(31, 5), Richtung::RIGHT},
        {"Wand links", P(0, 5), Richtung::LEFT},
        {"Wand oben", P(5, 0), Richtung::UP},
        {"Wand unten", P(5, 15), Richtung::DOWN},
    };
    for (unsigned i = 0; i < sizeof(faelle) / sizeof(faelle[0]); i++) {
      Spiel s(1);
      Punkt k = faelle[i].kopf;
      // Koerper entgegen der Laufrichtung anlegen
      int dx = 0, dy = 0;
      if (faelle[i].r == Richtung::RIGHT) dx = -1;
      if (faelle[i].r == Richtung::LEFT) dx = 1;
      if (faelle[i].r == Richtung::UP) dy = 1;
      if (faelle[i].r == Richtung::DOWN) dy = -1;
      Punkt teile[] = {k, P(k.x + dx, k.y + dy), P(k.x + 2 * dx, k.y + 2 * dy)};
      s.testSetzeSchlange(teile, 3, faelle[i].r);
      bool ok = s.schritt() == Ereignis::WANDKOLLISION && s.zustand() == Zustand::GAME_OVER &&
                Snake::gleich(s.kopf(), k);
      pruefe(faelle[i].name, ok);
    }
  }
  {
    // Selbstkollision: Kopf laeuft in den eigenen Koerper
    //   (5,5)K (6,5)
    //   (5,6)  (6,6)  -> Kopf (5,5) nach unten? Koerper so legen, dass DOWN trifft
    Spiel s(1);
    Punkt teile[] = {P(5, 5), P(6, 5), P(6, 6), P(5, 6), P(4, 6)};
    s.testSetzeSchlange(teile, 5, Richtung::LEFT);
    s.richtungSetzen(Richtung::DOWN);
    pruefe("Selbstkollision erkannt", s.schritt() == Ereignis::SELBSTKOLLISION);
    pruefe("Selbstkollision -> GAME_OVER", s.zustand() == Zustand::GAME_OVER);
    pruefe("nach Game Over: SPIEL_VORBEI", s.schritt() == Ereignis::SPIEL_VORBEI);
    pruefe("nach Game Over: keine Richtung", !s.richtungSetzen(Richtung::UP));
    s.neustart();
    pruefe("Neustart: laeuft wieder mit Laenge 3", s.zustand() == Zustand::LAEUFT && s.laenge() == 3);
  }
  {
    // Kopf darf ins Schwanzfeld, weil der Schwanz im selben Schritt weiterrueckt
    //   Kreis aus 4: (5,5)K (6,5) / (5,6) (6,6)
    Spiel s(1);
    Punkt teile[] = {P(5, 5), P(5, 6), P(6, 6), P(6, 5)};
    s.testSetzeSchlange(teile, 4, Richtung::UP);
    s.richtungSetzen(Richtung::RIGHT);  // (6,5) ist der Schwanz
    pruefe("Kopf in nachrueckendes Schwanzfeld: erlaubt", s.schritt() == Ereignis::NICHTS);
    pruefe("Kreis konsistent", konsistent(s) && s.laenge() == 4);
  }
  {
    // ... aber nicht, wenn dort Futter liegt und die Schlange waechst (Schwanz bleibt)
    Spiel s(1);
    Punkt teile[] = {P(5, 5), P(5, 6), P(6, 6), P(6, 5)};
    s.testSetzeSchlange(teile, 4, Richtung::UP);
    s.testSetzeFutter(6, 5);  // kann im Spiel nicht vorkommen, prueft aber die Regel
    s.richtungSetzen(Richtung::RIGHT);
    pruefe("Schwanzfeld beim Wachsen: Selbstkollision", s.schritt() == Ereignis::SELBSTKOLLISION);
  }

  // ---------- zeichne(): nur ueber den Writer ----------
  {
    Spiel s(5);
    Punkt teile[] = {P(5, 5), P(4, 5), P(3, 5)};
    s.testSetzeSchlange(teile, 3, Richtung::RIGHT);
    s.testSetzeFutter(10, 10);
    int kopf = 0, koerper = 0, futter = 0, ausserhalb = 0;
    bool kopfZuletzt = false;
    s.zeichne([&](int x, int y, Snake::Feld f) {
      if (x < 0 || x >= Snake::BREITE || y < 0 || y >= Snake::HOEHE) ausserhalb++;
      kopfZuletzt = (f == Snake::Feld::KOPF);
      if (f == Snake::Feld::KOPF) kopf += (x == 5 && y == 5);
      if (f == Snake::Feld::KOERPER) koerper++;
      if (f == Snake::Feld::FUTTER) futter += (x == 10 && y == 10);
    });
    pruefe("zeichne: 1 Kopf, 2 Koerper, 1 Futter", kopf == 1 && koerper == 2 && futter == 1);
    pruefe("zeichne: Kopf zuletzt, nichts ausserhalb", kopfZuletzt && ausserhalb == 0);
  }

  // ---------- GAME-04: Joystick-Richtung -> Snake ----------
  {
    using J = JoystickRichtung::Richtung;
    Spiel s(1);
    Punkt teile[] = {P(5, 5), P(4, 5), P(3, 5)};
    s.testSetzeSchlange(teile, 3, Richtung::RIGHT);
    pruefe("NEUTRAL aendert nichts", !SnakeSteuerung::steuere(s, J::NEUTRAL));
    s.schritt();
    pruefe("NEUTRAL: laeuft geradeaus weiter", Snake::gleich(s.kopf(), P(6, 5)));
    pruefe("Joystick LEFT (Umkehr) abgelehnt", !SnakeSteuerung::steuere(s, J::LEFT));
    pruefe("Joystick DOWN uebernommen", SnakeSteuerung::steuere(s, J::DOWN));
    s.schritt();
    pruefe("Joystick DOWN -> y+1", Snake::gleich(s.kopf(), P(6, 6)));
    pruefe("Joystick LEFT uebernommen", SnakeSteuerung::steuere(s, J::LEFT));
    s.schritt();
    pruefe("Joystick LEFT -> x-1", Snake::gleich(s.kopf(), P(5, 6)));
    pruefe("Joystick UP uebernommen", SnakeSteuerung::steuere(s, J::UP));
    // (5,5) ist inzwischen frei (Schlange: (5,6) (6,6) (6,5))
    pruefe("Joystick UP -> y-1", s.schritt() == Ereignis::NICHTS && Snake::gleich(s.kopf(), P(5, 5)));
    Snake::Richtung r;
    pruefe("umwandeln: NEUTRAL hat keine Snake-Richtung", !SnakeSteuerung::umwandeln(J::NEUTRAL, r));
  }

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
