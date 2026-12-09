/*
==========================================================
FlyoutCore.h

Cabecera interna del motor ModernFlyout (CORE V2).

Contiene lo que antes estaba encerrado en FlyoutCore.c:
constantes de ventana, estados del ciclo de apertura, el
tema de colores y la estructura de estado global.

Los procedimientos de ventana y el motor de animacion siguen
privados en FlyoutCore.c. Lo expuesto aqui es el estado, para
que el puente Harbour (FlyoutAPI.c / FlyoutBridge.c) pueda
cambiar ancho, tema, pin y contenido sin tocar el motor.
==========================================================
*/

#ifndef MF_FLYOUTCORE_H
#define MF_FLYOUTCORE_H

#include <windows.h>

/*-------------------------------------------------------------*/
/*                        CONSTANTES                           */
/*-------------------------------------------------------------*/

#define MF_CLASS_SIDEBAR     "MF_SIDEBAR"
#define MF_CLASS_PANEL       "MF_PANEL"

#define MF_TIMER_ANIMATE     100
#define MF_TIMER_AUTOHIDE    101
#define MF_TIMER_DELAYOPEN   102

/*
 * Ancho de la franja de captacion. MEDICION 15 (2026-10-22) la midio en 56 px por
 * orden del usuario ("la franja azul de captacion del mouse es muy grande; ademas
 * hay suciedad de texto dentro"): el numero 56 venia del arbol de diseno, donde la
 * barra es un elemento visible con boton propio, y aca es solo la zona por la que
 * entra el hover. 16 es el mismo cuadro que MF_ICON_SIZE: el puntero es un punto,
 * asi que la franja sigue siendo un blanco deliberado, y es el borde sobre el que
 * el panel se apoya al abrir (SidebarProc ya no pinta nada adentro). */

#define MF_SIDEBAR_WIDTH      16
#define MF_DEFAULT_WIDTH     320

#define MF_SPEED              24

/*-------------------------------------------------------------*/
/*                        ESTADOS                              */
/*-------------------------------------------------------------*/

typedef enum
{
    MF_STATE_HIDDEN = 0,

    MF_STATE_OPENING,

    MF_STATE_VISIBLE,

    MF_STATE_CLOSING

} MFSTATE;

/*-------------------------------------------------------------*/
/*                        TEMAS                                */
/*-------------------------------------------------------------*/

typedef struct
{

    COLORREF clrSidebar;

    COLORREF clrPanel;

    COLORREF clrBorder;

    COLORREF clrText;

    COLORREF clrHover;

    COLORREF clrSelected;

    /* Tinta de los glifos por rol (MEDICION 35): categoria y item se colorean
     * con colores de valor medio, no saturados, porque el predicado de tinta de
     * las sondas pide r, g y b por debajo de GLIFO_MAX = 120
     * (Tools\toolchain_probe\win11\icon_probe.py:188) para seguir contando el
     * glifo como oscuro sobre el panel. */

    COLORREF clrIconCat;

    COLORREF clrIconItem;

} MFTHEME;

/*-------------------------------------------------------------*/
/*                        ITEMS                                */
/*-------------------------------------------------------------*/

/*
 * El panel pinta una lista de filas. MF_MAX_ITEMS es el techo fisico
 * del arreglo (no hay realloc) y MF_ITEMS_TOP el margen superior donde
 * arranca la primera fila, por debajo del titulo que pinta PanelProc.
 * Las filas no miden todas igual: un separador mide
 * MF_SEPARATOR_HEIGHT, tomado del disenio ya escrito en el repo
 * (FlyoutLayout.c:36), no inventado aqui. Por eso la geometria se
 * acumula con MF_ItemTop() en vez de multiplicar indice por altura.
 */

#define MF_MAX_ITEMS          32
/* 28 medidos hasta MEDICION 33; 25 desde la 34: con 22 filas la pila pedia
 * 640 px contra 601 de cliente y la ultima fila (Salir) quedaba debajo del
 * doblez. Es el mayor alto que entra: 56 + 14*25 + 4*36 + 4*12 = 598. */
#define MF_ITEM_HEIGHT        25
#define MF_SEPARATOR_HEIGHT   12
#define MF_ITEMS_TOP          56

/*
 * MF_CATEGORY_HEIGHT=36 viene de FlyoutPaint.c:34. FlyoutLayout.c:34 pone
 * 38 para items de 30; sobre los 28 medidos de este core el mismo delta (+8)
 * da 36, y ese numero es el que coincide con el otro diseno. MF_INDENT=22 es
 * el unico indentado del repo (FlyoutLayout.c:38).
 */

#define MF_CATEGORY_HEIGHT    36
#define MF_INDENT             22

/* Cuanto avanza una muesca de la rueda: tres filas de texto. Es el criterio de
 * Windows (SPI_GETWHEELSCROLLLINES trae 3 por defecto) aplicado al alto propio
 * de esta lista, no un numero inventado para que se vea bien en Bloc. */

#define MF_SCROLL_STEP        ( MF_ITEM_HEIGHT * 3 )

/* Tope de profundidad: con 3 niveles el texto entra en x = 20 + 3*22 = 86,
 * todavia lejos del panel de 300. Es un recorte de pinta, no una guarda de
 * seguridad: el arreglo ya esta topado por MF_MAX_ITEMS. */

#define MF_MAX_LEVELS         3

/* largo del buffer del encabezado; el mismo de MFITEM.text (linea 170), que
 * es la cadena que la sonda ya mide. */

#define MF_TITLE_LEN          64

/* largo del buffer de la etiqueta del modo busqueda. Es el mismo 64 del
 * encabezado: la cuerda se trunca con las mismas reglas y el texto que entra
 * aca es del mismo tipo que el que la aplicacion ya manda a MF_TITLE. */

#define MF_SEARCHLABEL_LEN    64

/*
 * Geometria del icono, tomada del motor escrito en el repo:
 * FlyoutIcons.c:318-336 dibuja la caja a rc.left+8 y la centra verticalmente
 * con un cuadro de 16 (rc->top + (alto-16)/2). MF_ICON_GAP no esta en ninguna
 * parte: FlyoutPaint.c no tiene fase de icono, asi que el aire entre el glifo y
 * el texto se define aqui. Con 8+16+8 el texto cae en 32, fuera de los 24 donde
 * termina la caja: es la columna de todas las filas desde V3, o sea la unica
 * columna (ver MF_TEXT_LEFT abajo).
 */

#define MF_ICON_LEFT          8
#define MF_ICON_SIZE          16
#define MF_ICON_GAP           8

/*
 * V3: UNA columna de texto para todas las filas. Antes el pintado elegia 32 en
 * una fila con icono y 20 en una sin icono, o sea dos filas hermanas del mismo
 * nivel mostraban su texto corrido 12 px. Alinear sobre la columna con icono
 * (y no sobre la de 20) es lo que deja el canal del glifo reservado para el
 * icono que la fila todavia no declara. El margen de 20 que mediaron MEDICION
 * 5, 6 y 7 ya no lo usa ninguna fila: MF_TEXT_LEFT vale 32.
 */

#define MF_TEXT_LEFT          ( MF_ICON_LEFT + MF_ICON_SIZE + MF_ICON_GAP )

/*
 * Caja del caret de las filas de categoria: triangulo de 12 x 8 centrado
 * verticalmente en la banda y pegado al borde DERECHO del panel, a
 * MF_CARET_RIGHT del margen. Se lo pone a la derecha, y no delante del glifo
 * como insinua el arbol de diseno, porque la columna izquierda ya esta medida
 * desde MEDICION 5: correr el texto de las categorias romperia las sondas de
 * MEDICION 5, 6, 7 y 8 sin ningun beneficio funcional. La forma (vertice abajo
 * = abierta, vertice a la derecha = cerrada) es la de MF_RenderArrow en
 * FlyoutRenderer.c:446-521.
 */

#define MF_CARET_WIDTH    12
#define MF_CARET_HEIGHT   8
#define MF_CARET_RIGHT    12

/*
 * Cinta del caret de teclado: franja vertical de MF_SEL_WIDTH px pegada al borde
 * interior del panel (deja libre la linea de borde que se pinta en x=0). Se pinta
 * A LA IZQUIERDA y chiquita, no una banda de fila entera, para no tocar ninguna de
 * las columnas ya medidas: la caja del glifo arranca en MF_ICON_LEFT=8 y la tinta
 * de las bandas vacias se cuenta desde x=12, asi que [1,4) es la unica columna del
 * panel que ninguna sonda anterior reclama.
 */

#define MF_SEL_LEFT       1
#define MF_SEL_WIDTH      3

/* Largo del texto de la busqueda por tipado, incluido el NUL. Con 31 caracteres
 * alcanzaria para cualquier caption que admite el DSL (MF_TITLE_LEN=64 y el texto
 * de la fila son 64), pero el tope existe para que el pintado quepa en una linea. */

#define MF_SEARCH_LEN     32

typedef struct
{

    char text[ 64 ];

    /*
     * Accion numerica. Se guarda pero NO se dispara: el motor no tiene
     * puente de comandos hacia Harbour. La accion viva es action.
     */

    int command;

    /*
     * Accion como codeblock de Harbour, guardada como PHB_ITEM opaca
     * para no cascar esta cabecera contra hbapi.h. Quien la crea es
     * MF_AddItemEx() en FlyoutCore.c; el dueno del ciclo de vida es el
     * propio arreglo (MF_ClearItems y MF_Reset la liberan). Cuando no
     * es NULL, el click en la fila la ejecuta.
     */

    void * action;

    /*
     * Fila de tipo separador: pinta una linea, no tiene texto, no hace
     * hover y MF_ItemHitTest la salta (por eso el click es inerte).
     */

    BOOL Separator;

    /*
     * Fila de tipo categoria: encabezado de grupo. Mide MF_CATEGORY_HEIGHT
     * y su texto no se indenta. NO lleva accion: MF_FireItem ya devuelve 0
     * cuando action no es un codeblock, asi que la falta de accion es la
     * guarda, no hace falta otra condicion en el click.
     */

    BOOL Category;

    /*
     * Profundidad en el arbol declarado por el DSL (0 = raiz). Solo afecta
     * al pintado: el texto entra a MF_TEXT_LEFT + level * MF_INDENT. La BANDA
     * sigue cliqueable de x=0 al ancho del panel, a diferencia de FlyoutLayout.c,
     * que indentaba tambien el rc.left.
     */

    int level;

    /*
     * Repliegue del grupo: TRUE pinta el subarbol, FALSE lo esconde. Solo lo
     * lee una fila de categoria; las demas lo guardan TRUE y no se usa. Se
     * escribe en MF_AppendRow porque MF_ClearItems solo baja el contador y una
     * fila reutilizada heredaria el repliegue del grupo declarado antes.
     */

    BOOL expanded;

    /*
     * Nombre logico del icono, tal como lo declara el DSL con ICON "folder".
     * No es una ruta ni un recurso: se resuelve contra la tabla de glifos de
     * FlyoutCore.c, asi que un nombre desconocido nunca llega al pintado. Vacio
     * = fila sin icono: el canal del glifo queda vacio, pero el texto esta en la
     * misma columna que en las filas con icono, MF_TEXT_LEFT + level * MF_INDENT
     * (arreglo V3; antes de el, estas filas empezaban en 20 y desalineaban).
     */

    char icon[ 32 ];

} MFITEM;

/*-------------------------------------------------------------*/
/*                      ESTRUCTURA                             */
/*-------------------------------------------------------------*/

typedef struct
{

    HWND hMain;

    HWND hSidebar;

    HWND hPanel;

    RECT rcClient;

    int SidebarWidth;

    int PanelWidth;

    int PosX;

    int TargetX;

    /* Cuantos pixeles de contenido ya pasaron por encima del borde superior de
     * la zona de filas. 0 = la primera fila esta pegada al margen. Solamente
     * tiene sentido mientras MF_ContentHeight() supera el alto del cliente;
     * MF_ClampScroll() lo mantiene entre 0 y ese exceso. */

    int ScrollY;

    BOOL Visible;

    BOOL Pinned;

    /* El puntero esta dentro de MF_SIDEBAR y el rastreo de Windows (TrackMouseEvent)
       esta armado. Con esta bandera puesta, un WM_MOUSEMOVE en la barra NO es una
       entrada del puntero: es el movimiento sintetico que Windows re-manda cada vez
       que la animacion del panel cambia que ventana hay debajo del cursor. Medido en
       Tools/toolchain_probe/win13/reentrada_probe.py rama 7. */

    BOOL MouseTracking;

    BOOL Animation;

    BOOL AutoHide;

    MFSTATE State;

    MFTHEME Theme;

    /* El encabezado que se pinta arriba de las filas. Nace vacio con el
     * ZeroMemory de MF_Reset(): sin texto no hay cabecera. */

    char Title[ MF_TITLE_LEN ];

    /* Estado de la busqueda por tipado que abre VK_F3 (MEDICION 29). Searching es
     * el modo -lo que se ve en el encabezado- y Search el texto acumulado en
     * minusculas, porque el caracter sale del VK de WM_KEYDOWN y ahi no hay
     * mayusculas sin consultar el estado de SHIFT. El filtro se aplica con Search
     * lleno haya o no modo: MF_EndSearch y MF_Hide vacian los dos juntos, asi que
     * un cierre del panel no puede dejar filas escondidas. */

    BOOL Searching;

    char Search[ MF_SEARCH_LEN ];

    /* Formato con el que la cabecera muestra la consulta mientras dura el modo
     * busqueda. Nace vacio con el ZeroMemory de MF_Reset() y MF_SearchLabel()
     * devuelve en ese caso la etiqueta de siempre, asi que una aplicacion que no
     * la setea pinta exactamente lo mismo que antes de que existiera el campo. */

    char SearchLabel[ MF_SEARCHLABEL_LEN ];

    MFITEM Items[ MF_MAX_ITEMS ];

    int ItemCount;

    /* Indice bajo el mouse, -1 si el mouse no esta sobre ningun item. */

    int HoverItem;

    /*
     * Caret del teclado: fila sobre la que actuan las flechas, -1 si todavia nadie
     * pulso una tecla de navegacion. Es OTRO indice, no el del hover, porque el mouse
     * ya tiene su resaltado y compartirlo haria que mover la mano sobre el panel le
     * moviera la seleccion al teclado. Con -1 no se pinta nada, asi que ninguna de las
     * sondas de pixeles anteriores (que nunca usan el teclado) ve filas nuevas.
     */

    int SelItem;

    /*
     * Oraculo de ruteo, no de semantica: el ultimo VK que un handler del core vio y
     * cuantos vio. Sirven para separar "la tecla no llego a la ventana enfocada" de
     * "llego y la maquina no hizo nada", que desde afuera se ven identicos. Se anotan
     * ANTES de cualquier guarda, igual que la linea SB-MOVE del log.
     */

    UINT LastKey;

    int KeyCount;

    /* Los mismos cuatro contadores, pero por VENTANA que los vio. KeyCount es la
     * suma y no dice cual de los dos handlers entr, y la tanda de win14 necesita
     * justo eso: MF_SIDEBAR es la enfocada del hilo segun GetGUIThreadInfo y ainasi
     * ninguna tecla mueve el caret, mientras que con MF_PANEL enfocada (MF_FOCUS)
     * la misma tecla entra. Separar "el WM_KEYDOWN nunca llego a la barra" de
     * "llego pero IsDialogMessage no lo despacho" necesita el conteo por ventana, y
     * el de WM_GETDLGCODE dice si el gestor de dialogos la esta consultando. */

    int SidebarKeys;

    int PanelKeys;

    int SidebarDlg;

    int PanelDlg;

    /* Los mismos contadores, pero de WM_CHAR. Un WM_KEYDOWN de la letra 'a' llega
     * igual que el de F3 y no dice que caracter es; el caracter -con acento, con
     * la distribucion del teclado- solo existe en WM_CHAR, asi que antes de atar la
     * busqueda por tipado hay que medir si ese mensaje siquiera entra a las ventanas
     * propias. LastChar es oraculo de entrega, no de semantica. */

    int SidebarChars;

    int PanelChars;

    UINT LastChar;

    /* La ventana que tenia el foco del hilo cuando MF_PANEL lo tomo. La anota el
     * WM_SETFOCUS del panel, que wParam trae justamente la que lo pierde, asi que
     * queda llena por cualquier via de entrada -el clic dentro del panel (MEDICION
     * 29) o el MF_FOCUS() de la sonda- y no hace falta una bandera de "reclamado".
     * MF_Hide la usa para devolver el foco solo si el panel lo sigue teniendo: si
     * ya se fue a otra parte, cerrarlo no tiene derecho a robarlo. Sin controles
     * propios en la ventana -los sujetos de win13 a win19- el foco ya era de la
     * flyout y este campo nunca se usa; con un EDITBOX enfocado (Demo\Tareas,
     * win20) es lo unico que devuelve la posibilidad de tipear a la app. */

    HWND hFocusBack;

} FLYOUT;

/*-------------------------------------------------------------*/
/*                      ESTADO GLOBAL                          */
/*-------------------------------------------------------------*/

/*
 * Unica instancia. La crea FLYOUT_INIT y la limpia FLYOUT_END,
 * por eso MF_GetFlyout() devuelve NULL cuando el flyout no esta
 * montado: quien acceda desde otro .c debe validar antes de usar.
 */

extern FLYOUT gFlyout;

/*
 * Ancho con el que nace el panel. Vale mientras el flyout no exista:
 * MF_Reset() lo copia al estado, asi que se puede fijar antes de
 * FLYOUT_INIT desde otro .c.
 */

extern int gPanelWidthDefault;

void MF_SetDefaultPanelWidth(
    int width );

/*
 * Devuelve NULL si el flyout no esta montado (antes de FLYOUT_INIT
 * o despues de FLYOUT_END).
 */

FLYOUT * MF_GetFlyout( void );

/* Cambia el ancho del panel en caliente. No-op si el flyout no
 * esta montado o el ancho no es positivo. */

void MF_SetPanelWidth(
    int width );

/*
 * Texto del encabezado del panel. Lo pone la aplicacion (con PANEL TITLE en
 * el DSL o con MF_TITLE() desde Harbour); el motor no tiene nombre propio que
 * anunciar, por eso MF_Reset() lo deja vacio y una cabecera vacia NO pinta
 * nada en la banda de arriba. MF_SetTitle() devuelve 1 si el texto cambio y
 * 0 si ya estaba igual; MF_Title() es la lectura, siempre una cadena
 * terminada en 0 (vacia sin flyout).
 */

int MF_SetTitle(
    const char * text );

const char * MF_Title( void );

/*
 * Etiqueta del modo busqueda: el formato (con %s donde va la consulta) que la
 * cabecera pinta mientras Searching esta en TRUE. Es el unico texto del motor
 * que se ve, y por eso es el unico que una aplicacion de otro idioma necesita
 * cambiar. MF_SetSearchLabel() devuelve 1 si el texto cambio y 0 si ya estaba
 * igual, si no hay flyout montado o si el formato no tiene %s (sin ese hueco no
 * hay forma de mostrar la consulta, y la etiqueta se descarta entera).
 * MF_SearchLabel() es la lectura efectiva: la etiqueta plantada, o la de siempre
 * si nadie planto ninguna.
 */

int MF_SetSearchLabel(
    const char * text );

const char * MF_SearchLabel( void );

/*-------------------------------------------------------------*/
/*                 MOSTRAR / OCULTAR EL PANEL                  */
/*-------------------------------------------------------------*/

/*
 * MF_ShowPanel() y MF_HidePanel() le piden a la MISMA maquina de estados que
 * mueve el mouse (MF_StartOpen / MF_StartClose), asi que abrir o cerrar desde
 * Harbour se desliza igual que pasar el puntero por la barra lateral. Cada una
 * devuelve 1 si arranco un movimiento y 0 si no hizo nada: sin flyout montado,
 * si el panel ya estaba en ese movimiento o, en el cierre, si el panel esta
 * fijado porque MF_StartClose() respeta el veto de Pinned.
 *
 * MF_PanelState() es el oraculo de la maquina: -1 sin flyout y si no, el
 * MFSTATE de arriba (0 HIDDEN, 1 OPENING, 2 VISIBLE, 3 CLOSING). MF_PanelX()
 * devuelve el PosX del panel, que es lo que permite probar que el estado y la
 * posicion no se contradicen; sin flyout devuelve MF_PANELX_NONE, un valor que
 * ninguna posicion real puede tomar porque el panel nunca esta a la izquierda
 * de -PanelWidth.
 */

#define MF_PANELX_NONE ( -999999 )

int MF_ShowPanel( void );

int MF_HidePanel( void );

int MF_PanelState( void );

int MF_PanelX( void );

/*-------------------------------------------------------------*/
/*                 API DE ITEMS (motor)                        */
/*-------------------------------------------------------------*/

/*
 * Los items viven dentro de gFlyout, y MF_Reset() limpia el estado,
 * asi que solo se pueden agregar CON el flyout montado: MF_AddItem()
 * devuelve -1 si el flyout no existe, si el texto es NULL/vacio o si
 * se lleno MF_MAX_ITEMS.
 */

int MF_AddItem(
    const char * text,
    int command );

/*
 * Igual que MF_AddItem pero ademas guarda el codeblock de accion.
 * action es un PHB_ITEM creado por quien llama (HB_FUNC( MF_ITEM )) con
 * hb_itemNew sobre el item del parametro: la referencia que esa copia
 * añade pasa a ser del arreglo, que es quien la libera al limpiar. Si el
 * alta falla, MF_AddItemEx devuelve -1 despues de liberar action, asi que
 * el llamador no debe tocarlo en ningún caso.
 */

int MF_AddItemEx(
    const char * text,
    int command,
    void * action );

/*
 * Alta una fila separador: mide MF_SEPARATOR_HEIGHT, no lleva texto ni
 * accion, y MF_ItemHitTest la salta, asi que no hace hover ni dispara.
 * level es la profundidad a la que lo declaro el DSL: no mueve el pintado
 * (la linea va de x=12 al borde derecho siempre), pero es lo que lo esconde
 * junto con el grupo cuando un ancestro se replega. Devuelve el indice de la
 * fila nueva o -1 si el flyout no esta montado o se lleno MF_MAX_ITEMS.
 */

int MF_AddSeparator(
    int level );

/*
 * Alta una fila de categoria: mide MF_CATEGORY_HEIGHT, lleva texto, no
 * lleva accion, y su indice entra en el arreglo igual que un item (o sea
 * MF_ItemHitTest la devuelve, y el click resulta inerte porque action es
 * NULL). level es la profundidad del arbol declarado por el DSL; solo
 * desplaza el texto en el pintado. Devuelve el indice o -1 si el flyout no
 * esta montado, si el texto viene vacio o si se lleno MF_MAX_ITEMS.
 */

int MF_AddCategory(
    const char * text,
    int level );

/*
 * Igual que MF_AddItemEx pero guardando la profundidad de la fila. Se usa
 * para los hijos de una categoria. level negativo o mayor que
 * MF_MAX_LEVELS se recorta al rango, porque el indentado se pinta con el
 * numero tal cual.
 */

int MF_AddItemLevel(
    const char * text,
    int command,
    void * action,
    int level );

/*
 * API de iconos. MF_IsIconName() es pura: no necesita el flyout montado, y por
 * eso el DSL puede validar toda la declaracion ANTES de FLYOUT_INIT, con el
 * mismo criterio de las guardas que cortan antes de tocar el core.
 */

int MF_IsIconName(
    const char * name );

/* Devuelve el glifo con el que la tabla resuelve el nombre, o 0 si el nombre no
 * esta. Sirve para medir que la fila dice el icono que declara, no solo que
 * pinta algo: un glifo equivocado tambien tiene tinta. */

unsigned short MF_IconGlyph(
    const char * name );

/* Escribe el nombre en la fila. Devuelve 1 si el indice existe, la fila no es
 * separador y el nombre esta en la tabla; 0 sin tocar nada en cualquier otro
 * caso (por eso un nombre no valido no deja fila a medio pintar). */

int MF_SetItemIcon(
    int itemIndex,
    const char * name );

/* Nombre guardado en la fila, o cadena vacia si el indice no existe o la fila
 * nacio sin icono. El arreglo es dueno de la memoria. */

const char * MF_ItemIcon(
    int itemIndex );

/*
 * API de repliegue. MF_SetExpanded() escribe solo sobre una fila de categoria
 * y devuelve 0 sin tocar nada en cualquier otro caso (indice fuera, separador
 * o ITEM), igual que MF_SetItemIcon(). MF_IsExpanded() devuelve el campo
 * guardado, -1 si el indice no existe: en un ITEM el valor es TRUE de fabrica
 * y no significa nada, asi que lo que se consulta es MF_RowVisible().
 */

int MF_SetExpanded(
    int itemIndex,
    BOOL expanded );

int MF_IsExpanded(
    int itemIndex );

int MF_ToggleExpanded(
    int itemIndex );

/* 1 si la fila entra en el recorrido de pintado, 0 si la esconde el repliegue
 * de algun ancestro. El criterio es el nivel declarado: con un grupo de nivel L
 * replegado, quedan ocultas las filas siguientes de nivel > L hasta la primera
 * de nivel <= L. Vale igual para los separadores porque guardan la profundidad
 * en la que el DSL los declaro (MF_AddSeparator), asi que un SEPARATOR al final
 * de un grupo se esconde con el grupo, y uno declarado despues de END CATEGORY
 * sigue visible aunque el grupo de adentro este replegado. */

int MF_RowVisible(
    int itemIndex );

/*
 * Ejecuta la accion del item si tiene codeblock; no hace nada si el
 * indice es invalido o si la accion es numerica. Devuelve 1 cuando corrio
 * un codeblock y 0 en cualquier otro caso. PanelProc lo llama en
 * WM_LBUTTONDOWN; esta expuesto para poder medirlo sin mouse.
 */

int MF_FireItem(
    int itemIndex );

void MF_ClearItems( void );

int MF_ItemCount( void );

/* Indice de la fila que ocupa el punto (x,y) en coordenadas de cliente
 * del panel; -1 si no hay ninguna. Las filas separador y la banda del
 * titulo devuelven -1, que es lo que las vuelve inertes al hover y al
 * click. */

int MF_ItemHitTest(
    int x,
    int y );

/* Rect de la fila en coordenadas del cliente del panel. Deja el RECT a
 * cero si el indice no existe. */

void MF_GetItemRect(
    int itemIndex,
    PRECT outRect );

/* Altura de la fila itemIndex: MF_SEPARATOR_HEIGHT si es separador,
 * MF_CATEGORY_HEIGHT si es categoria y MF_ITEM_HEIGHT en cualquier otro
 * caso; 0 si el indice no existe O si la fila esta oculta por el repliegue
 * de un ancestro, que es el unico seam que necesita el pintado y el hit-test
 * para saltarsela. */

int MF_ItemHeight(
    int itemIndex );

/* Y en la que arranca la fila itemIndex, acumulando las alturas de las
 * anteriores sobre MF_ITEMS_TOP menos el desplazamiento de la rueda
 * (ScrollY); MF_ITEMS_TOP - ScrollY si el indice no existe. */

int MF_ItemTop(
    int itemIndex );

/* Alto total del contenido visible apilado: MF_ITEMS_TOP mas la suma de
 * MF_ItemHeight() de todas las filas. Si supera el alto del cliente del panel,
 * algo no entra y la rueda tiene recorrido. */

int MF_ContentHeight( void );

#endif
