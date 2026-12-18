---
title: "Strahlenvolumen"
---

Verwenden Sie **Strahlenvolumen** im Analysebereich, um zu sehen, wo sich Strahlen nach einer optischen Wechselwirkung im Raum konzentrieren.

Der Begrenzungsbereich ist standardmäßig ein an die Ergebnisszene angepasster Quader. Ändern Sie dessen Mittelpunkt und Abmessungen oder wählen Sie eine Kugel. Einfallende Sonnenstrahlen werden stets ausgeschlossen. **Unmittelbar von** wählt Segmente nach einem ausgewählten optischen Element bis zur nächsten physikalischen Wechselwirkung aus. **Zuvor von** berücksichtigt auch die nachfolgenden Segmente desselben Strahls. Aktivieren Sie **Austretende Strahlen verlängern**, um austretende Strahlen bis zur Begrenzung fortzuführen.

**Strahlenvolumen erzeugen** summiert die Weglängen der berücksichtigten Strahlen in kubischen Voxeln und normiert das skalare Feld auf seinen größten Wert. Die Auflösung der längsten Achse beträgt standardmäßig 128. Die Werte beschreiben die relative Strahlenwegdichte innerhalb des Volumens. Der geschätzte Raster-Speicherbedarf basiert auf den Abmessungen des Begrenzungsbereichs und umfasst auch die maximale Rastergröße bei der gewählten Auflösung. Das tatsächliche Raster wird an die berücksichtigten Strahlen angepasst. Ein kleiner Würfel am Begrenzungsbereich zeigt die geschätzte Voxelgröße an. Die Isoflächennetze benötigen zusätzlichen Speicher.

Fügen Sie Isowerte zwischen null und eins zur Liste hinzu, bearbeiten oder entfernen Sie sie. Die Konturen verwenden eine einheitliche tetraedrische Interpolation des Rasters, sodass Bereiche höherer Dichte innerhalb der Konturen geringerer Dichte liegen. Die Isofläche mit dem höchsten Isowert ist stets undurchsichtig. Unter **Darstellung** können Sie die Farbskala, Beleuchtung und den Flächenmodus auswählen.

- **Undurchsichtige Hüllen** zeigt undurchsichtige Flächen und die Rückseiten der Isoflächen mit kleineren Isowerten.
- **Halbtransparente Hüllen** zeigt die Rückseiten der Isoflächen mit kleineren Isowerten mit der eingestellten äußeren Deckkraft.
- **Vorderseiten mit Transparenzverlauf** zeigt die Vorderseiten aller Isoflächen, wobei die Deckkraft zu kleineren Isowerten hin abnimmt.

Die Deckkraft der äußeren Isoflächen steuert die Transparenz der unteren Isowerte in den beiden transparenten Modi. Die Isoflächen und die Szenengeometrie können ebenfalls ausgeblendet werden.

Erzeugte Volumen werden mit dem ausgewählten Simulationsergebnis gespeichert. Wählen Sie unter **Erzeugte Volumen** ein vorhandenes Volumen aus und bearbeiten Sie die Isowertliste, um die Konturen automatisch anhand des vorhandenen Rasters zu aktualisieren. Erzeugen Sie ein weiteres Volumen, um einen anderen Begrenzungsbereich, Filter oder eine andere Auflösung zu vergleichen.
