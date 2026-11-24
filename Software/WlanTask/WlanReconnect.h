// NET-02: Nicht blockierende Reconnect-Logik fuer das WLAN.
// Ohne Arduino-Abhaengigkeit: Der Aufrufer uebergibt den Verbindungsstatus und die Zeit
// (millis()) und fuehrt die zurueckgegebene Aktion aus. Dadurch auf dem Mac testbar
// (Software/tests/test_wlanreconnect.cpp).
//
// Ablauf: VERBUNDEN --Verbindung weg--> VERBINDET --Timeout--> WARTET --Wartezeit um--> VERBINDET ...
// Die Wartezeit verdoppelt sich nach jedem Fehlversuch (2 s, 4 s, 8 s, 16 s, max. 30 s),
// damit ein fehlendes Netz nicht dauernd belastet wird. aktualisiere() kehrt immer sofort zurueck.
#pragma once

#include <stdint.h>

class WlanReconnect {
 public:
  enum Zustand { GETRENNT, VERBINDET, VERBUNDEN, WARTET };
  enum Aktion { KEINE, VERBINDEN, ABBRECHEN };

  static const uint32_t VERSUCH_TIMEOUT_MS = 10000;  // so lange auf einen Verbindungsversuch warten
  static const uint32_t ERSTE_WARTEZEIT_MS = 2000;
  static const uint32_t MAX_WARTEZEIT_MS = 30000;

  // Einmal pro loop()-Durchlauf aufrufen. Unsigned-Subtraktion: funktioniert auch beim
  // Ueberlauf von millis() nach ca. 49 Tagen.
  Aktion aktualisiere(bool verbunden, uint32_t jetztMs) {
    if (verbunden) {
      if (zustand_ != VERBUNDEN) {
        zustand_ = VERBUNDEN;
        wartezeit_ = ERSTE_WARTEZEIT_MS;  // nach Erfolg wieder schnell reagieren
      }
      return KEINE;
    }

    switch (zustand_) {
      case GETRENNT:   // Programmstart
      case VERBUNDEN:  // Verbindung verloren
        return versuchStarten(jetztMs);

      case VERBINDET:
        if (jetztMs - startMs_ >= VERSUCH_TIMEOUT_MS) {
          zustand_ = WARTET;
          startMs_ = jetztMs;
          return ABBRECHEN;
        }
        return KEINE;

      case WARTET:
        if (jetztMs - startMs_ >= wartezeit_) {
          wartezeit_ = (wartezeit_ * 2 > MAX_WARTEZEIT_MS) ? MAX_WARTEZEIT_MS : wartezeit_ * 2;
          return versuchStarten(jetztMs);
        }
        return KEINE;
    }
    return KEINE;
  }

  Zustand zustand() const { return zustand_; }
  uint32_t versuche() const { return versuche_; }            // Verbindungsversuche seit Start
  uint32_t naechsteWartezeit() const { return wartezeit_; }  // fuer die naechste Pause

  static const char *text(Zustand z) {
    switch (z) {
      case GETRENNT:  return "GETRENNT";
      case VERBINDET: return "VERBINDET";
      case VERBUNDEN: return "VERBUNDEN";
      case WARTET:    return "WARTET";
    }
    return "?";
  }

 private:
  Aktion versuchStarten(uint32_t jetztMs) {
    zustand_ = VERBINDET;
    startMs_ = jetztMs;
    versuche_++;
    return VERBINDEN;
  }

  Zustand zustand_ = GETRENNT;
  uint32_t startMs_ = 0;
  uint32_t wartezeit_ = ERSTE_WARTEZEIT_MS;
  uint32_t versuche_ = 0;
};
