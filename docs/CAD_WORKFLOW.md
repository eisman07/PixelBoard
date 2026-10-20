# CAD-Vorbereitung und Pull Requests

## Strategie

Creo speichert lokale Versionen wie `gitter.prt.9` und `gitter.prt.10`.
`scripts/prepare_cad.py` durchsucht das Repository rekursiv (ohne `.git`
und ohne Symlink-Verzeichnisse). Pro Verzeichnis und Basisname wird die
höchste **numerische** Versionsnummer auf den festen Namen kopiert,
beispielsweise `gitter.prt.10` nach `gitter.prt`. `.PRT` wird ebenfalls erkannt.
Es werden ausschließlich Namen mit rein numerischem Suffix verarbeitet.

Auch Creo-Baugruppen werden verarbeitet: `pixelboard.asm.5` wird zu
`pixelboard.asm`. Für `.asm`/`.ASM` gelten dieselbe Versionsauswahl, derselbe
Archivschutz, dasselbe gezielte Staging und dieselben PR-Prüfungen wie für
`.prt`. Alle folgenden Regeln zu festen CAD-Dateien gelten für beide Typen.
Nummerierte `.asm.N`-Originale werden ebenfalls von Git ignoriert.

Ausnahme für bereits eingecheckte Altbestände: Ist auch die feste `.prt`
bereits in `HEAD` enthalten, werden unveränderte, ebenfalls in `HEAD`
enthaltene nummerierte Quellen von der Auswahl ausgeschlossen. Sie sind
historische Dateien und dürfen einen freigegebenen Stand nach einem Pull
nicht zurücksetzen. Neue lokale Versionen und gegenüber `HEAD` bearbeitete
nummerierte Quellen bleiben zulässig; unter diesen gewinnt die höchste
Versionsnummer. Auch eine neue `.1` kann so nach dem Öffnen der festen Datei
weiterverarbeitet werden, obwohl eine unveränderte alte `.18` archiviert ist.
Ohne eingecheckte feste Zieldatei bleibt die ursprüngliche Versionsauswahl
erhalten. Alle Altdateien bleiben lokal und in Git bestehen.

Originaldateien bleiben erhalten. Die Zieldatei wird anhand ihres Inhalts
verglichen und nur bei Änderungen atomar ersetzt. Ohne nummerierte Quellen
bleiben vorhandene feste Dateien unverändert; es werden keine Dateien gelöscht.
Fehlende Verzeichnisse, Lesefehler, ungültige Ziele und Kopierfehler führen zum
Abbruch. Creo sollte vor der Vorbereitung fertig gespeichert haben.

Die festen `.prt`-Dateien sind künftig die im Pull Request zu prüfenden
CAD-Stände. Ihre Historie verwaltet Git. Nummerierte Dateien werden über
`.gitignore` für neue Git-Aufnahmen ignoriert.

**Bereits getrackte nummerierte Dateien bleiben weiterhin getrackt.**
Sie wurden nicht entfernt und werden vom Skript nicht verändert. Keine
Bereinigung mit `git rm` oder `git rm --cached` ohne gesonderte Freigabe.
Auch `git add -A` oder `git commit -a` können weiterhin geänderte getrackte
Altversionen aufnehmen; die PR-Prüfung weist solche Änderungen zurück.

Solange diese Altversionen getrackt sind, liefert auch ein frischer Clone sie
mit. Der obige Schutz verhindert die automatische Rückkehr zu unveränderten
Archiven. Eine neue oder bearbeitete lokale Quelle kann das Skript fachlich
jedoch nicht bewerten. Nach einem Pull deshalb sicherstellen, dass lokale
Creo-Änderungen weiterhin zum gewünschten Stand gehören. Das dauerhafte
Entfernen der Altversionen aus dem Git-Index bleibt eine separate, noch
nicht freigegebene Migration.

## Einmalige Einrichtung je Clone

Voraussetzungen: Git und Python **3.9 oder neuer**. Es werden keine
zusätzlichen Python-Pakete benötigt. Bei grafischen Git-Clients muss Python
auch in deren Prozessumgebung erreichbar sein.

Zuerst im Repository prüfen, ob bereits eigene Hooks konfiguriert sind:

```sh
git config --show-origin --get core.hooksPath
```

Ohne Ausgabe ist kein eigener Hook-Pfad gesetzt. Vorhandene eigene Hooks
müssen mit diesem Ablauf zusammengeführt werden; die folgende Einstellung
ersetzt den verwendeten Hook-Pfad.

### macOS (Terminal im SPL-Ordner)

```sh
python3 --version
chmod +x .githooks/pre-commit
git config --local core.hooksPath .githooks
```

### Windows (PowerShell im SPL-Ordner)

Git for Windows bringt die Shell für den Hook mit. Python 3 inklusive Launcher
installieren und anschließend prüfen:

```powershell
py -3 --version
git config --local core.hooksPath .githooks
```

Der Hook versucht einen funktionierenden Python-3-Interpreter in der
Reihenfolge `python3`, `py -3`, `python`. `.gitattributes` sichert LF-Zeilenenden
für die Hook-Datei. Der Hook muss im Repository ausführbar eingecheckt werden
(Git-Dateimodus `100755`).

Kontrolle auf beiden Systemen:

```sh
git config --local --get core.hooksPath
```

Erwartete Ausgabe: `.githooks`. Die Einstellung ist lokal und muss nach jedem
neuen Clone erneut gesetzt werden. Der Hook ist unter `.githooks/pre-commit`
versioniert, nicht unter dem lokalen `.git/hooks/`.

## Verwendung

Nur vorbereiten, ohne Staging:

```sh
python3 scripts/prepare_cad.py
```

Vorbereiten und ausschließlich abweichende CAD-Ziele stagen:

```sh
python3 scripts/prepare_cad.py --stage
git diff --cached --stat
```

Unter Windows `python3` gegebenenfalls durch `py -3` ersetzen.
`--stage` vergleicht auch mit dem Git-Index: Bereits vorbereitete Dateien
werden bei Bedarf ebenfalls gestagt, etwa nach einem fehlgeschlagenen Commit.
Die kompletten vorbereiteten CAD-Ziele werden gestagt. Andere bereits
gestagte Dateien bleiben im Index, andere ungestagte Dateien bleiben ungestagt.
Das Skript setzt den Index nicht zurück. Nach einem Fehler immer den Index
prüfen; bereits erzeugte Ziele bzw. zuvor gestagte Dateien bleiben erhalten.

Der Pre-Commit-Hook ruft das Skript automatisch mit `--stage` auf. Bei einem
Fehler bricht der Commit ab. Er läuft bei jedem Commit, auch wenn dieser
ursprünglich nur Software betrifft; vorhandene neuere CAD-Stände werden dabei
ebenfalls vorbereitet und aufgenommen. Es erfolgen keine automatischen Pushes.

Git kann einen mit leerem Index gestarteten Commit trotz nachträglichem Staging
im Hook ablehnen. Für einen reinen CAD-Commit deshalb zuerst den obigen
`--stage`-Befehl ausführen. Danach normal committen. Bei einem weiteren
Commit-Versuch kann der bereits vorbereitete Stand verwendet werden.

Änderungen auf einem Arbeitsbranch committen und auf diesen Branch pushen.
Anschließend einen Pull Request nach `main` öffnen. Vor dem Commit lässt sich
der CAD-Stand mit dem Skript aktualisieren und anschließend in Creo prüfen;
der Hook ersetzt keine fachliche Modellprüfung.

## GitHub-Prüfung

`.github/workflows/check-cad.yml` läuft auf Pull Requests mit ausschließlich
lesendem Repository-Zugriff. Sie führt die automatisierten Tests aus und ruft
`scripts/check_cad.py --base <Basis-Commit-SHA>` auf. Neue, umbenannte oder
inhaltlich geänderte nummerierte Creo-Dateien (`.prt.N` und `.asm.N`) im PR werden zurückgewiesen.
Unveränderte getrackte Altversionen sind erlaubt. Die Action löscht oder
committet nichts und pusht nicht.

GitHub hat keinen Zugriff auf lokale, ignorierte Creo-Versionen. Die Prüfung
kann daher weder den lokal neuesten Stand bestätigen noch die fachliche
Gültigkeit einer `.prt`-Datei kontrollieren. Alte getrackte Versionen werden
bewusst nicht zum Vergleich mit künftig weiterentwickelten `.prt`-Dateien
verwendet. Für eine verbindliche Merge-Sperre muss `CAD checks / cad` in den
Repository-Regeln als erforderliche Prüfung konfiguriert werden; dies wird
durch die Workflow-Datei allein nicht eingerichtet.

## Tests

```sh
python3 -m unittest discover -s scripts/tests -v
```

Die Tests verwenden ausschließlich temporäre Ordner und Git-Repositories.
Sie verändern keine Projekt-CAD-Dateien und benötigen keinen Netzwerkzugriff.

Referenzen: [Checkout und Berechtigungen](https://github.com/actions/checkout),
[GitHub-Workflow-Syntax](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax).
