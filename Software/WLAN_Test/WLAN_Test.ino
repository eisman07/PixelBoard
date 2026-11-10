// NET-01: WLAN-Standalone-Test fuer den ESP32 (ohne eigenen FreeRTOS-Task).
// Verbindet sich mit dem WLAN, gibt Status und IP-Adresse seriell aus
// und meldet Verbindungsfehler mit Ursache.
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen.
// secrets.h ist per .gitignore ausgeschlossen und wird nie committet.

#include <WiFi.h>
#include "secrets.h"

const uint32_t VERBINDUNGS_TIMEOUT_MS = 15000;  // max. Wartezeit pro Verbindungsversuch
const uint32_t STATUS_INTERVALL_MS = 5000;      // Statusausgabe im loop()

// Uebersetzt den WiFi-Status in lesbaren Text, damit Fehler erkennbar sind.
const char *statusText(wl_status_t status) {
  switch (status) {
    case WL_IDLE_STATUS:     return "IDLE (wartet)";
    case WL_NO_SSID_AVAIL:   return "SSID nicht gefunden";
    case WL_SCAN_COMPLETED:  return "Scan abgeschlossen";
    case WL_CONNECTED:       return "VERBUNDEN";
    case WL_CONNECT_FAILED:  return "Verbindung fehlgeschlagen (Passwort falsch?)";
    case WL_CONNECTION_LOST: return "Verbindung verloren";
    case WL_DISCONNECTED:    return "Getrennt";
    default:                 return "Unbekannter Status";
  }
}

// Zeigt alle sichtbaren Netze an. Hilft, wenn die SSID nicht gefunden wird
// (z. B. Tippfehler oder ein 5-GHz-Netz, das der ESP32 nicht empfangen kann).
void netzeScannen() {
  Serial.println("Suche WLAN-Netze ...");
  int anzahl = WiFi.scanNetworks();
  if (anzahl <= 0) {
    Serial.println("  Keine Netze gefunden.");
  }
  for (int i = 0; i < anzahl; i++) {
    Serial.printf("  %2d: %-32s  RSSI %4d dBm  Kanal %2d\n",
                  i + 1, WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i), (int)WiFi.channel(i));
  }
  WiFi.scanDelete();
}

// Ein Verbindungsversuch mit Timeout. Gibt true zurueck, wenn verbunden.
bool verbinden() {
  Serial.printf("Verbinde mit \"%s\" ...\n", WLAN_SSID);
  WiFi.begin(WLAN_SSID, WLAN_PASSWORT);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < VERBINDUNGS_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  wl_status_t status = WiFi.status();
  if (status == WL_CONNECTED) {
    Serial.println("WLAN verbunden.");
    Serial.print("  IP-Adresse: ");
    Serial.println(WiFi.localIP());
    Serial.print("  Gateway:    ");
    Serial.println(WiFi.gatewayIP());
    Serial.printf("  Signal:     %d dBm\n", (int)WiFi.RSSI());
    Serial.print("  MAC:        ");
    Serial.println(WiFi.macAddress());
    return true;
  }

  Serial.printf("FEHLER nach %lu ms: %s (Status %d)\n",
                (unsigned long)VERBINDUNGS_TIMEOUT_MS, statusText(status), (int)status);
  WiFi.disconnect();
  return false;
}

void setup() {
  Serial.begin(9600);
  delay(1000);  // Zeit, um den Seriellen Monitor zu oeffnen
  Serial.println();
  Serial.println("NET-01 WLAN-Test gestartet");

  WiFi.mode(WIFI_STA);  // ESP32 als normaler WLAN-Client
  WiFi.disconnect();
  delay(100);

  netzeScannen();

  if (!verbinden()) {
    Serial.println("Erster Versuch fehlgeschlagen. Neuer Versuch im loop().");
  }
}

void loop() {
  static uint32_t letzteAusgabe = 0;
  if (millis() - letzteAusgabe < STATUS_INTERVALL_MS) {
    return;
  }
  letzteAusgabe = millis();

  wl_status_t status = WiFi.status();
  if (status == WL_CONNECTED) {
    Serial.printf("Status: %s, IP %s, %d dBm\n",
                  statusText(status), WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
  } else {
    // Einfacher erneuter Versuch; das richtige Reconnect-Verhalten ist Ticket NET-02.
    Serial.printf("Status: %s\n", statusText(status));
    verbinden();
  }
}
