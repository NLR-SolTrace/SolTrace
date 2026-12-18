---
title: "Export"
---

Der Export schreibt ausgewählte Ergebnisdaten zur externen Analyse in eine Datei. Wählen Sie das Ergebnis und das Ausgabeformat passend zum geplanten Arbeitsablauf außerhalb von SolTrace.

Der Netzexport für Flusskarten schreibt eine von SolTrace erweiterte OBJ-Datei mit üblichen Eckpunkten, Texturkoordinaten, Normalen und Flächen. Auf jede Fläche folgen `fa` für den Flächeninhalt und `fv` für die Anzahl der Strahlen in der zugehörigen Zelle. Strikte OBJ-Programme können bei diesen zusätzlichen Datensätzen eine Warnung ausgeben.

Große Berechnungen können große Exportdateien erzeugen. Verwenden Sie weniger Strahlen oder filtern Sie das Ergebnis, wenn Sie nur einen Ausschnitt benötigen.
