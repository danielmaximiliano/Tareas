/*
==========================================================
FlyoutDSL.prg

Puente Harbour entre las clause declarativas de Flyout.ch y
el core real (Source/FlyoutCore.c).

Implementa SOLAMENTE las clause que hoy tienen respaldo en el
core, o sea las HB_FUNC que realmente existen:

    DEFINE FLYOUT OF "<ventana>"   -> __MF_BEGIN
    PANEL WIDTH <n>                -> __MF_WIDTH   (2do arg de FLYOUT_INIT)
    PANEL TITLE "<texto>"          -> __MF_TITLE   (MF_TITLE, clause de FlyoutDSL.ch)
    CATEGORY "<texto>"             -> __MF_CATEGORY   (MF_CATEGORY)
    END CATEGORY                   -> __MF_ENDCATEGORY
    ITEM "<texto>" [ACTION <b>]    -> __MF_ITEM    (MF_ITEM, 3er arg = nivel)
    ICON "<nombre>"                -> __MF_ICON    (MF_SETICON)
    SEPARATOR                      -> __MF_SEPARATOR
    END FLYOUT                     -> __MF_END     (FLYOUT_INIT + filas)

La pila de categorias es un SOLO contador (nivel), no el arbol de hashes
del DSL viejo (FlyoutDSL.prg de la raiz, huerfano): como el storage del core es
un arreglo plano, el pre-order ya esta dado por el orden de declaracion y el
nivel alcanza para reconstruir la jerarquia. CATEGORY adentro de CATEGORY
indenta un nivel mas, igual que la pila vieja.

Las demas clause de Flyout.ch (SVG, PNG, TOOLTIP, SHORTCUT, CHECKED,
DISABLED, FAVORITE, THEME*, SEARCH*, PANEL DOCK|PIN|UNPIN|MINWIDTH|MAXWIDTH|
EXPLORER|OUTPUT|TERMINAL|PROPERTIES|BOOKMARKS|GIT|AI) NO se definen
a proposito: el simbolo __MF_* que buscan no existe y hbmk2 corta el build
con "Referenced, missing, but unknown function(s): __MF_SVG()", que es un
fallo honesto a tiempo de UNION (no de ejecucion: medido 2026-10-20 con
Tools/toolchain_probe/win9/GapA.hbp). Definirlas como no-op seria una
implementacion a medias.

ICON si esta puenteada, y con dos cortes distintos: la forma (fuera de DEFINE,
sin fila, sobre separador) se levanta en la clause, y el NOMBRE se valida en
END FLYOUT contra MF_ISICON, antes de FLYOUT_INIT, porque un nombre equivocado
no es un error de gramatica sino de tabla y el core no debe quedar a medio
armar por el.

Las guardas de abajo levantan con __MF_Falla, no con Break(); ver ese
comentario para el por que.

El nombre de la ventana lo pide el DSL (clause OF de FlyoutDSL.ch) solo para
poder nombrar la ventana en el mensaje de falla. El handle se resuelve con
MF_PARENT(), que mira las ventanas raiz del hilo y no necesita ninguna tabla
de formas de otro motor. Antes lo daba GetFormHandle(), y eso ataba el flyout
al registro de HMG: medido 2026-10-24 en Tools/nohmg_probe, con _DEFINEWINDOW
stubbeado el puente cae con BASE/1003 Variable does not exist: _TAREASWIN,
porque GetFormHandle resuelve el handle por macro sobre una variable publica
que crea _DefineWindow.
==========================================================
*/

#include "gui.ch"

/*
 * filas es el borrador del panel: cada entrada es
 * { texto, accion, esSeparador, esCategoria, nivel, icono }, con el nombre de
 * icono en cadena vacia cuando la fila no declara ninguno. Se replaya de golpe
 * en END FLYOUT, porque FLYOUT_INIT hace MF_Reset sobre las filas del core.
 */

STATIC ventana := NIL
STATIC ancho   := 0
STATIC titulo  := ""
STATIC nivel   := 0
STATIC filas   := {}


FUNCTION __MF_BEGIN( nombreVentana )

LOCAL manejador

   manejador := MF_PARENT()

   IF Empty( manejador )

      __MF_Falla( "DEFINE FLYOUT OF " + nombreVentana + ": MF_PARENT devolvio " + ;
                  "cero con " + AllTrim( Str( MF_ROOTS() ) ) + " raices en el hilo" )

      RETURN .F.

   ENDIF

   ventana := manejador
   ancho   := 0
   titulo  := ""
   nivel   := 0
   filas   := {}

RETURN .T.


FUNCTION __MF_WIDTH( anchoNuevo )

   IF ventana == NIL

      __MF_Falla( "PANEL WIDTH fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   ancho := anchoNuevo

RETURN .T.


/*
 * PANEL TITLE es la unica clause del DSL que escribe en la banda de arriba del
 * panel (la cabecera). Se guarda en el borrador y se replaya en END FLYOUT, como
 * las filas: FLYOUT_INIT hace MF_Reset sobre el estado, asi que un MF_TITLE()
 * llamado antes de esa linea se borraria. Sin la clause el core no pinta
 * encabezado: el texto es de la aplicacion, no del motor.
 */

FUNCTION __MF_TITLE( texto )

   IF ventana == NIL

      __MF_Falla( "PANEL TITLE fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   titulo := texto

RETURN .T.


FUNCTION __MF_ITEM( texto, accion )

LOCAL fila

   IF ventana == NIL

      __MF_Falla( "ITEM fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   fila := { texto, accion, .F., .F., nivel, "" }

   AAdd( filas, fila )

RETURN .T.


/*
 * CATEGORY abre grupo: la fila nueva es de categoria al nivel ACTUAL y el
 * contador sube, o sea los ITEM que siguen entran un nivel mas adentro.
 * Anida (CATEGORY dentro de CATEGORY) porque el nivel de la fila se lee del
 * contador compartido en vez de suponer 0.
 */

FUNCTION __MF_CATEGORY( texto )

   IF ventana == NIL

      __MF_Falla( "CATEGORY fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   AAdd( filas, { texto, NIL, .F., .T., nivel, "" } )

   nivel++

RETURN .T.


/*
 * Cierra el grupo abierto mas reciente. La pila vieja del DSL huerfano hacia
 * ASize( stack, Len(stack)-1 ) sin validar, y un END CATEGORY suelto le
 * dejaba la pila vacia al ITEM siguiente (medido leyendo ese archivo, no
 * ejecutado); aca el desbalance se levanta con __MF_Falla y el nivel no baja
 * de 0.
 */

FUNCTION __MF_ENDCATEGORY()

   IF ventana == NIL

      __MF_Falla( "END CATEGORY fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   IF nivel == 0

      __MF_Falla( "END CATEGORY sin CATEGORY abierta" )

      RETURN .F.

   ENDIF

   nivel--

RETURN .T.


/*
 * ICON cuelga de la ULTIMA fila declarada, que es como lo usa el ejemplo de
 * Flyout.ch:235-265: CATEGORY "Archivo" / ICON "folder", y adentro
 * ITEM "Nuevo" / SHORTCUT ... / ICON "new". El nombre NO se valida aqui:
 * la tabla vive del lado del core y se comprueba en END FLYOUT, antes de
 * FLYOUT_INIT.
 */

FUNCTION __MF_ICON( nombre )

LOCAL ultima

   IF ventana == NIL

      __MF_Falla( "ICON fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   IF Len( filas ) == 0

      __MF_Falla( "ICON sin fila a la que colgar" )

      RETURN .F.

   ENDIF

   ultima := filas[ Len( filas ) ]

   IF ultima[ 3 ]

      __MF_Falla( "ICON sobre un SEPARATOR" )

      RETURN .F.

   ENDIF

   ultima[ 6 ] := nombre

RETURN .T.


FUNCTION __MF_SEPARATOR()

   IF ventana == NIL

      __MF_Falla( "SEPARATOR fuera de DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   /* El separador guarda la profundidad a la que se declaro, no 0: es lo que
      lo esconde junto con el grupo cuando un CATEGORY se replega. El pintado
      no usa ese nivel (la linea va de x=12 al borde derecho siempre), asi que
      MEDICION 6 sigue en su lugar; lo que cambio es lo que informa MF_ITEMLVL
      sobre la fila de separador. */

   AAdd( filas, { "", NIL, .T., .F., nivel, "" } )

RETURN .T.


/*
 * FLYOUT_INIT hace MF_Reset sobre las filas del core, asi que tiene que
 * correr ANTES de replayar las filas del DSL; al reves el alta del panel
 * borraria los items que el DEFINE acaba de acumular.
 */

FUNCTION __MF_END()

LOCAL fila
LOCAL indice
LOCAL numero

   IF ventana == NIL

      __MF_Falla( "END FLYOUT sin DEFINE FLYOUT" )

      RETURN .F.

   ENDIF

   /* Antes de FLYOUT_INIT: si quedo un grupo abierto el bloque esta mal
      declarado, y aun no se toco el core. */

   IF nivel <> 0

      __MF_Falla( "CATEGORY sin END CATEGORY" )

      RETURN .F.

   ENDIF

   /*
    * Tambien antes de FLYOUT_INIT: los nombres de icono. MF_ISICON es pura
    * (no necesita el flyout montado), asi que la declaracion completa se
    * comprueba sin tocar el core y el error nombra la fila que fallo. Si se
    * validara durante el replay, un ICON "exitx" en la fila 6 dejaria seis
    * filas colgadas en el panel a medio armar.
    */

   numero := 0

   FOR EACH fila IN filas

      numero++

      /* SET EXACT OFF hace que fila[ 6 ] <> "" sea .F. contra una cadena
         vacia: el predicado de "hay icono" tiene que ser Len() > 0. Medido
         2026-10-20 en win11/Ref.prg (T7). */

      IF Len( fila[ 6 ] ) > 0 .AND. MF_ISICON( fila[ 6 ] ) == 0

         __MF_Falla( 'ICON "' + fila[ 6 ] + '" no esta en la tabla de ' + ;
                     "iconos (fila " + AllTrim( Str( numero ) ) + ")" )

         RETURN .F.

      ENDIF

   NEXT

   FLYOUT_INIT( ventana, ancho )

   /* Len() > 0, no titulo <> "": con SET EXACT OFF la segunda es .F. contra una
      cadena vacia (medido 2026-10-20 en win11/Ref.prg T7). */

   IF Len( titulo ) > 0

      MF_TITLE( titulo )

   ENDIF

   FOR EACH fila IN filas

      /* Se reinicia: el separador no pasa por las ramas que asignan indice, y
         un indice heredado de la fila anterior alta el icono en la fila
         equivocada si alguien abre someday ICON sobre separador. */

      indice := -1

      IF fila[ 3 ]

         MF_SEPARATOR( fila[ 5 ] )

      ELSEIF fila[ 4 ]

         indice := MF_CATEGORY( fila[ 1 ], fila[ 5 ] )

      ELSE

         indice := MF_ITEM( fila[ 1 ], fila[ 2 ], fila[ 5 ] )

      ENDIF

      IF Len( fila[ 6 ] ) > 0 .AND. indice >= 0

         MF_SETICON( indice, fila[ 6 ] )

      ENDIF


   NEXT

   ventana := NIL
   titulo  := ""
   nivel   := 0
   filas   := {}

RETURN .T.


/*
 * Levanta un error de runtime que NOMBRA la clause, y lo levanta siempre.
 *
 * No se escribe con Break(): con hmg.ch incluido, la regla
 * include/i_altsyntax.ch:401 traduce BREAK <x> a
 *    IF( _HMG_SYSDATA[383], _HMG_SYSDATA[443] := <x>, EVAL({|b| BREAK(b)}, <x>) )
 * y el BREAK de adentro es __BREAKBLOCK, que sin una BEGIN SEQUENCE activa
 * VUELVE SIN ERROR (medido 2026-10-20 en win9/SeqE.prg: la marca
 * R2-DESPUES-BREAKBLOCK se imprimo y el handler de ErrorBlock no se llamo
 * ni una vez). Una guarda escrita con Break() es, en un programa que usa el
 * DSL sin secuencia abierta, un no-op silencioso: exactamente lo que esta
 * sonda existe para descartar.
 *
 * __ERRRT_SBASE( <subsystem>, <code>, <texto>, <args>, <ncuantos> ) levanta
 * siempre y deja <texto> en oErr:description; el mapa completo de miembros
 * del objeto de error de este Harbour (severity, subsystem, operation, args,
 * description, filename, canRetry, canDefault existen; arguments, component,
 * components, operations, funcname, lineno, canIgnore, canSuspend NO) esta
 * medido en win9/SeqH.prg.
 */

FUNCTION __MF_Falla( mensaje )

   __ERRRT_SBASE( 0, 1004, mensaje, NIL, 0 )

RETURN NIL
