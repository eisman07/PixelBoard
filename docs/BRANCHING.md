# Branching-Strategie für paralleles Arbeiten

> **Status:** Vorschlag aus der Teamdiskussion vom 2026-11-16, diktiert am 2026-11-17 (Wispr-Flow-Aufnahme). Ob sich die Strategie bewährt, ist noch offen.

## Problem: alle arbeiten direkt am selben Code

Arbeiten mehrere Personen gleichzeitig am gleichen Programmcode, wird bei **jedem Push gemergt**.

- Der noch nicht funktionierende Code mehrerer Teammitglieder wird zusammengemergt.
- Beim nächsten Pull bekommt man einen Stand, der **in mehrfacher Hinsicht nicht funktioniert**.

## Lösung: Branches

Branches **entkoppeln Push und Merge**:

- Jeder Branch kann unabhängig von den anderen gepusht werden.
- Ein Branch wird erst gemergt, **wenn sein Code funktioniert**.

## Environments: drei Schritte pro Feature

| Schritt | Inhalt | Wo wird gearbeitet? | Beispiel im Repo |
|---|---|---|---|
| 1 | Standalone **ohne** FreeRTOS | eigenes Environment (eigener Branch) | `Software/WLAN_Test/`, `Software/Weather_Test/` |
| 2 | Standalone **mit** FreeRTOS | eigenes Environment (eigener Branch) | `Software/WLAN_Reconnect/`, `Software/WeatherTask/` |
| 3 | Einbau ins Gesamtprogramm | Environment des Gesamtprogramms | Tickets INT-01 bis INT-03 (`KANBAN.md`) |

Die Schritte 1 und 2 laufen getrennt vom Gesamtprogramm. Erst Schritt 3 verändert das gemeinsame Programm.

## Merge-Konflikte vermeiden

- Es arbeitet möglichst **immer nur eine Person am dritten Schritt** (Einbau ins Gesamtprogramm).
- Alle anderen arbeiten in ihren eigenen Environments (Schritte 1 und 2).
- Muss doch gleichzeitig im Gesamtprogramm-Environment gearbeitet werden, verwenden wir dafür **zusätzliche Branches**.

---

*Hinweise zur Aufbereitung:* Das Diktat wurde sprachlich bereinigt (z. B. „Merchants“ → Mergen, „re-authorize“ → FreeRTOS, am 2026-11-17 bestätigt). Die Beispielordner in der Tabelle sind nachträglich aus der Ordnerstruktur unter `Software/` ergänzt.
