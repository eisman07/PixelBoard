// CLOUD-02: DHT22-Messwerte regelmaessig in Google Sheets uebertragen (FreeRTOS).
//
// Drei Tasks:
//   WlanTask   – haelt das WLAN mit WlanReconnect.h (NET-02) aufrecht, alle 100 ms.
//   SensorTask – liest den DHT22 alle 5 s, prueft mit DhtMesswert.h und legt den letzten
//                gueltigen Wert in gemeinsamen, per Mutex geschuetzten Daten ab.
//                Schnittstelle fuer die spaetere Anzeige (Modus SENSOR, INT-01): sensorLesen().
//   SheetsTask – sendet alle SENDE_INTERVALL_MS den aktuellen Wert mit Clemens' Sende-Funktion
//                (SheetsClient.h, CLOUD-01) ins Tabellenblatt "dht22": Zeitstempel | dht22 | °C | %.
//                Sheets::senden() blockiert 2–6 s – aber nur diesen Task.
//
// Intervall: 10 min (144 Zeilen pro Tag). Zimmertemperatur/-feuchte aendern sich langsam,
// und Google begrenzt Apps-Script-Aufrufe pro Tag (docs/SHEETS.md: 5–15 min empfohlen).
// Der erste Wert wird gesendet, sobald WLAN und eine gueltige Messung da sind.
//
// Kopien (Arduino kompiliert nur den Sketch-Ordner; Gleichheit per cmp, docs/TESTS.md):
//   WlanReconnect.h  <- Software/WLAN_Reconnect/
//   SheetsClient.h   <- Software/Sheets_Test/
//   DhtMesswert.h    <- Software/DHT22_Test/
//
// Vorbereitung: secrets.example.h nach secrets.h kopieren, WLAN-Daten und SHEETS_URL eintragen
// (Einrichtung des Sheets: docs/SHEETS.md). Bibliotheken: "DHT sensor library", "Adafruit Unified Sensor".
// Board-Einstellung: CPU Frequency = 160 MHz (docs/HARDWARE.md).

#include <WiFi.h>
#include <DHT.h>
#include "secrets.h"
#include "WlanReconnect.h"
#include "SheetsClient.h"
#include "DhtMesswert.h"

const uint8_t DHT_PIN = 13;  // TODO: erst nach SENSOR-01 (Software/DHT22_Test/) bestaetigt
const uint32_t MESS_INTERVALL_MS = 5000;                // DHT22: mindestens 2 s
const uint32_t SENDE_INTERVALL_MS = 10UL * 60 * 1000;   // 10 min
const uint32_t MAX_WERT_ALTER_MS = 60UL * 1000;         // aelter -> nicht senden (Sensor ausgefallen)
const uint32_t WIEDERHOLEN_NACH_MS = 5000;              // ein zweiter Versuch bei Verbindungsfehler

// ---------- Gemeinsame Daten ----------
struct SensorDaten {
  bool gueltig = false;         // mind. eine gueltige Messung
  float temperatur = 0.0f;      // °C, letzter gueltiger Wert
  float feuchte = 0.0f;         // %, letzter gueltiger Wert
  uint32_t zeitpunktMs = 0;     // millis() der letzten gueltigen Messung
  uint32_t messungen = 0;
  uint32_t fehler = 0;
  const char *letzterFehler = "keiner";
};

static SensorDaten sensor;
static SemaphoreHandle_t sensorMutex;

// Schnittstelle fuer andere Tasks: liefert eine Kopie, Mutex nur kurz gehalten.
void sensorLesen(SensorDaten &kopie) {
  xSemaphoreTake(sensorMutex, portMAX_DELAY);
  kopie = sensor;
  xSemaphoreGive(sensorMutex);
}

// ---------- WlanTask (wie WeatherTask/TimeTask) ----------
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

// ---------- SensorTask ----------
void sensorTask(void *) {
  DHT dht(DHT_PIN, DHT22);
  dht.begin();
  vTaskDelay(pdMS_TO_TICKS(2000));  // DHT22 nach dem Einschalten

  TickType_t letzterStart = xTaskGetTickCount();
  for (;;) {
    const float h = dht.readHumidity();
    const float t = dht.readTemperature();
    const DhtMesswert::Ergebnis e = DhtMesswert::pruefe(t, h);

    xSemaphoreTake(sensorMutex, portMAX_DELAY);
    sensor.messungen++;
    if (e == DhtMesswert::Ergebnis::OK) {
      sensor.gueltig = true;
      sensor.temperatur = t;
      sensor.feuchte = h;
      sensor.zeitpunktMs = millis();
    } else {
      sensor.fehler++;  // letzter gueltiger Wert bleibt erhalten
      sensor.letzterFehler = DhtMesswert::text(e);
    }
    xSemaphoreGive(sensorMutex);

    if (e == DhtMesswert::Ergebnis::OK) {
      Serial.printf("[SENSOR] %.1f °C, %.1f %%\n", t, h);
    } else {
      Serial.printf("[SENSOR] FEHLER: %s\n", DhtMesswert::text(e));
    }
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(MESS_INTERVALL_MS));
  }
}

// ---------- SheetsTask ----------
// Ein Sendeversuch (mit einer Wiederholung bei Verbindungsfehlern, docs/SHEETS.md).
bool messwertSenden() {
  SensorDaten d;
  sensorLesen(d);
  if (!d.gueltig) {
    Serial.printf("[SHEETS] nichts gesendet: noch keine gueltige Messung (%s)\n", d.letzterFehler);
    return false;
  }
  const uint32_t alter = millis() - d.zeitpunktMs;
  if (alter > MAX_WERT_ALTER_MS) {
    Serial.printf("[SHEETS] nichts gesendet: Messwert %lu s alt (%s)\n", (unsigned long)(alter / 1000),
                  d.letzterFehler);
    return false;
  }

  float werte[] = {d.temperatur, d.feuchte};
  int http = 0;
  Sheets::Ergebnis e = Sheets::KEIN_WLAN;
  for (int versuch = 1; versuch <= 2; versuch++) {
    const uint32_t start = millis();
    e = Sheets::senden(SHEETS_URL, "dht22", werte, 2, http);
    Serial.printf("[SHEETS] %.1f °C, %.1f %% -> %s (HTTP %d, %lu ms, Versuch %d)\n", werte[0], werte[1],
                  Sheets::text(e), http, (unsigned long)(millis() - start), versuch);
    if (e != Sheets::VERBINDUNG && e != Sheets::KEIN_WLAN) break;
    if (versuch == 1) vTaskDelay(pdMS_TO_TICKS(WIEDERHOLEN_NACH_MS));
  }
  return e == Sheets::OK;
}

void sheetsTask(void *) {
  // Erste Sendung, sobald WLAN und Messwert da sind – nicht erst nach 10 min.
  for (;;) {
    SensorDaten d;
    sensorLesen(d);
    if (WiFi.status() == WL_CONNECTED && d.gueltig) break;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }

  TickType_t letzterStart = xTaskGetTickCount();
  uint32_t ok = 0, nichtOk = 0;
  for (;;) {
    if (messwertSenden()) {
      ok++;
    } else {
      nichtOk++;
    }
    Serial.printf("[SHEETS] gesendet %lu, nicht gesendet %lu; naechste Sendung in %lu min\n",
                  (unsigned long)ok, (unsigned long)nichtOk, (unsigned long)(SENDE_INTERVALL_MS / 60000));
    vTaskDelayUntil(&letzterStart, pdMS_TO_TICKS(SENDE_INTERVALL_MS));
  }
}

void setup() {
  Serial.begin(9600);
  delay(1000);
  Serial.println();
  Serial.println("CLOUD-02 DHT22 -> Google Sheets gestartet");

  sensorMutex = xSemaphoreCreateMutex();

  // SheetsTask braucht fuer HTTPS (TLS) mehr Stack. Sensor hoeher priorisiert, damit das
  // kurze DHT22-Timing nicht von einem laufenden Sendevorgang verzoegert wird.
  xTaskCreate(wlanTask, "WlanTask", 4096, NULL, 1, NULL);
  xTaskCreate(sensorTask, "SensorTask", 4096, NULL, 2, NULL);
  xTaskCreate(sheetsTask, "SheetsTask", 8192, NULL, 1, NULL);
}

void loop() {
  vTaskDelete(NULL);  // Arbeit machen die Tasks
}
