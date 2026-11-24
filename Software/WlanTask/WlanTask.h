// NET-03: Gemeinsamer WlanTask fuer das Gesamtprogramm.
//
// Genau EIN Task verwaltet das WLAN (Verbinden, Reconnect mit WlanReconnect.h aus NET-02).
// Alle anderen Netzwerk-Tasks (Wetter, Zeit, Sheets) rufen nie WiFi.begin()/disconnect() auf,
// sondern fragen nur den Status ab:
//
//   wlanTaskStarten(ssid, passwort);   // einmal in setup()
//   wlanVerbunden()                    // true/false, kehrt sofort zurueck
//   wlanWarten(timeoutMs)              // blockiert NUR den aufrufenden Task, bis WLAN da ist
//   wlanStatusLesen(status)            // Kopie mit Zaehlern, z. B. fuer Anzeige (NET-05)
//
// Der Status liegt in einer FreeRTOS-Event-Group: Lesen ist aus jedem Task sicher und ohne
// Mutex moeglich. Geschrieben wird nur vom WlanTask selbst.
//
// WlanReconnect.h ist eine Kopie aus Software/WLAN_Reconnect/ (Gleichheit mit cmp pruefen,
// zentrale Ablage folgt mit NET-04).
//
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <freertos/event_groups.h>
#include "WlanReconnect.h"

struct WlanStatus {
  bool verbunden = false;
  WlanReconnect::Zustand zustand = WlanReconnect::GETRENNT;
  uint32_t versuche = 0;        // Verbindungsversuche seit Start
  uint32_t verbindungen = 0;    // erfolgreiche Verbindungen seit Start (1 = nie getrennt)
  uint32_t seitMs = 0;          // millis() beim letzten Wechsel verbunden <-> getrennt
};

namespace WlanTaskIntern {
const EventBits_t BIT_VERBUNDEN = BIT0;
const uint32_t ZYKLUS_MS = 100;

static EventGroupHandle_t ereignisse = NULL;
static SemaphoreHandle_t statusMutex = NULL;
static WlanStatus status;
static const char *ssid = NULL;
static const char *passwort = NULL;

inline void statusSetzen(bool verbunden, const WlanReconnect &wlan, bool wechsel) {
  xSemaphoreTake(statusMutex, portMAX_DELAY);
  status.verbunden = verbunden;
  status.zustand = wlan.zustand();
  status.versuche = wlan.versuche();
  if (wechsel) {
    status.seitMs = millis();
    if (verbunden) status.verbindungen++;
  }
  xSemaphoreGive(statusMutex);
}

inline void task(void *) {
  WlanReconnect wlan;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);  // Reconnect macht WlanReconnect, nicht der WiFi-Treiber
  bool warVerbunden = false;

  for (;;) {
    bool verbunden = WiFi.status() == WL_CONNECTED;
    WlanReconnect::Aktion aktion = wlan.aktualisiere(verbunden, millis());

    if (verbunden != warVerbunden) {
      if (verbunden) {
        xEventGroupSetBits(ereignisse, BIT_VERBUNDEN);
        Serial.printf("[WLAN] verbunden, IP %s\n", WiFi.localIP().toString().c_str());
      } else {
        xEventGroupClearBits(ereignisse, BIT_VERBUNDEN);
        Serial.println("[WLAN] Verbindung verloren");
      }
      warVerbunden = verbunden;
      statusSetzen(verbunden, wlan, true);
    } else if (aktion != WlanReconnect::KEINE) {
      statusSetzen(verbunden, wlan, false);
    }

    if (aktion == WlanReconnect::VERBINDEN) {
      Serial.printf("[WLAN] Versuch %lu ...\n", (unsigned long)wlan.versuche());
      WiFi.disconnect();
      WiFi.begin(ssid, passwort);
    } else if (aktion == WlanReconnect::ABBRECHEN) {
      Serial.printf("[WLAN] erfolglos, naechster Versuch in %lu s\n",
                    (unsigned long)(wlan.naechsteWartezeit() / 1000));
      WiFi.disconnect();
    }
    vTaskDelay(pdMS_TO_TICKS(ZYKLUS_MS));
  }
}
}  // namespace WlanTaskIntern

// Einmal in setup() aufrufen, bevor andere Tasks wlanVerbunden()/wlanWarten() nutzen.
// ssid/passwort muessen dauerhaft gueltig sein (z. B. #define aus secrets.h).
inline void wlanTaskStarten(const char *ssid, const char *passwort,
                            UBaseType_t prioritaet = 1, uint32_t stack = 4096) {
  WlanTaskIntern::ssid = ssid;
  WlanTaskIntern::passwort = passwort;
  WlanTaskIntern::ereignisse = xEventGroupCreate();
  WlanTaskIntern::statusMutex = xSemaphoreCreateMutex();
  // Trenngrund ausgeben, z. B. 201 = Netz nicht gefunden (5 GHz? Hotspot aus?),
  // 15 = falsches Passwort (docs/HARDWARE.md).
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    Serial.printf("[WLAN] getrennt, Grund %u\n", (unsigned)info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  xTaskCreate(WlanTaskIntern::task, "WlanTask", stack, NULL, prioritaet, NULL);
}

// Kehrt sofort zurueck.
inline bool wlanVerbunden() {
  return (xEventGroupGetBits(WlanTaskIntern::ereignisse) & WlanTaskIntern::BIT_VERBUNDEN) != 0;
}

// Wartet hoechstens timeoutMs auf eine Verbindung (portMAX_DELAY = unbegrenzt).
// Blockiert nur den aufrufenden Task. Rueckgabe: true, wenn verbunden.
inline bool wlanWarten(uint32_t timeoutMs) {
  TickType_t ticks = (timeoutMs == portMAX_DELAY) ? portMAX_DELAY : pdMS_TO_TICKS(timeoutMs);
  EventBits_t bits = xEventGroupWaitBits(WlanTaskIntern::ereignisse, WlanTaskIntern::BIT_VERBUNDEN,
                                         pdFALSE, pdTRUE, ticks);
  return (bits & WlanTaskIntern::BIT_VERBUNDEN) != 0;
}

// Liefert eine Kopie des Status, Mutex nur kurz gehalten.
inline void wlanStatusLesen(WlanStatus &kopie) {
  xSemaphoreTake(WlanTaskIntern::statusMutex, portMAX_DELAY);
  kopie = WlanTaskIntern::status;
  xSemaphoreGive(WlanTaskIntern::statusMutex);
}
