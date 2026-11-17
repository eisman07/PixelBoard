// Vorlage fuer die Zugangsdaten.
// Diese Datei nach "secrets.h" (gleicher Ordner) kopieren und die Werte eintragen.
// secrets.h ist in .gitignore eingetragen und darf nie committet werden.
#pragma once

#define WLAN_SSID     "DEIN_WLAN_NAME"
#define WLAN_PASSWORT "DEIN_WLAN_PASSWORT"

// Web-App-URL aus Apps Script (Bereitstellen -> Neue Bereitstellung -> Web-App), endet auf /exec.
// Geheim halten: Wer die URL kennt, kann ins Sheet schreiben.
#define SHEETS_URL    "https://script.google.com/macros/s/DEINE_BEREITSTELLUNGS_ID/exec"
