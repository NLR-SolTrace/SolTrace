---
title: "Conteos de Rayos"
---

Rayos a recolectar es el objetivo de rayos que impactan en algún elemento de la escena. Los rayos que pasan de largo no cuentan para ese objetivo. Elige un valor predefinido o introduce una cantidad exacta con la opción personalizada. Recolectar más rayos reduce el ruido estadístico y requiere más tiempo.

Límite de lanzamiento es la condición de parada para los rayos lanzados, incluidos los que no impactan. Auto recalcula el límite cada vez que cambia el objetivo, con la siguiente potencia de diez por encima del objetivo y un máximo de 2 000 000 000. Un límite predefinido o personalizado se mantiene fijo. Si el trazado alcanza el límite antes de llegar al objetivo, puede devolver resultados parciales.

Los núcleos de CPU determinan cuántos hilos pueden usar los trazadores de CPU. La semilla permite repetir trazados de forma reproducible.
