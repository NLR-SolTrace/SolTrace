---
title: "Skripte"
---

Skripte können SolTrace-Abläufe automatisieren, Parameter bereitstellen und ihre Ergebnisse im Ausgabebereich anzeigen. Laden Sie ein integriertes Skript oder öffnen Sie eine lokale Skriptdatei. Bearbeiten Sie das Skript bei Bedarf und führen Sie es im ausgewählten Arbeitsordner aus.

Neue Skripte sollten mit einem JSON-Objekt in einem Blockkommentar beginnen. Das Manifest enthält Titel, Beschreibung und ein geordnetes Array `parameters`. Jeder Parameter deklariert `id`, `type` und `default`. Optional sind Anzeigename (`name`), Beschreibung (`description`), Grenzwerte, Schrittweite, Dezimalstellen, Textoptionen und Vektoreinheit. Unterstützte Typen sind `integer`, `real`, `string`, `vec3`/`vector3d` und `position`. JavaScript erhält `position` wie einen Vektor als Array mit drei Zahlen. Zusätzlich stehen ein nicht modaler Zahleneditor und ein Verschiebemanipulator in der 3D-Ansicht zur Verfügung. Vorhandene Skripte können weiterhin den älteren TITLE/DESC/PROPERTY-Header verwenden.

Unter **Skript-API** finden Sie die für Skripte verfügbaren Befehle und Objekte.
