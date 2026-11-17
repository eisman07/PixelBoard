// Host-Test fuer DhtMesswert.h (SENSOR-02 / CLOUD-02), ohne Hardware:
//   g++ -std=c++11 -Wall -Wextra -I../DHT22_Test test_dhtmesswert.cpp -o test_dhtmesswert && ./test_dhtmesswert
#include <math.h>
#include <stdio.h>
#include "DhtMesswert.h"

static int fehler = 0;
static int anzahl = 0;

static void pruefe(const char *name, bool ok) {
  anzahl++;
  if (!ok) {
    printf("FEHLER: %s\n", name);
    fehler++;
  }
}

using DhtMesswert::Ergebnis;

int main() {
  pruefe("Zimmerwerte OK", DhtMesswert::pruefe(21.5f, 45.0f) == Ergebnis::OK);
  pruefe("Grenzen OK (-40/0)", DhtMesswert::pruefe(-40.0f, 0.0f) == Ergebnis::OK);
  pruefe("Grenzen OK (80/100)", DhtMesswert::pruefe(80.0f, 100.0f) == Ergebnis::OK);
  pruefe("Temperatur NaN -> KEIN_WERT", DhtMesswert::pruefe(NAN, 45.0f) == Ergebnis::KEIN_WERT);
  pruefe("Feuchte NaN -> KEIN_WERT", DhtMesswert::pruefe(21.0f, NAN) == Ergebnis::KEIN_WERT);
  pruefe("unendlich -> KEIN_WERT", DhtMesswert::pruefe(INFINITY, 45.0f) == Ergebnis::KEIN_WERT);
  pruefe("-40.1 °C unplausibel", DhtMesswert::pruefe(-40.1f, 45.0f) == Ergebnis::TEMPERATUR_UNPLAUSIBEL);
  pruefe("80.1 °C unplausibel", DhtMesswert::pruefe(80.1f, 45.0f) == Ergebnis::TEMPERATUR_UNPLAUSIBEL);
  pruefe("-0.1 % unplausibel", DhtMesswert::pruefe(20.0f, -0.1f) == Ergebnis::FEUCHTE_UNPLAUSIBEL);
  pruefe("100.1 % unplausibel", DhtMesswert::pruefe(20.0f, 100.1f) == Ergebnis::FEUCHTE_UNPLAUSIBEL);
  pruefe("Temperatur wird zuerst gemeldet",
         DhtMesswert::pruefe(200.0f, 200.0f) == Ergebnis::TEMPERATUR_UNPLAUSIBEL);
  pruefe("text()", DhtMesswert::text(Ergebnis::OK)[0] == 'O');

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
