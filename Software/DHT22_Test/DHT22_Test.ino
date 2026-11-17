// SENSOR-01 + SENSOR-02: DHT22-Datenpin finden und Sensor standalone auslesen (ohne FreeRTOS-Task).
//
// SENSOR-01: GPIO 13 ist nur ein Kandidat (docs/HARDWARE.md). Beim Start wird zuerst GPIO 13,
//   danach jeder freie Kandidaten-GPIO einmal abgefragt. Der Pin, an dem ein gueltiger
//   Messwert zurueckkommt, wird ausgegeben -> in docs/HARDWARE.md als bestaetigt eintragen
//   und DHT_PIN unten (sowie in Software/SensorSheets/) darauf setzen.
// SENSOR-02: Danach alle 2,5 s Temperatur und Luftfeuchtigkeit mit Plausibilitaetspruefung.
//
// Nicht abgefragt werden bereits belegte oder ungeeignete Pins:
//   14/34/35 Joystick, 27/32/33 externer Joystick, 25/26 LED-Panels,
//   0/2/12 Boot-Strapping, 1/3 Serial, 6-11 Flash, 36/39 nur Eingang (DHT braucht Ausgang).
//
// Bibliotheken: "DHT sensor library" und "Adafruit Unified Sensor" (Adafruit, Bibliotheksverwalter).
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include <DHT.h>
#include "DhtMesswert.h"

const uint8_t DHT_PIN = 13;   // bestaetigt per Pinsuche am 2026-11-17 (SENSOR-01, docs/HARDWARE.md)
const bool PIN_SUCHE = false;  // true: beim Start alle KANDIDATEN abfragen (z. B. nach Umbau)
const uint8_t KANDIDATEN[] = {13, 4, 5, 15, 16, 17, 18, 19, 21, 22, 23};
const unsigned long MESS_INTERVALL_MS = 2500;  // DHT22: mindestens 2 s

DHT *dht = nullptr;
uint8_t aktiverPin = DHT_PIN;
unsigned long messungen = 0, fehler = 0;

// Fragt den Pin einmal ab. true, wenn ein plausibler Messwert zurueckkommt.
bool pinTesten(uint8_t pin, float &t, float &h) {
  DHT probe(pin, DHT22);
  probe.begin();
  h = probe.readHumidity(true);  // true: sofort messen, nicht auf das 2-s-Intervall warten
  t = probe.readTemperature(false, false);
  pinMode(pin, INPUT);  // Pin wieder freigeben
  return DhtMesswert::pruefe(t, h) == DhtMesswert::Ergebnis::OK;
}

uint8_t pinSuchen() {
  Serial.println("SENSOR-01: Suche DHT22-Datenpin ...");
  int gefunden = -1;
  for (uint8_t pin : KANDIDATEN) {
    float t, h;
    const bool ok = pinTesten(pin, t, h);
    if (ok) {
      Serial.printf("  GPIO %2u: ANTWORT  %.1f °C  %.1f %%\n", pin, t, h);
      if (gefunden < 0) gefunden = pin;
    } else {
      Serial.printf("  GPIO %2u: -\n", pin);
    }
    delay(50);
  }
  if (gefunden < 0) {
    Serial.printf("SENSOR-01: Kein DHT22 gefunden. Verkabelung/Versorgung pruefen. Weiter mit GPIO %u.\n", DHT_PIN);
    return DHT_PIN;
  }
  Serial.printf("SENSOR-01: DHT22 antwortet an GPIO %d -> in docs/HARDWARE.md eintragen.\n", gefunden);
  return (uint8_t)gefunden;
}

void setup() {
  Serial.begin(9600);
  delay(2000);  // DHT22 braucht nach dem Einschalten ca. 1-2 s
  Serial.println();
  Serial.println("SENSOR-01/02 DHT22-Test gestartet");

  aktiverPin = PIN_SUCHE ? pinSuchen() : DHT_PIN;
  dht = new DHT(aktiverPin, DHT22);
  dht->begin();
  Serial.printf("SENSOR-02: Lese DHT22 an GPIO %u alle %lu ms\n", aktiverPin, MESS_INTERVALL_MS);
}

void loop() {
  static unsigned long letzteMessung = 0;
  const unsigned long jetzt = millis();
  if (jetzt - letzteMessung < MESS_INTERVALL_MS) return;
  letzteMessung = jetzt;

  const float h = dht->readHumidity();
  const float t = dht->readTemperature();
  messungen++;
  const DhtMesswert::Ergebnis e = DhtMesswert::pruefe(t, h);
  if (e == DhtMesswert::Ergebnis::OK) {
    Serial.printf("[%6lu s] Temperatur %5.1f °C | Luftfeuchtigkeit %5.1f %% | Fehler %lu/%lu\n",
                  jetzt / 1000, t, h, fehler, messungen);
  } else {
    fehler++;
    Serial.printf("[%6lu s] FEHLER: %s | Fehler %lu/%lu\n", jetzt / 1000, DhtMesswert::text(e), fehler,
                  messungen);
  }
}
