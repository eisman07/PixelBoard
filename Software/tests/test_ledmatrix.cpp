// Host-Test für LedMatrix.h (ohne Hardware):
//   g++ -std=c++11 -Wall -Wextra -I../LedMatrix test_ledmatrix.cpp -o test_ledmatrix && ./test_ledmatrix
// Erwartete Werte gelten für die Platzhalter LED0_RECHTS = false, LED0_UNTEN = false.
#include <stdio.h>
#include "LedMatrix.h"

static int fehler = 0;

static void pruefe(int x, int y, int erwartet) {
  int ist = LedMatrix::xyZuIndex(x, y);
  if (ist != erwartet) {
    printf("FEHLER (%d,%d): erwartet %d, ist %d\n", x, y, erwartet, ist);
    fehler++;
  }
}

int main() {
  // Eckpunkte oberes Panel
  pruefe(0, 0, 0);
  pruefe(0, 7, 7);
  pruefe(1, 7, 8);      // Zickzack: Spalte 1 läuft zurück nach oben
  pruefe(1, 0, 15);
  pruefe(31, 0, 255);   // Spalte 31 ungerade -> oben ist das Ende
  pruefe(31, 7, 248);

  // Übergang oberes/unteres Panel und 180°-Drehung
  pruefe(31, 15, 256);  // LED 0 des unteren Panels liegt rechts unten
  pruefe(31, 8, 263);
  pruefe(0, 8, 504);    // linke obere Ecke des unteren Panels = Spalte 31, ungerade
  pruefe(0, 15, 511);   // (0, maxY) = letzte LED des unteren Panels

  // Grenzen
  pruefe(-1, 0, LedMatrix::UNGUELTIG);
  pruefe(0, -1, LedMatrix::UNGUELTIG);
  pruefe(32, 0, LedMatrix::UNGUELTIG);
  pruefe(0, 16, LedMatrix::UNGUELTIG);

  // Jede Koordinate muss genau einen eindeutigen Index treffen.
  bool belegt[LedMatrix::ANZAHL_LEDS] = {false};
  for (int y = 0; y < LedMatrix::HOEHE; y++) {
    for (int x = 0; x < LedMatrix::BREITE; x++) {
      int i = LedMatrix::xyZuIndex(x, y);
      if (i < 0 || i >= LedMatrix::ANZAHL_LEDS || belegt[i]) {
        printf("FEHLER: Index %d bei (%d,%d) ungueltig oder doppelt\n", i, x, y);
        fehler++;
      } else {
        belegt[i] = true;
      }
    }
  }

  printf(fehler == 0 ? "Alle Tests bestanden\n" : "%d Fehler\n", fehler);
  return fehler == 0 ? 0 : 1;
}
