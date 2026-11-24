// TIME-03: Uhrzeit auf der LED-Matrix (Modus CLOCK) als FreeRTOS-Programm (Standalone mit FreeRTOS).
//
// Vier Tasks:
//   WlanTask    – wie TIME-02 (Clemens): haelt das WLAN mit WlanReconnect.h (NET-02) aufrecht.
//   TimeTask    – wie TIME-02 (Clemens): SNTP einmal starten, alle 250 ms UhrzeitDaten unter Mutex.
//   UhrTask     – (Noah) liest alle 100 ms uhrzeitLesen() und zeichnet nur bei einer Aenderung
//                 (Minute, Stunde, blinkender Doppelpunkt, Zeit gueltig) ueber DisplayTask::zeichne().
//   DisplayTask – (LED-07) einziger Task mit FastLED, wartet auf Notification.
//
// Anzeige: "HH:MM" doppelt gross (6x10 je Ziffer) mittig ueber beide Panels, Doppelpunkt blinkt
// im Sekundentakt. Solange noch keine NTP-Zeit da ist: "--:--" (UhrAnzeige.h, Host-Test).
// Kein direkter Zugriff auf FastLED oder das LED-Mapping.
//
// WlanTask, TimeTask, UhrzeitDaten und uhrzeitLesen() sind unveraendert aus Software/TimeTask/
// uebernommen; fuer INT-02 kommen sie von dort. Der Platzhalter-AnzeigeTask entfaellt.
//
// Kopien (Arduino kompiliert nur den Sketch-Ordner; Gleichheit per cmp, docs/TESTS.md):
//   DisplayBild.h, DisplayTask.h/.cpp, LedDisplay.h/.cpp, LedMatrix.h, LedText.h, UhrAnzeige.h
//   <- Software/LedMatrix/;  WlanReconnect.h, secrets.example.h <- Software/TimeTask/
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen (nur 2,4 GHz).
// Bibliothek: FastLED. Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>
#include "secrets.h"
#include "WlanReconnect.h"
#include "DisplayBild.h"
#include "DisplayTask.h"
#include "UhrAnzeige.h"

const char *ZEITZONE = "CET-1CEST,M3.5.0,M10.5.0/3";  // wie TIME-01
const char *NTP_SERVER_1 = "pool.ntp.org";
const char *NTP_SERVER_2 = "time.nist.gov";
const uint32_t NTP_INTERVALL_MS = 60UL * 60 * 1000;

const uint32_t UHR_TAKT_MS = 100;
const DisplayBild::Farbe UHR_FARBE = DisplayBild::WEISS;

// ---------- Gemeinsame Daten (wie TIME-02) ----------
struct UhrzeitDaten {
  bool gueltig = false;
  struct tm zeit = {};
  uint32_t syncs = 0;
  uint32_t letzterSyncMs = 0;
};

static UhrzeitDaten uhrzeit;
static SemaphoreHandle_t uhrzeitMutex;

static volatile uint32_t syncZaehler = 0;
static volatile uint32_t syncZeitMs = 0;
void ntpSynchronisiert(struct timeval *) {
  syncZeitMs = millis();
  syncZaehler = syncZaehler + 1;
}

void uhrzeitLesen(UhrzeitDaten &kopie) {
  xSemaphoreTake(uhrzeitMutex, portMAX_DELAY);
  kopie = uhrzeit;
  xSemaphoreGive(uhrzeitMutex);
}

// ---------- WlanTask (wie TIME-02) ----------
void wlanTask(void *) {
  WlanReconnect wlan;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);

  for (;;) {
    WlanReconnect::Aktion aktion = wlan.aktualisiere(WiFi.status() == WL_CONNECTED, millis());
    if (aktion == WlanReconnect::VERBINDEN) {
      Serial.printf("[WLAN] Versuch %lu ...\n", (unsigned long)wlan.versuche());
      WiFi.disconnect();
      WiFi.begin(WLAN_SSID, WLAN_PASSWORT);
    } else if (aktion == WlanReconnect::ABBRECHEN) {
      Serial.printf("[WLAN] erfolglos, naechster Versuch in %lu s\n",
                    (unsigned long)(wlan.naechsteWartezeit() / 1000));
      WiFi.disconnect();
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// ---------- TimeTask (wie TIME-02) ----------
void timeTask(void *) {
  while (WiFi.status() != WL_CONNECTED) {
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  sntp_set_time_sync_notification_cb(ntpSynchronisiert);
  sntp_set_sync_interval(NTP_INTERVALL_MS);
  configTzTime(ZEITZONE, NTP_SERVER_1, NTP_SERVER_2);
  Serial.printf("[ZEIT] SNTP gestartet, Abgleich alle %lu min\n",
                (unsigned long)(sntp_get_sync_interval() / 60000));

  uint32_t gemeldeteSyncs = 0;
  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    struct tm jetzt;
    bool gueltig = getLocalTime(&jetzt, 0);

    xSemaphoreTake(uhrzeitMutex, portMAX_DELAY);
    uhrzeit.gueltig = gueltig;
    if (gueltig) uhrzeit.zeit = jetzt;
    uhrzeit.syncs = syncZaehler;
    uhrzeit.letzterSyncMs = syncZeitMs;
    xSemaphoreGive(uhrzeitMutex);

    if (syncZaehler != gemeldeteSyncs) {
      gemeldeteSyncs = syncZaehler;
      Serial.printf("[ZEIT] NTP-Abgleich Nr. %lu\n", (unsigned long)gemeldeteSyncs);
    }
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(250));
  }
}

// ---------- UhrTask (TIME-03) ----------
void uhrTask(void *) {
  bool ersterFrame = true;
  UhrAnzeige::Stand letzter = {};
  uint32_t frames = 0;

  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    UhrzeitDaten d;
    uhrzeitLesen(d);
    const UhrAnzeige::Stand stand =
      UhrAnzeige::standAus(d.gueltig, d.zeit.tm_hour, d.zeit.tm_min, d.zeit.tm_sec);

    if (ersterFrame || stand != letzter) {
      DisplayTask::zeichne([&stand](DisplayBild::Bild &bild) {
        UhrAnzeige::zeichne(bild, stand, UHR_FARBE);
      });
      frames++;

      // Nur Minuten- bzw. Gueltigkeitswechsel melden, nicht jedes Blinken.
      if (ersterFrame || stand.gueltig != letzter.gueltig || stand.minute != letzter.minute ||
          stand.stunde != letzter.stunde) {
        if (stand.gueltig) {
          char text[40];
          strftime(text, sizeof(text), "%d.%m.%Y %H:%M:%S %Z", &d.zeit);
          Serial.printf("[UHR] %02d:%02d angezeigt (Zeit %s, %lu Frames)\n", stand.stunde,
                        stand.minute, text, (unsigned long)frames);
        } else {
          Serial.println("[UHR] --:-- angezeigt (noch keine NTP-Zeit)");
        }
      }
      letzter = stand;
      ersterFrame = false;
    }
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(UHR_TAKT_MS));
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("TIME-03 UhrTask gestartet");

  uhrzeitMutex = xSemaphoreCreateMutex();
  if (!DisplayTask::starte()) {
    Serial.println("[DISPLAY] Start fehlgeschlagen");
  }
  xTaskCreate(wlanTask, "WlanTask", 4096, NULL, 1, NULL);
  xTaskCreate(timeTask, "TimeTask", 4096, NULL, 1, NULL);
  xTaskCreate(uhrTask, "UhrTask", 4096, NULL, 1, NULL);
}

void loop() {
  vTaskDelete(NULL);
}
