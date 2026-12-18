---
title: "Strahlenbeiträge"
---

Beitragsfilter bestimmen, welche Wechselwirkungen Leistung zu einer neu berechneten Flusskarte beitragen. Sie ändern weder das gespeicherte Ergebnis noch bereits berechnete Karten.

- **Alle** berücksichtigt sämtliche Beiträge. Deaktivieren Sie **Direkte Sonnenstrahlen einschließen**, um Treffer ohne vorherige physikalische Wechselwirkung auszuschließen.
- **Unmittelbar von** berücksichtigt Treffer, deren letzte physikalische Wechselwirkung an einem ausgewählten Element stattfand.
- **Zuvor von** berücksichtigt Treffer, wenn eine beliebige frühere physikalische Wechselwirkung an einem ausgewählten Element stattfand.

Ein Strahl trifft beispielsweise von der Sonne aus zuerst B, dann C und schließlich das kartierte Element A.

- **Alle** berücksichtigt den Treffer auf A.
- **Unmittelbar von** berücksichtigt den Treffer, wenn C ausgewählt ist. Ist nur B ausgewählt, wird der Treffer ausgeschlossen.
- **Zuvor von** berücksichtigt den Treffer, wenn B, C oder beide Elemente ausgewählt sind.

Jeder Treffer auf A wird anhand des bisherigen Strahlenverlaufs ausgewertet. Bei mehreren ausgewählten Elementen genügt eine Übereinstimmung mit einem davon. Reflexion, Transmission und Absorption gelten als physikalische Wechselwirkungen. Virtuelle Durchquerungen werden dabei übersprungen.

Wählen Sie die Elemente in der Liste oder über **In der 3D-Ansicht auswählen** aus. Durch Anklicken lassen sich Elemente aus- oder abwählen. Klicken Sie auf **Auswahl abschließen** oder drücken Sie Esc, um zur Filterliste zurückzukehren.

**Nur hier endende Strahlen** beschränkt jeden Modus auf Treffer, bei denen der Strahl vom kartierten Element absorbiert wurde. **Filter zurücksetzen** stellt **Alle** wieder her, berücksichtigt direkte Sonnenstrahlen und löscht die Elementauswahl sowie den Filter für endende Strahlen.
