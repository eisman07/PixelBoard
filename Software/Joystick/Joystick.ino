// JOY-01 + JOY-02: Joystick-Hardwaretest mit Richtungserkennung (Standalone, ohne FreeRTOS-Task).
//
// Ausgabe (Serial, 9600 Baud):
//   - beim Start: gemessene Ruhelage (Joystick dabei NICHT beruehren)
//   - sofort: kurzer / langer Tastendruck, jeder Richtungswechsel
//   - alle 500 ms: X, Y, bisher gemessene Minima/Maxima, aktuelle Richtung
//
// Ablauf JOY-01 (Ergebnisse in docs/TESTS.md und docs/HARDWARE.md eintragen):
//   1. Hebel in alle vier Endlagen druecken -> Min/Max = ADC-Wertebereich je Achse.
//   2. Notieren, welche Hebelrichtung X bzw. Y groesser macht (Achsenrichtung).
//   3. Kurz druecken (< 1 s) und lang druecken (>= 1 s) -> je genau eine Meldung.
// Ablauf JOY-02: Hebel nach oben/unten/links/rechts -> passende Richtung; stimmt sie nicht,
// in EINSTELLUNGEN invertiereX/invertiereY/tauscheAchsen setzen.
//
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include "Joystick.h"
#include "JoystickRichtung.h"

const int TASTER_PIN = 14;  // bestaetigt (docs/HARDWARE.md)
const int X_PIN = 34;
const int Y_PIN = 35;
const unsigned long AUSGABE_INTERVALL = 500;
const int MITTE_MESSUNGEN = 32;

Joystick joystick(TASTER_PIN, X_PIN, Y_PIN);
JoystickRichtung::Erkennung richtung;

int minX = 1 << 30, maxX = -1, minY = 1 << 30, maxY = -1;
unsigned long letzteAusgabe = 0;

void ruhelageMessen() {
  long summeX = 0, summeY = 0;
  for (int i = 0; i < MITTE_MESSUNGEN; i++) {
    joystick.aktualisiere();
    summeX += joystick.getX();
    summeY += joystick.getY();
    delay(10);
  }
  const int mx = (int)(summeX / MITTE_MESSUNGEN);
  const int my = (int)(summeY / MITTE_MESSUNGEN);
  richtung.setzeMitte(mx, my);
  Serial.printf("Ruhelage: X=%d Y=%d (Schwelle %d, Hysterese %d)\n", mx, my,
                richtung.einstellungen().schwelle, richtung.einstellungen().hysterese);
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("JOY-01/02 Joystick-Test gestartet - Joystick nicht beruehren ...");
  ruhelageMessen();
  Serial.println("Jetzt Hebel bewegen und Taster druecken.");
}

void loop() {
  joystick.aktualisiere();
  const int x = joystick.getX();
  const int y = joystick.getY();
  if (x < minX) minX = x;
  if (x > maxX) maxX = x;
  if (y < minY) minY = y;
  if (y > maxY) maxY = y;

  if (joystick.wurdeGedrueckt()) {
    Serial.println("Taster wurde kurz gedrückt");
  }
  if (joystick.wurdeLangeGedrueckt()) {
    Serial.println("Taster wurde lange gedrückt");
  }

  const JoystickRichtung::Richtung vorher = richtung.aktuell();
  const JoystickRichtung::Richtung jetzt = richtung.auswerten(x, y, millis());
  if (jetzt != vorher) {
    Serial.printf("Richtung: %s (X %d, Y %d)\n", JoystickRichtung::text(jetzt), x, y);
  }

  const unsigned long aktuelleZeit = millis();
  if (aktuelleZeit - letzteAusgabe >= AUSGABE_INTERVALL) {
    letzteAusgabe = aktuelleZeit;
    Serial.printf("X: %4d | Y: %4d | X %4d..%4d | Y %4d..%4d | %s\n", x, y, minX, maxX, minY, maxY,
                  JoystickRichtung::text(jetzt));
  }
  delay(5);  // ca. 200 Abfragen/s, genug fuer Entprellung und Richtung
}
