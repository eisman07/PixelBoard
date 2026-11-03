# Prüfung der Kollegenbranches

Stand: 2026-10-20. Momentaufnahme nach `git fetch origin --prune`.

## Geprüfte Stände

| Branch | Commit | Abweichung zu main |
| --- | --- | --- |
| `main` | `442518f` | CAD-Automatisierung aus PR #1 bereits enthalten |
| `noah` | `0306626` | 1 eigener Commit, 28 neue CAD-Dateien; 5 main-Commits fehlen |
| `koray` | `fbed383` | 1 eigener Commit, 5 neue CAD-Dateien; 5 main-Commits fehlen |
| `clemens` | `83ada20` | Keine eigenen neuen Commits; 5 main-Commits fehlen |

Bei der GitHub-Abfrage waren keine offenen Pull Requests vorhanden.
Die Kollegenbranches enthalten keine neuen Software- oder Dokumentationsänderungen.

## Befunde

1. Die neuen CAD-Dateien liegen im Repository-Hauptverzeichnis statt unter
   `Hardware/Pixelboard/` und tragen noch Creo-Versionsnummern. Die bereits
   eingeführte Strategie verlangt feste `.prt`-Namen, siehe `CAD_WORKFLOW.md`.
2. Beide Kollegenbranches fügen `eckteil.prt.6` mit unterschiedlichem Inhalt
   hinzu. Ein kombinierter Merge erzeugt einen binären Add/Add-Konflikt.
   Welcher Entwurf fachlich verwendet werden soll, ist `UNKNOWN`.
3. Auch die neuesten Dateien `noah:eckteil.prt.15`,
   `koray:eckteil.prt.6` und `main:Hardware/Pixelboard/eckteil.prt` sind
   unterschiedlich. Ebenso unterscheiden sich Noahs `gitter.prt.5` und die
   vorhandene feste `gitter.prt` auf main. Eine höhere Creo-Versionsnummer
   allein belegt keinen fachlich neueren Stand über unterschiedliche
   Rechner, Verzeichnisse und Entwürfe hinweg.
4. Auf Korays Branch sind `gitter_T1.prt.6` und `gitter_T2.prt - Kopie.6`
   byteidentisch (Git-Blob `1ebcfa84146c566d416cd51dd973d45307fa9b23`).
   Der Kopiename entspricht nicht `*.prt.N`; Vorbereitung und PR-Prüfung
   erkennen ihn nicht als nummeriertes Creo-Bauteil. `UNKNOWN`: Ist T2 eine
   bewusst identische Kopie oder fehlt ein eigener Entwurf?
5. Beide Kollegenbranches enthalten die neue Hook-/Skript-/Workflow-Struktur
   noch nicht. Der aktuelle Workflow checkt ausdrücklich den PR-Head aus;
   ohne Aktualisierung würden dort bereits die fehlenden Tests/Skripte
   Probleme verursachen. Ein direkter PR der unveränderten Branches ist
   daher nicht bereit zur Übernahme.

## Höchste gefundene Version je Kollegenbranch

| Quelle | Bauteil | Höchste Version |
| --- | --- | --- |
| Noah | `baumann_eckteil.prt` | 3 |
| Noah | `displayplatte.prt` | 1 |
| Noah | `eckteil.prt` | 15 |
| Noah | `gitter.prt` | 5 |
| Noah | `seitenplatte-1.prt` | 1 |
| Noah | `seitenplatte-2.prt` | 1 |
| Noah | `waermeleitplatte.prt` | 2 |
| Koray | `eckteil.prt` | 6 |
| Koray | `gitter_T1.prt` | 6 |
| Koray | `stirnplatte_01.prt` | 2 |
| Koray | `stirnplatte_02.prt` | 2 |

`gitter_T2.prt - Kopie.6` ist gesondert zu klären; keine automatische Umbenennung
oder Verwerfung vorgenommen.

## Verbindliche Auswahl und vorbereitete Integration

**Bestätigte Nutzerentscheidung (2026-10-20):** Je Bauteil einen gemeinsamen
Stand auswählen; alternative Entwürfe nicht als dauerhafte Parallelstände
integrieren. Konkrete Nutzerentscheidung: **Eckteil von Noah, Gitter bisheriger
Stand, T1/T2 zusätzlich.** T1/T2 werden trotz identischem Dateiinhalt unter
getrennten festen Namen übernommen. Die übrigen eigenständigen Bauteile
werden mit ihrer jeweils höchsten Branch-Version ergänzt.

Ein gemeinsamer Integrationsbranch `codex/cad-integration` basiert auf
`main:442518f`. Er übernimmt ausschließlich die ausgewählten festen Dateien,
statt die konfligierenden Originalbranches vollständig zu mergen. Ein PR
fasst die zusammengehörige Auswahl zusammen. Alle Ziele liegen unter
`Hardware/Pixelboard/`:

| Fester Zielname | Quelle |
| --- | --- |
| `eckteil.prt` | `noah:0306626`, `eckteil.prt.15` |
| `gitter.prt` | unverändert aus `main:442518f` |
| `baumann_eckteil.prt` | `noah:0306626`, `baumann_eckteil.prt.3` |
| `displayplatte.prt` | `noah:0306626`, `displayplatte.prt.1` |
| `seitenplatte-1.prt` | `noah:0306626`, `seitenplatte-1.prt.1` |
| `seitenplatte-2.prt` | `noah:0306626`, `seitenplatte-2.prt.1` |
| `waermeleitplatte.prt` | `noah:0306626`, `waermeleitplatte.prt.2` |
| `gitter_T1.prt` | `koray:fbed383`, `gitter_T1.prt.6` |
| `gitter_T2.prt` | `koray:fbed383`, `gitter_T2.prt - Kopie.6` |
| `stirnplatte_01.prt` | `koray:fbed383`, `stirnplatte_01.prt.2` |
| `stirnplatte_02.prt` | `koray:fbed383`, `stirnplatte_02.prt.2` |

### Schutz der ausgewählten CAD-Stände

Die bisherigen getrackten `eckteil.prt.*` auf main stammen aus einem anderen
Stand. Der bisherige Hook hätte das ausdrücklich ausgewählte Eckteil beim
nächsten Commit durch die alte `.12` ersetzt. Deshalb behandelt die
Vorbereitung nun unveränderte getrackte Quellen als Archiv, sobald auch die
feste Zieldatei eingecheckt ist. Neue/bearbeitete lokale Quellen bleiben
weiterhin zulässig; alle Archivdateien bleiben erhalten. Details und Folgen
für die Versionsauswahl: `CAD_WORKFLOW.md`, Anforderung CAD-007.

Lokale, ignorierte Quellen für `rahmen-kurz`, `rahmen-lang` und `rueckplatte`
gehören nicht zu den geprüften Kollegenbranches. Die Vorbereitung hat ihre
festen Kopien lokal erzeugt; sie bleiben außerhalb dieses Integrations-PRs.
Damit der automatische Hook diese zusätzlichen lokalen Teile nicht ungefragt
in den Import aufnimmt, wird der Importcommit einmalig mit deaktiviertem
Hook und einer expliziten Dateiliste erstellt. Die Vorbereitung wurde zuvor
ausgeführt und die ausgewählten Dateien danach byteweise überprüft. Der
lokale Hook bleibt für nachfolgende reguläre Commits aktiviert.

### Status der gemeinsamen Integration

PR #2 wurde nach main gemergt (`fed7254`). Der lokale main wurde danach per
Fast-forward abgeglichen. Die fachliche Prüfung in Creo wurde durch Codex
nicht durchgeführt.

### Ursprünglicher Ablauf vor dem Merge

1. Den Integrations-PR auf GitHub prüfen, insbesondere grüne CAD-Prüfungen.
2. Betroffene Modelle in Creo öffnen und die fachliche Eignung prüfen.
3. Nach Freigabe den Integrations-PR nach main mergen; kein direkter Push
   nach main. Die alten Kollegenbranches enthalten weiter die originalen
   nummerierten Quellen und sollen nicht zusätzlich unverändert gemergt werden.
4. Kollegen aktualisieren ihre Arbeitsbranches auf main und richten den
   lokalen Hook gemäß `CAD_WORKFLOW.md` ein. Erforderliche PR-Prüfungen und
   Reviews können zusätzlich über Repository-Regeln abgesichert werden;
   deren aktuelle Einstellung wurde nicht geprüft.

## Ergänzung: lokale Rahmen und Rückplatte

Bestätigter Nutzerauftrag vom 2026-10-20: Die zuvor aus PR #2 ausgenommenen
lokalen Rahmen- und Rückplatten-Dateien ebenfalls nach main übernehmen.
Die festen Ziele liegen unter `Hardware/Pixelboard/`:

| Fester Zielname | Lokale Originalquelle |
| --- | --- |
| `rahmen-kurz.prt` | `rahmen-kurz.prt.1` |
| `rahmen-lang.prt` | `rahmen-lang.prt.2` (höher als vorhandene `.1`) |
| `rueckplatte.prt` | `rueckplatte.prt.1` |

Die Aufnahme erfolgt über `codex/cad-rahmen-rueckplatte` und einen eigenen
Pull Request auf Basis von `main:fed7254`. Nummerierte Originale bleiben
lokal und ignoriert. Keine vorhandenen CAD-Dateien werden gelöscht oder
ersetzt; bestehende feste Bauteile aus PR #2 bleiben unverändert.

**Ausgeführt und bestanden:** Vorbereitungsskript und byteweiser Vergleich
aller drei festen Dateien mit den oben genannten neuesten Originalquellen.
SHA-256 und Änderungszeiten aller 34 nummerierten CAD-Originale unverändert;
keine Änderung bestehender getrackter Dateien durch die Vorbereitung.
**Nicht ausgeführt:** Fachliche Prüfung der Geometrie in Creo.

## Ergänzung: lokale Baugruppe

Auf Nutzerauftrag wird der neue lokale Stand vom 2026-10-20 nach GitHub
übertragen. Die höchste vorhandene Baugruppenversion ist
`Hardware/Pixelboard/pixelboard.asm.5`; feste Zieldatei ist `pixelboard.asm`
im selben Verzeichnis. Die Quellen `.asm.1` bis `.asm.5` bleiben lokal
erhalten und werden künftig ignoriert. Der CAD-Ablauf und die PR-Prüfung
wurden dafür auf `.asm.N` erweitert. Dateivergleich und Testnachweise stehen
in `TESTS.md`; eine fachliche Baugruppenprüfung in Creo wurde nicht ausgeführt.

## Ergänzung: Baugruppe aus PR #6 (2026-11-03)

Noahs PR #6 (`2b74a1c`) legt eine neue `pixelboard.asm` im Repo-Root ab
(`981313c`) und löscht im zweiten Commit u. a. `eckteil.prt`,
`displayplatte.prt`, `baumann_eckteil.prt`, die CAD-Prüfung, den Hook und
`CLAUDE.md`. Commit `0351b67` aktualisiert die Baugruppe im Root und in
`Hardware/Pixelboard/` (zwei abweichende Dateien). Auf Nutzerauftrag gilt:
alles liegt in `Hardware/Pixelboard/`; übernommen wird nur deren
`pixelboard.asm`. Root-Kopie und Löschungen werden nicht übernommen. Nachweise in `TESTS.md`.

## Ausgeführte Prüfungen der ursprünglichen Branches

- **Bestanden:** Alle 19 vorhandenen CAD-Tests auf dem lokalen main-Stand.
- **Bestanden:** Dateilisten, Merge-Basen, Versionsgruppen und Git-Blob-IDs
  aus den abgerufenen Branches verglichen.
- **Ausgeführt:** Merge-Simulationen in temporären lokalen Klonen mit
  `git merge-tree --write-tree`. main + Noah und main + Koray jeweils ohne
  Git-Konflikt; kombinierter Stand mit Konflikt bei `eckteil.prt.6`.
- **Ausgeführt, erwartungsgemäß abgelehnt:** Aktuelle CAD-PR-Prüfung gegen
  beide Kollegenstände in temporären Klonen. Noah: 28 nummerierte Dateien
  beanstandet; Koray: 4 erkannt und beanstandet, 1 Kopiename nicht erkannt.
- **Nicht ausgeführt:** Öffnen/Funktionsprüfung der CAD-Modelle in Creo,
  Ausführung eines Kollegen-PRs auf GitHub oder Prüfung von Branch-Regeln.
- Bei dieser ursprünglichen Prüfung wurden keine Projektbranches oder
  CAD-Dateien geändert und keine Commits, Pushes oder Merges im Projekt
  ausgeführt. Die danach ausgewählte Integration ist oben gesondert dokumentiert.
