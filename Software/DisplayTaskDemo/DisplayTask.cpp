#include "DisplayTask.h"
#include "LedDisplay.h"

namespace DisplayTask {

  // gemeinsam: von allen Modulen unter Mutex beschrieben.
  // ausgabe:   private Kopie des DisplayTasks; static, damit 1,5 KB nicht auf dem Task-Stack liegen.
  static DisplayBild::Bild gemeinsam;
  static DisplayBild::Bild ausgabe;

  static SemaphoreHandle_t mutex = NULL;
  static TaskHandle_t taskHandle = NULL;

  // 32-Bit-Zugriffe sind auf dem ESP32 atomar; geschrieben wird jeweils nur von einer Seite
  // (anfragen unter Mutex, der Rest nur im DisplayTask).
  static volatile uint32_t anzahlFrames = 0;
  static volatile uint32_t anzahlAnfragen = 0;
  static volatile uint32_t letzteShowUs = 0;
  static volatile uint32_t maxShowUs = 0;

  static void displayTask(void *) {
    for (;;) {
      // Blockiert, bis ein Modul etwas gezeichnet hat. pdTRUE: mehrere Meldungen -> ein Frame.
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

      xSemaphoreTake(mutex, portMAX_DELAY);
      ausgabe = gemeinsam;
      xSemaphoreGive(mutex);

      // Ausgabe ausserhalb des Mutex: Module koennen waehrend show() schon weiterzeichnen.
      ausgabe.ausgeben([](int x, int y, const DisplayBild::Farbe &f) {
        LedDisplay::setPixel(x, y, CRGB(f.r, f.g, f.b));
      });

      const uint32_t start = micros();
      LedDisplay::show();
      const uint32_t dauer = micros() - start;

      letzteShowUs = dauer;
      if (dauer > maxShowUs) maxShowUs = dauer;
      anzahlFrames = anzahlFrames + 1;

      vTaskDelay(pdMS_TO_TICKS(MIN_FRAME_ABSTAND_MS));
    }
  }

  bool starte(UBaseType_t prioritaet) {
    if (taskHandle != NULL) return true;

    if (mutex == NULL) {
      mutex = xSemaphoreCreateMutex();
      if (mutex == NULL) return false;
    }

    LedDisplay::begin();  // beide Panels, GPIO 25/26, Anzeige geloescht

    TaskHandle_t neu = NULL;
    if (xTaskCreate(displayTask, "DisplayTask", STACK_GROESSE, NULL, prioritaet, &neu) != pdPASS) {
      return false;
    }
    taskHandle = neu;
    xTaskNotifyGive(taskHandle);  // ersten (leeren) Frame ausgeben
    return true;
  }

  bool laeuft() {
    return taskHandle != NULL;
  }

  Statistik statistik() {
    Statistik s;
    s.frames = anzahlFrames;
    s.anfragen = anzahlAnfragen;
    s.letzteShowUs = letzteShowUs;
    s.maxShowUs = maxShowUs;
    s.freierStack = taskHandle != NULL ? (uint32_t)uxTaskGetStackHighWaterMark(taskHandle) : 0;
    return s;
  }

  namespace intern {

    bool sperren() {
      if (taskHandle == NULL) return false;
      xSemaphoreTake(mutex, portMAX_DELAY);
      return true;
    }

    DisplayBild::Bild &bild() {
      return gemeinsam;
    }

    void freigebenUndMelden() {
      anzahlAnfragen = anzahlAnfragen + 1;
      xSemaphoreGive(mutex);
      xTaskNotifyGive(taskHandle);
    }

  }

}
