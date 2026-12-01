# SPL – PixelBoard (Teamprojekt)

**Pflicht:** Zu Beginn `STATUS.md` lesen. `STATUS.md` nach jeder größeren abgeschlossenen Aufgabe und am Sitzungsende aktualisieren (Regeln: `../CLAUDE.md`).

Projektregeln und Struktur stehen in `AGENTS.md` (gemeinsam mit anderen Agenten genutzt, hier nicht duplizieren):

@AGENTS.md

## Ergänzungen

- Git-Repository `eisman07/PixelBoard` (Branch `main`). Commit/Push nur auf ausdrücklichen Auftrag.
- Quelle der Wahrheit: Aufgaben → `KANBAN.md`, Hardware → `docs/HARDWARE.md`, Tests → `docs/TESTS.md`. `STATUS.md` fasst nur den eigenen Stand zusammen und verweist dorthin.
- Clemens ist laut `KANBAN.md` Dev 2: Network / Time / Weather (+ CLOUD-01 Google Sheets).
- WLAN-Zugangsdaten und API-Schlüssel nie ins Repository (laut `KANBAN.md`, NET-01/WEATHER-01).
- ESP32 kompilieren/hochladen mit CPU 160 MHz: `"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile --fqbn esp32:esp32:esp32:CPUFreq=160 --upload -p /dev/cu.usbserial-0001 <Sketch-Ordner>` (240 MHz ist auf dem Board fehlerhaft, `docs/HARDWARE.md`).
- Host-Test WLAN-Reconnect: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../WLAN_Reconnect test_wlanreconnect.cpp -o test_wlanreconnect && ./test_wlanreconnect`
- Host-Test Wetter-Parser: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../Weather_Test test_wetterparser.cpp -o test_wetterparser && ./test_wetterparser`
- Host-Test LED-Mapping: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../LedMatrix test_ledmatrix.cpp -o test_ledmatrix && ./test_ledmatrix`
- Host-Test DisplayBild (LED-07): `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../LedMatrix test_displaybild.cpp -o test_displaybild && ./test_displaybild`
- Host-Test LED-Laufschrift: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../LedMatrix test_ledscroller.cpp -o test_ledscroller && ./test_ledscroller`
- Host-Test LED-Schrift: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../LedMatrix test_ledtext.cpp -o test_ledtext && ./test_ledtext`
- Host-Test Snake: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../Snake -I../Joystick test_snake.cpp -o test_snake && ./test_snake`
- Host-Test Joystick-Richtung: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../Joystick test_joystickrichtung.cpp -o test_joystickrichtung && ./test_joystickrichtung`
- Host-Test Joystick-Klasse: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -Istubs -I../Joystick test_joystick.cpp -o test_joystick && ./test_joystick`
- Host-Test DHT22-Plausibilität: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../DHT22_Test test_dhtmesswert.cpp -o test_dhtmesswert && ./test_dhtmesswert`
- Host-Test Moduswechsel: `cd Software/tests && g++ -std=c++11 -Wall -Wextra -I../Modus -I../Joystick test_moduswechsel.cpp -o test_moduswechsel && ./test_moduswechsel`
- Koray ist laut `KANBAN.md` Dev 3: Sensor / Joystick / Snake / Sheets (CLOUD-02).
