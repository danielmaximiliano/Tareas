/*
==========================================================
Tareas.prg

El arbol del menu:

  Panel                 categoria, icono "open"
    Tarea nueva         icono "new"
    Guardar la lista
    Recargar el archivo
    Vaciar la lista
    --
    Fijar/Soltar el panel
    Ocultar el panel
    Mostrar/Ocultar las hechas
    Replegar los grupos
    --
  <proyecto>            una categoria por proyecto, icono "folder"
    o titulo            una fila por tarea: o pendiente, > en curso,
    > titulo              x hecha
    + N mas             solo si el grupo no entra entero
    --
  Ayuda
    Acerca de Tareas
    Salir               icono "exit"

Archivo: C:\Proyectos\Tareas\Tareas.prg
==========================================================
*/

#include "gui.ch"
#include "Flyout.ch"
#include "FlyoutDSL.ch"

#define IZQUIERDA     330


#define PRESUPUESTO   30
#define TOPE_GRUPO    5
#define LARGO_FILA    34
#define LARGO_GRUPO   28

#define ARCHIVO       "tareas.dat"

#define PENDIENTE     1
#define ENCURSO       2
#define HECHA         3


#define SIN_ESTADO    4

STATIC tareas     := {}   && { { titulo, estado, proyecto, nota }, ... }
STATIC seleccion  := 0    && numero de la tarea elegida; 0 es ninguna
STATIC filaTarea  := {}   && pares { numero, indice de fila }
STATIC categorias := {}   && indices de fila de las categorias del menu
STATIC muestraMas := {}   && proyectos que se muestran por completo
STATIC verHechas  := .F.
STATIC filtro     := 0    && 0 es "todas"; 1, 2, 3 un estado y 4 los sin estado


FUNCTION Main()
   SET TOOLTIPFORECOLOR { 0, 0, 0 }

   SET DEFAULT ICON TO "Tareas"

   DEFINE WINDOW TareasWin ;
      AT 0,0 ;
      WIDTH 1000 ;
      HEIGHT 640 ;
      TITLE "Tareas" ;
      MAIN ;
      ON INIT Arranca() ;
      ON RELEASE FLYOUT_END()

      DEFINE FLYOUT OF "TareasWin"

         PANEL WIDTH 300

         PANEL TITLE "Tareas"

      END FLYOUT


      @ 4,350 LABEL cartelPendiente ;
         VALUE "o Pendiente" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 240, 165, 0 } ;
         FONTCOLOR { 0, 0, 0 } ;
         TOOLTIP "Ver solo las pendientes (otro clic: ver todas)" ;
         ACTION { || PoneFiltro( PENDIENTE ) }

      @ 4,500 LABEL cartelCurso ;
         VALUE "> En curso" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 0, 120, 215 } ;
         FONTCOLOR { 255, 255, 255 } ;
         TOOLTIP "Ver solo las en curso (otro clic: ver todas)" ;
         ACTION { || PoneFiltro( ENCURSO ) }

      @ 4,650 LABEL cartelHecha ;
         VALUE "x Hecha" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 16, 140, 70 } ;
         FONTCOLOR { 255, 255, 255 } ;
         TOOLTIP "Ver solo las hechas (otro clic: ver todas)" ;
         ACTION { || PoneFiltro( HECHA ) }

      @ 4,800 LABEL cartelLibre ;
         VALUE "- Sin estado" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 128, 128, 128 } ;
         FONTCOLOR { 255, 255, 255 } ;
         TOOLTIP "Ver solo las que no tienen ninguno de los tres estados" ;
         ACTION { || PoneFiltro( SIN_ESTADO ) }

      @ 24,IZQUIERDA LABEL cabecera ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 16 ;
         BOLD

      @ 58,IZQUIERDA LABEL detalle ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 22 ;
         FONT "Segoe UI" ;
         SIZE 10

      @ 92,IZQUIERDA LABEL rotulo ;
         VALUE "Nota de la tarea" ;
         WIDTH 620 ;
         HEIGHT 20 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ITALIC

      DEFINE EDITBOX nota
         ROW 116
         COL IZQUIERDA
         WIDTH 620
         HEIGHT 240
         FONTNAME "Segoe UI"
         FONTSIZE 11
         MAXLENGTH 4096
      END EDITBOX


      @ 112,326 LABEL marcoNorte ;
         VALUE "" ;
         WIDTH 628 ;
         HEIGHT 4 ;
         BACKCOLOR { 128, 128, 128 }

      @ 356,326 LABEL marcoSur ;
         VALUE "" ;
         WIDTH 628 ;
         HEIGHT 4 ;
         BACKCOLOR { 128, 128, 128 }

      @ 116,326 LABEL marcoOeste ;
         VALUE "" ;
         WIDTH 4 ;
         HEIGHT 240 ;
         BACKCOLOR { 128, 128, 128 }

      @ 116,950 LABEL marcoEste ;
         VALUE "" ;
         WIDTH 4 ;
         HEIGHT 240 ;
         BACKCOLOR { 128, 128, 128 }

      @ 372,IZQUIERDA BUTTON bGuardaNota ;
         CAPTION "Guardar la nota" ;
         TOOLTIP "Actualiza la nota; pulsa Guardar la lista para guardarla en tareas.dat." ;
         WIDTH 150 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || Dispara( "nota" ) }

      @ 372,490 BUTTON bPendiente ;
         CAPTION "Pendiente" ;
         TOOLTIP "Marca la tarea como pendiente; pulsa Guardar la lista para conservar el cambio." ;
         WIDTH 120 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || EstadoTarea( 1 ) }

      @ 372,620 BUTTON bCurso ;
         CAPTION "En curso" ;
         TOOLTIP "Marca la tarea como en curso; pulsa Guardar la lista para conservar el cambio." ;
         WIDTH 120 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || EstadoTarea( 2 ) }

      @ 372,750 BUTTON bHecha ;
         CAPTION "Hecha" ;
         TOOLTIP "Marca la tarea como hecha; pulsa Guardar la lista para conservar el cambio." ;
         WIDTH 120 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || EstadoTarea( 3 ) }

      @ 410,IZQUIERDA BUTTON bNueva ;
         CAPTION "Tarea nueva" ;
         TOOLTIP "Crea una tarea en el proyecto seleccionado; guarda la lista para conservarla." ;
         WIDTH 150 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || Dispara( "nueva" ) }

      @ 410,490 BUTTON bGuarda ;
         CAPTION "Guardar la lista" ;
         TOOLTIP "Guarda todas las tareas y notas en tareas.dat." ;
         WIDTH 160 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || Dispara( "guardar" ) }

      @ 410,660 BUTTON bRecarga ;
         CAPTION "Recargar el archivo" ;
         TOOLTIP "Vuelve a leer tareas.dat y descarta cambios no guardados." ;
         WIDTH 180 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || Dispara( "recargar" ) }

      @ 410,850 BUTTON bAcerca ;
         CAPTION "Acerca de" ;
         TOOLTIP "Muestra información sobre la aplicación." ;
         WIDTH 100 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || Dispara( "acerca" ) }

      @ 460,IZQUIERDA LABEL estado ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 26 ;
         FONT "Segoe UI" ;
         SIZE 10

      @ 492,IZQUIERDA LABEL pista ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 26 ;
         FONT "Segoe UI" ;
         ITALIC ;
         SIZE 10
		 
@ 10,30 IMAGE Image_1 PICTURE 'Resource\Tareas.png' WIDTH 250 HEIGHT 250 TRANSPARENT

   END WINDOW

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bGuardaNota", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bGuardaNota", "TOOLTIP" ), 1 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bPendiente", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bPendiente", "TOOLTIP" ), 2 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bCurso", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bCurso", "TOOLTIP" ), 3 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bHecha", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bHecha", "TOOLTIP" ), 4 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bNueva", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bNueva", "TOOLTIP" ), 5 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bGuarda", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bGuarda", "TOOLTIP" ), 6 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bRecarga", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bRecarga", "TOOLTIP" ), 7 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "bAcerca", "TareasWin" ), ;
      GetFormToolTipHandle( "TareasWin" ), ;
      GetProperty( "TareasWin", "bAcerca", "TOOLTIP" ), 8 )

   CENTER WINDOW TareasWin

   ACTIVATE WINDOW TareasWin

RETURN NIL


*-----------------------------------------------------------
*  Al abrir: los datos, el menu armado desde esos datos, y la
*  primera tarea ya elegida para que la ventana no muestre un
*  area de edicion vacia sin explicacion.
*-----------------------------------------------------------

FUNCTION Arranca()

   CargaTareas()

   seleccion := 1

   PintaLeyenda()

   PintaMenu()
   MuestraTarea()

   SetProperty( "TareasWin", "pista", "VALUE", ;
      "Pasa el mouse por el borde izquierdo de la ventana; los cuatro cartelitos de arriba son filtros por estado." )

   Estado( Resumen() )

RETURN NIL


FUNCTION PintaMenu()

LOCAL plan
LOCAL fila
LOCAL indice
LOCAL grupos
LOCAL tope
LOCAL agregadas
LOCAL numero
LOCAL i

   MF_CLEARITEMS()

   filaTarea  := {}
   categorias := {}

   grupos := Len( Proyectos() )
   tope   := TOPE_GRUPO


   DO WHILE .T.

      plan := ArmarPlan( grupos, tope )

      IF Len( plan ) <= PRESUPUESTO
         EXIT
      ENDIF

      IF Len( muestraMas ) > 0

         muestraMas := {}

      ELSEIF tope > 0

         tope--

      ELSEIF grupos > 1

         grupos--

      ELSE
         EXIT
      ENDIF

   ENDDO

   agregadas := 0

   FOR i := 1 TO Len( plan )

      fila   := plan[ i ]
      indice := -1

      DO CASE

      CASE fila[ 1 ] == "S"

         indice := MF_SEPARATOR( fila[ 3 ] )

      CASE fila[ 1 ] == "C"

         indice := MF_CATEGORY( fila[ 2 ], fila[ 3 ] )

         IF indice >= 0 .AND. Len( fila[ 5 ] ) > 0
            MF_SETICON( indice, fila[ 5 ] )
         ENDIF

         IF indice >= 0
            AAdd( categorias, indice )
         ENDIF

      OTHERWISE

         indice := MF_ITEM( fila[ 2 ], Accion( fila[ 4 ] ), fila[ 3 ] )

         IF indice >= 0

            IF Len( fila[ 5 ] ) > 0
               MF_SETICON( indice, fila[ 5 ] )
            ENDIF

            numero := fila[ 6 ]

            IF numero > 0
               AAdd( filaTarea, { numero, indice } )
            ENDIF

         ENDIF

      ENDCASE

      IF indice < 0
         EXIT
      ENDIF

      agregadas++

   NEXT


   MF_TITLE( "Tareas - " + AllTrim( Str( NumPendientes(), 0 ) ) + " pendientes" )


   IF seleccion > 0

      indice := FilaDeTarea( seleccion )

      IF indice >= 0
         MF_SETSEL( indice )
      ENDIF

   ENDIF

RETURN agregadas

FUNCTION ArmarPlan( grupos, tope )

LOCAL plan     := {}
LOCAL nombres  := Proyectos()
LOCAL proyecto
LOCAL numero
LOCAL limite
LOCAL puestas
LOCAL resto
LOCAL i

   AAdd( plan, { "C", "Panel", 0, "", "open", 0 } )
   AAdd( plan, { "I", "Tarea nueva", 1, "nueva", "new", 0 } )
   AAdd( plan, { "I", "Guardar la lista", 1, "guardar", "", 0 } )
   AAdd( plan, { "I", "Recargar el archivo", 1, "recargar", "", 0 } )
   AAdd( plan, { "I", "Vaciar la lista", 1, "vaciar", "", 0 } )
   AAdd( plan, { "S", "", 1, "", "", 0 } )

   IF MF_ISPINNED() == 1
      AAdd( plan, { "I", "Soltar el panel", 1, "soltar", "", 0 } )
   ELSE
      AAdd( plan, { "I", "Fijar el panel", 1, "fijar", "", 0 } )
   ENDIF

   AAdd( plan, { "I", "Ocultar el panel", 1, "ocultar", "", 0 } )

   IF verHechas
      AAdd( plan, { "I", "Ocultar las hechas", 1, "hechas", "", 0 } )
   ELSE
      AAdd( plan, { "I", "Mostrar las hechas", 1, "hechas", "", 0 } )
   ENDIF

   AAdd( plan, { "I", "Replegar los grupos", 1, "replegar", "", 0 } )
   AAdd( plan, { "S", "", 1, "", "", 0 } )

   i := 0

   FOR EACH proyecto IN nombres

      i++

      IF i > grupos
         EXIT
      ENDIF

      AAdd( plan, { "C", Recorta( proyecto, LARGO_GRUPO ), 0, "", "folder", 0 } )

      limite := tope

      IF MuestraTodo( proyecto )
         limite := Len( tareas )
      ENDIF

      puestas := 0
      resto   := 0

      FOR numero := 1 TO Len( tareas )

         IF tareas[ numero ][ 3 ] == proyecto .AND. Entra( numero )

            IF puestas < limite

               AAdd( plan, { "I", ;
                  Recorta( Marca( numero ) + " " + tareas[ numero ][ 1 ], LARGO_FILA ), ;
                  1, "t:" + AllTrim( Str( numero, 0 ) ), "", numero } )

               puestas++

            ELSE
               resto++
            ENDIF

         ENDIF

      NEXT

      IF resto > 0
         AAdd( plan, { "I", "+ " + AllTrim( Str( resto, 0 ) ) + " mas", ;
            1, "mas:" + proyecto, "", 0 } )
      ELSEIF MuestraTodo( proyecto ) .AND. puestas > 0
         AAdd( plan, { "I", "- Quitar las demas", 1, "menos:" + proyecto, "", 0 } )
      ENDIF

      AAdd( plan, { "S", "", 1, "", "", 0 } )

   NEXT

   AAdd( plan, { "C", "Ayuda", 0, "", "", 0 } )
   AAdd( plan, { "I", "Acerca de Tareas", 1, "acerca", "", 0 } )
   AAdd( plan, { "I", "Salir", 1, "salir", "exit", 0 } )

RETURN plan

FUNCTION Accion( clave )

RETURN { || Dispara( clave ) }


FUNCTION Dispara( clave )

LOCAL mensaje
LOCAL separador
LOCAL proyecto
LOCAL colgar  := .F.
LOCAL agregadas
LOCAL numero
LOCAL i

   separador := At( ":", clave )

   proyecto := ""

   IF separador > 0
      proyecto := Substr( clave, separador + 1 )
   ENDIF

   mensaje := ""

   DO CASE

   CASE clave == "nueva"

      mensaje := TareaNueva()

   CASE clave == "nota"

      mensaje := GuardaNota()

   CASE clave == "guardar"

      mensaje := GuardaLista()

   CASE clave == "recargar"

      mensaje := RecargaLista()

   CASE clave == "vaciar"

      tareas    := {}
      seleccion := 0
      mensaje   := "Lista vaciada"

   CASE clave == "fijar"

      MF_PIN()
      mensaje := "Panel fijado: se queda abierto"

   CASE clave == "soltar"

      MF_UNPIN()
      mensaje := "Panel suelto: se cierra al salir el cursor"

   CASE clave == "ocultar"

      MF_HIDE()
      mensaje := "Panel oculto"

   CASE clave == "hechas"

      verHechas := !verHechas
	  
      filtro := 0

      PintaLeyenda()

      IF verHechas
         mensaje := "Las hechas estan a la vista"
      ELSE
         mensaje := "Las hechas estan ocultas"
      ENDIF

   CASE clave == "replegar"

      colgar  := .T.
      mensaje := "Grupos replegados"

   CASE clave == "acerca"

      AcercaDe()
      mensaje := ""

   CASE clave == "salir"

      RELEASE WINDOW TareasWin
      RETURN NIL

   CASE Left( clave, 2 ) == "t:"

      numero := Val( proyecto )

      IF numero >= 1 .AND. numero <= Len( tareas )
         seleccion := numero
         mensaje   := "Tarea elegida: " + tareas[ numero ][ 1 ]
      ELSE
         mensaje := "La tarea " + proyecto + " ya no esta en la lista"
      ENDIF

   CASE Left( clave, 4 ) == "mas:"

      AAdd( muestraMas, proyecto )
      mensaje := "Grupo abierto: " + proyecto

   CASE Left( clave, 6 ) == "menos:"

      QuitaDe( proyecto )
      mensaje := "Grupo cerrado: " + proyecto

   ENDCASE

   agregadas := PintaMenu()

   IF colgar

      FOR i := 1 TO Len( categorias )
         MF_COLLAPSE( categorias[ i ] )
      NEXT

   ENDIF

   IF Left( clave, 4 ) == "mas:" .AND. !MuestraTodo( proyecto )
      mensaje := "No habia lugar en el menu: se replego otra cosa"
   ENDIF

   MuestraTarea()

   Estado( mensaje + " (" + AllTrim( Str( agregadas, 0 ) ) + ;
      " filas en el menu) | " + NombreFiltro() )

RETURN NIL

FUNCTION TareaNueva()

LOCAL titulo
LOCAL proyecto

   titulo := "Tarea " + AllTrim( Str( Len( tareas ) + 1, 0 ) )

   DO CASE

   CASE seleccion > 0
      proyecto := tareas[ seleccion ][ 3 ]

   CASE Len( tareas ) > 0
      proyecto := tareas[ 1 ][ 3 ]

   OTHERWISE
      proyecto := "Sin proyecto"

   ENDCASE

   AAdd( tareas, { titulo, PENDIENTE, proyecto, "" } )

   seleccion := Len( tareas )

RETURN "Agregada " + titulo + " en " + proyecto


FUNCTION GuardaNota()

LOCAL cuerpo

   IF seleccion == 0
      RETURN "No hay tarea elegida"
   ENDIF

   cuerpo := GetProperty( "TareasWin", "nota", "VALUE" )

   tareas[ seleccion ][ 4 ] := cuerpo

RETURN "Nota de " + tareas[ seleccion ][ 1 ] + " guardada (" + ;
   AllTrim( Str( Len( cuerpo ), 0 ) ) + " caracteres)"


FUNCTION EstadoTarea( nuevo )

LOCAL nombre

   IF seleccion == 0
      Estado( "No hay tarea elegida" )
      RETURN NIL
   ENDIF

   tareas[ seleccion ][ 2 ] := nuevo

   nombre := NombreEstado( nuevo )

   PintaMenu()
   MuestraTarea()

   Estado( tareas[ seleccion ][ 1 ] + " paso a " + nombre + ". " + Resumen() )

RETURN NIL


FUNCTION GuardaLista()

LOCAL escrito

   escrito := EscribeArchivo( ARCHIVO, Serializar() )

   IF escrito
      RETURN AllTrim( Str( Len( tareas ), 0 ) ) + " tareas guardadas en " + ARCHIVO
   ENDIF

RETURN "No se pudo escribir " + ARCHIVO


FUNCTION RecargaLista()

LOCAL antes

   antes := Len( tareas )

   CargaTareas()

   IF Len( tareas ) == 0
      seleccion := 0
   ELSEIF seleccion > Len( tareas )
      seleccion := 1
   ENDIF

   PintaMenu()
   MuestraTarea()

RETURN "De " + AllTrim( Str( antes, 0 ) ) + " a " + ;
   AllTrim( Str( Len( tareas ), 0 ) ) + " tareas, leidas de " + ARCHIVO


FUNCTION AcercaDe()

   MsgInfo( ;
      "Tareas - rastreador de tareas con el panel lateral ModernFlyout." + ;
      CHR( 13 ) + CHR( 10 ) + ;
      "El menu no esta declarado: se arma desde la lista de tareas y se " + ;
      "vuelve a armar despues de cada accion." + CHR( 13 ) + CHR( 10 ) + ;
      "Los datos viven en " + ARCHIVO + ", al lado del ejecutable." , ;
      "Acerca de Tareas" )

RETURN ""


FUNCTION MuestraTarea()

   IF seleccion < 1 .OR. seleccion > Len( tareas )

      SetProperty( "TareasWin", "cabecera", "VALUE", "Ninguna tarea elegida" )
      SetProperty( "TareasWin", "detalle", "VALUE", ;
         "Elija una fila del menu lateral, o pulse Tarea nueva." )
      SetProperty( "TareasWin", "nota", "VALUE", "" )

      PintaMarco( 0 )

      RETURN NIL

   ENDIF

   SetProperty( "TareasWin", "cabecera", "VALUE", tareas[ seleccion ][ 1 ] )

   SetProperty( "TareasWin", "detalle", "VALUE", ;
      tareas[ seleccion ][ 3 ] + " - " + NombreEstado( tareas[ seleccion ][ 2 ] ) + ;
      " - tarea " + AllTrim( Str( seleccion, 0 ) ) + " de " + ;
      AllTrim( Str( Len( tareas ), 0 ) ) )

   SetProperty( "TareasWin", "nota", "VALUE", tareas[ seleccion ][ 4 ] )

   PintaMarco( tareas[ seleccion ][ 2 ] )

RETURN NIL


FUNCTION NombreEstado( estado )

DO CASE

   CASE estado = PENDIENTE
      RETURN "Pendiente"

   CASE estado = ENCURSO
      RETURN "En curso"

   CASE estado = HECHA
      RETURN "Hecha"

ENDCASE

RETURN "Sin estado"


FUNCTION Marca( numero )

DO CASE

   CASE tareas[ numero ][ 2 ] = PENDIENTE
      RETURN "o"

   CASE tareas[ numero ][ 2 ] = ENCURSO
      RETURN ">"

   CASE tareas[ numero ][ 2 ] = HECHA
      RETURN "x"

ENDCASE

RETURN "-"


FUNCTION ColorEstado( estado )

DO CASE

   CASE estado = PENDIENTE
      RETURN { 240, 165, 0 }

   CASE estado = ENCURSO
      RETURN { 0, 120, 215 }

   CASE estado = HECHA
      RETURN { 16, 140, 70 }

ENDCASE

RETURN { 128, 128, 128 }


FUNCTION ColorRefEstado( estado )

LOCAL color

   color := ColorEstado( estado )

RETURN color[ 3 ] * 65536 + color[ 2 ] * 256 + color[ 1 ]

FUNCTION PintaMarco( estado )

LOCAL color

   color := ColorEstado( estado )

   SetProperty( "TareasWin", "marcoNorte", "BACKCOLOR", color )
   SetProperty( "TareasWin", "marcoSur",   "BACKCOLOR", color )
   SetProperty( "TareasWin", "marcoOeste", "BACKCOLOR", color )
   SetProperty( "TareasWin", "marcoEste",  "BACKCOLOR", color )

   MF_SetCaptionColor( ColorRefEstado( estado ) )

RETURN NIL


FUNCTION PoneFiltro( codigo )

   IF filtro == codigo
      filtro := 0
   ELSE
      filtro := codigo
   ENDIF

   PintaLeyenda()


   IF seleccion > 0 .AND. !Entra( seleccion )
      seleccion := PrimeraDelFiltro()
   ENDIF

   IF seleccion == 0


      seleccion := PrimeraDelFiltro()
   ENDIF

   PintaMenu()
   MuestraTarea()

   Estado( Resumen() )

RETURN NIL


FUNCTION PrimeraDelFiltro()

LOCAL numero

   FOR numero := 1 TO Len( tareas )

      IF Entra( numero )
         RETURN numero
      ENDIF

   NEXT

RETURN 0


FUNCTION NumEstado( codigo )

LOCAL total := 0
LOCAL fila

   FOR EACH fila IN tareas

      IF codigo == SIN_ESTADO

         IF fila[ 2 ] < PENDIENTE .OR. fila[ 2 ] > HECHA
            total++
         ENDIF

      ELSEIF fila[ 2 ] == codigo
         total++
      ENDIF

   NEXT

RETURN total

FUNCTION Coincide( numero )

   IF filtro == SIN_ESTADO
      RETURN tareas[ numero ][ 2 ] < PENDIENTE .OR. ;
             tareas[ numero ][ 2 ] > HECHA
   ENDIF

RETURN tareas[ numero ][ 2 ] == filtro


FUNCTION NombreFiltro()

   IF filtro == 0
      RETURN "filtro: todas"
   ENDIF

RETURN "filtro: " + NombreEstado( filtro )


FUNCTION Resumen()

   RETURN AllTrim( Str( Len( tareas ), 0 ) ) + " tareas | " + ;
          "pendientes: " + AllTrim( Str( NumEstado( PENDIENTE ), 0 ) ) + " | " + ;
          "en curso: "   + AllTrim( Str( NumEstado( ENCURSO ),   0 ) ) + " | " + ;
          "hechas: "     + AllTrim( Str( NumEstado( HECHA ),     0 ) ) + " | " + ;
          "sin estado: " + AllTrim( Str( NumEstado( SIN_ESTADO ), 0 ) ) + " | " + ;
          NombreFiltro() + " | Menu con " + ;
          AllTrim( Str( MF_ITEMCOUNT(), 0 ) ) + " filas."

FUNCTION PintaLeyenda()

   PintaCartel( "cartelPendiente", PENDIENTE )
   PintaCartel( "cartelCurso",     ENCURSO )
   PintaCartel( "cartelHecha",     HECHA )
   PintaCartel( "cartelLibre",     SIN_ESTADO )

RETURN NIL


FUNCTION PintaCartel( nombre, codigo )

LOCAL color

   color := ColorEstado( codigo )

   IF filtro == 0 .OR. filtro == codigo

      SetProperty( "TareasWin", nombre, "BACKCOLOR", color )

      IF codigo == PENDIENTE
         SetProperty( "TareasWin", nombre, "FONTCOLOR", { 0, 0, 0 } )
      ELSE
         SetProperty( "TareasWin", nombre, "FONTCOLOR", { 255, 255, 255 } )
      ENDIF

   ELSE

      SetProperty( "TareasWin", nombre, "BACKCOLOR", { 240, 240, 240 } )
      SetProperty( "TareasWin", nombre, "FONTCOLOR", color )

   ENDIF

RETURN NIL


FUNCTION Entra( numero )

   IF filtro > 0
      RETURN Coincide( numero )
   ENDIF

   IF !verHechas .AND. tareas[ numero ][ 2 ] == HECHA
      RETURN .F.
   ENDIF

RETURN .T.


FUNCTION NumPendientes()

LOCAL total := 0
LOCAL fila

   FOR EACH fila IN tareas
      IF fila[ 2 ] == PENDIENTE
         total++
      ENDIF
   NEXT

RETURN total



FUNCTION Proyectos()

LOCAL nombres := {}
LOCAL fila
LOCAL candidato
LOCAL visto
LOCAL i

   FOR EACH fila IN tareas

      candidato := fila[ 3 ]
      visto     := .F.

      FOR i := 1 TO Len( nombres )
         IF nombres[ i ] == candidato
            visto := .T.
            EXIT
         ENDIF
      NEXT

      IF !visto
         AAdd( nombres, candidato )
      ENDIF

   NEXT

RETURN nombres


FUNCTION MuestraTodo( proyecto )

LOCAL i

   FOR i := 1 TO Len( muestraMas )
      IF muestraMas[ i ] == proyecto
         RETURN .T.
      ENDIF
   NEXT

RETURN .F.


FUNCTION QuitaDe( proyecto )

LOCAL nuevos := {}
LOCAL i

   FOR i := 1 TO Len( muestraMas )
      IF muestraMas[ i ] != proyecto
         AAdd( nuevos, muestraMas[ i ] )
      ENDIF
   NEXT

   muestraMas := nuevos

RETURN NIL


FUNCTION FilaDeTarea( numero )

LOCAL par
LOCAL i

   FOR i := 1 TO Len( filaTarea )

      par := filaTarea[ i ]

      IF par[ 1 ] == numero
         RETURN par[ 2 ]
      ENDIF

   NEXT

RETURN -1


FUNCTION Recorta( texto, largo )

   IF Len( texto ) <= largo
      RETURN texto
   ENDIF

RETURN Left( texto, largo - 3 ) + "..."


FUNCTION Estado( texto )

   SetProperty( "TareasWin", "estado", "VALUE", texto )

RETURN NIL


FUNCTION CargaTareas()

LOCAL texto

   texto := LeeArchivo( ARCHIVO )

   IF Len( texto ) == 0

      tareas := Semilla()
      EscribeArchivo( ARCHIVO, Serializar() )

      RETURN NIL

   ENDIF

   tareas := Deserializar( texto )

RETURN NIL


FUNCTION LeeArchivo( nombre )

LOCAL handle
LOCAL pedazo
LOCAL texto
LOCAL leido

   IF !File( nombre )
      RETURN ""
   ENDIF

   handle := FOPEN( nombre )

   IF handle < 0
      RETURN ""
   ENDIF

   texto  := ""
   pedazo := Space( 4096 )

   DO WHILE .T.

      leido := FREAD( handle, @pedazo, 4096 )

      IF leido <= 0
         EXIT
      ENDIF

      texto += Left( pedazo, leido )

      IF leido < 4096
         EXIT
      ENDIF

   ENDDO

   FCLOSE( handle )

RETURN texto


FUNCTION EscribeArchivo( nombre, contenido )

LOCAL handle

   handle := FCREATE( nombre, 0 )

   IF handle < 0
      RETURN .F.
   ENDIF

   FWRITE( handle, contenido, Len( contenido ) )
   FCLOSE( handle )

RETURN .T.


FUNCTION Serializar()

LOCAL texto := ""
LOCAL fila

   FOR EACH fila IN tareas

      texto += Str( fila[ 2 ], 0 ) + "|" + Escapa( fila[ 3 ] ) + "|" + ;
              Escapa( fila[ 1 ] ) + "|" + Escapa( fila[ 4 ] ) + ;
              CHR( 13 ) + CHR( 10 )

   NEXT

RETURN texto


FUNCTION Deserializar( contenido )

LOCAL lista  := {}
LOCAL lineas := Lineas( contenido )
LOCAL partes
LOCAL linea
LOCAL estado

   FOR EACH linea IN lineas

      partes := Partes( linea )

      IF Len( partes ) >= 4

         estado := Val( partes[ 1 ] )

         IF estado >= 1 .AND. estado <= 3

            AAdd( lista, { Desescapa( partes[ 3 ] ), estado, ;
               Desescapa( partes[ 2 ] ), Desescapa( partes[ 4 ] ) } )

         ENDIF

      ENDIF

   NEXT

RETURN lista


FUNCTION Lineas( contenido )

LOCAL lineas := {}
LOCAL actual := ""
LOCAL i
LOCAL caracter

   FOR i := 1 TO Len( contenido )

      caracter := Substr( contenido, i, 1 )

      IF caracter == Chr( 10 )

         AAdd( lineas, QuitaCR( actual ) )
         actual := ""

      ELSE
         actual += caracter
      ENDIF

   NEXT

   IF Len( actual ) > 0
      AAdd( lineas, QuitaCR( actual ) )
   ENDIF

RETURN lineas

FUNCTION QuitaCR( texto )

   IF Right( texto, 1 ) == Chr( 13 )
      RETURN Left( texto, Len( texto ) - 1 )
   ENDIF

RETURN texto


FUNCTION Partes( linea )

LOCAL partes := {}
LOCAL actual := ""
LOCAL i

   FOR i := 1 TO Len( linea )

      IF Substr( linea, i, 1 ) == "|"

         AAdd( partes, actual )
         actual := ""

      ELSE
         actual += Substr( linea, i, 1 )
      ENDIF

   NEXT

   AAdd( partes, actual )

RETURN partes


FUNCTION Escapa( texto )

   texto := StrTran( texto, "~", "~~" )
   texto := StrTran( texto, "|", "~p" )
   texto := StrTran( texto, CHR( 13 ) + CHR( 10 ), "~n" )
   texto := StrTran( texto, CHR( 10 ), "~n" )
   texto := StrTran( texto, CHR( 13 ), "" )

RETURN texto


FUNCTION Desescapa( texto )

   && Primero se apartan los "~~" (que son "~" literal). Con el orden viejo,
   && un "~n" o "~p" que el usuario escribio como texto (guardado como "~~n"
   && o "~~p") se expandia igual a nueva linea o pipe: "~~n" terminaba en
   && "~" + CRLF y la nota se corrompia al recargar tareas.dat. CHR( 1 ) es
   && un marcador que Escapa nunca produce y el texto real casi no puede
   && contener.

   texto := StrTran( texto, "~~", CHR( 1 ) )
   texto := StrTran( texto, "~n", CHR( 13 ) + CHR( 10 ) )
   texto := StrTran( texto, "~p", "|" )

RETURN StrTran( texto, CHR( 1 ), "~" )


FUNCTION Semilla()

LOCAL lista := {}

   AAdd( lista, { "Soldar el conector del sensor", PENDIENTE, "Taller", ;
      "El cable se despega con el calor. Probar con el soldador mas caliente " + ;
      "y limpiar la pista antes." } )

   AAdd( lista, { "Medir el consumo en reposo", ENCURSO, "Taller", ;
      "Anotar los mA de la placa sin radios encendidos." } )

   AAdd( lista, { "Comprar la fuente de 5 V", PENDIENTE, "Taller", "" } )

   AAdd( lista, { "Renovar el seguro del auto", PENDIENTE, "Casa", ;
      "Vence el mes que viene. Pedir la carta verde." } )

   AAdd( lista, { "Ordenar la caja de los cables", HECHA, "Casa", "" } )

RETURN lista
