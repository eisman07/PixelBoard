/**
 * @OnlyCurrentDoc
 * Beschraenkt die Berechtigung auf DIESES Sheet (statt Zugriff auf alle Tabellen im Konto).
 */
// CLOUD-01: Google Apps Script als Empfaenger fuer das PixelBoard.
// Einrichtung: docs/SHEETS.md. Dieses Skript wird im Google Sheet unter
// Erweiterungen -> Apps Script eingefuegt und als Web-App bereitgestellt.
//
// Erwartet per HTTP POST einen JSON-Text:
//   {"typ":"test","werte":[1, -45.0, 12]}
// und haengt im Tabellenblatt mit dem Namen <typ> eine Zeile an:
//   Zeitstempel | typ | wert1 | wert2 | ...
// Antwort: {"ok":true,"text":"gespeichert"} oder {"ok":false,"text":"<Grund>"}

var MAX_WERTE = 10;

function doPost(e) {
  try {
    if (!e || !e.postData || !e.postData.contents) {
      return antwort(false, 'keine Daten');
    }
    var daten = JSON.parse(e.postData.contents);

    // Nur einfache Namen erlauben (wird als Tabellenblatt-Name verwendet).
    var typ = String(daten.typ || '');
    if (!/^[a-z0-9_]{1,20}$/.test(typ)) {
      return antwort(false, 'typ ungueltig');
    }

    var werte = Array.isArray(daten.werte) ? daten.werte.slice(0, MAX_WERTE) : [];
    for (var i = 0; i < werte.length; i++) {
      if (typeof werte[i] !== 'number' || !isFinite(werte[i])) {
        return antwort(false, 'wert ' + (i + 1) + ' ist keine Zahl');
      }
    }

    var tabelle = SpreadsheetApp.getActiveSpreadsheet();
    var blatt = tabelle.getSheetByName(typ) || tabelle.insertSheet(typ);

    // Sperre: falls zwei Geraete gleichzeitig senden, kommen sich die Zeilen nicht in die Quere.
    var sperre = LockService.getScriptLock();
    sperre.waitLock(10000);
    try {
      blatt.appendRow([new Date(), typ].concat(werte));
    } finally {
      sperre.releaseLock();
    }
    return antwort(true, 'gespeichert');
  } catch (fehler) {
    return antwort(false, String(fehler));
  }
}

// Zum Pruefen im Browser: Web-App-URL aufrufen -> {"ok":true,"text":"PixelBoard-Empfaenger bereit"}
function doGet() {
  return antwort(true, 'PixelBoard-Empfaenger bereit');
}

function antwort(ok, text) {
  return ContentService
      .createTextOutput(JSON.stringify({ ok: ok, text: text }))
      .setMimeType(ContentService.MimeType.JSON);
}
