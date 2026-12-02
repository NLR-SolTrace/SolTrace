---
title: "Strahlenanzahl"
---

**Aufzuzeichnende Strahlen** gibt an, wie viele Strahlen ein Szenenelement treffen sollen. Strahlen, die alle Elemente verfehlen, zählen nicht dazu. Wählen Sie eine Voreinstellung oder geben Sie unter **Benutzerdefiniert** eine genaue Anzahl ein. Mehr aufgezeichnete Strahlen verringern das statistische Rauschen und erhöhen die Rechenzeit.

Das **Startlimit für Strahlen** beendet die Berechnung nach einer bestimmten Anzahl gestarteter Strahlen, einschließlich derer, die alles verfehlen. **Automatisch** berechnet das Limit bei jeder Änderung des Ziels neu. Das Limit ist dann die nächsthöhere Zehnerpotenz, höchstens jedoch 2 Milliarden. Feste und benutzerdefinierte Limits ändern sich nicht. Beim vorzeitigen Erreichen des Limits können Teilergebnisse vorliegen.

**CPU-Kerne** begrenzt die Anzahl der Threads für CPU-Simulationen. Der Startwert des Zufallsgenerators ermöglicht reproduzierbare Läufe.
