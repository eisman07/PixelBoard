// CLOUD-01: Sende-Funktion fuer Google Sheets (Apps-Script-Web-App, docs/SHEETS.md).
// Diese Datei ist die Schnittstelle fuer CLOUD-02 (Koray): einfach in den eigenen
// Sketch-Ordner kopieren und Sheets::senden() aufrufen.
//
// Beispiel:
//   float werte[] = {21.5, 48.0};               // z. B. Temperatur, Luftfeuchtigkeit
//   int http;
//   Sheets::Ergebnis e = Sheets::senden(SHEETS_URL, "dht22", werte, 2, http);
//   if (e != Sheets::OK) Serial.println(Sheets::text(e));
//
// Blockiert den aufrufenden Task fuer die Dauer der Anfrage (meist 2–4 s, hoechstens ca.
// 3 x TIMEOUT_MS). In FreeRTOS daher in einem eigenen Task aufrufen, nicht im DisplayTask.
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <math.h>

namespace Sheets {

enum Ergebnis {
  OK,
  KEIN_WLAN,       // WLAN nicht verbunden, nichts gesendet
  UNGUELTIG,       // typ/werte unzulaessig (gleiche Regeln wie apps_script.gs)
  VERBINDUNG,      // Server nicht erreichbar / Timeout (httpCode < 0)
  HTTP_FEHLER,     // Server antwortet mit Fehlerstatus
  ABGELEHNT        // Skript meldet {"ok":false,...} (z. B. falsches Format)
};

const uint32_t TIMEOUT_MS = 10000;
const size_t MAX_WERTE = 10;

inline const char *text(Ergebnis e) {
  switch (e) {
    case OK:          return "OK";
    case KEIN_WLAN:   return "kein WLAN";
    case UNGUELTIG:   return "typ oder werte ungueltig";
    case VERBINDUNG:  return "Server nicht erreichbar";
    case HTTP_FEHLER: return "HTTP-Fehlerstatus";
    case ABGELEHNT:   return "vom Skript abgelehnt";
  }
  return "unbekannt";
}

// typ: 1–20 Zeichen aus a–z, 0–9, _ (wird zum Tabellenblatt-Namen).
inline bool typGueltig(const char *typ) {
  size_t n = strlen(typ);
  if (n == 0 || n > 20) return false;
  for (size_t i = 0; i < n; i++) {
    char c = typ[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
  }
  return true;
}

// httpCode: letzter HTTP-Status (negativ = Verbindungsfehler), zur Fehlersuche.
inline Ergebnis senden(const char *url, const char *typ, const float *werte, size_t anzahl, int &httpCode) {
  httpCode = 0;
  if (WiFi.status() != WL_CONNECTED) return KEIN_WLAN;
  if (!typGueltig(typ) || anzahl > MAX_WERTE) return UNGUELTIG;

  // JSON von Hand bauen: {"typ":"test","werte":[1.00,-45.00]}
  String json = String("{\"typ\":\"") + typ + "\",\"werte\":[";
  for (size_t i = 0; i < anzahl; i++) {
    if (!isfinite(werte[i])) return UNGUELTIG;  // NaN/inf ist kein gueltiges JSON
    if (i > 0) json += ",";
    json += String(werte[i], 2);
  }
  json += "]}";

  WiFiClientSecure client;
  client.setInsecure();                          // wie WEATHER-02: Zertifikat ungeprueft
  client.setHandshakeTimeout(TIMEOUT_MS / 1000); // Core-Standard waeren 120 s

  // Schritt 1: POST. Google antwortet mit 302 und einer zweiten Adresse (Location), unter der
  // die Antwort des Skripts liegt; das Skript ist zu diesem Zeitpunkt schon gelaufen.
  // Der automatische Redirect des HTTPClient nimmt die POST-Header mit und bekommt dann
  // HTTP 400 (im Test 2026-11-10 beobachtet) – daher der Weiterleitung selbst folgen.
  String weiter;
  {
    HTTPClient http;
    http.setConnectTimeout(TIMEOUT_MS);
    http.setTimeout(TIMEOUT_MS);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    const char *kopf[] = {"Location"};
    http.collectHeaders(kopf, 1);
    if (!http.begin(client, url)) return VERBINDUNG;
    http.addHeader("Content-Type", "application/json");

    httpCode = http.POST(json);
    if (httpCode < 0) {
      http.end();
      return VERBINDUNG;
    }
    if (httpCode == HTTP_CODE_OK) {  // falls Google ohne Weiterleitung antwortet
      String antwort = http.getString();
      http.end();
      return antwort.indexOf("\"ok\":true") >= 0 ? OK : ABGELEHNT;
    }
    if (httpCode != HTTP_CODE_FOUND && httpCode != HTTP_CODE_SEE_OTHER) {
      http.end();
      return HTTP_FEHLER;
    }
    weiter = http.header("Location");
    http.end();
  }
  if (weiter.length() == 0) return HTTP_FEHLER;

  // Schritt 2: frische GET-Anfrage an die Weiterleitungsadresse -> Antwort des Skripts.
  WiFiClientSecure client2;
  client2.setInsecure();
  client2.setHandshakeTimeout(TIMEOUT_MS / 1000);
  HTTPClient http2;
  http2.setConnectTimeout(TIMEOUT_MS);
  http2.setTimeout(TIMEOUT_MS);
  if (!http2.begin(client2, weiter)) return VERBINDUNG;
  httpCode = http2.GET();
  if (httpCode < 0) {
    http2.end();
    return VERBINDUNG;
  }
  if (httpCode != HTTP_CODE_OK) {
    http2.end();
    return HTTP_FEHLER;
  }
  String antwort = http2.getString();
  http2.end();
  return antwort.indexOf("\"ok\":true") >= 0 ? OK : ABGELEHNT;
}

}  // namespace Sheets
