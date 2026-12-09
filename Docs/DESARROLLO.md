# Referencia de desarrollo

## Entorno

- Lenguaje: Harbour (`.prg`, modo GUI de HMG).
- Interfaz: HMG y el panel lateral ModernFlyout.
- Fuente adicional: C para mantener válidos los textos de tooltip durante toda la vida del control nativo de Windows.
- Proyecto del IDE: `Tareas.hbp`.

## Archivos principales

| Archivo | Responsabilidad |
| --- | --- |
| `Tareas.hbp` | Fuentes Harbour incluidos en la compilación del proyecto. |
| `Tareas.hbc` | Rutas de inclusión, bibliotecas locales y fuentes C adicionales. |
| `Source/Tareas.prg` | Ventana, acciones, estado de la aplicación, filtros y persistencia de tareas. |
| `Source/FlyoutDSL.prg` | Puente Harbour para declarar y construir el panel ModernFlyout. |
| `Include/FlyoutDSL.ch` | Cláusulas DSL adicionales usadas por el panel. |
| `Include/Flyout.ch` | Declaraciones del DSL ModernFlyout. |
| `Source/FlyoutCore.c` | Núcleo nativo del panel lateral. |
| `Source/ToolTipText.c` | Conserva en memoria los textos entregados a los tooltips nativos. |
| `tareas.dat` | Datos persistidos de la aplicación en español. |
| `Tasks.hbp`, `Source/Tasks.prg`, `task.dat` | Proyecto, fuente y datos de la versión en inglés. |

## Modelo en memoria

La colección `tareas` guarda cada tarea como un arreglo de cuatro elementos en este orden: `{ titulo, estado, proyecto, nota }`. Los valores de estado definidos en el fuente son `PENDIENTE = 1`, `ENCURSO = 2`, `HECHA = 3`; `SIN_ESTADO = 4` se usa para el filtro, pero no se acepta como estado guardado al deserializar.

El panel no es una vista enlazada automáticamente a los datos. `PintaMenu()` calcula un plan de filas agrupadas y lo reconstruye a partir de `tareas`. Al seleccionar una acción, `Dispara()` ejecuta la operación y actualiza la vista.

## Compilación

Abra `Tareas.hbp` desde el IDE Harbour HMG configurado para compilar el proyecto. El archivo HBP incluye `Source/Tareas.prg` y `Source/FlyoutDSL.prg`; el HBC incorpora `Source/FlyoutCore.c` y `Source/ToolTipText.c`, además de las rutas de `Include` y `Source`.

La aplicación también puede compilarse con los scripts de construcción de HMG disponibles en el entorno (`build.bat` para 32 bits y `build64.bat` para 64 bits). Deben usarse las bibliotecas y el compilador compatibles con la instalación HMG activa.

## Mantenimiento

- Si se cambia el nombre de la ventana o de un control, actualizar también las llamadas `SetProperty()`, `GetControlHandle()` y la asociación del tooltip que usan ese nombre.
- Si se agregan botones con tooltip, agregar el texto en la definición del control y registrar el texto persistente con un número de slot distinto en `TASK_SET_PERSISTENT_TOOLTIP()`.
- Si cambia el formato del archivo, actualizar conjuntamente `Serializar()`, `Deserializar()` y `Docs/FORMATO-DAT.md`. Conviene preservar una copia de los `.dat` existentes al introducir un formato incompatible.
- `tareas.dat` y `task.dat` son archivos de datos independientes. No se debe usar uno como reemplazo automático del otro.
