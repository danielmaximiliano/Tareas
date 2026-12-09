# Guía de uso

## Ventana principal

La ventana **Tareas** muestra a la izquierda el panel con las tareas agrupadas por proyecto y, a la derecha, los detalles de la tarea seleccionada, su nota y los controles de edición. Al iniciar, se selecciona la primera tarea disponible.

Cada fila del panel muestra un indicador de estado y el título:

| Indicador | Estado |
| --- | --- |
| `o` | Pendiente |
| `>` | En curso |
| `x` | Hecha |
| `-` | Sin estado |

Los grupos pueden desplegarse para ver más tareas. El panel limita la cantidad de filas para mantener el menú compacto; la opción **`+ N mas`** amplía un grupo y **Replegar los grupos** vuelve a contraerlos.

## Filtros

Los rótulos de colores del borde superior izquierdo filtran la lista por estado: **Pendiente**, **En curso**, **Hecha** o **Sin estado**. Al volver a pulsar el filtro activo se muestran todas las tareas. El menú también permite mostrar u ocultar las tareas hechas.

## Crear y editar tareas

1. Seleccione un proyecto o una tarea del panel.
2. Pulse **Tarea nueva**. La nueva tarea se agrega al proyecto de la tarea seleccionada; si no hay selección, usa el primer proyecto existente o crea el proyecto **Sin proyecto**.
3. Edite la nota en el cuadro de texto y pulse **Guardar la nota** para actualizarla en memoria.
4. Use **Pendiente**, **En curso** o **Hecha** para cambiar el estado de la tarea seleccionada.
5. Pulse **Guardar la lista** para conservar en disco las tareas, estados y notas.

Los cambios de edición se mantienen en memoria hasta guardar la lista. El botón **Recargar el archivo** vuelve a leer `tareas.dat` y descarta los cambios todavía no guardados. **Vaciar la lista** vacía la lista en memoria; para conservar esa lista vacía hay que pulsar **Guardar la lista**.

## Panel lateral

El menú **Panel** reúne las acciones para crear, guardar, recargar o vaciar la lista; fijar o soltar el panel; ocultarlo; mostrar u ocultar las tareas hechas; y replegar los grupos. **Acerca de Tareas** muestra información de la aplicación y **Salir** la cierra.

Al pasar el puntero sobre los botones aparece una ayuda breve. La barra inferior informa el resultado de la acción, el resumen de estados y el filtro activo.

## Persistencia y recuperación

La aplicación guarda los datos en `tareas.dat`, en texto plano. Si el archivo no existe, está vacío o no se puede leer, al iniciar se carga una lista de ejemplo y se intenta escribirla en el archivo. Por eso, un archivo vacío puede ser reemplazado por datos de ejemplo durante el arranque. Haga una copia del `.dat` antes de modificarlo fuera de la aplicación.

Para conservar una lista vacía, use **Vaciar la lista** y después **Guardar la lista**: al volver a abrir, un archivo de longitud cero se interpreta como inicialización y recupera la lista de ejemplo. La aplicación no tiene actualmente una representación persistente diferenciada para una lista intencionalmente vacía.
