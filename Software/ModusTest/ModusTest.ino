// INT-05: Moduswechsel per Joystick als FreeRTOS-Test (Schritt 2 laut docs/BRANCHING.md:
// standalone mit FreeRTOS, noch ohne Gesamtprogramm INT-04 und ohne LED-Anzeige).
//
// Tasks:
//   EingabeTask  – liest alle 10 ms den Joystick (Joystick.h, JoystickRichtung.h) und meldet
//                  Richtungswechsel sowie kurze/lange Tastendruecke an den ModusTask.
//   ModusTask    – wartet blockierend auf Eingaben (keine Busy-Loop) und fuehrt den
//                  Zustandsautomaten aus ModusWechsel.h aus. Der aktive Modus steht als genau
//                  ein Bit in einer Event-Group; Snake-Befehle gehen per Queue an den SnakeTask.
//   ClockTask, WeatherTask, SensorTask – Platzhalter fuer die Anzeigen (TIME-03, WEATHER-05,
//                  Sensor-Anzeige). Jeder wartet mit xEventGroupWaitBits auf sein Modus-Bit und
//                  ist dadurch pausiert (0 % CPU), solange ein anderer Modus aktiv ist. Kein
//                  vTaskSuspend: ein Task koennte sonst mitten in Serial.printf angehalten werden
//                  und die serielle Ausgabe fuer alle blockieren.
//   SnakeTask    – echtes Spielmodell (SnakeSpiel.h, SnakeSteuerung.h), Ausgabe nur seriell.
//                  Meldet Game Over an den ModusTask zurueck.
//
// Bedienung: siehe ModusWechsel.h (LEFT/RIGHT = Modus, im SNAKE-Startbild kurz = Start,
// im Spiel kurz = Pause, lang = Spiel beenden).
//
// Kopien (Arduino kompiliert nur den Sketch-Ordner; Gleichheit per cmp, docs/TESTS.md):
//   Joystick.h, JoystickRichtung.h <- Software/Joystick/
//   ModusWechsel.h                 <- Software/Modus/
//   SnakeSpiel.h, SnakeSteuerung.h <- Software/Snake/
//
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md). Joystick beim Start nicht beruehren.

#include <esp_random.h>
#include <freertos/event_groups.h>
#include "Joystick.h"
#include "JoystickRichtung.h"
#include "ModusWechsel.h"
#include "SnakeSpiel.h"
#include "SnakeSteuerung.h"

const int TASTER_PIN = 14;  // bestaetigt (docs/HARDWARE.md)
const int X_PIN = 34;
const int Y_PIN = 35;

const uint32_t EINGABE_TAKT_MS = 10;
const uint32_t ANZEIGE_TAKT_MS = 2000;  // Platzhalter-Anzeigen: Lebenszeichen alle 2 s
const uint32_t SNAKE_TAKT_MS = 500;     // langsam, damit die serielle Ausgabe lesbar bleibt

enum class EingabeTyp : uint8_t { RICHTUNG, KURZ, LANG, SPIEL_ENDE };
struct Eingabe {
  EingabeTyp typ;
  JoystickRichtung::Richtung richtung;
};
struct SnakeKommando {
  Modus::SnakeBefehl befehl;
  JoystickRichtung::Richtung richtung;
};

static QueueHandle_t eingabeQueue;    // EingabeTask, SnakeTask -> ModusTask
static QueueHandle_t snakeQueue;      // ModusTask -> SnakeTask
static EventGroupHandle_t modusBits;  // genau ein Bit gesetzt = aktiver Modus

static void *alsParameter(Modus::Betrieb b) {
  return reinterpret_cast<void *>(static_cast<intptr_t>(static_cast<int>(b)));
}

static EventBits_t bitVon(Modus::Betrieb b) { return (EventBits_t)1 << static_cast<int>(b); }
static const EventBits_t ALLE_MODI = (1 << Modus::ANZAHL) - 1;

static void melde(EingabeTyp typ, JoystickRichtung::Richtung r = JoystickRichtung::Richtung::NEUTRAL) {
  const Eingabe e = {typ, r};
  xQueueSend(eingabeQueue, &e, 0);  // Queue voll -> Eingabe verwerfen, nie blockieren
}

// ---------- EingabeTask ----------
void eingabeTask(void *) {
  Joystick joystick(TASTER_PIN, X_PIN, Y_PIN);
  JoystickRichtung::Erkennung erkennung;

  long summeX = 0, summeY = 0;
  const int n = 32;
  for (int i = 0; i < n; i++) {
    joystick.aktualisiere();
    summeX += joystick.getX();
    summeY += joystick.getY();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  erkennung.setzeMitte((int)(summeX / n), (int)(summeY / n));
  Serial.printf("[EINGABE] Ruhelage X=%d Y=%d\n", erkennung.einstellungen().mitteX,
                erkennung.einstellungen().mitteY);

  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    joystick.aktualisiere();
    if (joystick.wurdeGedrueckt()) melde(EingabeTyp::KURZ);
    if (joystick.wurdeLangeGedrueckt()) melde(EingabeTyp::LANG);

    const JoystickRichtung::Richtung vorher = erkennung.aktuell();
    const JoystickRichtung::Richtung jetzt =
        erkennung.auswerten(joystick.getX(), joystick.getY(), millis());
    if (jetzt != vorher && jetzt != JoystickRichtung::Richtung::NEUTRAL) {
      melde(EingabeTyp::RICHTUNG, jetzt);  // nur Wechsel, Halten erzeugt keine Flut
    }
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(EINGABE_TAKT_MS));
  }
}

// ---------- ModusTask ----------
void modusTask(void *) {
  Modus::Wechsel wechsel;  // Start: CLOCK
  xEventGroupSetBits(modusBits, bitVon(wechsel.modus()));
  Serial.printf("[MODUS] Start: %s\n", Modus::text(wechsel.modus()));

  for (;;) {
    Eingabe in;
    xQueueReceive(eingabeQueue, &in, portMAX_DELAY);  // schlaeft, bis eine Eingabe kommt

    Modus::Ergebnis e;
    switch (in.typ) {
      case EingabeTyp::RICHTUNG:
        e = wechsel.richtung(in.richtung);
        Serial.printf("[EINGABE] %s\n", JoystickRichtung::text(in.richtung));
        break;
      case EingabeTyp::KURZ:
        e = wechsel.kurz();
        Serial.println("[EINGABE] kurz");
        break;
      case EingabeTyp::LANG:
        e = wechsel.lang();
        Serial.println("[EINGABE] lang");
        break;
      case EingabeTyp::SPIEL_ENDE:
      default:
        e = wechsel.spielEnde();
        break;
    }

    if (e.modusGewechselt) {
      xEventGroupClearBits(modusBits, ALLE_MODI);
      xEventGroupSetBits(modusBits, bitVon(e.nachher));
      Serial.printf("[MODUS] %s -> %s\n", Modus::text(e.vorher), Modus::text(e.nachher));
    }
    if (e.snake != Modus::SnakeBefehl::KEINER) {
      const SnakeKommando k = {e.snake, e.richtung};
      xQueueSend(snakeQueue, &k, 0);
    }
  }
}

// ---------- Platzhalter-Anzeigen (CLOCK, WEATHER, SENSOR) ----------
void anzeigeTask(void *param) {
  const Modus::Betrieb meiner = static_cast<Modus::Betrieb>(static_cast<int>(reinterpret_cast<intptr_t>(param)));
  uint32_t nr = 0;  // laeuft nach einer Pause weiter -> Task war pausiert, nicht neu gestartet
  for (;;) {
    // Pausiert hier, solange ein anderer Modus aktiv ist (Bit wird nicht geloescht).
    xEventGroupWaitBits(modusBits, bitVon(meiner), pdFALSE, pdTRUE, portMAX_DELAY);
    nr++;
    Serial.printf("[%s] Anzeige aktiv #%lu\n", Modus::text(meiner), (unsigned long)nr);
    vTaskDelay(pdMS_TO_TICKS(ANZEIGE_TAKT_MS));
  }
}

// ---------- SnakeTask ----------
void snakeTask(void *) {
  static Snake::Spiel spiel(esp_random());  // static: Modell (ca. 1,6 KB) nicht auf dem Task-Stack
  bool laeuft = false;
  bool pause = false;
  TickType_t naechsterSchritt = xTaskGetTickCount();

  for (;;) {
    TickType_t warte = portMAX_DELAY;  // kein laufendes Spiel: schlafen bis zum naechsten Befehl
    if (laeuft && !pause) {
      const int32_t rest = (int32_t)(naechsterSchritt - xTaskGetTickCount());
      warte = rest > 0 ? (TickType_t)rest : 0;
    }

    SnakeKommando k;
    if (xQueueReceive(snakeQueue, &k, warte) == pdTRUE) {
      switch (k.befehl) {
        case Modus::SnakeBefehl::STARTEN:
          spiel.neustart();
          laeuft = true;
          pause = false;
          naechsterSchritt = xTaskGetTickCount() + pdMS_TO_TICKS(SNAKE_TAKT_MS);
          Serial.println("[SNAKE] Spiel gestartet");
          break;
        case Modus::SnakeBefehl::RICHTUNG:
          if (laeuft && !pause) {
            const bool ok = SnakeSteuerung::steuere(spiel, k.richtung);
            Serial.printf("[SNAKE] Richtung %s %s\n", JoystickRichtung::text(k.richtung),
                          ok ? "uebernommen" : "abgelehnt (Umkehr)");
          }
          break;
        case Modus::SnakeBefehl::PAUSE:
          if (laeuft) {
            pause = !pause;
            naechsterSchritt = xTaskGetTickCount() + pdMS_TO_TICKS(SNAKE_TAKT_MS);
            Serial.println(pause ? "[SNAKE] Pause" : "[SNAKE] weiter");
          }
          break;
        case Modus::SnakeBefehl::BEENDEN:
          laeuft = false;
          Serial.printf("[SNAKE] Spiel beendet (Punkte %d), zurueck zum Startbild\n", spiel.punkte());
          break;
        case Modus::SnakeBefehl::KEINER:
          break;
      }
      continue;  // Wartezeit bis zum naechsten Schritt neu berechnen
    }

    // Zeit fuer den naechsten Schritt
    naechsterSchritt += pdMS_TO_TICKS(SNAKE_TAKT_MS);
    const Snake::Ereignis e = spiel.schritt();
    const Snake::Punkt kopf = spiel.kopf();
    Serial.printf("[SNAKE] Kopf (%d,%d) Laenge %d %s\n", kopf.x, kopf.y, spiel.laenge(),
                  e == Snake::Ereignis::NICHTS ? "" : Snake::text(e));
    if (spiel.zustand() != Snake::Zustand::LAEUFT) {
      laeuft = false;
      Serial.printf("[SNAKE] Spielende (Punkte %d) - kurz = neues Spiel, LEFT/RIGHT = Modus\n",
                    spiel.punkte());
      melde(EingabeTyp::SPIEL_ENDE);
    }
  }
}

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println();
  Serial.println("INT-05 Modus-Test gestartet - Joystick beim Start nicht beruehren");

  eingabeQueue = xQueueCreate(8, sizeof(Eingabe));
  snakeQueue = xQueueCreate(8, sizeof(SnakeKommando));
  modusBits = xEventGroupCreate();

  xTaskCreate(anzeigeTask, "ClockTask", 4096, alsParameter(Modus::Betrieb::CLOCK), 1, NULL);
  xTaskCreate(anzeigeTask, "WeatherTask", 4096, alsParameter(Modus::Betrieb::WEATHER), 1, NULL);
  xTaskCreate(anzeigeTask, "SensorTask", 4096, alsParameter(Modus::Betrieb::SENSOR), 1, NULL);
  xTaskCreate(snakeTask, "SnakeTask", 4096, NULL, 1, NULL);
  xTaskCreate(modusTask, "ModusTask", 4096, NULL, 2, NULL);
  xTaskCreate(eingabeTask, "EingabeTask", 4096, NULL, 3, NULL);
}

void loop() {
  vTaskDelete(NULL);  // Arbeit machen die Tasks
}
