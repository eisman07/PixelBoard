// Host-Test fuer LedText.h und die Verwendung mit dem zentralen XY-Mapping:
//   g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledtext.cpp -o test_ledtext && ./test_ledtext
#include <stdio.h>
#include <string.h>
#include "LedMatrix.h"
#include "LedText.h"

static int fehler = 0;

static void pruefe(bool bedingung, const char *meldung) {
  if (!bedingung) {
    printf("FEHLER: %s\n", meldung);
    ++fehler;
  }
}

int main() {
  bool leds[LedMatrix::ANZAHL_LEDS] = {false};
  int geschriebenePixel = 0;
  const auto pixel = [&leds, &geschriebenePixel](int x, int y, bool an) {
    const int index = LedMatrix::xyZuIndex(x, y);
    if (index == LedMatrix::UNGUELTIG) {
      ++fehler;
      return;
    }
    leds[index] = an;
    ++geschriebenePixel;
  };

  LedText::zeichneZeichen(0, 0, 'A', pixel);
  const bool erwartetA[5][3] = {
    {true, true, true}, {true, false, true}, {true, true, true},
    {true, false, true}, {true, false, true}
  };
  for (int y = 0; y < 5; ++y) {
    for (int x = 0; x < 3; ++x) {
      const int index = LedMatrix::xyZuIndex(x, y);
      pruefe(leds[index] == erwartetA[y][x], "Glyph A stimmt nicht mit dem 3x5-Muster ueberein");
    }
  }
  pruefe(geschriebenePixel == 15, "Ein Zeichen muss genau 15 logische Pixel schreiben");

  memset(leds, 0, sizeof(leds));
  const int ende = LedText::zeichneText(1, 2, "a1", pixel);
  pruefe(ende == 8, "zeichneText liefert nicht die X-Koordinate hinter dem Text");
  pruefe(leds[LedMatrix::xyZuIndex(1, 2)], "Kleinbuchstabe wird nicht als Grossbuchstabe dargestellt");
  pruefe(leds[LedMatrix::xyZuIndex(6, 2)], "Ziffer nach einem Buchstaben wird nicht dargestellt");

  const int leerEnde = LedText::zeichneText(7, 0, "", pixel);
  pruefe(leerEnde == 7, "Leerer Text muss seine Startposition zurueckgeben");
  pruefe(LedText::zeichneText(9, 0, 0, pixel) == 9, "Null-Text muss sicher ignoriert werden");

  printf(fehler == 0 ? "Alle LED-Text-Tests bestanden\n" : "%d Fehler\n", fehler);
  return fehler == 0 ? 0 : 1;
}
