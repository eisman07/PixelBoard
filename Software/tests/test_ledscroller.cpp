// Host-Test fuer LedScroller.h und das zentrale XY-Mapping:
//   g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_ledscroller.cpp -o /tmp/pixelboard_test_ledscroller && /tmp/pixelboard_test_ledscroller
#include <stdio.h>
#include "LedMatrix.h"
#include "LedScroller.h"

static int fehler = 0;

static void pruefe(bool bedingung, const char *meldung) {
  if (!bedingung) {
    printf("FEHLER: %s\n", meldung);
    ++fehler;
  }
}

int main() {
  bool leds[LedMatrix::ANZAHL_LEDS] = {false};
  const auto pixel = [&leds](int x, int y, bool an) {
    const int index = LedMatrix::xyZuIndex(x, y);
    if (index != LedMatrix::UNGUELTIG) leds[index] = an;
  };

  LedScroller::Laufschrift lauftext;
  pruefe(lauftext.starte("A", 8, 1, 100), "Ein gueltiger Einzelpanel-Text muss starten");
  pruefe(lauftext.istAktiv(), "Laufschrift muss nach dem Start aktiv sein");
  pruefe(lauftext.aktualisiere(0, pixel), "Erster Frame muss sofort gezeichnet werden");
  pruefe(!lauftext.aktualisiere(99, pixel), "Frame darf vor Ablauf des Intervalls nicht wechseln");
  pruefe(lauftext.aktualisiere(100, pixel), "Frame muss nach Ablauf des Intervalls wechseln");
  pruefe(leds[LedMatrix::xyZuIndex(31, 1)], "Text muss am rechten Matrixrand eintreten");
  pruefe(!lauftext.aktualisiere(150, pixel), "Geschwindigkeit muss pro Pixel einstellbar sein");
  pruefe(lauftext.aktualisiere(200, pixel), "Naechster Pixel-Schritt muss nach 100 ms erfolgen");
  pruefe(!leds[LedMatrix::xyZuIndex(31, 2)], "Vorheriger Frame muss vor dem Neuzeichnen geloescht werden");
  pruefe(leds[LedMatrix::xyZuIndex(30, 2)], "Text muss beim Scrollen nach links wandern");

  pruefe(!lauftext.starte("", 8, 1, 100), "Leerer Text darf nicht starten");
  pruefe(!lauftext.istAktiv(), "Ungueltiger Start muss den Lauf stoppen");
  pruefe(!lauftext.aktualisiere(300, pixel), "Gestoppte Laufschrift darf keinen Frame zeichnen");
  pruefe(!lauftext.starte("A", 8, 4, 100), "Zeichen ausserhalb der Panelhoehe darf nicht starten");

  printf(fehler == 0 ? "Alle Laufschrift-Tests bestanden\n" : "%d Fehler\n", fehler);
  return fehler == 0 ? 0 : 1;
}
