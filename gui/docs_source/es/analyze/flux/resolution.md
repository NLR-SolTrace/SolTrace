---
title: "Resolución del mapa de flujo"
---

La resolución de la cuadrícula determina el número de celdas de flujo y el tamaño de la textura exportada. Elige una resolución cuadrada entre 128 × 128 y 4096 × 4096. Los valores altos conservan más detalle espacial, pero pueden hacer más visible el ruido del muestreo y requieren más tiempo de cálculo y memoria.

El suavizado reduce el ruido del muestreo sin disminuir la resolución de la cuadrícula. **Ninguno** conserva los valores originales de las celdas. **Leve**, **Medio** e **Intenso** aplican un suavizado gaussiano con radios cada vez mayores en la cuadrícula. La energía y el área física de la superficie se suavizan en conjunto. La potencia total representada se conserva.

**Detalle de la superficie** controla con qué precisión se aproxima la geometría curva o analítica para proyectar los impactos y calcular el área física de los píxeles. El tamaño de las celdas de flujo se mantiene. Los valores altos pueden mejorar la precisión en superficies muy curvas a cambio de más tiempo de cálculo.

**Mostrar la malla triangular** superpone la malla de la superficie para facilitar el diagnóstico. El flujo se acumula en el espacio de la imagen y su distribución debería ser independiente de los bordes de los triángulos.
