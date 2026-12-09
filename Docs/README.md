# Documentación de Tareas

**Tareas** es una aplicación de escritorio para organizar tareas por proyecto, registrar notas y seguir su estado. Está escrita en Harbour con HMG y utiliza un panel lateral ModernFlyout para navegar por la lista.

## Documentos

- [Guía HTML bilingüe](Tareas-Tasks.html): documento único con selector entre español e inglés.
- [Guía de uso](GUIA.md): controles, estados, filtros y guardado.
- [Formato de `tareas.dat`](FORMATO-DAT.md): estructura del archivo y reglas de lectura/escritura.
- [Referencia técnica](DESARROLLO.md): componentes, archivos del proyecto y compilación.

## Proyecto

El proyecto HMG en español es `Tareas.hbp`. Su ventana principal es `TareasWin` y el archivo de datos predeterminado se llama `tareas.dat`. La aplicación en inglés está en `Tasks.hbp` y utiliza `task.dat`.

Los archivos `.dat` se encuentran junto al ejecutable en el uso habitual. Como el nombre está configurado como una ruta relativa, Windows los busca en el directorio de trabajo desde el que se inicia la aplicación.
