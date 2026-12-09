# Formato de `tareas.dat`

## Resumen

`tareas.dat` es un archivo de texto plano, codificado con los bytes de texto que escribe Harbour. Contiene una tarea por línea y termina normalmente cada línea con CRLF (`\r\n`). No incluye encabezado ni versión de formato.

Cada línea tiene cuatro campos separados por el carácter `|`, en este orden:

```text
estado|proyecto|titulo|nota
```

Ejemplo legible:

```text
1|Taller|Medir el consumo|Anotar los mA en reposo.
2|Casa|Llamar al seguro|Vence el mes que viene.~nPedir la carta verde.
3|Taller|Ordenar herramientas|
```

## Campos

| Campo | Significado | Valores |
| --- | --- | --- |
| `estado` | Estado numérico de la tarea | `1` pendiente, `2` en curso, `3` hecha |
| `proyecto` | Nombre del grupo en el panel | Texto |
| `titulo` | Título de la tarea | Texto |
| `nota` | Nota asociada | Texto; puede estar vacío |

Aunque la interfaz reconoce el estado **Sin estado** para datos en memoria, el lector actual solo carga registros con estado `1`, `2` o `3`; otros valores se omiten al recargar.

## Caracteres escapados

Para que el separador y los saltos de línea puedan aparecer en los campos:

| Texto almacenado | Texto original |
| --- | --- |
| `~~` | `~` literal |
| `~p` | `|` |
| `~n` | Salto de línea CRLF dentro del campo |

El orden de conversión es importante: primero se escapan las tildes. Por ejemplo, el texto original `~n` se almacena como `~~n` y se restaura literalmente, no como un salto de línea.

## Lectura y escritura

- Al guardar, se reescribe el archivo completo con el contenido que está actualmente en memoria.
- Al recargar, el contenido actual en memoria se reemplaza por los registros válidos leídos del archivo.
- Las líneas con menos de cuatro campos o con estado fuera de `1`–`3` se descartan.
- Si el archivo no existe o su contenido leído tiene longitud cero, la aplicación crea su lista de ejemplo e intenta escribirla.
- El archivo no es una base de datos: no tiene índices, bloqueo multiusuario, transacciones, validación de integridad ni migración de versiones.

Se recomienda cerrar la aplicación o usar **Guardar la lista** antes de editar el archivo manualmente, conservar una copia de seguridad y respetar el orden de los cuatro campos.
