---
title: "Skripte"
---

Skripte können SolTrace-Abläufe automatisieren, Parameter bereitstellen und ihre Ergebnisse im Ausgabebereich anzeigen. Laden Sie ein integriertes Skript oder öffnen Sie eine lokale Skriptdatei. Bearbeiten Sie das Skript bei Bedarf und führen Sie es im ausgewählten Arbeitsordner aus.

Neue Skripte sollten mit einem JSON-Objekt in einem Blockkommentar beginnen. Das Manifest enthält Titel, Beschreibung und ein geordnetes Array `parameters`. Jeder Parameter deklariert `id`, `type` und `default`. Optional sind Anzeigename (`name`), Beschreibung (`description`), Grenzwerte, Schrittweite, Dezimalstellen, Textoptionen und Vektoreinheit. Unterstützte Typen sind `integer`, `real`, `string`, `vec3`/`vector3d` und `position`. JavaScript erhält `position` wie einen Vektor als Array mit drei Zahlen. Zusätzlich stehen ein nicht modaler Zahleneditor und ein Verschiebemanipulator in der 3D-Ansicht zur Verfügung. Vorhandene Skripte können weiterhin den älteren TITLE/DESC/PROPERTY-Header verwenden.

Öffnen Sie **Skript-API** im Skriptbereich oder im Editor. Suchen Sie nach Funktionsnamen, Parametern oder Beschreibungen oder wählen Sie ein API-Objekt aus. Wählen Sie eine Funktion, um ihre Signatur, Argumente, ihren Rückgabetyp und ihre Verwendung anzuzeigen.

**Bearbeiten** öffnet einen separaten Skripteditor mit JavaScript-Syntaxhervorhebung und einer durchsuchbaren API-Referenz neben dem Code. Mit **Übernehmen** prüfen Sie den Entwurf und stellen ihn zur Ausführung im Skriptbereich bereit.

Verwenden Sie **Skript-Header**, um Titel, Beschreibung und Parameter getrennt vom Skriptinhalt zu bearbeiten. **Entwurf aktualisieren** ersetzt den einleitenden Kommentar im Editor, sodass Sie ihn vor dem Übernehmen oder Speichern prüfen können.

## Externe API

Öffnen Sie in der Desktop-Anwendung **Externe API** im Skriptbereich und wählen Sie, ob Änderungen zulässig sind. Starten Sie die Verbindung und kopieren Sie die Verbindungsdaten für einen lokalen Client. Beim Stoppen der API werden bestehende Verbindungen geschlossen und das Sitzungstoken widerrufen.

Die Verbindungsdaten enthalten den Endpunkt (einen Unix-Domain-Socket unter macOS/Linux oder eine Named Pipe unter Windows), das Sitzungstoken, die Schreibberechtigung und die API-Version. Das Protokoll verwendet UTF-8-kodiertes JSON-RPC 2.0 mit Zeilenumbrüchen als Trennzeichen. Senden Sie pro Zeile ein Anfrageobjekt oder ein JSON-RPC-Batch-Array. Antworten verwenden dieselbe Zeilentrennung. Benachrichtigungen ohne ID erhalten keine Antwort.

Authentifizieren Sie jede neue Verbindung, bevor Sie API-Aufrufe ausführen.

```json
{"jsonrpc":"2.0","id":1,"method":"rpc.authenticate","params":{"token":"<session token>"}}
{"jsonrpc":"2.0","id":2,"method":"api.list","params":{}}
{"jsonrpc":"2.0","id":3,"method":"db.get_scene_summary","params":{}}
```

`api.list` gibt Methodennamen, Beschreibungen, Parameterschemata und Angaben zum Nur-Lese-Zugriff zurück. Benannte und positionsabhängige Parameter werden unterstützt. Die gemeinsamen Namensräume sind `db`, `scenes`, `sim` und `flux`. `script.last_run` liefert den zuletzt ausgeführten Code, die Konsolenausgabe und verfügbare Fehlerdetails. Entitätsreferenzen sind numerische IDs, die für die jeweilige Szene gelten. Mit `flux.list_elements` lassen sich IDs aus der ausgewählten Ergebnisszene abfragen. Fragen Sie bei länger laufenden Simulationen und Flusskartenberechnungen regelmäßig `sim.status` und `flux.get_stats` ab. Relative Dateipfade beziehen sich auf den Skript-Arbeitsordner.

Für MCP-kompatible Clients kann SolTrace mit `-DSOLTRACE_BUILD_MCP=ON` gebaut werden. Dazu ist Cargo erforderlich. Neben der GUI wird die native ausführbare Datei `soltrace-mcp` erzeugt. Die Desktop-Release-Pakete enthalten diese Datei, sodass ein Rust-Compiler nur für Builds aus dem Quellcode erforderlich ist. Mit **MCP-Konfiguration kopieren** erhalten Sie den Befehl, das Endpunktargument und die Umgebungsvariable für das Sitzungstoken Ihres Clients. Starten Sie den Client neu oder konfigurieren Sie ihn neu, wenn sich der SolTrace-Endpunkt ändert.
