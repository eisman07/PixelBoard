// NET-02: WLAN-Reconnect-Test fuer den ESP32 (ohne eigenen FreeRTOS-Task).
// Erkennt einen Verbindungsverlust und verbindet sich ohne blockierendes Warten neu.
// Logik: WlanReconnect.h (Host-Test in Software/tests/test_wlanreconnect.cpp).
//
// Test: Hotspot ausschalten -> "Verbindung verloren", Versuche mit wachsender Pause;
// Hotspot wieder einschalten -> "VERBUNDEN". Der Herzschlag laeuft die ganze Zeit
// weiter und zeigt, dass loop() nie blockiert.
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen.

#include <WiFi.h>
#include "secrets.h"
#include "WlanReconnect.h"

const uint32_t HERZSCHLAG_MS = 2000;

WlanReconnect wlan;
WlanReconnect::Zustand letzterZustand = WlanReconnect::GETRENNT;

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("NET-02 WLAN-Reconnect-Test gestartet");

  WiFi.mode(WIFI_STA);
  // Eingebautes Auto-Reconnect aus, damit nur unsere Logik neu verbindet (nachvollziehbar).
  WiFi.setAutoReconnect(false);
}

void loop() {
  uint32_t jetzt = millis();
  WlanReconnect::Aktion aktion = wlan.aktualisiere(WiFi.status() == WL_CONNECTED, jetzt);

  // Zustandswechsel melden
  if (wlan.zustand() != letzterZustand) {
    if (wlan.zustand() == WlanReconnect::VERBUNDEN) {
      Serial.printf("[%6lu ms] VERBUNDEN, IP %s, %d dBm\n", (unsigned long)jetzt,
                    WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
    } else if (letzterZustand == WlanReconnect::VERBUNDEN) {
      Serial.printf("[%6lu ms] Verbindung verloren!\n", (unsigned long)jetzt);
    }
    letzterZustand = wlan.zustand();
  }

  // Beide Aktionen kehren sofort zurueck; ob die Verbindung klappt, sieht der naechste Durchlauf.
  if (aktion == WlanReconnect::VERBINDEN) {
    Serial.printf("[%6lu ms] Versuch %lu: verbinde mit \"%s\" ...\n",
                  (unsigned long)jetzt, (unsigned long)wlan.versuche(), WLAN_SSID);
    WiFi.disconnect();
    WiFi.begin(WLAN_SSID, WLAN_PASSWORT);
  } else if (aktion == WlanReconnect::ABBRECHEN) {
    Serial.printf("[%6lu ms] Versuch erfolglos (Status %d), naechster in %lu s\n",
                  (unsigned long)jetzt, (int)WiFi.status(),
                  (unsigned long)(wlan.naechsteWartezeit() / 1000));
    WiFi.disconnect();
  }

  // Herzschlag: beweist, dass loop() weiterlaeuft, auch ohne WLAN.
  static uint32_t letzterHerzschlag = 0;
  static uint32_t durchlaeufe = 0;
  durchlaeufe++;
  if (jetzt - letzterHerzschlag >= HERZSCHLAG_MS) {
    Serial.printf("[%6lu ms] Herzschlag: %s, %lu loop-Durchlaeufe seit letztem Herzschlag\n",
                  (unsigned long)jetzt, WlanReconnect::text(wlan.zustand()), (unsigned long)durchlaeufe);
    letzterHerzschlag = jetzt;
    durchlaeufe = 0;
  }
}
