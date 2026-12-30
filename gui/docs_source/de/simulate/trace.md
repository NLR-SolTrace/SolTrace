---
title: "Simulations-Engines"
---

Wählen Sie die Engine für die Strahlverfolgung in der aktuellen Szene. Die **klassische Engine** ist die breit kompatible CPU-Implementierung. Die **Embree-Engine** beschleunigt die Verfolgung auf der CPU mit Intel Embree und ist meist die bevorzugte CPU-Option. Die **NVIDIA-GPU-Engine** verwendet OptiX zur Beschleunigung auf einer kompatiblen NVIDIA-GPU.

Die verfügbaren Engines hängen von der SolTrace-Build-Konfiguration ab. Die NVIDIA-GPU-Engine erscheint nur in Builds mit OptiX-Unterstützung und benötigt eine kompatible GPU und einen entsprechenden Treiber.

Verwenden Sie bei jeder Engine zunächst wenige Strahlen, um das Modell zu prüfen. Erhöhen Sie die Anzahl, sobald Geometrie und Materialien für die Analyse bereit sind. Mehr Strahlen verringern meist das statistische Rauschen, benötigen aber mehr Rechenzeit und erzeugen mehr Ergebnisdaten.
