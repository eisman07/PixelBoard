// WEATHER-03: Robustes Auslesen der Aussentemperatur aus der Open-Meteo-Antwort.
// Ohne Arduino-Abhaengigkeit, damit es auf dem Mac getestet werden kann
// (Software/tests/test_wetterparser.cpp). Format: docs/WEATHER_API.md
//
// Grundsatz: Jede fehlerhafte, unvollstaendige oder unerwartete Antwort fuehrt zu
// einem Fehlercode statt zu einem Absturz oder einem erfundenen Wert.
#pragma once

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

namespace WetterParser {

enum class Ergebnis {
  OK,
  LEER,              // keine Antwort / leerer Text
  API_FEHLER,        // Open-Meteo meldet {"error":true,"reason":...}
  KEIN_CURRENT,      // Objekt "current" fehlt oder ist nicht abgeschlossen
  KEINE_TEMPERATUR,  // "temperature_2m" fehlt im Objekt "current"
  KEINE_ZAHL,        // Wert ist keine Zahl (z. B. null oder Text)
  UNPLAUSIBEL        // Zahl ausserhalb des realistischen Bereichs
};

// Realistischer Bereich fuer Aussentemperaturen in Mitteleuropa mit Reserve.
const float MIN_TEMPERATUR = -60.0f;
const float MAX_TEMPERATUR = 60.0f;

inline const char *text(Ergebnis e) {
  switch (e) {
    case Ergebnis::OK:               return "OK";
    case Ergebnis::LEER:             return "Antwort leer";
    case Ergebnis::API_FEHLER:       return "API meldet Fehler";
    case Ergebnis::KEIN_CURRENT:     return "Objekt \"current\" fehlt";
    case Ergebnis::KEINE_TEMPERATUR: return "temperature_2m fehlt";
    case Ergebnis::KEINE_ZAHL:       return "Wert ist keine Zahl";
    case Ergebnis::UNPLAUSIBEL:      return "Wert unplausibel";
  }
  return "Unbekannt";
}

inline size_t leerzeichenUeberspringen(const std::string &s, size_t pos) {
  while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) {
    pos++;
  }
  return pos;
}

// Sucht "schluessel" : und liefert die Position direkt nach dem Doppelpunkt
// (Leerzeichen uebersprungen), nur im Bereich [von, bis). npos, wenn nicht gefunden.
inline size_t wertPosition(const std::string &s, const char *schluessel, size_t von, size_t bis) {
  std::string muster = std::string("\"") + schluessel + "\"";
  size_t pos = s.find(muster, von);
  while (pos != std::string::npos && pos < bis) {
    size_t p = leerzeichenUeberspringen(s, pos + muster.size());
    if (p < bis && s[p] == ':') {
      return leerzeichenUeberspringen(s, p + 1);
    }
    pos = s.find(muster, pos + 1);  // z. B. Schluessel als Wert-Text, weitersuchen
  }
  return std::string::npos;
}

// Findet zu '{' an Position start die passende '}' (Strings werden beachtet).
// npos, wenn die Antwort abgeschnitten ist.
inline size_t objektEnde(const std::string &s, size_t start) {
  int tiefe = 0;
  bool inString = false;
  for (size_t i = start; i < s.size(); i++) {
    char c = s[i];
    if (inString) {
      if (c == '\\') i++;          // escaptes Zeichen ueberspringen
      else if (c == '"') inString = false;
    } else if (c == '"') {
      inString = true;
    } else if (c == '{') {
      tiefe++;
    } else if (c == '}') {
      tiefe--;
      if (tiefe == 0) return i;
    }
  }
  return std::string::npos;
}

inline Ergebnis temperaturAuslesen(const char *json, float &temperatur) {
  if (json == nullptr || json[0] == '\0') return Ergebnis::LEER;
  std::string s(json);

  size_t fehler = wertPosition(s, "error", 0, s.size());
  if (fehler != std::string::npos && s.compare(fehler, 4, "true") == 0) {
    return Ergebnis::API_FEHLER;
  }

  size_t current = wertPosition(s, "current", 0, s.size());
  if (current == std::string::npos || current >= s.size() || s[current] != '{') {
    return Ergebnis::KEIN_CURRENT;
  }
  size_t ende = objektEnde(s, current);
  if (ende == std::string::npos) return Ergebnis::KEIN_CURRENT;

  size_t wert = wertPosition(s, "temperature_2m", current, ende);
  if (wert == std::string::npos) return Ergebnis::KEINE_TEMPERATUR;

  // strtof liest eine Zahl und sagt ueber "rest", wie weit es gekommen ist.
  const char *anfang = s.c_str() + wert;
  char *rest = nullptr;
  float zahl = std::strtof(anfang, &rest);
  if (rest == anfang) return Ergebnis::KEINE_ZAHL;  // z. B. null oder "abc"
  size_t nach = leerzeichenUeberspringen(s, wert + (rest - anfang));
  if (nach > ende || (s[nach] != ',' && s[nach] != '}')) return Ergebnis::KEINE_ZAHL;

  if (!std::isfinite(zahl) || zahl < MIN_TEMPERATUR || zahl > MAX_TEMPERATUR) {
    return Ergebnis::UNPLAUSIBEL;
  }
  temperatur = zahl;
  return Ergebnis::OK;
}

}  // namespace WetterParser
