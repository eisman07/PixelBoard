// WEATHER-04: WeatherTask als periodischer FreeRTOS-Task (Standalone-Test).
//
// Drei Tasks:
//   WlanTask    – haelt das WLAN mit WlanReconnect.h (NET-02) aufrecht, alle 100 ms.
//   WeatherTask – holt periodisch die Aussentemperatur (Open-Meteo, WetterParser.h aus WEATHER-03)
//                 und legt sie in gemeinsamen, per Mutex geschuetzten Daten ab.
//   AnzeigeTask – Platzhalter fuer Noahs DisplayTask: liest jede Sekunde die gemeinsamen Daten.
//                 Laeuft er waehrend eines Netzwerkfehlers weiter, blockiert das Netzwerk nichts.
//
// WlanReconnect.h und WetterParser.h sind Kopien aus Software/WLAN_Reconnect/ und
// Software/Weather_Test/ (die Arduino-Toolchain kompiliert nur den Sketch-Ordner).
// Bei Aenderungen beide Stellen anpassen; Gleichheit wird in docs/TESTS.md mit cmp geprueft.
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren und SSID/Passwort eintragen.
//
// WICHTIG Board-Einstellung: CPU Frequency = 160 MHz (arduino-cli: esp32:esp32:esp32:CPUFreq=160).
// Mit dem Standard 240 MHz laeuft unser Board real nur mit 80 MHz und alle FreeRTOS-Zeiten
// (vTaskDelay, vTaskDelayUntil) sind 3x zu lang. Siehe docs/HARDWARE.md.

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "secrets.h"
#include "WlanReconnect.h"
#include "WetterParser.h"

// Standort: VERMUTUNG Innsbruck (docs/WEATHER_API.md).
const char *WETTER_URL =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=47.27&longitude=11.39&current=temperature_2m&timezone=Europe%2FVienna";

// Open-Meteo aktualisiert nur alle 15 min. Fuer diesen Test kuerzer, damit man mehrere
// Abrufe sieht; im Endstand (INT-02) auf 15 min setzen.
const uint32_t WETTER_INTERVALL_MS = 60UL * 1000;         // Endstand: 15UL * 60 * 1000
const uint32_t WETTER_FEHLER_RETRY_MS = 20UL * 1000;      // nach Fehler frueher neu versuchen
const uint32_t HTTP_TIMEOUT_MS = 10000;

// ---------- Gemeinsame Daten ----------
// Nur ueber wetterSchreiben()/wetterLesen() zugreifen, die den Mutex nehmen.
struct WetterDaten {
  bool gueltig = false;                 // mind. einmal erfolgreich abgerufen
  float temperatur = 0.0f;              // letzter gueltiger Wert in °C
  uint32_t zeitpunktMs = 0;             // millis() beim letzten Erfolg
  uint32_t erfolge = 0;
  uint32_t fehler = 0;
  const char *letzterFehler = "keiner";
};

static WetterDaten wetter;
static SemaphoreHandle_t wetterMutex;

void wetterLesen(WetterDaten &kopie) {
  xSemaphoreTake(wetterMutex, portMAX_DELAY);
  kopie = wetter;  // Kopie: der Mutex wird nur ganz kurz gehalten
  xSemaphoreGive(wetterMutex);
}

void wetterErfolg(float temperatur) {
  xSemaphoreTake(wetterMutex, portMAX_DELAY);
  wetter.gueltig = true;
  wetter.temperatur = temperatur;
  wetter.zeitpunktMs = millis();
  wetter.erfolge++;
  xSemaphoreGive(wetterMutex);
}

void wetterFehler(const char *grund) {
  // Alter gueltiger Wert bleibt erhalten – die Anzeige zeigt lieber "alt" als nichts.
  xSemaphoreTake(wetterMutex, portMAX_DELAY);
  wetter.fehler++;
  wetter.letzterFehler = grund;
  xSemaphoreGive(wetterMutex);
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
    vTaskDelay(pdMS_TO_TICKS(100));  // gibt die CPU frei
  }
}

// ---------- WeatherTask ----------
// Ein Abruf. Blockiert hoechstens bis HTTP_TIMEOUT_MS – aber nur diesen Task.
bool wetterAbrufen() {
  if (WiFi.status() != WL_CONNECTED) {
    wetterFehler("kein WLAN");
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();  // wie WEATHER-02: verschluesselt, Zertifikat ungeprueft
  // Standard im ESP32-Core 3.3.8: 120 s TLS-Handshake-Timeout. Im Test hing ein Abruf
  // dadurch ca. 2 min, als der Hotspot wegfiel. Angabe in Sekunden.
  client.setHandshakeTimeout(HTTP_TIMEOUT_MS / 1000);
  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(client, WETTER_URL)) {
    wetterFehler("HTTP begin");
    return false;
  }

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    http.end();
    wetterFehler(code < 0 ? "Verbindung zum Server" : "HTTP-Status");
    Serial.printf("[WETTER] FEHLER: HTTP %d\n", code);
    return false;
  }
  String antwort = http.getString();
  http.end();

  float temperatur;
  WetterParser::Ergebnis e = WetterParser::temperaturAuslesen(antwort.c_str(), temperatur);
  if (e != WetterParser::Ergebnis::OK) {
    wetterFehler(WetterParser::text(e));
    Serial.printf("[WETTER] FEHLER beim Auslesen: %s\n", WetterParser::text(e));
    return false;
  }
  wetterErfolg(temperatur);
  Serial.printf("[WETTER] neu: %.1f °C\n", temperatur);
  return true;
}

void weatherTask(void *) {
  for (;;) {
    bool ok = wetterAbrufen();
    uint32_t pause = ok ? WETTER_INTERVALL_MS : WETTER_FEHLER_RETRY_MS;
    if (!ok) {
      Serial.printf("[WETTER] neuer Versuch in %lu s\n", (unsigned long)(pause / 1000));
    }
    vTaskDelay(pdMS_TO_TICKS(pause));  // blockiert nur diesen Task, die anderen laufen weiter
  }
}

// ---------- AnzeigeTask (Platzhalter fuer DisplayTask) ----------
void anzeigeTask(void *) {
  TickType_t letzterStart = xTaskGetTickCount();
  uint32_t nr = 0;  // laufende Nummer: Luecken zeigen verlorene Ausgaben
  for (;;) {
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(1000));
    nr++;
    WetterDaten d;
    wetterLesen(d);
    if (d.gueltig) {
      Serial.printf("[ANZEIGE #%lu %6lu ms] %.1f °C (Alter %lu s) | WLAN %s | OK %lu, Fehler %lu (%s)\n",
                    (unsigned long)nr, (unsigned long)millis(), d.temperatur,
                    (unsigned long)((millis() - d.zeitpunktMs) / 1000),
                    WiFi.status() == WL_CONNECTED ? "ja" : "nein",
                    (unsigned long)d.erfolge, (unsigned long)d.fehler, d.letzterFehler);
    } else {
      Serial.printf("[ANZEIGE #%lu %6lu ms] noch keine Wetterdaten | WLAN %s | Fehler %lu (%s)\n",
                    (unsigned long)nr, (unsigned long)millis(), WiFi.status() == WL_CONNECTED ? "ja" : "nein",
                    (unsigned long)d.fehler, d.letzterFehler);
    }
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("WEATHER-04 WeatherTask-Test gestartet");

  wetterMutex = xSemaphoreCreateMutex();

  // Stackgroessen: HTTPS (TLS) braucht deutlich mehr Stack als einfache Ausgaben.
  // Anzeige hat hoehere Prioritaet, damit sie auch bei laufendem Abruf puenktlich ist.
  xTaskCreate(wlanTask, "WlanTask", 4096, NULL, 1, NULL);
  xTaskCreate(weatherTask, "WeatherTask", 8192, NULL, 1, NULL);
  xTaskCreate(anzeigeTask, "AnzeigeTask", 4096, NULL, 2, NULL);
}

void loop() {
  vTaskDelete(NULL);  // wie im FreeRTOS-Grundprogramm: Arbeit machen die Tasks
}
