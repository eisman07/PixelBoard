// WEATHER-02: Wetter-Standalone-Test fuer den ESP32 (ohne eigenen FreeRTOS-Task).
// Verbindet sich mit dem WLAN, ruft die aktuelle Aussentemperatur bei Open-Meteo ab
// und gibt sie seriell aus. API-Auswahl und Datenformat: docs/WEATHER_API.md
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen.
// Open-Meteo braucht keinen API-Schluessel.

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "secrets.h"
#include "WetterParser.h"  // WEATHER-03: robustes Auslesen, Host-Test in Software/tests/

// Standort: VERMUTUNG Innsbruck, im Team noch nicht festgelegt (siehe docs/WEATHER_API.md).
const char *WETTER_URL =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=47.27&longitude=11.39&current=temperature_2m&timezone=Europe%2FVienna";

const uint32_t WLAN_TIMEOUT_MS = 15000;
const uint32_t ABFRAGE_INTERVALL_MS = 60000;  // nur fuer den Test; Daten aendern sich alle 15 min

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

void wetterAbrufen() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("FEHLER: Kein WLAN, Abfrage uebersprungen");
    return;
  }

  WiFiClientSecure client;
  // Nur fuer den Test: Zertifikat wird nicht geprueft (verschluesselt, aber ohne
  // Echtheitspruefung des Servers). Fuer den Endstand ggf. Root-Zertifikat hinterlegen.
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, WETTER_URL)) {
    Serial.println("FEHLER: HTTP-Verbindung konnte nicht vorbereitet werden");
    return;
  }

  Serial.println("Frage Open-Meteo ab ...");
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    // Negative Codes sind Verbindungsfehler des HTTPClient, positive HTTP-Statuscodes.
    Serial.printf("FEHLER: HTTP %d (%s)\n", code, http.errorToString(code).c_str());
    http.end();
    return;
  }

  String antwort = http.getString();
  http.end();
  Serial.print("Antwort: ");
  Serial.println(antwort);

  float temperatur;
  WetterParser::Ergebnis ergebnis = WetterParser::temperaturAuslesen(antwort.c_str(), temperatur);
  if (ergebnis == WetterParser::Ergebnis::OK) {
    Serial.printf("Aussentemperatur: %.1f °C\n", temperatur);
  } else {
    // Kein Absturz und kein erfundener Wert: Fehler melden, beim naechsten Intervall neu versuchen.
    Serial.printf("FEHLER beim Auslesen: %s\n", WetterParser::text(ergebnis));
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("WEATHER-02 Wetter-Test gestartet");

  if (wlanVerbinden()) {
    wetterAbrufen();
  }
}

void loop() {
  static uint32_t letzteAbfrage = millis();
  if (millis() - letzteAbfrage >= ABFRAGE_INTERVALL_MS) {
    letzteAbfrage = millis();
    wetterAbrufen();
  }
}
