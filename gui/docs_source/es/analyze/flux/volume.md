---
title: "Volumen de rayos"
---

Utiliza **Volumen de rayos** en Analizar para visualizar las regiones del espacio donde se concentran los rayos tras una interacción óptica.

La región de recorte inicial es una caja ajustada a la escena. Puedes modificar su centro y dimensiones o seleccionar una esfera. Los segmentos de rayos solares entrantes se excluyen siempre. **Procedentes inmediatamente de** selecciona los segmentos posteriores a un elemento óptico seleccionado hasta la siguiente interacción física. **Procedentes de** incluye los segmentos posteriores del mismo rayo. Activa **Prolongar rayos que escapan** para prolongarlos hasta el límite de recorte.

**Generar volumen de rayos** acumula la distancia que recorren los rayos seleccionados dentro de cada vóxel cúbico y normaliza el campo con respecto a su valor máximo. La resolución del eje más largo es 128 de forma predeterminada. Los valores representan la densidad relativa de las trayectorias en ese volumen.

La estimación de memoria de la cuadrícula depende de la región de recorte e incluye el tamaño máximo para la resolución seleccionada. La cuadrícula real se ajusta a los rayos seleccionados. Un pequeño cubo en la región de recorte muestra el tamaño estimado del vóxel a la resolución seleccionada. Las mallas de las isosuperficies requieren memoria adicional.

Añade, edita o elimina entradas de la lista de isovalores, entre cero y uno. Los contornos utilizan una interpolación tetraédrica coherente de la cuadrícula, de modo que las regiones de mayor densidad quedan contenidas dentro de los contornos de menor densidad. La isosuperficie superior es siempre opaca. En **Apariencia** puedes elegir el mapa de colores, la iluminación y el modo de visualización.

- **Capas opacas** muestra superficies opacas y las caras posteriores de las isosuperficies inferiores.
- **Capas translúcidas** muestra las caras posteriores de las isosuperficies inferiores con la opacidad exterior seleccionada.
- **Caras frontales con opacidad gradual** muestra las caras frontales de todas las superficies, con una opacidad que disminuye hacia los isovalores inferiores.

Puedes ajustar la opacidad exterior en los modos translúcido y gradual, u ocultar las superficies y la geometría de la escena.

Los volúmenes se conservan con el resultado de la simulación. Selecciona un volumen existente en **Volúmenes creados** y edita la lista de isovalores para actualizar automáticamente sus isosuperficies con la cuadrícula existente. Genera otro volumen para comparar una región de recorte, un filtro o una resolución diferentes.
