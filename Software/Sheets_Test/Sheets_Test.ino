// CLOUD-01: Google-Sheets-Standalone-Test fuer den ESP32 (ohne eigenen FreeRTOS-Task).
// Sendet Testwerte (kein DHT22): laufende Nummer, WLAN-Signalstaerke, Laufzeit.
// Einrichtung von Sheet und Apps-Script-Web-App: docs/SHEETS.md
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und WLAN-Daten sowie die
// Web-App-URL eintragen. Die URL ist geheim zu halten (wer sie kennt, kann ins Sheet schreiben).
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include <WiFi.h>
#include "secrets.h"
#include "SheetsClient.h"

const uint32_t WLAN_TIMEOUT_MS = 15000;
const uint32_t SENDE_INTERVALL_MS = 60000;  // Test: 1 Zeile pro Minute
const uint32_t MAX_SENDUNGEN = 5;           // danach aufhoeren, damit das Sheet nicht vollaeuft

uint32_t nummer = 0;

bool wlanVerbinden() {
  Serial.printf("Verbinde mit \"%s\" ...\n", WLAN_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();  // laufenden Versuch beenden, sonst "sta is connecting, cannot set config"
  delay(100);
  WiFi.begin(WLAN_SSID, WLAN_PASSWORT);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WLAN_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("FEHLER: WLAN nicht verbunden (Status %d)\n", (int)WiFi.status());
    return false;
  }
  Serial.print("WLAN verbunden, IP ");
  Serial.println(WiFi.localIP());
  return true;
}

void testwertSenden() {
  nummer++;
  float werte[] = {(float)nummer, (float)WiFi.RSSI(), (float)(millis() / 1000)};
  Serial.printf("Sende Nr. %lu: [%.0f, %.0f dBm, %.0f s] ...\n",
                (unsigned long)nummer, werte[0], werte[1], werte[2]);

  uint32_t start = millis();
  int http;
  Sheets::Ergebnis e = Sheets::senden(SHEETS_URL, "test", werte, 3, http);
  Serial.printf("  -> %s (HTTP %d, %lu ms)\n", Sheets::text(e), http, (unsigned long)(millis() - start));

  // Im Test riss das Hotspot-WLAN direkt nach dem ersten Verbinden kurz ab (DNS-Fehler),
  // daher bei Verbindungsfehlern einmal nach 5 s wiederholen.
  if (e == Sheets::VERBINDUNG || e == Sheets::KEIN_WLAN) {
    delay(5000);
    start = millis();
    e = Sheets::senden(SHEETS_URL, "test", werte, 3, http);
    Serial.printf("  -> 2. Versuch: %s (HTTP %d, %lu ms)\n", Sheets::text(e), http,
                  (unsigned long)(millis() - start));
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("CLOUD-01 Google-Sheets-Test gestartet");
  if (wlanVerbinden()) {
    testwertSenden();
  }
}

void loop() {
  static uint32_t letzteSendung = millis();
  if (nummer >= MAX_SENDUNGEN) return;
  if (millis() - letzteSendung >= SENDE_INTERVALL_MS) {
    letzteSendung = millis();
    if (WiFi.status() != WL_CONNECTED) {
      wlanVerbinden();
    }
    testwertSenden();
    if (nummer >= MAX_SENDUNGEN) {
      Serial.println("Test beendet (MAX_SENDUNGEN erreicht).");
    }
  }
}
