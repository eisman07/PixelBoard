#ifndef DISPLAY_TASK_H
#define DISPLAY_TASK_H

// LED-07: DisplayTask – der einzige Task, der die LED-Matrix ausgibt (FastLED.show()).
//
// Schnittstelle fuer alle anderen Module (Uhr, Wetter, Snake, Sensor, WLAN-Status):
//
//   DisplayTask::zeichne([](DisplayBild::Bild &bild) {
//     bild.fuelleRechteck(0, 0, 32, 8, DisplayBild::SCHWARZ);   // nur eigenen Bereich loeschen
//     LedText::zeichneText(1, 1, "12:34", DisplayBild::TextStift(bild, DisplayBild::WEISS));
//   });
//
// Ablauf:
//   1. zeichne() nimmt den Mutex, ruft den Zeichner mit dem gemeinsamen Bild auf,
//      gibt den Mutex frei und weckt den DisplayTask per Task-Notification.
//   2. Der DisplayTask schlaeft blockiert in ulTaskNotifyTake() (kein Busy-Loop).
//      Geweckt kopiert er das Bild unter Mutex (ca. 1,5 KB, kurz), gibt den Mutex frei,
//      uebertraegt die Kopie ueber LedDisplay::setPixel() und ruft LedDisplay::show().
//   3. Danach wartet er MIN_FRAME_ABSTAND_MS. Meldungen in dieser Zeit werden zu einem
//      Frame zusammengefasst (max. 50 Frames/s, egal wie oft gezeichnet wird).
//
// Warum Mutex + Notification statt Queue: Ein Modul aendert oft nur einen Teil der Anzeige
// (z. B. ein WLAN-Status-Pixel ueber der Uhr). Mit einem gemeinsamen Bild geht das direkt;
// eine Queue muesste ganze Frames (je 1,5 KB) oder eigene Zeichenbefehle transportieren.
// Der Mutex sorgt dafuer, dass der DisplayTask nie ein halb gezeichnetes Bild ausgibt.
//
// Regeln fuer den Zeichner: kurz halten, nicht blockieren (kein vTaskDelay, kein Serial-Warten)
// und zeichne() nicht verschachtelt aufrufen (der Mutex ist nicht rekursiv -> Deadlock).
// Andere Module verwenden weder FastLED noch LedDisplay direkt.

#include <Arduino.h>
#include "DisplayBild.h"

namespace DisplayTask {

  const uint32_t MIN_FRAME_ABSTAND_MS = 20;
  const uint32_t STACK_GROESSE = 4096;

  struct Statistik {
    uint32_t frames;      // ausgegebene Frames (LedDisplay::show()-Aufrufe)
    uint32_t anfragen;    // zeichne()-Aufrufe aller Module
    uint32_t letzteShowUs;
    uint32_t maxShowUs;   // laengste Dauer von LedDisplay::show()
    uint32_t freierStack; // kleinster freier Stack des DisplayTasks in Byte (High Water Mark)
  };

  // Initialisiert LedDisplay (GPIO 25/26), legt Mutex und Task an. Einmal in setup() aufrufen,
  // bevor ein anderer Task zeichne() verwendet. Mehrfacher Aufruf ist harmlos.
  bool starte(UBaseType_t prioritaet = 3);

  bool laeuft();

  Statistik statistik();

  namespace intern {
    bool sperren();
    DisplayBild::Bild &bild();
    void freigebenUndMelden();
  }

  // Zeichnet unter Mutex in das gemeinsame Bild und meldet dem DisplayTask einen neuen Frame.
  // Liefert false, wenn der DisplayTask noch nicht gestartet ist (dann wird nichts gezeichnet).
  template <typename Zeichner>
  bool zeichne(Zeichner zeichner) {
    if (!intern::sperren()) return false;
    zeichner(intern::bild());
    intern::freigebenUndMelden();
    return true;
  }

}

#endif
