// GAME-05: Snake als FreeRTOS-Task auf der 32x16-Matrix, gesteuert mit dem Joystick (Standalone-Test).
//
// Zwei Tasks:
//   EingabeTask – liest alle 10 ms den Joystick (Joystick.h), leitet Richtungen ab
//                 (JoystickRichtung.h, JOY-02) und legt sie in eine Queue; Taster ebenso.
//   SnakeTask   – Spieltakt (250 ms, mit jedem Futter 5 ms schneller bis 100 ms): nimmt pro Takt
//                 eine gueltige Richtung aus der Queue (SnakeSteuerung.h, GAME-04), bewegt das
//                 Modell (SnakeSpiel.h, GAME-01..03) und zeichnet ausschliesslich ueber Noahs
//                 Rendering-Schnittstelle LedDisplay::setPixel() (keine eigene LED-Mapping-Logik).
//
// Bedienung: Start = Taster kurz oder Hebel bewegen. Im Spiel: Taster kurz = Pause/Weiter,
//   Taster lang = Neustart. Nach Game Over: Taster kurz = neues Spiel.
//
// Eine Queue (statt einer einzelnen Variable) puffert schnelle Doppel-Eingaben wie UP, LEFT
// innerhalb eines Takts: Pro Takt wird genau eine angenommene Richtung verbraucht, die naechste
// wartet auf den folgenden Takt. Ungueltige (180°-Umkehr) werden verworfen.
//
// Nur der SnakeTask greift auf die Anzeige zu, daher hier kein Mutex. Fuer INT-02 die direkten
// LedDisplay-Aufrufe durch die Schnittstelle des DisplayTasks (LED-07) ersetzen.
//
// Kopien (Arduino kompiliert nur den Sketch-Ordner; Gleichheit per cmp, docs/TESTS.md):
//   LedDisplay.h/.cpp, LedMatrix.h, LedText.h <- Software/LedMatrix/
//   Joystick.h, JoystickRichtung.h            <- Software/Joystick/
//   SnakeSpiel.h, SnakeSteuerung.h            <- Software/Snake/
//
// Bibliothek: FastLED. Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include <esp_random.h>
#include "LedDisplay.h"
#include "LedMatrix.h"
#include "LedText.h"
#include "Joystick.h"
#include "JoystickRichtung.h"
#include "SnakeSpiel.h"
#include "SnakeSteuerung.h"

static_assert(Snake::BREITE == LedMatrix::BREITE && Snake::HOEHE == LedMatrix::HOEHE,
              "Snake-Spielfeld muss der LED-Matrix entsprechen");

const int TASTER_PIN = 14;  // bestaetigt (docs/HARDWARE.md)
const int X_PIN = 34;
const int Y_PIN = 35;

const uint32_t EINGABE_TAKT_MS = 10;
const uint32_t START_TAKT_MS = 250;
const uint32_t MIN_TAKT_MS = 100;
const uint32_t TAKT_SCHRITT_MS = 5;   // pro gefressenem Futter schneller
const uint32_t MENUE_TAKT_MS = 50;    // Start/Pause/Ende: nur Eingaben pruefen
const uint32_t GAME_OVER_HALTEN_MS = 1000;

enum class Taste : uint8_t { KURZ, LANG };
enum class Modus { START, LAEUFT, PAUSE, ENDE };

static QueueHandle_t richtungQueue;  // JoystickRichtung::Richtung
static QueueHandle_t tasteQueue;     // Taste

// ---------- EingabeTask ----------
void eingabeTask(void *) {
  Joystick joystick(TASTER_PIN, X_PIN, Y_PIN);
  JoystickRichtung::Erkennung erkennung;

  // Ruhelage messen (Joystick beim Einschalten nicht beruehren).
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
    if (joystick.wurdeGedrueckt()) {
      const Taste t = Taste::KURZ;
      xQueueSend(tasteQueue, &t, 0);  // Queue voll -> Eingabe verwerfen, nie blockieren
    }
    if (joystick.wurdeLangeGedrueckt()) {
      const Taste t = Taste::LANG;
      xQueueSend(tasteQueue, &t, 0);
    }

    const JoystickRichtung::Richtung vorher = erkennung.aktuell();
    const JoystickRichtung::Richtung jetzt = erkennung.auswerten(joystick.getX(), joystick.getY(), millis());
    if (jetzt != vorher && jetzt != JoystickRichtung::Richtung::NEUTRAL) {
      xQueueSend(richtungQueue, &jetzt, 0);  // nur Wechsel melden, Halten erzeugt keine Flut
    }
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(EINGABE_TAKT_MS));
  }
}

// ---------- Anzeige (nur ueber LedDisplay::setPixel) ----------
CRGB farbeVon(Snake::Feld f) {
  // Farbreihenfolge der Panels ist noch UNKNOWN (docs/HARDWARE.md); Rot/Gruen bleiben auch
  // bei vertauschten Kanaelen unterscheidbar, der Kopf ist weiss.
  switch (f) {
    case Snake::Feld::KOPF:    return CRGB::White;
    case Snake::Feld::KOERPER: return CRGB::Green;
    case Snake::Feld::FUTTER:  return CRGB::Red;
  }
  return CRGB::Black;
}

void zeichneSpiel(const Snake::Spiel &spiel, bool kopfRot = false) {
  LedDisplay::clear();
  spiel.zeichne([kopfRot](int x, int y, Snake::Feld f) {
    LedDisplay::setPixel(x, y, (kopfRot && f == Snake::Feld::KOPF) ? CRGB::Red : farbeVon(f));
  });
  LedDisplay::show();
}

// Text waagrecht zentriert; oberes Panel y = 1, unteres Panel y = 9.
void zeichneZeile(const char *text, int y, const CRGB &farbe) {
  const int breite = (int)strlen(text) * LedText::SCHRITTWEITE - LedText::ZEICHEN_ABSTAND;
  const int x = (LedMatrix::BREITE - breite) / 2;
  LedText::zeichneText(x, y, text, [&farbe](int px, int py, bool an) {
    if (an) LedDisplay::setPixel(px, py, farbe);
  });
}

void zeigeStart() {
  LedDisplay::clear();
  zeichneZeile("SNAKE", 1, CRGB::Green);
  zeichneZeile("GO!", 9, CRGB::White);
  LedDisplay::show();
}

void zeigePause(const Snake::Spiel &spiel) {
  zeichneSpiel(spiel);
  zeichneZeile("II", 1, CRGB::White);  // Pause-Zeichen ueber dem Spielfeld
  LedDisplay::show();
}

void zeigeEnde(const Snake::Spiel &spiel) {
  char punkte[12];  // reicht fuer jeden int
  snprintf(punkte, sizeof(punkte), "%d", spiel.punkte());
  LedDisplay::clear();
  if (spiel.zustand() == Snake::Zustand::GEWONNEN) {
    zeichneZeile("WIN!", 1, CRGB::Green);
  } else {
    zeichneZeile("OVER", 1, CRGB::Red);
  }
  zeichneZeile(punkte, 9, CRGB::White);
  LedDisplay::show();
}

uint32_t taktFuer(const Snake::Spiel &spiel) {
  const uint32_t schneller = (uint32_t)spiel.punkte() * TAKT_SCHRITT_MS;
  return schneller >= START_TAKT_MS - MIN_TAKT_MS ? MIN_TAKT_MS : START_TAKT_MS - schneller;
}

// ---------- SnakeTask ----------
void snakeTask(void *) {
  static Snake::Spiel spiel(esp_random());  // static: Modell (ca. 1,6 KB) nicht auf dem Task-Stack
  Modus modus = Modus::START;
  zeigeStart();

  auto neuesSpiel = [&]() {
    spiel.neustart();
    xQueueReset(richtungQueue);  // alte Eingaben nicht ins neue Spiel mitnehmen
    modus = Modus::LAEUFT;
    zeichneSpiel(spiel);
    Serial.println("[SNAKE] neues Spiel");
  };

  TickType_t letzterTakt = xTaskGetTickCount();
  for (;;) {
    Taste taste;
    while (xQueueReceive(tasteQueue, &taste, 0) == pdTRUE) {
      if (taste == Taste::LANG) {
        neuesSpiel();
      } else if (modus == Modus::START || modus == Modus::ENDE) {
        neuesSpiel();
      } else if (modus == Modus::LAEUFT) {
        modus = Modus::PAUSE;
        zeigePause(spiel);
      } else if (modus == Modus::PAUSE) {
        modus = Modus::LAEUFT;
        xQueueReset(richtungQueue);
        zeichneSpiel(spiel);
      }
    }

    JoystickRichtung::Richtung r;
    if (modus == Modus::START) {
      if (xQueueReceive(richtungQueue, &r, 0) == pdTRUE) {
        neuesSpiel();
        SnakeSteuerung::steuere(spiel, r);  // erste Bewegung gleich in Hebelrichtung
      }
    } else if (modus == Modus::LAEUFT) {
      while (xQueueReceive(richtungQueue, &r, 0) == pdTRUE) {
        if (SnakeSteuerung::steuere(spiel, r)) break;  // eine angenommene Richtung pro Takt
      }
      const Snake::Ereignis e = spiel.schritt();
      if (e == Snake::Ereignis::GEFRESSEN) {
        Serial.printf("[SNAKE] Futter! Laenge %d, Takt %lu ms\n", spiel.laenge(),
                      (unsigned long)taktFuer(spiel));
      }
      if (spiel.zustand() != Snake::Zustand::LAEUFT) {
        Serial.printf("[SNAKE] %s, Punkte %d\n", Snake::text(e), spiel.punkte());
        zeichneSpiel(spiel, spiel.zustand() == Snake::Zustand::GAME_OVER);
        vTaskDelay(pdMS_TO_TICKS(GAME_OVER_HALTEN_MS));
        zeigeEnde(spiel);
        xQueueReset(tasteQueue);  // waehrend des Haltens gedrueckt -> nicht sofort neu starten
        modus = Modus::ENDE;
        letzterTakt = xTaskGetTickCount();
      } else {
        zeichneSpiel(spiel);
      }
    } else {
      xQueueReset(richtungQueue);  // Pause/Ende: Hebel ignorieren
    }

    const uint32_t takt = (modus == Modus::LAEUFT) ? taktFuer(spiel) : MENUE_TAKT_MS;
    vTaskDelayUntil(&letzterTakt, pdMS_TO_TICKS(takt));
  }
}

void setup() {
  Serial.begin(9600);
  delay(500);
  Serial.println();
  Serial.println("GAME-05 SnakeTask gestartet - Joystick beim Start nicht beruehren");

  LedDisplay::begin();  // beide Panels, GPIO 25/26
  richtungQueue = xQueueCreate(4, sizeof(JoystickRichtung::Richtung));
  tasteQueue = xQueueCreate(4, sizeof(Taste));

  xTaskCreate(eingabeTask, "EingabeTask", 4096, NULL, 2, NULL);
  xTaskCreate(snakeTask, "SnakeTask", 4096, NULL, 1, NULL);
}

void loop() {
  vTaskDelete(NULL);  // Arbeit machen die Tasks
}
