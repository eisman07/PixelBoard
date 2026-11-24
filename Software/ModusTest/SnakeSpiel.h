// GAME-01 bis GAME-03: Snake-Spielmodell ohne LED-Hardware und ohne Arduino-Abhaengigkeit.
//
//   GAME-01  Spielfeld 32x16, Schlange (Ringpuffer), Position, Richtung, Bewegung
//   GAME-02  Futter erzeugen (nur auf freien Feldern), Futter erkennen, Wachstum
//   GAME-03  Wandkollision, Selbstkollision, Game-Over-Zustand (und "gewonnen" bei vollem Feld)
//
// Host-Test: Software/tests/test_snake.cpp. Koordinaten wie LedMatrix: (0,0) links oben,
// x nach rechts, y nach unten. Das Modell zeichnet nicht selbst: zeichne() ruft fuer jedes
// belegte Feld einen Writer auf; der Aufrufer verbindet ihn mit LedDisplay::setPixel().
//
// Kopien liegen in den Sketch-Ordnern, die sie brauchen (Gleichheit per cmp, docs/TESTS.md).
#ifndef SNAKE_SPIEL_H
#define SNAKE_SPIEL_H

#include <stdint.h>

namespace Snake {

const int BREITE = 32;  // = LedMatrix::BREITE (wird im SnakeTask per static_assert geprueft)
const int HOEHE = 16;   // = LedMatrix::HOEHE
const int FELDER = BREITE * HOEHE;
const int MAX_LAENGE = FELDER;
const int START_LAENGE = 3;

enum class Richtung { UP, DOWN, LEFT, RIGHT };
enum class Zustand { LAEUFT, GAME_OVER, GEWONNEN };
enum class Ereignis {
  NICHTS,           // ein Feld weiter bewegt
  GEFRESSEN,        // Futter gefressen, Schlange um 1 laenger, neues Futter liegt
  WANDKOLLISION,    // -> GAME_OVER
  SELBSTKOLLISION,  // -> GAME_OVER
  GEWONNEN,         // Feld komplett gefuellt
  SPIEL_VORBEI      // schritt() nach Spielende: nichts passiert
};
enum class Feld { KOPF, KOERPER, FUTTER };

struct Punkt {
  int8_t x;
  int8_t y;
};

inline bool gleich(Punkt a, Punkt b) { return a.x == b.x && a.y == b.y; }

inline bool istGegenteil(Richtung a, Richtung b) {
  return (a == Richtung::UP && b == Richtung::DOWN) || (a == Richtung::DOWN && b == Richtung::UP) ||
         (a == Richtung::LEFT && b == Richtung::RIGHT) || (a == Richtung::RIGHT && b == Richtung::LEFT);
}

inline const char *text(Ereignis e) {
  switch (e) {
    case Ereignis::NICHTS:          return "NICHTS";
    case Ereignis::GEFRESSEN:       return "GEFRESSEN";
    case Ereignis::WANDKOLLISION:   return "WANDKOLLISION";
    case Ereignis::SELBSTKOLLISION: return "SELBSTKOLLISION";
    case Ereignis::GEWONNEN:        return "GEWONNEN";
    case Ereignis::SPIEL_VORBEI:    return "SPIEL_VORBEI";
  }
  return "?";
}

class Spiel {
 public:
  // seed: Startwert fuer den Futter-Zufall (auf dem ESP32 z. B. esp_random()); 0 wird ersetzt.
  explicit Spiel(uint32_t seed = 1) : zufall_(seed != 0 ? seed : 1) { neustart(); }

  // Schlange mit START_LAENGE in der Mitte, Blick nach rechts, Futter liegt.
  void neustart() {
    for (int i = 0; i < FELDER; i++) belegt_[i] = false;
    laenge_ = 0;
    kopf_ = 0;
    const int8_t y = HOEHE / 2;
    for (int i = 0; i < START_LAENGE; i++) {  // Schwanz zuerst (links), Kopf zuletzt (rechts)
      kopfAnhaengen({static_cast<int8_t>(BREITE / 4 + i), y});
    }
    richtung_ = naechste_ = Richtung::RIGHT;
    zustand_ = Zustand::LAEUFT;
    futterPlatzieren();
  }

  // Richtung fuer den naechsten Schritt vormerken. Eine Umkehr (180°) gegen die zuletzt
  // gelaufene Richtung wird ignoriert, sonst wuerde die Schlange in sich selbst laufen.
  bool richtungSetzen(Richtung r) {
    if (zustand_ != Zustand::LAEUFT || istGegenteil(richtung_, r)) return false;
    naechste_ = r;
    return true;
  }

  // Ein Spieltakt: Kopf ein Feld in die vorgemerkte Richtung bewegen.
  Ereignis schritt() {
    if (zustand_ != Zustand::LAEUFT) return Ereignis::SPIEL_VORBEI;
    richtung_ = naechste_;

    const Punkt k = kopf();
    Punkt neu = k;
    switch (richtung_) {
      case Richtung::UP:    neu.y--; break;
      case Richtung::DOWN:  neu.y++; break;
      case Richtung::LEFT:  neu.x--; break;
      case Richtung::RIGHT: neu.x++; break;
    }

    if (!imFeld(neu.x, neu.y)) {
      zustand_ = Zustand::GAME_OVER;
      return Ereignis::WANDKOLLISION;
    }

    const bool frisst = hatFutter_ && gleich(neu, futter_);
    const Punkt schwanz = segment(laenge_ - 1);
    // In das Schwanzfeld darf der Kopf, weil der Schwanz im selben Schritt weiterrueckt –
    // ausser die Schlange waechst gerade (dann bleibt der Schwanz liegen).
    const bool schwanzRueckt = !frisst;
    if (belegt_[index(neu.x, neu.y)] && !(schwanzRueckt && gleich(neu, schwanz))) {
      zustand_ = Zustand::GAME_OVER;
      return Ereignis::SELBSTKOLLISION;
    }

    if (schwanzRueckt) {
      belegt_[index(schwanz.x, schwanz.y)] = false;
      laenge_--;
    }
    kopfAnhaengen(neu);

    if (!frisst) return Ereignis::NICHTS;

    hatFutter_ = false;
    if (laenge_ >= MAX_LAENGE) {
      zustand_ = Zustand::GEWONNEN;
      return Ereignis::GEWONNEN;
    }
    futterPlatzieren();
    return Ereignis::GEFRESSEN;
  }

  Zustand zustand() const { return zustand_; }
  Richtung richtung() const { return richtung_; }
  int laenge() const { return laenge_; }
  int punkte() const { return laenge_ - START_LAENGE; }  // = Anzahl gefressener Futter
  Punkt kopf() const { return segment(0); }
  // i = 0 ist der Kopf, i = laenge()-1 der Schwanz.
  Punkt segment(int i) const { return koerper_[(kopf_ + i) % MAX_LAENGE]; }
  bool hatFutter() const { return hatFutter_; }
  Punkt futter() const { return futter_; }
  bool istSchlange(int x, int y) const { return imFeld(x, y) && belegt_[index(x, y)]; }

  // Ruft pixel(x, y, Feld) fuer Futter, Koerper und Kopf auf (Kopf zuletzt).
  // Leere Felder werden nicht gemeldet: Der Aufrufer loescht vorher die Anzeige.
  template <typename PixelWriter>
  void zeichne(PixelWriter pixel) const {
    if (hatFutter_) pixel(futter_.x, futter_.y, Feld::FUTTER);
    for (int i = laenge_ - 1; i >= 1; i--) {
      const Punkt p = segment(i);
      pixel(p.x, p.y, Feld::KOERPER);
    }
    if (laenge_ > 0) pixel(kopf().x, kopf().y, Feld::KOPF);
  }

  // ---- Nur fuer Tests: definierte Ausgangslagen herstellen ----
  // teile[0] = Kopf. Alle Punkte muessen im Feld liegen und benachbart sein.
  void testSetzeSchlange(const Punkt *teile, int anzahl, Richtung r) {
    for (int i = 0; i < FELDER; i++) belegt_[i] = false;
    laenge_ = 0;
    kopf_ = 0;
    for (int i = anzahl - 1; i >= 0; i--) kopfAnhaengen(teile[i]);
    richtung_ = naechste_ = r;
    zustand_ = Zustand::LAEUFT;
    hatFutter_ = false;
  }
  void testSetzeFutter(int x, int y) {
    futter_ = {static_cast<int8_t>(x), static_cast<int8_t>(y)};
    hatFutter_ = true;
  }
  void testEntferneFutter() { hatFutter_ = false; }

 private:
  static bool imFeld(int x, int y) { return x >= 0 && x < BREITE && y >= 0 && y < HOEHE; }
  static int index(int x, int y) { return y * BREITE + x; }

  void kopfAnhaengen(Punkt p) {
    kopf_ = (kopf_ + MAX_LAENGE - 1) % MAX_LAENGE;
    koerper_[kopf_] = p;
    belegt_[index(p.x, p.y)] = true;
    laenge_++;
  }

  // xorshift32: klein, schnell, reproduzierbar (Tests nutzen feste Seeds).
  uint32_t zufall() {
    uint32_t z = zufall_;
    z ^= z << 13;
    z ^= z >> 17;
    z ^= z << 5;
    zufall_ = z;
    return z;
  }

  // Waehlt gleichverteilt ein freies Feld; terminiert immer (keine Wiederhol-Schleife).
  void futterPlatzieren() {
    const int frei = FELDER - laenge_;
    if (frei <= 0) {
      hatFutter_ = false;
      return;
    }
    int k = static_cast<int>(zufall() % static_cast<uint32_t>(frei));
    for (int i = 0; i < FELDER; i++) {
      if (belegt_[i]) continue;
      if (k == 0) {
        futter_ = {static_cast<int8_t>(i % BREITE), static_cast<int8_t>(i / BREITE)};
        hatFutter_ = true;
        return;
      }
      k--;
    }
  }

  Punkt koerper_[MAX_LAENGE];
  bool belegt_[FELDER];
  int kopf_ = 0;    // Index des Kopfes in koerper_
  int laenge_ = 0;
  Richtung richtung_ = Richtung::RIGHT;  // zuletzt gelaufen
  Richtung naechste_ = Richtung::RIGHT;  // fuer den naechsten Schritt vorgemerkt
  Zustand zustand_ = Zustand::LAEUFT;
  Punkt futter_ = {0, 0};
  bool hatFutter_ = false;
  uint32_t zufall_;
};

}  // namespace Snake

#endif
