---
title: "Übersicht"
---

SolTrace ist eine Anwendung zur optischen Strahlverfolgung. Sie modelliert konzentrierende Solarenergiesysteme (CSP) und bewertet deren optische Leistung. Das National Laboratory of the Rockies (NLR) entwickelte die Anwendung für Systeme, die für einfachere analytische Werkzeuge zu komplex sind. Sie eignet sich auch für viele allgemeine Aufgaben der optischen Modellierung.

In SolTrace beschreiben Sie eine Szene mit Strahlenquellen, optischen Materialien, Oberflächengeometrien und in Stufen angeordneten Elementen. Danach verfolgen Sie die Strahlen durch die Szene. Die Oberfläche folgt diesem Ablauf: Szene laden oder erstellen, Strahlenquelle und optisches Modell konfigurieren, die Strahlverfolgung ausführen und die resultierenden Strahlen, Schnittpunkte, Flusskarten und Exportdaten untersuchen.

SolTrace eignet sich besonders für Fälle, in denen Geometrie, Abschattung, Blockierung, Reflexion, Transmission, Brechung, Neigungsfehler, spiegelnde Streuung oder der auf den Empfänger treffende Strahlungsanteil das Ergebnis bestimmen. Sie können das optische System direkt modellieren und prüfen, wie die Strahlen mit den konfigurierten Elementen wechselwirken.

Die aktuelle Qt-Oberfläche ergänzt die SolTrace-Engine um eine interaktive 3D-Ansicht, Editoren für wiederverwendbare Materialien und Geometrien, mehrere Simulations-Engines, Ergebnisverwaltung, Flussanalyse, Exportwerkzeuge und eine Skriptschnittstelle.

Typische Anwendungen sind:

- Heliostaten, Parabolschüsseln, Parabolrinnen, Empfänger, Sekundäroptik und andere CSP-Komponenten untersuchen.
- Optische Konfigurationen vor der Wahl eines Entwurfs vergleichen.
- Strahlverläufe und Schnittpunkte bei unerwarteten Ergebnissen analysieren.
- Flusskarten und Strahlendaten für weiterführende technische Analysen erzeugen.
- Wiederkehrende Studien mit Skripten oder externen Abläufen automatisieren.

Für codebasierte Studien stellt das SolTrace-Projekt die Python-Schnittstelle `pysoltrace` bereit. Die grafische Oberfläche dient dem interaktiven Modellaufbau, der Prüfung, der Fehlersuche und der Analyse.
