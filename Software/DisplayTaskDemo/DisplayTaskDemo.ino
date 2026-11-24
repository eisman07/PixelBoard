// LED-07: DisplayTask als FreeRTOS-Task (Standalone-Test mit FreeRTOS, Schritt 2 laut docs/BRANCHING.md).
//
// Vier Tasks:
//   DisplayTask  – (DisplayTask.cpp) einziger Task mit FastLED; schlaeft, bis gezeichnet wurde.
//   ZaehlerTask  – jede Sekunde: Laufzeit "MM:SS" weiss auf dem oberen Panel (loescht nur y 0..7).
//   LauftextTask – alle 80 ms: Laufschrift gruen auf dem unteren Panel (loescht nur y 8..15).
//   StatistikTask– alle 5 s: Frames, zeichne()-Aufrufe, show()-Dauer und freier Stack seriell.
//
// Zaehler und Laufschrift zeichnen unabhaengig voneinander in dasselbe Bild. Sie benutzen nur
// DisplayTask::zeichne(), nie FastLED oder LedDisplay. Erwartung auf der Matrix: oben laeuft die
// Zeit sekundengenau weiter, unten scrollt der Text gleichmaessig, nichts flackert oder zerreisst.
//
// Kopien (Arduino kompiliert nur den Sketch-Ordner; Gleichheit per cmp, docs/TESTS.md):
//   DisplayBild.h, DisplayTask.h/.cpp, LedDisplay.h/.cpp, LedMatrix.h, LedText.h, LedScroller.h
//   <- Software/LedMatrix/
//
// Bibliothek: FastLED. Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include "DisplayBild.h"
#include "DisplayTask.h"
#include "LedMatrix.h"
#include "LedScroller.h"
#include "LedText.h"

const int PANEL_HOEHE = LedMatrix::PANEL_HOEHE;
const uint32_t ZAEHLER_TAKT_MS = 1000;
const uint32_t LAUFTEXT_TAKT_MS = 80;
const uint32_t STATISTIK_TAKT_MS = 5000;

static const char LAUFTEXT[] = "DISPLAYTASK LED-07";

// ---------- ZaehlerTask: oberes Panel ----------
void zaehlerTask(void *) {
  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    const uint32_t sekunden = millis() / 1000;
    char text[8];
    snprintf(text, sizeof(text), "%02lu:%02lu", (unsigned long)((sekunden / 60) % 100),
             (unsigned long)(sekunden % 60));

    const int breite = (int)strlen(text) * LedText::SCHRITTWEITE - LedText::ZEICHEN_ABSTAND;
    const int x = (LedMatrix::BREITE - breite) / 2;
    const int y = (PANEL_HOEHE - LedText::ZEICHEN_HOEHE) / 2;

    DisplayTask::zeichne([&](DisplayBild::Bild &bild) {
      bild.fuelleRechteck(0, 0, LedMatrix::BREITE, PANEL_HOEHE, DisplayBild::SCHWARZ);
      LedText::zeichneText(x, y, text, DisplayBild::TextStift(bild, DisplayBild::WEISS));
    });

    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(ZAEHLER_TAKT_MS));
  }
}

// ---------- LauftextTask: unteres Panel ----------
void lauftextTask(void *) {
  LedScroller::Laufschrift laufschrift;
  // Intervall 1 ms: Jeder Aufruf zeichnet einen Schritt; das Tempo bestimmt LAUFTEXT_TAKT_MS.
  laufschrift.starte(LAUFTEXT, PANEL_HOEHE, (PANEL_HOEHE - LedText::ZEICHEN_HOEHE) / 2, 1);

  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    const unsigned long jetzt = millis();
    DisplayTask::zeichne([&](DisplayBild::Bild &bild) {
      // dy = PANEL_HOEHE: die Laufschrift rechnet in 32x8 und landet so auf dem unteren Panel.
      // mitHintergrund = true: das Loeschen der Laufschrift betrifft nur y 8..15.
      laufschrift.aktualisiere(jetzt, DisplayBild::TextStift(bild, DisplayBild::GRUEN, 0,
                                                             PANEL_HOEHE, true));
    });
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(LAUFTEXT_TAKT_MS));
  }
}

// ---------- StatistikTask ----------
void statistikTask(void *) {
  TickType_t letzterStart = xTaskGetTickCount();
  uint32_t vorherFrames = 0;
  uint32_t vorherAnfragen = 0;
  for (;;) {
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(STATISTIK_TAKT_MS));
    const DisplayTask::Statistik s = DisplayTask::statistik();
    Serial.printf("[DISPLAY] %lu Frames (+%lu), %lu zeichne() (+%lu), show %lu us (max %lu us), "
                  "freier Stack %lu B\n",
                  (unsigned long)s.frames, (unsigned long)(s.frames - vorherFrames),
                  (unsigned long)s.anfragen, (unsigned long)(s.anfragen - vorherAnfragen),
                  (unsigned long)s.letzteShowUs, (unsigned long)s.maxShowUs,
                  (unsigned long)s.freierStack);
    vorherFrames = s.frames;
    vorherAnfragen = s.anfragen;
  }
}

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println();
  Serial.println("LED-07 DisplayTask-Test gestartet");

  if (!DisplayTask::starte()) {
    Serial.println("[DISPLAY] Start fehlgeschlagen");
    return;
  }

  xTaskCreate(zaehlerTask, "ZaehlerTask", 4096, NULL, 1, NULL);
  xTaskCreate(lauftextTask, "LauftextTask", 4096, NULL, 1, NULL);
  xTaskCreate(statistikTask, "StatistikTask", 4096, NULL, 1, NULL);
}

void loop() {
  vTaskDelete(NULL);  // Arbeit machen die Tasks
}
