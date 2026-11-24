// Host-Test fuer DisplayBild.h (LED-07, Bild und TextStift des DisplayTasks):
//   g++ -std=c++11 -Wall -Wextra -Wpedantic -I../LedMatrix test_displaybild.cpp -o /tmp/pixelboard_test_displaybild && /tmp/pixelboard_test_displaybild
// Die FreeRTOS-Teile (DisplayTask.cpp: Mutex, Notification, FastLED) werden auf dem ESP32
// mit Software/DisplayTaskDemo/ geprueft (docs/TESTS.md).
#include <stdio.h>
#include "DisplayBild.h"
#include "LedMatrix.h"
#include "LedScroller.h"
#include "LedText.h"

using DisplayBild::Bild;
using DisplayBild::Farbe;

static int fehler = 0;

static void pruefe(bool bedingung, const char *meldung) {
  if (!bedingung) {
    printf("FEHLER: %s\n", meldung);
    ++fehler;
  }
}

static int zaehleFarbe(const Bild &bild, const Farbe &farbe) {
  int anzahl = 0;
  for (int y = 0; y < LedMatrix::HOEHE; ++y) {
    for (int x = 0; x < LedMatrix::BREITE; ++x) {
      if (bild.pixel(x, y) == farbe) ++anzahl;
    }
  }
  return anzahl;
}

static void testGroesseUndStart() {
  pruefe(Bild::BREITE == 32 && Bild::HOEHE == 16, "Bild muss der 32x16-Matrix entsprechen");
  Bild bild;
  pruefe(zaehleFarbe(bild, DisplayBild::SCHWARZ) == LedMatrix::ANZAHL_LEDS,
         "Neues Bild muss komplett schwarz sein");
}

static void testSetPixel() {
  Bild bild;
  const Farbe farbe = {1, 2, 3};
  pruefe(bild.setPixel(0, 0, farbe), "(0,0) muss setzbar sein");
  pruefe(bild.setPixel(31, 15, farbe), "(31,15) muss setzbar sein");
  pruefe(bild.pixel(0, 0) == farbe, "(0,0) muss die gesetzte Farbe liefern");
  pruefe(bild.pixel(31, 15) == farbe, "(31,15) muss die gesetzte Farbe liefern");
  pruefe(bild.pixel(1, 0) == DisplayBild::SCHWARZ, "Nachbarpixel darf sich nicht aendern");

  pruefe(!bild.setPixel(-1, 0, farbe), "x = -1 muss abgelehnt werden");
  pruefe(!bild.setPixel(32, 0, farbe), "x = 32 muss abgelehnt werden");
  pruefe(!bild.setPixel(0, -1, farbe), "y = -1 muss abgelehnt werden");
  pruefe(!bild.setPixel(0, 16, farbe), "y = 16 muss abgelehnt werden");
  pruefe(zaehleFarbe(bild, farbe) == 2, "Abgelehnte Pixel duerfen nichts veraendern");
  pruefe(bild.pixel(-1, 0) == DisplayBild::SCHWARZ, "Pixel ausserhalb muss SCHWARZ liefern");
  pruefe(bild.pixel(0, 16) == DisplayBild::SCHWARZ, "Pixel unterhalb muss SCHWARZ liefern");
}

static void testFuellenUndLeeren() {
  Bild bild;
  bild.fuellen(DisplayBild::ROT);
  pruefe(zaehleFarbe(bild, DisplayBild::ROT) == LedMatrix::ANZAHL_LEDS, "fuellen muss alle Pixel setzen");
  bild.leeren();
  pruefe(zaehleFarbe(bild, DisplayBild::SCHWARZ) == LedMatrix::ANZAHL_LEDS, "leeren muss alle Pixel loeschen");
}

static void testRechteckNurEigenerBereich() {
  Bild bild;
  bild.fuellen(DisplayBild::WEISS);
  // Oberes Panel loeschen, unteres muss unveraendert bleiben.
  bild.fuelleRechteck(0, 0, LedMatrix::BREITE, LedMatrix::PANEL_HOEHE, DisplayBild::SCHWARZ);
  pruefe(zaehleFarbe(bild, DisplayBild::SCHWARZ) == LedMatrix::LEDS_PRO_PANEL,
         "Rechteck muss genau das obere Panel loeschen");
  pruefe(bild.pixel(31, 7) == DisplayBild::SCHWARZ, "(31,7) gehoert zum oberen Panel");
  pruefe(bild.pixel(0, 8) == DisplayBild::WEISS, "(0,8) gehoert zum unteren Panel und bleibt");

  // Teilweise ausserhalb: wird abgeschnitten, kein Absturz, nichts ausserhalb.
  Bild rand;
  rand.fuelleRechteck(30, 14, 5, 5, DisplayBild::BLAU);
  pruefe(zaehleFarbe(rand, DisplayBild::BLAU) == 4, "Rechteck am Rand muss abgeschnitten werden");
  rand.fuelleRechteck(-3, -3, 2, 2, DisplayBild::BLAU);
  pruefe(zaehleFarbe(rand, DisplayBild::BLAU) == 4, "Rechteck komplett ausserhalb darf nichts zeichnen");
}

static void testAusgebenUeberMapping() {
  Bild bild;
  const Farbe a = {10, 20, 30};
  const Farbe b = {40, 50, 60};
  bild.setPixel(0, 0, a);
  bild.setPixel(31, 15, b);

  // Wie im DisplayTask: jeden Pixel ueber das zentrale Mapping in einen LED-Puffer schreiben.
  Farbe leds[LedMatrix::ANZAHL_LEDS];
  int aufrufe = 0;
  int ungueltig = 0;
  bild.ausgeben([&](int x, int y, const Farbe &f) {
    ++aufrufe;
    const int index = LedMatrix::xyZuIndex(x, y);
    if (index == LedMatrix::UNGUELTIG) {
      ++ungueltig;
      return;
    }
    leds[index] = f;
  });
  pruefe(aufrufe == LedMatrix::ANZAHL_LEDS, "ausgeben muss jeden Pixel genau einmal melden");
  pruefe(ungueltig == 0, "ausgeben darf nur gueltige Koordinaten melden");
  pruefe(leds[LedMatrix::xyZuIndex(0, 0)] == a, "(0,0) muss am Mapping-Index ankommen");
  pruefe(leds[LedMatrix::xyZuIndex(31, 15)] == b, "(31,15) muss am Mapping-Index ankommen");
  pruefe(leds[LedMatrix::xyZuIndex(5, 5)] == DisplayBild::SCHWARZ, "Leere Pixel muessen schwarz ankommen");
}

static void testTextStift() {
  // Ohne Hintergrund: "aus"-Pixel lassen Vorhandenes stehen (z. B. Status-Pixel).
  Bild bild;
  bild.setPixel(1, 1, DisplayBild::BLAU);
  LedText::zeichneZeichen(0, 0, '1', DisplayBild::TextStift(bild, DisplayBild::WEISS));
  // '1' = {2,6,2,2,7}: Zeile 0 nur Mitte an, Zeile 1 Mitte und links.
  pruefe(bild.pixel(1, 0) == DisplayBild::WEISS, "'1' Zeile 0 Mitte muss an sein");
  pruefe(bild.pixel(0, 0) == DisplayBild::SCHWARZ, "'1' Zeile 0 links muss aus bleiben");
  pruefe(bild.pixel(0, 1) == DisplayBild::WEISS, "'1' Zeile 1 links muss an sein");
  pruefe(bild.pixel(2, 1) == DisplayBild::SCHWARZ, "'1' Zeile 1 rechts muss aus bleiben");

  // Mit Hintergrund und Versatz: landet auf dem unteren Panel und loescht "aus"-Pixel.
  Bild unten;
  unten.fuellen(DisplayBild::ROT);
  LedText::zeichneZeichen(0, 0, '1', DisplayBild::TextStift(unten, DisplayBild::GRUEN, 0, 8, true));
  pruefe(unten.pixel(1, 8) == DisplayBild::GRUEN, "Versatz dy = 8 muss aufs untere Panel zeichnen");
  pruefe(unten.pixel(0, 8) == DisplayBild::SCHWARZ, "mitHintergrund muss aus-Pixel loeschen");
  pruefe(unten.pixel(1, 0) == DisplayBild::ROT, "Oberes Panel darf vom Versatz-Text unberuehrt bleiben");
}

static void testLaufschriftAufUnteremPanel() {
  // Wie LauftextTask in DisplayTaskDemo: 32x8-Laufschrift mit dy = 8.
  Bild bild;
  bild.fuelleRechteck(0, 0, LedMatrix::BREITE, LedMatrix::PANEL_HOEHE, DisplayBild::WEISS);
  LedScroller::Laufschrift laufschrift;
  pruefe(laufschrift.starte("A", LedMatrix::PANEL_HOEHE, 1, 1), "Laufschrift muss starten");
  const DisplayBild::TextStift stift(bild, DisplayBild::GRUEN, 0, LedMatrix::PANEL_HOEHE, true);
  // Erster Frame steht noch rechts ausserhalb (x = 32), der zweite tritt bei x = 31 ein.
  pruefe(laufschrift.aktualisiere(0, stift), "Erster Laufschrift-Frame muss gezeichnet werden");
  pruefe(laufschrift.aktualisiere(1, stift), "Zweiter Laufschrift-Frame muss gezeichnet werden");
  pruefe(bild.pixel(31, 9) == DisplayBild::GRUEN, "Text muss rechts auf dem unteren Panel eintreten");
  pruefe(zaehleFarbe(bild, DisplayBild::WEISS) == LedMatrix::LEDS_PRO_PANEL,
         "Laufschrift darf das obere Panel nicht loeschen");
}

int main() {
  testGroesseUndStart();
  testSetPixel();
  testFuellenUndLeeren();
  testRechteckNurEigenerBereich();
  testAusgebenUeberMapping();
  testTextStift();
  testLaufschriftAufUnteremPanel();

  printf(fehler == 0 ? "Alle DisplayBild-Tests bestanden\n" : "%d Fehler\n", fehler);
  return fehler == 0 ? 0 : 1;
}
