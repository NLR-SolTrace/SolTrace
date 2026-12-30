---
title: "Auflösung der Flusskarte"
---

Die Rasterauflösung bestimmt die Anzahl der Rasterzellen und die Größe der exportierten Textur. Wählen Sie eine quadratische Auflösung von 128 × 128 bis 4096 × 4096. Höhere Werte zeigen mehr räumliche Details, können aber das Stichprobenrauschen stärker sichtbar machen und erfordern mehr Rechenzeit und Speicher.

Die Glättung reduziert Stichprobenrauschen bei unveränderter Rasterauflösung. **Keine** behält die ursprünglichen Zellwerte bei. **Schwach**, **Mittel** und **Stark** wenden eine Gauß-Glättung mit zunehmendem Zellradius an. Energie und physikalische Oberfläche werden gemeinsam geglättet. Die insgesamt dargestellte Leistung bleibt erhalten.

**Oberflächendetails** bestimmt, wie fein gekrümmte oder analytische Geometrien beim Projizieren der Treffer und Berechnen der physikalischen Pixelflächen angenähert werden. Die Größe der Rasterzellen bleibt gleich. Höhere Werte können bei stark gekrümmten Flächen die Genauigkeit verbessern, erhöhen aber die Rechenzeit.

**Dreiecksnetz anzeigen** blendet das erzeugte Oberflächennetz zur Diagnose ein. Die Flusswerte werden im Bildraum summiert und sollten den Dreieckskanten nicht folgen.
