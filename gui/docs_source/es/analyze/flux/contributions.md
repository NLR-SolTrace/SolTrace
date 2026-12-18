---
title: "Contribuciones de Rayos"
---

Los filtros de contribución determinan qué interacciones añaden potencia a un mapa de flujo nuevo. No modifican el resultado de trazado guardado ni un mapa existente.

- **Todos** incluye todos los impactos. Desactiva **Incluir rayos solares directos** para excluir impactos sin una interacción física anterior.
- **Procedentes inmediatamente de** incluye impactos cuya última interacción física tuvo lugar en cualquiera de los elementos seleccionados.
- **Procedentes de** incluye impactos cuando cualquier interacción física anterior tuvo lugar en un elemento seleccionado.

Por ejemplo, un rayo viaja desde el sol hasta B, después C y finalmente A, el elemento del mapa de flujo.

- **Todos** incluye el impacto en A.
- **Procedentes inmediatamente de** incluye el impacto si C está seleccionado. Seleccionar únicamente B excluye este impacto.
- **Procedentes de** incluye el impacto si B, C o ambos están seleccionados.

Cada impacto en A se evalúa según la trayectoria anterior del rayo. La reflexión, la transmisión y la absorción cuentan como interacciones físicas. Los cruces virtuales se omiten.

Selecciona los elementos en la lista o mediante **Seleccionar en la vista 3D**. Haz clic en los elementos de la vista para añadirlos o quitarlos y luego elige **Finalizar selección** o pulsa Esc para regresar a la lista de filtros. Activa **Solo rayos que terminan aquí** para incluir únicamente los impactos absorbidos por el elemento del mapa. **Restablecer filtros** vuelve a incluir todas las contribuciones y la luz solar directa, y borra la selección y el filtro de terminación.
