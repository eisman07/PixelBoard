// TIME-02: TimeTask als FreeRTOS-Task (Standalone-Test), aufgebaut wie Software/WeatherTask/.
//
// Drei Tasks:
//   WlanTask    – haelt das WLAN mit WlanReconnect.h (NET-02) aufrecht, alle 100 ms.
//   TimeTask    – startet einmal SNTP (Zeitzone CET/CEST wie TIME-01) und aktualisiert danach
//                 alle 250 ms die gemeinsamen Uhrzeit-Daten aus der internen Uhr des ESP32.
//   AnzeigeTask – Platzhalter fuer Noahs DisplayTask: liest jede Sekunde die Uhrzeit-Daten.
//
// Kein unnoetiges NTP-Polling: Der NTP-Server wird NICHT jede Sekunde gefragt. Die interne Uhr
// laeuft selbst weiter; SNTP gleicht sie nur alle NTP_INTERVALL_MS im Hintergrund ab.
// Jeder Abgleich wird gezaehlt (Callback), damit man das im Test sieht.
//
// WlanReconnect.h ist eine Kopie aus Software/WLAN_Reconnect/ (Gleichheit mit cmp pruefen).
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen.
// Board-Einstellung: CPU Frequency = 160 MHz (esp32:esp32:esp32:CPUFreq=160), siehe docs/HARDWARE.md.

#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>
#include "secrets.h"
#include "WlanReconnect.h"

const char *ZEITZONE = "CET-1CEST,M3.5.0,M10.5.0/3";  // wie TIME-01
const char *NTP_SERVER_1 = "pool.ntp.org";
const char *NTP_SERVER_2 = "time.nist.gov";

// Abgleich mit dem NTP-Server: 1 h (Core-Standard waeren 3 h). Die ESP32-Uhr weicht in
// einer Stunde nur wenig ab, fuer eine Anzeige mit Sekunden reicht das.
const uint32_t NTP_INTERVALL_MS = 60UL * 60 * 1000;

// ---------- Gemeinsame Daten ----------
struct UhrzeitDaten {
  bool gueltig = false;   // Zeit mind. einmal per NTP gestellt
  struct tm zeit = {};    // lokale Zeit (inkl. Sommerzeit-Flag tm_isdst)
  uint32_t syncs = 0;     // Anzahl NTP-Abgleiche seit Start
  uint32_t letzterSyncMs = 0;
};

static UhrzeitDaten uhrzeit;
static SemaphoreHandle_t uhrzeitMutex;

// Wird von SNTP aufgerufen (lwIP-Task), wenn die Zeit neu gestellt wurde.
static volatile uint32_t syncZaehler = 0;
static volatile uint32_t syncZeitMs = 0;
void ntpSynchronisiert(struct timeval *) {
  syncZeitMs = millis();
  syncZaehler = syncZaehler + 1;
}

// Schnittstelle fuer andere Tasks (z. B. DisplayTask): liefert eine Kopie.
void uhrzeitLesen(UhrzeitDaten &kopie) {
  xSemaphoreTake(uhrzeitMutex, portMAX_DELAY);
  kopie = uhrzeit;
  xSemaphoreGive(uhrzeitMutex);
}

// ---------- WlanTask ----------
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

// ---------- TimeTask ----------
void timeTask(void *) {
  // SNTP erst starten, wenn das WLAN einmal steht (Netzwerk-Interface ist dann bereit).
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
    // Nur die interne Uhr lesen (kein Netzwerk). Timeout 0: nie warten.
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
    // 250 ms statt 1 s: Sonst liest die Anzeige bis zu 1 s alte Werte (im Test beobachtet).
    // Kostet kaum etwas, weil nur die interne Uhr gelesen wird.
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(250));
  }
}

// ---------- AnzeigeTask (Platzhalter fuer DisplayTask) ----------
void anzeigeTask(void *) {
  TickType_t letzterStart = xTaskGetTickCount();
  uint32_t nr = 0;
  for (;;) {
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(1000));
    nr++;
    UhrzeitDaten d;
    uhrzeitLesen(d);
    const char *wlan = WiFi.status() == WL_CONNECTED ? "ja" : "nein";
    if (d.gueltig) {
      char text[40];
      strftime(text, sizeof(text), "%d.%m.%Y %H:%M:%S %Z", &d.zeit);
      Serial.printf("[ANZEIGE #%lu] %s | NTP-Abgleiche %lu, letzter vor %lu s | WLAN %s\n",
                    (unsigned long)nr, text, (unsigned long)d.syncs,
                    (unsigned long)((millis() - d.letzterSyncMs) / 1000), wlan);
    } else {
      Serial.printf("[ANZEIGE #%lu] --:--:-- (noch keine Zeit) | WLAN %s\n", (unsigned long)nr, wlan);
    }
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("TIME-02 TimeTask-Test gestartet");

  uhrzeitMutex = xSemaphoreCreateMutex();
  xTaskCreate(wlanTask, "WlanTask", 4096, NULL, 1, NULL);
  xTaskCreate(timeTask, "TimeTask", 4096, NULL, 1, NULL);
  xTaskCreate(anzeigeTask, "AnzeigeTask", 4096, NULL, 2, NULL);
}

void loop() {
  vTaskDelete(NULL);
}
