// FreeRTOS-Grundprogramm: drei unabhängige Tasks geben A, B und C aus.
// Der ESP32-Arduino-Core enthält FreeRTOS bereits, daher ist keine externe Library nötig.

struct TaskParameter {
  char buchstabe;
  uint32_t periodeMs;
};

// static: Die Parameter müssen gültig bleiben, solange die Tasks laufen.
static TaskParameter paramA = {'A', 2000};
static TaskParameter paramB = {'B', 3000};
static TaskParameter paramC = {'C', 5000};

// Ein gemeinsamer Task-Code für alle drei Tasks, die Unterschiede kommen über den Parameter.
void ausgabeTask(void *pvParameters) {
  TaskParameter *param = (TaskParameter *)pvParameters;
  TickType_t letzterStart = xTaskGetTickCount();

  for (;;) {
    // vTaskDelayUntil hält eine feste Periode ein, unabhängig von der Laufzeit der Ausgabe.
    // Während des Wartens ist der Task blockiert und belegt keine Rechenzeit.
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(param->periodeMs));
    Serial.println(param->buchstabe);
  }
}

void setup() {
  Serial.begin(9600);
  Serial.println("FreeRTOS-Test gestartet");

  // Stackgröße 2048 Byte reicht für eine einfache Serial-Ausgabe, Priorität 1 für alle Tasks.
  xTaskCreate(ausgabeTask, "TaskA", 2048, &paramA, 1, NULL);
  xTaskCreate(ausgabeTask, "TaskB", 2048, &paramB, 1, NULL);
  xTaskCreate(ausgabeTask, "TaskC", 2048, &paramC, 1, NULL);
}

void loop() {
  // Die Arbeit erledigen die Tasks. Der loop-Task wird nicht benötigt und löscht sich selbst.
  vTaskDelete(NULL);
}
