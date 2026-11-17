// SENSOR-02 / CLOUD-02: Plausibilitaetspruefung fuer einen DHT22-Messwert.
//
// Ohne Arduino-Abhaengigkeit (Host-Test: Software/tests/test_dhtmesswert.cpp).
// Grenzen laut DHT22-Datenblatt: Temperatur -40..80 °C, Luftfeuchtigkeit 0..100 %.
// Die Adafruit-DHT-Library liefert NaN, wenn der Sensor nicht antwortet (falscher Pin,
// Pruefsummenfehler, zu schnelles Abfragen < 2 s).
//
// Kopien liegen in Software/SensorSheets/ (Gleichheit per cmp, docs/TESTS.md).
#ifndef DHT_MESSWERT_H
#define DHT_MESSWERT_H

#include <math.h>

namespace DhtMesswert {

enum class Ergebnis {
  OK,
  KEIN_WERT,               // NaN/unendlich: Sensor hat nicht (richtig) geantwortet
  TEMPERATUR_UNPLAUSIBEL,  // ausserhalb -40..80 °C
  FEUCHTE_UNPLAUSIBEL      // ausserhalb 0..100 %
};

const float TEMPERATUR_MIN = -40.0f;
const float TEMPERATUR_MAX = 80.0f;
const float FEUCHTE_MIN = 0.0f;
const float FEUCHTE_MAX = 100.0f;

// Der DHT22 darf hoechstens alle 2 s abgefragt werden (Datenblatt).
const unsigned long MIN_ABFRAGE_ABSTAND_MS = 2000;

inline Ergebnis pruefe(float temperatur, float feuchte) {
  if (!isfinite(temperatur) || !isfinite(feuchte)) return Ergebnis::KEIN_WERT;
  if (temperatur < TEMPERATUR_MIN || temperatur > TEMPERATUR_MAX) return Ergebnis::TEMPERATUR_UNPLAUSIBEL;
  if (feuchte < FEUCHTE_MIN || feuchte > FEUCHTE_MAX) return Ergebnis::FEUCHTE_UNPLAUSIBEL;
  return Ergebnis::OK;
}

inline const char *text(Ergebnis e) {
  switch (e) {
    case Ergebnis::OK:                     return "OK";
    case Ergebnis::KEIN_WERT:              return "keine Antwort vom Sensor";
    case Ergebnis::TEMPERATUR_UNPLAUSIBEL: return "Temperatur unplausibel";
    case Ergebnis::FEUCHTE_UNPLAUSIBEL:    return "Luftfeuchtigkeit unplausibel";
  }
  return "?";
}

}  // namespace DhtMesswert

#endif
