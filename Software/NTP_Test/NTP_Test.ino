// TIME-01: NTP-Standalone-Test fuer den ESP32 (ohne eigenen FreeRTOS-Task).
// Verbindet sich mit dem WLAN, holt die Uhrzeit per NTP und gibt jede Sekunde
// die lokale Zeit inkl. Zeitzone und Sommerzeit seriell aus.
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen
// (gleiche Werte wie in WLAN_Test). secrets.h ist per .gitignore ausgeschlossen.

#include <WiFi.h>
#include <time.h>
#include "secrets.h"

// Zeitzone Mitteleuropa (Oesterreich) als POSIX-Regel:
// CET = UTC+1, CEST = UTC+2, Sommerzeit von letztem Sonntag im Maerz 02:00
// bis letztem Sonntag im Oktober 03:00. Die Umstellung rechnet die C-Bibliothek selbst.
const char *ZEITZONE = "CET-1CEST,M3.5.0,M10.5.0/3";

// Mehrere Server, falls einer nicht erreichbar ist.
const char *NTP_SERVER_1 = "pool.ntp.org";
const char *NTP_SERVER_2 = "time.nist.gov";

const uint32_t WLAN_TIMEOUT_MS = 15000;
const uint32_t NTP_TIMEOUT_MS = 30000;  // erste Antwort kam im Test erst nach >10 s (Handy-Hotspot)

bool wlanVerbinden() {
  Serial.printf("Verbinde mit \"%s\" ...\n", WLAN_SSID);
  WiFi.mode(WIFI_STA);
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

// Startet die NTP-Synchronisation und wartet, bis eine gueltige Zeit vorliegt.
// Ohne Synchronisation steht die ESP32-Uhr auf 1970 – das wird hier erkannt.
bool zeitSynchronisieren() {
  configTzTime(ZEITZONE, NTP_SERVER_1, NTP_SERVER_2);
  Serial.println("Warte auf NTP-Zeit ...");

  struct tm zeit;
  if (!getLocalTime(&zeit, NTP_TIMEOUT_MS)) {
    Serial.println("FEHLER: Keine Zeit vom NTP-Server erhalten.");
    return false;
  }
  Serial.println("NTP-Zeit erhalten.");
  return true;
}

void zeitAusgeben() {
  struct tm zeit;
  if (!getLocalTime(&zeit, 0)) {
    Serial.println("Zeit noch nicht gueltig");
    return;
  }
  char text[64];
  // %Z liefert CET oder CEST, tm_isdst zeigt, ob Sommerzeit aktiv ist.
  strftime(text, sizeof(text), "%A, %d.%m.%Y %H:%M:%S %Z", &zeit);
  Serial.printf("%s (Sommerzeit: %s)\n", text, zeit.tm_isdst > 0 ? "ja" : "nein");
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("TIME-01 NTP-Test gestartet");

  if (wlanVerbinden()) {
    zeitSynchronisieren();
  }
}

void loop() {
  static uint32_t letzteAusgabe = 0;
  if (millis() - letzteAusgabe >= 1000) {
    letzteAusgabe = millis();
    zeitAusgeben();
  }
}
