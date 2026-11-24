// Host-Test fuer UhrAnzeige.h (TIME-03, Uhrzeit "HH:MM" auf der Matrix):
//   g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_uhranzeige.cpp -o /tmp/pixelboard_test_uhranzeige && /tmp/pixelboard_test_uhranzeige
// Layout: Ziffern 6x10 bei x = 1..6, 8..13, 18..23, 25..30; Doppelpunkt x = 15..16; y = 3..12.
#include <stdio.h>
#include "DisplayBild.h"
#include "UhrAnzeige.h"

using DisplayBild::Bild;

static int fehler = 0;
static const DisplayBild::Farbe FARBE = DisplayBild::WEISS;

static void pruefe(bool bedingung, const char *meldung) {
  if (!bedingung) {
    printf("FEHLER: %s\n", meldung);
    ++fehler;
  }
}

static bool an(const Bild &bild, int x, int y) {
  return bild.pixel(x, y) == FARBE;
}

// Alle Pixel eines Rechtecks an bzw. aus?
static bool alleAn(const Bild &bild, int x, int y, int b, int h) {
  for (int py = y; py < y + h; ++py)
    for (int px = x; px < x + b; ++px)
      if (!an(bild, px, py)) return false;
  return true;
}

static bool alleAus(const Bild &bild, int x, int y, int b, int h) {
  for (int py = y; py < y + h; ++py)
    for (int px = x; px < x + b; ++px)
      if (an(bild, px, py)) return false;
  return true;
}

static Bild zeichne(const UhrAnzeige::Stand &stand) {
  Bild bild;
  bild.fuellen(DisplayBild::ROT);  // altes Bild: muss komplett ueberschrieben werden
  UhrAnzeige::zeichne(bild, stand, FARBE);
  return bild;
}

static void testLayoutKonstanten() {
  pruefe(UhrAnzeige::GESAMT_BREITE == 30, "Uhr muss 30 Spalten breit sein");
  pruefe(UhrAnzeige::START_X == 1, "Uhr muss bei x = 1 beginnen (zentriert)");
  pruefe(UhrAnzeige::START_Y == 3, "Uhr muss bei y = 3 beginnen (zentriert)");
  pruefe(UhrAnzeige::START_X + UhrAnzeige::GESAMT_BREITE <= LedMatrix::BREITE, "Uhr muss in die Breite passen");
}

static void testZwoelfVierunddreissig() {
  const Bild bild = zeichne(UhrAnzeige::standAus(true, 12, 34, 0));

  pruefe(bild.pixel(0, 0) == DisplayBild::SCHWARZ, "Altes Bild muss geloescht sein");
  pruefe(alleAus(bild, 0, 0, 32, 3), "Zeilen 0..2 muessen frei bleiben");
  pruefe(alleAus(bild, 0, 13, 32, 3), "Zeilen 13..15 muessen frei bleiben");
  pruefe(alleAus(bild, 0, 0, 1, 16) && alleAus(bild, 31, 0, 1, 16), "Rand x = 0 und x = 31 muss frei bleiben");

  // '1' = {2,6,2,2,7} bei x = 1: oben nur die Mitte (x 3..4), unten volle Breite (x 1..6).
  pruefe(alleAn(bild, 3, 3, 2, 2), "'1' oben Mitte muss 2x2 an sein");
  pruefe(alleAus(bild, 1, 3, 2, 2), "'1' oben links muss aus sein");
  pruefe(alleAn(bild, 1, 11, 6, 2), "'1' Fuss muss volle Breite haben");

  // '2' = {7,1,7,4,7} bei x = 8: Zeile 1 nur rechts, Zeile 3 nur links.
  pruefe(alleAn(bild, 12, 5, 2, 2) && alleAus(bild, 8, 5, 4, 2), "'2' Zeile 1 nur rechts");
  pruefe(alleAn(bild, 8, 9, 2, 2) && alleAus(bild, 10, 9, 4, 2), "'2' Zeile 3 nur links");

  // Doppelpunkt x = 15..16 in Zeile 1 und 3 (y 5..6 und 9..10), dazwischen aus.
  pruefe(alleAn(bild, 15, 5, 2, 2) && alleAn(bild, 15, 9, 2, 2), "Doppelpunkt muss in geraden Sekunden an sein");
  pruefe(alleAus(bild, 15, 3, 2, 2) && alleAus(bild, 15, 7, 2, 2) && alleAus(bild, 15, 11, 2, 2),
         "Zwischen den Punkten muss frei sein");
  pruefe(alleAus(bild, 14, 3, 1, 10) && alleAus(bild, 17, 3, 1, 10), "Abstand um den Doppelpunkt muss frei sein");

  // '3' bei x = 18: Zeile 0 voll; '4' = {5,5,7,1,1} bei x = 25: Zeile 0 aussen an, Mitte aus.
  pruefe(alleAn(bild, 18, 3, 6, 2), "'3' oben muss voll sein");
  pruefe(alleAn(bild, 25, 3, 2, 2) && alleAus(bild, 27, 3, 2, 2) && alleAn(bild, 29, 3, 2, 2),
         "'4' oben: links und rechts an, Mitte aus");
  pruefe(alleAn(bild, 29, 11, 2, 2) && alleAus(bild, 25, 11, 4, 2), "'4' unten nur rechts");
}

static void testDoppelpunktBlinkt() {
  const Bild aus = zeichne(UhrAnzeige::standAus(true, 12, 34, 1));
  pruefe(alleAus(aus, 15, 3, 2, 10), "Doppelpunkt muss in ungeraden Sekunden aus sein");
  pruefe(alleAn(aus, 18, 3, 6, 2), "Ziffern muessen bei aus-Doppelpunkt bleiben");
}

static void testFuehrendeNullUndGrenzen() {
  const Bild bild = zeichne(UhrAnzeige::standAus(true, 0, 5, 0));
  // '0' = {7,5,5,5,7}: Zeile 2 aussen an, Mitte aus.
  pruefe(alleAn(bild, 1, 7, 2, 2) && alleAus(bild, 3, 7, 2, 2) && alleAn(bild, 5, 7, 2, 2),
         "00:05 muss mit fuehrender Null beginnen");
  // '5' = {7,4,7,1,7} bei x = 25: Zeile 1 nur links.
  pruefe(alleAn(bild, 25, 5, 2, 2) && alleAus(bild, 27, 5, 4, 2), "Minute 05 muss als 5 enden");

  pruefe(UhrAnzeige::standAus(true, 23, 59, 59).gueltig, "23:59:59 muss gueltig sein");
  pruefe(UhrAnzeige::standAus(true, 23, 59, 60).gueltig, "Schaltsekunde 60 muss gueltig sein");
  pruefe(!UhrAnzeige::standAus(true, 24, 0, 0).gueltig, "Stunde 24 muss ungueltig sein");
  pruefe(!UhrAnzeige::standAus(true, -1, 0, 0).gueltig, "Stunde -1 muss ungueltig sein");
  pruefe(!UhrAnzeige::standAus(true, 12, 60, 0).gueltig, "Minute 60 muss ungueltig sein");
  pruefe(!UhrAnzeige::standAus(true, 12, 0, 61).gueltig, "Sekunde 61 muss ungueltig sein");
}

static void testUngueltigZeigtStriche() {
  const Bild bild = zeichne(UhrAnzeige::standAus(false, 12, 34, 1));
  // '-' = Zeile 2 voll -> y 7..8 ueber jede Ziffer.
  const int ziffernX[4] = {1, 8, 18, 25};
  for (int i = 0; i < 4; ++i) {
    pruefe(alleAn(bild, ziffernX[i], 7, 6, 2), "'--:--': Strich muss ueber die ganze Ziffer gehen");
    pruefe(alleAus(bild, ziffernX[i], 3, 6, 4) && alleAus(bild, ziffernX[i], 9, 6, 4),
           "'--:--': ober- und unterhalb des Strichs muss frei sein");
  }
  pruefe(alleAn(bild, 15, 5, 2, 2) && alleAn(bild, 15, 9, 2, 2),
         "'--:--': Doppelpunkt muss ohne gueltige Zeit ruhig an sein");
}

static void testAenderungserkennung() {
  using UhrAnzeige::standAus;
  pruefe(standAus(true, 12, 34, 0) == standAus(true, 12, 34, 2), "Gleiche Minute und Doppelpunkt: kein Neuzeichnen");
  pruefe(standAus(true, 12, 34, 0) != standAus(true, 12, 34, 1), "Doppelpunkt-Wechsel muss neu zeichnen");
  pruefe(standAus(true, 12, 34, 58) != standAus(true, 12, 35, 0), "Minutenwechsel muss neu zeichnen");
  pruefe(standAus(true, 12, 59, 0) != standAus(true, 13, 0, 0), "Stundenwechsel muss neu zeichnen");
  pruefe(standAus(false, 1, 2, 0) == standAus(false, 3, 4, 1), "Ohne gueltige Zeit: immer gleiches Bild");
  pruefe(standAus(false, 0, 0, 0) != standAus(true, 0, 0, 0), "Zeit wird gueltig: muss neu zeichnen");
}

int main() {
  testLayoutKonstanten();
  testZwoelfVierunddreissig();
  testDoppelpunktBlinkt();
  testFuehrendeNullUndGrenzen();
  testUngueltigZeigtStriche();
  testAenderungserkennung();

  printf(fehler == 0 ? "Alle Uhr-Anzeige-Tests bestanden\n" : "%d Fehler\n", fehler);
  return fehler == 0 ? 0 : 1;
}
