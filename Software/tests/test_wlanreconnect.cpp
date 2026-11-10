// Host-Test für WlanReconnect.h (NET-02, ohne Hardware):
//   g++ -std=c++11 -Wall -Wextra -I../WLAN_Reconnect test_wlanreconnect.cpp -o test_wlanreconnect && ./test_wlanreconnect
#include <stdio.h>
#include "WlanReconnect.h"

static int fehler = 0;
static int anzahl = 0;

static void pruefe(const char *name, bool ok) {
  anzahl++;
  if (!ok) {
    printf("FEHLER: %s\n", name);
    fehler++;
  }
}

typedef WlanReconnect W;

int main() {
  // 1) Start ohne Verbindung: sofort ein Versuch
  {
    W w;
    pruefe("Start -> VERBINDEN", w.aktualisiere(false, 0) == W::VERBINDEN);
    pruefe("Start -> Zustand VERBINDET", w.zustand() == W::VERBINDET);
    pruefe("waehrend Versuch keine Aktion", w.aktualisiere(false, 5000) == W::KEINE);
    pruefe("Verbindung klappt", w.aktualisiere(true, 6000) == W::KEINE && w.zustand() == W::VERBUNDEN);
    pruefe("verbunden bleibt ruhig", w.aktualisiere(true, 100000) == W::KEINE);
    pruefe("1 Versuch", w.versuche() == 1);
  }

  // 2) Verbindungsverlust -> sofort neuer Versuch
  {
    W w;
    w.aktualisiere(true, 0);
    pruefe("Verlust -> VERBINDEN", w.aktualisiere(false, 1000) == W::VERBINDEN);
    pruefe("wieder verbunden", w.aktualisiere(true, 3000) == W::KEINE && w.zustand() == W::VERBUNDEN);
  }

  // 3) Netz dauerhaft weg: Timeout, Abbruch, wachsende Wartezeit bis Maximum
  {
    W w;
    uint32_t t = 0;
    w.aktualisiere(false, t);                                   // Versuch 1
    pruefe("vor Timeout keine Aktion", w.aktualisiere(false, t + W::VERSUCH_TIMEOUT_MS - 1) == W::KEINE);
    t += W::VERSUCH_TIMEOUT_MS;
    pruefe("Timeout -> ABBRECHEN", w.aktualisiere(false, t) == W::ABBRECHEN);
    pruefe("Zustand WARTET", w.zustand() == W::WARTET);

    uint32_t erwartet[] = {2000, 4000, 8000, 16000, 30000, 30000};
    bool alleOk = true;
    for (int i = 0; i < 6; i++) {
      if (w.aktualisiere(false, t + erwartet[i] - 1) != W::KEINE) alleOk = false;  // zu früh
      t += erwartet[i];
      if (w.aktualisiere(false, t) != W::VERBINDEN) alleOk = false;              // pünktlich
      t += W::VERSUCH_TIMEOUT_MS;
      if (w.aktualisiere(false, t) != W::ABBRECHEN) alleOk = false;
    }
    pruefe("Wartezeiten 2/4/8/16/30/30 s", alleOk);
    pruefe("7 Versuche", w.versuche() == 7);

    // Erfolg setzt Wartezeit zurück
    w.aktualisiere(true, t + 1);
    pruefe("Erfolg setzt Wartezeit zurueck", w.naechsteWartezeit() == W::ERSTE_WARTEZEIT_MS);
  }

  // 4) Verbindung kommt während der Wartezeit von selbst zurück
  {
    W w;
    w.aktualisiere(false, 0);
    w.aktualisiere(false, W::VERSUCH_TIMEOUT_MS);  // ABBRECHEN
    pruefe("in Wartezeit verbunden", w.aktualisiere(true, W::VERSUCH_TIMEOUT_MS + 500) == W::KEINE &&
                                         w.zustand() == W::VERBUNDEN);
  }

  // 5) millis()-Überlauf (nach ca. 49 Tagen)
  {
    W w;
    uint32_t kurzVorUeberlauf = 0xFFFFFFFFu - 3000;
    w.aktualisiere(false, kurzVorUeberlauf);
    pruefe("Ueberlauf: vor Timeout keine Aktion", w.aktualisiere(false, kurzVorUeberlauf + 5000) == W::KEINE);
    pruefe("Ueberlauf: Timeout korrekt", w.aktualisiere(false, kurzVorUeberlauf + W::VERSUCH_TIMEOUT_MS) == W::ABBRECHEN);
  }

  if (fehler == 0) {
    printf("Alle %d Tests bestanden\n", anzahl);
    return 0;
  }
  printf("%d von %d Tests fehlgeschlagen\n", fehler, anzahl);
  return 1;
}
