// Host-Test fuer die Joystick-Klasse (Software/Joystick/Joystick.h) mit simulierten Pins und Zeit:
//   g++ -std=c++11 -Wall -Wextra -Istubs -I../Joystick test_joystick.cpp -o test_joystick && ./test_joystick
// Deckt die in docs/TESTS.md geplanten Tastertests ab (Ruhe, kurz, lang, Prellen, Grenze 1000 ms,
// X/Y unabhaengig). Prueft das Verhalten, das die Klasse heute hat.
// millis()-Ueberlauf wird hier NICHT geprueft: Auf dem Mac ist unsigned long 64 Bit, auf dem ESP32 32 Bit.
#include <stdio.h>
#include "Arduino.h"
#include "Joystick.h"

// ---- simulierte Hardware ----
static int pinModus[40];
static int pinPegel[40];
static int adcWert[40];
static unsigned long jetzt = 0;

void pinMode(int pin, int modus) { pinModus[pin] = modus; }
int digitalRead(int pin) { return pinPegel[pin]; }
int analogRead(int pin) { return adcWert[pin]; }
unsigned long millis() { return jetzt; }

static int fehler = 0;
static int anzahl = 0;

static void pruefe(const char *name, bool ok) {
  anzahl++;
  if (!ok) {
    printf("FEHLER: %s\n", name);
    fehler++;
  }
}

const int T = 14, X = 34, Y = 35;

// Taster gedrueckt = LOW (INPUT_PULLUP, negative Logik)
static void taster(bool gedrueckt) { pinPegel[T] = gedrueckt ? LOW : HIGH; }

struct Zaehler {
  int kurz = 0;
  int lang = 0;
};

// Zeit in 5-ms-Schritten vorruecken, wie loop() im Sketch; Ereignisse zaehlen.
static void laufe(Joystick &j, unsigned long dauerMs, Zaehler &z) {
  for (unsigned long t = 0; t < dauerMs; t += 5) {
    jetzt += 5;
    j.aktualisiere();
    if (j.wurdeGedrueckt()) z.kurz++;
    if (j.wurdeLangeGedrueckt()) z.lang++;
  }
}

int main() {
  // Pins und Rohwerte
  {
    jetzt = 1000;
    taster(false);
    Joystick j(T, X, Y);
    pruefe("Taster-Pin INPUT_PULLUP", pinModus[T] == INPUT_PULLUP);
    adcWert[X] = 123;
    adcWert[Y] = 3456;
    j.aktualisiere();
    pruefe("X roh", j.getX() == 123);
    pruefe("Y roh", j.getY() == 3456);
    adcWert[X] = 4095;
    j.aktualisiere();
    pruefe("X aendert sich unabhaengig von Y", j.getX() == 4095 && j.getY() == 3456);
  }

  // Ruhe: keine Ereignisse
  {
    jetzt = 1000;
    taster(false);
    Joystick j(T, X, Y);
    Zaehler z;
    laufe(j, 3000, z);
    pruefe("Ruhe: kein Ereignis", z.kurz == 0 && z.lang == 0 && !j.istGedrueckt());
  }

  // Kurzer Druck: genau ein Kurz-Ereignis, erst nach dem Loslassen
  {
    jetzt = 1000;
    taster(false);
    Joystick j(T, X, Y);
    Zaehler z;
    laufe(j, 100, z);
    taster(true);
    laufe(j, 300, z);
    pruefe("kurz: waehrend Druck noch kein Ereignis", z.kurz == 0 && j.istGedrueckt());
    taster(false);
    laufe(j, 500, z);
    pruefe("kurz: genau ein Kurz-Ereignis", z.kurz == 1 && z.lang == 0);
  }

  // Langer Druck: genau ein Lang-Ereignis waehrend des Haltens, danach kein Kurz-Ereignis
  {
    jetzt = 1000;
    taster(false);
    Joystick j(T, X, Y);
    Zaehler z;
    laufe(j, 100, z);
    taster(true);
    laufe(j, 1500, z);
    pruefe("lang: Ereignis waehrend Halten", z.lang == 1 && z.kurz == 0);
    taster(false);
    laufe(j, 500, z);
    pruefe("lang: danach kein Kurz-Ereignis", z.lang == 1 && z.kurz == 0);
  }

  // Prellen beim Druecken: zusaetzliche Flanken innerhalb 50 ms werden ignoriert
  {
    jetzt = 1000;
    taster(false);
    Joystick j(T, X, Y);
    Zaehler z;
    laufe(j, 100, z);
    for (int i = 0; i < 6; i++) {  // 30 ms Prellen
      taster(i % 2 == 0);
      laufe(j, 5, z);
    }
    taster(true);
    laufe(j, 200, z);
    taster(false);
    laufe(j, 300, z);
    pruefe("Prellen: genau ein Kurz-Ereignis", z.kurz == 1 && z.lang == 0);
  }

  // Grenze 1000 ms: genau 1000 ms gehalten zaehlt als lang
  {
    jetzt = 1000;
    taster(false);
    Joystick j(T, X, Y);
    j.aktualisiere();
    jetzt += 100;
    taster(true);
    j.aktualisiere();  // Druckbeginn
    jetzt += 999;
    j.aktualisiere();
    pruefe("999 ms: noch nicht lang", !j.wurdeLangeGedrueckt());
    jetzt += 1;
    j.aktualisiere();
    pruefe("1000 ms: lang", j.wurdeLangeGedrueckt());
  }

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
