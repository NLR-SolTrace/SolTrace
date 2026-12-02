---
title: "Metodología"
---

SolTrace utiliza el trazado de rayos por el método de Monte Carlo. Muestrea rayos de la fuente configurada y sigue sus interacciones con los elementos de la escena. La geometría determina dónde incide un rayo. El material óptico asignado determina cómo interactúa con esa superficie.

Primero ejecuta un trazado con pocos rayos para comprobar la alineación y las trayectorias. Aumenta el número de rayos que registrar si necesitas reducir el ruido estadístico en resultados como los mapas de flujo. Revisa también el límite de rayos lanzados, ya que alcanzarlo puede detener el trazado antes de registrar la cantidad objetivo.
