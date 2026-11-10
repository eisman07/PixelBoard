// Host-Test für WetterParser.h (WEATHER-03, ohne Hardware):
//   g++ -std=c++11 -Wall -Wextra -I../Weather_Test test_wetterparser.cpp -o test_wetterparser && ./test_wetterparser
#include <stdio.h>
#include <math.h>
#include "WetterParser.h"

using WetterParser::Ergebnis;

static int fehler = 0;
static int anzahl = 0;

// Prüft Ergebnis-Code und bei OK auch den Wert.
static void pruefe(const char *name, const char *json, Ergebnis erwartet, float erwarteterWert = 0.0f) {
  anzahl++;
  float wert = -999.0f;
  Ergebnis ist = WetterParser::temperaturAuslesen(json, wert);
  if (ist != erwartet) {
    printf("FEHLER %s: erwartet \"%s\", ist \"%s\"\n", name, WetterParser::text(erwartet), WetterParser::text(ist));
    fehler++;
  } else if (ist == Ergebnis::OK && fabsf(wert - erwarteterWert) > 0.001f) {
    printf("FEHLER %s: Wert erwartet %.2f, ist %.2f\n", name, erwarteterWert, wert);
    fehler++;
  } else if (ist != Ergebnis::OK && wert != -999.0f) {
    printf("FEHLER %s: Wert bei Fehler verändert (%.2f)\n", name, wert);
    fehler++;
  }
}

int main() {
  // Echte Antwort vom 2026-11-10 (docs/WEATHER_API.md)
  pruefe("echte Antwort",
         "{\"latitude\":47.26144,\"longitude\":11.382597,\"generationtime_ms\":0.018,"
         "\"utc_offset_seconds\":3600,\"timezone\":\"Europe/Vienna\",\"timezone_abbreviation\":\"GMT+1\","
         "\"elevation\":590.0,\"current_units\":{\"time\":\"iso8601\",\"interval\":\"seconds\","
         "\"temperature_2m\":\"°C\"},\"current\":{\"time\":\"2026-11-10T13:30\",\"interval\":900,"
         "\"temperature_2m\":12.0}}",
         Ergebnis::OK, 12.0f);

  // Gültige Varianten
  pruefe("negativ", "{\"current\":{\"temperature_2m\":-7.4}}", Ergebnis::OK, -7.4f);
  pruefe("ganze Zahl", "{\"current\":{\"temperature_2m\":3}}", Ergebnis::OK, 3.0f);
  pruefe("Leerzeichen/Zeilen", "{ \"current\" : {\n  \"temperature_2m\" : 21.5 ,\n \"interval\": 900 } }",
         Ergebnis::OK, 21.5f);
  pruefe("Wert vor anderen Feldern", "{\"current\":{\"temperature_2m\":0.0,\"time\":\"x\"}}", Ergebnis::OK, 0.0f);
  pruefe("Grenze -60", "{\"current\":{\"temperature_2m\":-60}}", Ergebnis::OK, -60.0f);

  // Leere / fehlende Antworten
  pruefe("nullptr", nullptr, Ergebnis::LEER);
  pruefe("leer", "", Ergebnis::LEER);
  pruefe("kein JSON", "<html>502 Bad Gateway</html>", Ergebnis::KEIN_CURRENT);

  // API-Fehlermeldung (HTTP 400 von Open-Meteo)
  pruefe("API-Fehler", "{\"error\":true,\"reason\":\"Latitude must be in range of -90 to 90°.\"}",
         Ergebnis::API_FEHLER);

  // Struktur fehlt oder unvollständig
  pruefe("nur Einheit", "{\"current_units\":{\"temperature_2m\":\"°C\"}}", Ergebnis::KEIN_CURRENT);
  pruefe("current kein Objekt", "{\"current\":12.0}", Ergebnis::KEIN_CURRENT);
  pruefe("abgeschnitten", "{\"current\":{\"time\":\"2026-11-10T13:30\",\"temperature_2m\":12", Ergebnis::KEIN_CURRENT);
  pruefe("Temperatur fehlt", "{\"current\":{\"time\":\"2026-11-10T13:30\"}}", Ergebnis::KEINE_TEMPERATUR);
  pruefe("Temperatur nur außerhalb current",
         "{\"current\":{\"time\":\"x\"},\"hourly\":{\"temperature_2m\":5.0}}", Ergebnis::KEINE_TEMPERATUR);
  pruefe("Schlüsselname als Text", "{\"current\":{\"time\":\"temperature_2m\"}}", Ergebnis::KEINE_TEMPERATUR);
  pruefe("geschweifte Klammer im Text",
         "{\"current\":{\"time\":\"a}b\",\"temperature_2m\":4.5}}", Ergebnis::OK, 4.5f);

  // Wert ist keine (gültige) Zahl
  pruefe("null", "{\"current\":{\"temperature_2m\":null}}", Ergebnis::KEINE_ZAHL);
  pruefe("Text", "{\"current\":{\"temperature_2m\":\"warm\"}}", Ergebnis::KEINE_ZAHL);
  pruefe("Zahl mit Müll", "{\"current\":{\"temperature_2m\":12abc}}", Ergebnis::KEINE_ZAHL);
  pruefe("leerer Wert", "{\"current\":{\"temperature_2m\":}}", Ergebnis::KEINE_ZAHL);

  // Unplausible Werte
  pruefe("zu heiß", "{\"current\":{\"temperature_2m\":999}}", Ergebnis::UNPLAUSIBEL);
  pruefe("zu kalt", "{\"current\":{\"temperature_2m\":-273.15}}", Ergebnis::UNPLAUSIBEL);
  pruefe("unendlich", "{\"current\":{\"temperature_2m\":1e999}}", Ergebnis::UNPLAUSIBEL);

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
