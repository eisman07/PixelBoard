// NET-03: Test fuer den gemeinsamen WlanTask (WlanTask.h).
//
// Ein WlanTask, drei Netzwerk-Tasks als Stellvertreter fuer WeatherTask, TimeTask und SheetsTask.
// Keiner von ihnen ruft WiFi.begin()/disconnect() auf, alle fragen nur den Status ab, jeweils
// auf eine andere Art:
//   WetterTest – alle 10 s: wlanVerbunden(); ohne WLAN wird der Abruf uebersprungen
//   ZeitTest   – alle 15 s: wlanWarten(unbegrenzt), wartet also bis das WLAN wieder da ist
//   SheetsTest – alle 20 s: wlanWarten(5 s); danach Abbruch statt endlos warten
// Als echte Netzwerkaktion loest jeder Task den Hostnamen seines spaeteren Servers per DNS auf.
// AnzeigeTask gibt jede Sekunde eine Zeile aus; Luecken in der Nummer zeigen Blockaden.
//
// Test: Hotspot aus- und wieder einschalten. Erwartung: WLAN kommt allein zurueck, alle drei
// Tasks arbeiten danach weiter, die Anzeige laeuft lueckenlos durch.
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen.
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include <WiFi.h>
#include "secrets.h"
#include "WlanTask.h"

// Jeder Zaehler wird nur von seinem eigenen Task geschrieben; die Anzeige liest nur.
// 32-Bit-Zugriffe sind auf dem ESP32 atomar, fuer eine Testausgabe genuegt das.
struct Zaehler {
  uint32_t ok = 0;
  uint32_t fehler = 0;
  uint32_t uebersprungen = 0;
};

static Zaehler wetterZ, zeitZ, sheetsZ;

static void dnsTest(const char *tag, const char *host, Zaehler &z) {
  IPAddress ip;
  if (WiFi.hostByName(host, ip) == 1) {
    z.ok++;
    Serial.printf("[%s] %s -> %s\n", tag, host, ip.toString().c_str());
  } else {
    z.fehler++;
    Serial.printf("[%s] DNS fuer %s fehlgeschlagen\n", tag, host);
  }
}

void wetterTest(void *) {
  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    if (wlanVerbunden()) {
      dnsTest("WETTER", "api.open-meteo.com", wetterZ);
    } else {
      wetterZ.uebersprungen++;
      Serial.println("[WETTER] kein WLAN, Abruf uebersprungen");
    }
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(10000));
  }
}

void zeitTest(void *) {
  for (;;) {
    if (!wlanVerbunden()) Serial.println("[ZEIT] warte auf WLAN ...");
    wlanWarten(portMAX_DELAY);
    dnsTest("ZEIT", "pool.ntp.org", zeitZ);
    vTaskDelay(pdMS_TO_TICKS(15000));
  }
}

void sheetsTest(void *) {
  for (;;) {
    if (wlanWarten(5000)) {
      dnsTest("SHEETS", "script.google.com", sheetsZ);
    } else {
      sheetsZ.uebersprungen++;
      Serial.println("[SHEETS] nach 5 s kein WLAN, Sendung verschoben");
    }
    vTaskDelay(pdMS_TO_TICKS(20000));
  }
}

void anzeigeTask(void *) {
  TickType_t letzterStart = xTaskGetTickCount();
  uint32_t nr = 0;
  for (;;) {
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(1000));
    nr++;
    WlanStatus s;
    wlanStatusLesen(s);
    Serial.printf("[ANZEIGE #%lu %6lu ms] WLAN %-4s %-9s seit %lu s | Versuche %lu, Verbindungen %lu | "
                  "W %lu/%lu/%lu  Z %lu/%lu  S %lu/%lu/%lu (ok/fehler/uebersprungen)\n",
                  (unsigned long)nr, (unsigned long)millis(), s.verbunden ? "ja" : "nein",
                  WlanReconnect::text(s.zustand), (unsigned long)((millis() - s.seitMs) / 1000),
                  (unsigned long)s.versuche, (unsigned long)s.verbindungen,
                  (unsigned long)wetterZ.ok, (unsigned long)wetterZ.fehler, (unsigned long)wetterZ.uebersprungen,
                  (unsigned long)zeitZ.ok, (unsigned long)zeitZ.fehler,
                  (unsigned long)sheetsZ.ok, (unsigned long)sheetsZ.fehler, (unsigned long)sheetsZ.uebersprungen);
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("NET-03 gemeinsamer WlanTask - Test gestartet");

  wlanTaskStarten(WLAN_SSID, WLAN_PASSWORT);  // muss vor den anderen Tasks laufen
  xTaskCreate(wetterTest, "WetterTest", 4096, NULL, 1, NULL);
  xTaskCreate(zeitTest, "ZeitTest", 4096, NULL, 1, NULL);
  xTaskCreate(sheetsTest, "SheetsTest", 4096, NULL, 1, NULL);
  xTaskCreate(anzeigeTask, "AnzeigeTask", 4096, NULL, 2, NULL);
}

void loop() {
  vTaskDelete(NULL);  // Arbeit machen die Tasks
}
