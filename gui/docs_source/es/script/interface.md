---
title: "Scripts"
---

Los scripts pueden automatizar flujos de trabajo de SolTrace, exponer parámetros y mostrar la salida en el panel inferior. Carga un script integrado o abre un archivo local, edítalo si es necesario y ejecútalo desde la carpeta de trabajo seleccionada.

Los scripts nuevos deben comenzar con un objeto JSON dentro de un comentario de bloque. El manifiesto incluye el título, la descripción y un arreglo ordenado `parameters`. Cada parámetro declara un `id`, `type` y `default`, con opciones para el nombre visible (`name`), la descripción (`description`), los límites, el incremento, la precisión decimal, las opciones de texto o la unidad del vector. Los tipos admitidos son `integer`, `real`, `string`, `vec3`/`vector3d` y `position`. JavaScript recibe `position` como un arreglo de tres números, igual que un vector, y además ofrece un editor numérico no modal y un manipulador de traslación en la vista 3D. Los scripts existentes pueden seguir usando el encabezado TITLE/DESC/PROPERTY anterior.

Abre **API de scripts** desde el panel de scripts o dentro del editor. Busca por nombre de función, parámetro o descripción, o explora los objetos de la API. Selecciona una función para ver su firma, argumentos, tipo de retorno y modo de uso.

**Editar** abre un editor de scripts en una ventana separada, con resaltado de sintaxis de JavaScript y la referencia de la API con búsqueda junto al código. Usa **Aplicar** para validar el borrador y dejarlo listo para ejecutarlo desde el panel de scripts.

Usa **Encabezado del script** para editar el título, la descripción y los parámetros por separado del cuerpo del script. **Actualizar borrador** reemplaza el comentario inicial en el editor para que puedas revisarlo antes de aplicar los cambios o guardar el script.

## API externa

En la aplicación de escritorio, abre **API externa** desde el panel de scripts y elige si quieres permitir cambios. Inicia la conexión y copia los datos de conexión para un cliente local. Al detener la API, se cierran las conexiones existentes y se revoca el token de sesión.

Los datos de conexión contienen el punto de conexión (un socket de dominio Unix en macOS/Linux o una canalización con nombre en Windows), el token de sesión, los permisos de escritura y la versión de la API. El protocolo utiliza JSON-RPC 2.0 codificado en UTF-8, con saltos de línea como separadores. Envía un objeto de solicitud o un arreglo de solicitudes JSON-RPC por línea. Las respuestas utilizan el mismo formato. Las notificaciones sin ID no reciben respuesta.

Autentica cada conexión nueva antes de realizar llamadas a la API.

```json
{"jsonrpc":"2.0","id":1,"method":"rpc.authenticate","params":{"token":"<session token>"}}
{"jsonrpc":"2.0","id":2,"method":"api.list","params":{}}
{"jsonrpc":"2.0","id":3,"method":"db.get_scene_summary","params":{}}
```

`api.list` devuelve nombres de métodos, descripciones, esquemas de parámetros y anotaciones de solo lectura. Se admiten parámetros por nombre y por posición. Los espacios de nombres compartidos son `db`, `scenes`, `sim` y `flux`. `script.last_run` devuelve el último código ejecutado, la salida de la consola y los detalles de error disponibles. Las referencias a entidades son ID numéricos específicos de su escena. Consulta `flux.list_elements` para obtener los ID de la escena del resultado seleccionado. Para simulaciones y cálculos de mapas de flujo prolongados, consulta periódicamente `sim.status` y `flux.get_stats`. Las rutas relativas se resuelven desde la carpeta de trabajo del script.

Para clientes compatibles con MCP, compila SolTrace con `-DSOLTRACE_BUILD_MCP=ON`. La compilación requiere Cargo y genera un ejecutable nativo `soltrace-mcp` junto a la interfaz gráfica. Los paquetes de distribución de escritorio incluyen este ejecutable, por lo que el compilador de Rust solo se necesita para compilar desde el código fuente. Usa **Copiar configuración de MCP** para obtener el comando, el argumento del punto de conexión y la variable de entorno del token de sesión para tu cliente. Reinicia o vuelve a configurar el cliente cuando cambie el punto de conexión de SolTrace.
