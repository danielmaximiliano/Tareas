/*
 * =====================================================================
 *
 * ModernFlyout
 *
 * FlyoutCore.c
 *
 * CORE V2
 *
 * =====================================================================
 */

#define _WIN32_WINNT 0x0601

#include <windows.h>
#include <commctrl.h>

#include <stdio.h>
#include <string.h>

#include "hbapi.h"
#include "hbvm.h"
#include "hbstack.h"
#include "hbapiitm.h"

#pragma comment(lib,"Comctl32.lib")

#include "FlyoutCore.h"

/*-------------------------------------------------------------*/
/*                ESTADO GLOBAL (definicion)                   */
/*-------------------------------------------------------------*/

FLYOUT gFlyout;

/*
 * Ancho con el que nace el panel. MF_Reset() lo aplica, por eso
 * se puede fijar ANTES de crear el flyout.
 */

int gPanelWidthDefault = MF_DEFAULT_WIDTH;

/*-------------------------------------------------------------*/
/*                    DECLARACIONES                            */
/*-------------------------------------------------------------*/

static void MF_Reset             ( void );

static void MF_RegisterClasses   ( void );

static void MF_UnregisterClasses ( void );

static void MF_CreateWindows     ( HWND );

static void MF_DestroyWindows    ( void );

static void MF_Resize            ( void );

static void MF_Show              ( void );

static void MF_Hide              ( void );

static void MF_RecortaHermanos   ( void );

static void MF_StartOpen         ( void );

static void MF_StartClose        ( void );

static void MF_MovePanel         ( int );

static void MF_DefaultTheme      ( void );

static void MF_PaintItems        ( HDC );

static void MF_ReleaseActions    ( void );

static int MF_AppendRow          ( const char *, int, void *, BOOL, BOOL, int );

static void MF_NoteKey           ( UINT );

static int MF_OwnerOf            ( int );

static int MF_GroupOwner         ( int );

static int MF_NextVisible        ( int );

static int MF_PrevVisible        ( int );

static int MF_FirstVisible       ( void );

static int MF_LastVisible        ( void );

static int MF_SetSel             ( int );

static void MF_ClampSel          ( void );

static void MF_ClampScroll       ( void );

static void MF_ScrollIntoView    ( int );

static void MF_ScrollBy          ( int );

static BOOL MF_CursorOverPanel   ( void );

static void MF_ActivateRow       ( int );

static void MF_KeyDownVk         ( UINT );

static void MF_BeginSearch       ( void );

static void MF_EndSearch         ( void );

static void MF_SearchKey         ( UINT );

static int  MF_MatchesRow        ( int );

static LRESULT CALLBACK SidebarProc(

        HWND,

        UINT,

        WPARAM,

        LPARAM );

static LRESULT CALLBACK PanelProc(

        HWND,

        UINT,

        WPARAM,

        LPARAM );

static LRESULT CALLBACK MainSubclass(

        HWND,

        UINT,

        WPARAM,

        LPARAM,

        UINT_PTR,

        DWORD_PTR );

/*-------------------------------------------------------------*/
/*                      RESET                                                         */
/*-------------------------------------------------------------*/

static void MF_Reset( void )
{

    /* Los codeblocks vivos son items con contador de referencias: el
     * ZeroMemory de abajo los dejaria colgados para siempre, asi que se
     * liberan ANTES de borrar el estado. */

    MF_ReleaseActions();

    ZeroMemory(

        &gFlyout,

        sizeof( gFlyout ) );

    gFlyout.SidebarWidth = MF_SIDEBAR_WIDTH;

    gFlyout.PanelWidth = gPanelWidthDefault;

    gFlyout.PosX = -gPanelWidthDefault;

    gFlyout.TargetX = MF_SIDEBAR_WIDTH;

    gFlyout.Animation = TRUE;

    gFlyout.AutoHide = TRUE;

    gFlyout.State = MF_STATE_HIDDEN;

    /* ItemCount ya queda en 0 por el ZeroMemory; HoverItem NO:
     * 0 significa "el item 0 esta bajo el mouse". */

    gFlyout.ItemCount = 0;

    gFlyout.HoverItem = -1;

    /* Idem con el caret del teclado: 0 seria "la fila 0 esta seleccionada"
     * y pintaria su cinta antes de que nadie pulse una flecha. */

    gFlyout.SelItem = -1;

    MF_DefaultTheme();

}

/*-------------------------------------------------------------*/

static void MF_DefaultTheme( void )
{

    gFlyout.Theme.clrSidebar  = RGB(55,90,170);

    gFlyout.Theme.clrPanel    = RGB(250,250,250);

    gFlyout.Theme.clrBorder   = RGB(220,220,220);

    gFlyout.Theme.clrText     = RGB(40,40,40);

    gFlyout.Theme.clrHover    = RGB(226,238,255);

    gFlyout.Theme.clrSelected = RGB(0,120,215);

    /* Los dos tintes de glifo quedan por debajo de 120 en los tres canales
     * por el predicado de tinta oscuro de las sondas (GLIFO_MAX = 120,
     * Tools\toolchain_probe\win11\icon_probe.py:188). El azul de acento del
     * sistema -clrSelected, RGB(0,120,215)- no sirve para un glifo porque su
     * canal azul sale del umbral y la fila dejaria de contar tinta. */

    gFlyout.Theme.clrIconCat  = RGB(0,60,115);

    gFlyout.Theme.clrIconItem = RGB(45,100,115);

}

/*-------------------------------------------------------------*/
/*                  REGISTRO DE CLASES                                    */
/*-------------------------------------------------------------*/

/* Las brushes de fondo de clase NO las copia RegisterClassExA ni las destruye
 * Windows: sin guardarlas se perdia una por registro, y si la clase ya existia
 * (FLYOUT_INIT tras FLYOUT_END en la misma sesion) el registro fallaba en
 * silencio y se perdia otra. Se crean una sola vez, se reutilizan y se liberan
 * en MF_UnregisterClasses(), que llama FLYOUT_END. Ojo: si entre dos ciclos
 * cambia el tema, la brush de clase conserva el color del primer registro. */

static HBRUSH s_hbrSidebar = NULL;
static HBRUSH s_hbrPanel   = NULL;

static void MF_RegisterClasses( void )
{
    WNDCLASSEXA wc;

    /* GetClassInfoExA evita registrar dos veces la misma clase (el segundo
     * RegisterClassExA fallaria con ERROR_CLASS_ALREADY_EXISTS y la brush
     * nueva quedaria perdida). */

    if( ! GetClassInfoExA(
                GetModuleHandle( NULL ),
                MF_CLASS_SIDEBAR,
                &wc ) )
    {
        ZeroMemory(
            &wc,
            sizeof( wc ) );

        wc.cbSize        = sizeof( wc );
        wc.style         = CS_HREDRAW | CS_VREDRAW;
        wc.hInstance     = GetModuleHandle( NULL );
        wc.hCursor       = LoadCursor(
                                NULL,
                                IDC_ARROW );

        if( s_hbrSidebar == NULL )
            s_hbrSidebar =
                CreateSolidBrush(
                    gFlyout.Theme.clrSidebar );

        wc.hbrBackground = s_hbrSidebar;

        wc.lpfnWndProc   = SidebarProc;

        wc.lpszClassName = MF_CLASS_SIDEBAR;

        RegisterClassExA(
            &wc );
    }

    if( ! GetClassInfoExA(
                GetModuleHandle( NULL ),
                MF_CLASS_PANEL,
                &wc ) )
    {
        ZeroMemory(
            &wc,
            sizeof( wc ) );

        wc.cbSize        = sizeof( wc );
        wc.style         = CS_HREDRAW | CS_VREDRAW;
        wc.hInstance     = GetModuleHandle( NULL );
        wc.hCursor       = LoadCursor(
                                NULL,
                                IDC_ARROW );

        if( s_hbrPanel == NULL )
            s_hbrPanel =
                CreateSolidBrush(
                    gFlyout.Theme.clrPanel );

        wc.hbrBackground = s_hbrPanel;

        wc.lpfnWndProc   = PanelProc;

        wc.lpszClassName = MF_CLASS_PANEL;

        RegisterClassExA(
            &wc );
    }
}

/*-------------------------------------------------------------*/

static void MF_UnregisterClasses( void )
{
    HINSTANCE hInst =
        GetModuleHandle( NULL );

    UnregisterClassA(
        MF_CLASS_SIDEBAR,
        hInst );

    UnregisterClassA(
        MF_CLASS_PANEL,
        hInst );

    if( s_hbrSidebar != NULL )
    {
        DeleteObject(
            s_hbrSidebar );

        s_hbrSidebar = NULL;
    }

    if( s_hbrPanel != NULL )
    {
        DeleteObject(
            s_hbrPanel );

        s_hbrPanel = NULL;
    }
}

/*-------------------------------------------------------------*/
/*                  CREACION DE VENTANAS                             */
/*-------------------------------------------------------------*/

static void MF_CreateWindows(
    HWND hMain )
{
    GetClientRect(
        hMain,
        &gFlyout.rcClient );

    gFlyout.hSidebar =
        CreateWindowExA(

            0,

            MF_CLASS_SIDEBAR,

            "",

            WS_CHILD |
            WS_VISIBLE |
            WS_CLIPSIBLINGS |
            WS_CLIPCHILDREN,

            0,
            0,

            gFlyout.SidebarWidth,

            gFlyout.rcClient.bottom,

            hMain,

            NULL,

            GetModuleHandle( NULL ),

            NULL );

    /* Veredicto del A/B medido en win14 (MEDICION 14), con el arnes ya corregido:
     * ruteo_probe.py dio 5/5 y key_probe.py 22/22 sobre el binario CON este estilo
     * (Key.exe sha256 f0ccc8b7ca4f1ae9, 10:21:28) y los MISMOS numeros sobre el
     * binario SIN el estilo, con el resto del codigo igual (Key.exe sha256
     * accbbdcfa3ae5887, 10:36:38). Logs: ruteo_run_m14ab_CON_*, ruteo_run_m14ab_SIN_*,
     * key_run_r15_crudo_*, key_run_m14ab_SIN_*. Re-medidos los dos sobre el
     * artefacto final con el estilo restaurado (Key.exe sha256 8c11f7c83ba4e9ba,
     * 10:38:50): ruteo_run_m14_final_* 5/5 y key_run_m14_final_* 22/22.
     * El estilo hace que el gestor de dialogos descienda a los HIJOS de la ventana
     * cuando busca quien responde por el foco, y la ventana del panel no tiene
     * ningun hijo: no puede ser el gate de nada. Se queda como estaba. */

    gFlyout.hPanel =
        CreateWindowExA(

            WS_EX_CONTROLPARENT,

            MF_CLASS_PANEL,

            "",

            WS_CHILD |
            WS_CLIPSIBLINGS |
            WS_CLIPCHILDREN,

            -gFlyout.PanelWidth,

            0,

            gFlyout.PanelWidth,

            gFlyout.rcClient.bottom,

            hMain,

            NULL,

            GetModuleHandle( NULL ),

            NULL );

    gFlyout.PosX = -gFlyout.PanelWidth;

    SetWindowPos(

        gFlyout.hSidebar,

        HWND_TOP,

        0,

        0,

        0,

        0,

        SWP_NOSIZE |
        SWP_NOACTIVATE );

    ShowWindow(

        gFlyout.hPanel,

        SW_HIDE );
}

/*-------------------------------------------------------------*/

static void MF_DestroyWindows( void )
{
    if( IsWindow( gFlyout.hPanel ) )
    {
        DestroyWindow(
            gFlyout.hPanel );

        gFlyout.hPanel = NULL;
    }

    if( IsWindow( gFlyout.hSidebar ) )
    {
        DestroyWindow(
            gFlyout.hSidebar );

        gFlyout.hSidebar = NULL;
    }
}

/*-------------------------------------------------------------*/

static void MF_MovePanel(
    int positionX )
{
    gFlyout.PosX = positionX;

    if( IsWindow( gFlyout.hPanel ) )
    {
        MoveWindow(

            gFlyout.hPanel,

            gFlyout.PosX,

            0,

            gFlyout.PanelWidth,

            gFlyout.rcClient.bottom,

            TRUE );
    }
}

/*-------------------------------------------------------------*/

static void MF_Resize( void )
{
    if( !IsWindow( gFlyout.hMain ) )
        return;

    GetClientRect(

        gFlyout.hMain,

        &gFlyout.rcClient );

    /* Con la ventana achicada, el tope del scroll cambia: sin esto la rueda
     * podria dejar el contenido desplazado mas alla de lo que el cliente nuevo
     * puede mostrar, y la ultima fila volveria a cortarse por arriba. */

    MF_ClampScroll();

    if( IsWindow( gFlyout.hSidebar ) )
    {
        MoveWindow(

            gFlyout.hSidebar,

            0,

            0,

            gFlyout.SidebarWidth,

            gFlyout.rcClient.bottom,

            TRUE );
    }

    if( IsWindow( gFlyout.hPanel ) )
    {
        MoveWindow(

            gFlyout.hPanel,

            gFlyout.PosX,

            0,

            gFlyout.PanelWidth,

            gFlyout.rcClient.bottom,

            TRUE );
    }
}

/*-------------------------------------------------------------*/
/*          INSTRUMENTO TEMPORAL DE DIAGNOSTICO                */
/*-------------------------------------------------------------*/

/*
 * Tanda de re-entrada del hover, 2026-10-20. La sonda
 * Tools/toolchain_probe/win13/reentrada_probe.py midio (rama 6, 18:06:42) que con
 * el cursor aparcado dentro de MF_SIDEBAR, y SIN un solo SetCursorPos, el panel
 * vuelve a abrir en el mismo asentamiento del cierre: la ventana del panel pasa
 * escondida UNA muestra de 172, o sea <=4 ms entre el SW_HIDE de MF_Hide() y el
 * SW_SHOW de la reapertura. Tambien midio que la hipotesis del barrido era falsa:
 * el rect del panel cubre el punto en 91 de 172 muestras pero el z-order de hijos
 * es estable MF_SIDEBAR>Static>MF_PANEL>Static, asi que la barra nunca queda
 * tapada y WindowFromPoint nunca contesta MF_PANEL.
 *
 * Lo unico que falta es que mensaje entra por SidebarProc, y eso solo se ve desde
 * dentro: MF_StartOpen() tiene tres llamamientos en el fuente (WM_MOUSEMOVE,
 * WM_LBUTTONDOWN y MF_ShowPanel) y desde fuera no se puede saber cual fue. Este
 * bloque escribe al lado del ejecutable, en sidebar_diag.log, una linea por cada
 * punto de interes. Se apaga con MF_DIAG 0 y se quita cuando la re-entrada este
 * arreglada y medida.
 *
 * APAGADO el 2026-10-20 (21:0x), despues de medir la re-entrada: las ramas 8 y 9
 * de Tools/toolchain_probe/win13/reentrada_probe.py leen este log, asi que con 0
 * quedan SIN INSTRUMENTO y no cuentan. Volviendo a 1 se vuelven a medir solas.
 */

#define MF_DIAG 0

#if MF_DIAG

static void MF_Diag(
    const char * etiqueta,
    DWORD        msg,
    DWORD        flags,
    int          x,
    int          y )
{
    char   ruta[ MAX_PATH ];
    char   linea[ 160 ];
    char * barra;
    DWORD  escritos;
    HANDLE archivo;

    if( GetModuleFileNameA(
            NULL,
            ruta,
            MAX_PATH ) == 0 )
    {
        return;
    }

    barra = strrchr(
                ruta,
                '\\' );

    if( barra == NULL )
        return;

    strcpy(
        barra + 1,
        "sidebar_diag.log" );

    archivo = CreateFileA(
                    ruta,
                    GENERIC_WRITE,
                    FILE_SHARE_READ,
                    NULL,
                    OPEN_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL,
                    NULL );

    if( archivo == INVALID_HANDLE_VALUE )
        return;

    SetFilePointer(
        archivo,
        0,
        NULL,
        FILE_END );

    sprintf(
        linea,
        "%s tick=%lu msg=%lu flags=%lu x=%d y=%d estado=%d posx=%d\r\n",
        etiqueta,
        GetTickCount(),
        msg,
        flags,
        x,
        y,
        (int) gFlyout.State,
        gFlyout.PosX );

    WriteFile(
        archivo,
        linea,
        (DWORD) strlen(
                    linea ),
        &escritos,
        NULL );

    CloseHandle(
        archivo );
}

#else

#define MF_Diag( etiqueta, msg, flags, x, y )

#endif

/*-------------------------------------------------------------*/
/*               CAMBIO DE ESTADOS                                             */
/*-------------------------------------------------------------*/

static void MF_Show( void )
{
    if( gFlyout.State == MF_STATE_VISIBLE )
        return;

    gFlyout.State = MF_STATE_VISIBLE;

    gFlyout.Visible = TRUE;

    MF_Diag(
        "SHOW",
        0,
        0,
        0,
        0 );

    ShowWindow(

        gFlyout.hPanel,

        SW_SHOW );

    SetWindowPos(

        gFlyout.hPanel,

        HWND_TOP,

        gFlyout.SidebarWidth,

        0,

        0,

        0,

        SWP_NOSIZE |
        SWP_NOACTIVATE );
}

/*-------------------------------------------------------------*/

static void MF_Hide( void )
{
    if( gFlyout.State == MF_STATE_HIDDEN )
        return;

    gFlyout.State = MF_STATE_HIDDEN;

    gFlyout.Visible = FALSE;

    /* MEDICION 29: el foco se devuelve ANTES del SW_HIDE. Al ocultarse una ventana
       con el foco, Windows se lo pasa al padre y el EDITBOX de la aplicacion queda
       sin caret ni teclado; devolverlo despues ya no repara el estado que ve la app.

       Solamente cuando el panel lo sigue teniendo: si el foco se fue a otra ventana
       -el usuario clickeo otro control, otra aplicacion- cerrar el flyout no tiene
       derecho a arrancarlo de alli. */

    if( GetFocus() == gFlyout.hPanel )
    {
        if( IsWindow( gFlyout.hFocusBack ) )
        {
            SetFocus(
                gFlyout.hFocusBack );
        }

        gFlyout.hFocusBack = NULL;
    }

    ShowWindow(

        gFlyout.hPanel,

        SW_HIDE );

    gFlyout.PosX = -gFlyout.PanelWidth;

    /* El filtro no sobrevive al cierre: al reabrir, la lista tiene que estar
       entera y la cabecera otra vez la de la aplicacion, sin que nadie tenga
       que acordarse de apagar la busqueda. */

    gFlyout.Searching = FALSE;

    gFlyout.Search[ 0 ] = 0;

    MF_Diag(
        "HIDE",
        0,
        0,
        0,
        0 );
}

/*-------------------------------------------------------------*/
/*                  APERTURA / CIERRE                                       */
/*-------------------------------------------------------------*/

/*
 * MEDICION 35 (2026-11-04): arreglo de RAIZ del rayado vertical del fondo sobre
 * el menu abierto (opcion 2 del contrato; la opcion 1, el repintado al cerrar la
 * apertura, sigue puesta y es la que repara los controles creados despues).
 *
 * Que pasa: cada paso de la animacion cubre MF_SPEED = 24 px y el formulario
 * invalida en la ventana raiz la franja que el panel acaba de cubrir. Un hermano
 * del panel que solapa esa franja y que NO tiene WS_CLIPSIBLINGS se repinta
 * ENCIMA del menu, con su borrado de fondo, y deja bandas del ancho exacto de
 * MF_SPEED. El IMAGE de HMG es un Static con estilo 0x5000000E: ese bit no esta.
 *
 * Medido antes de escribir esto, con el arnes
 * %TEMP%\ModernFlyout\Tareas\rayas_clip_probe2.py:
 *   - repintar SOLO el Static sobre el panel ya limpio -> 33 bandas, 4 de 11
 *     filas rayadas;
 *   - dar el estilo sin SWP_FRAMECHANGED -> sigue rayado (el clip no se reaplica,
 *     la primera tanda por eso dio falso negativo);
 *   - dar el estilo CON SWP_FRAMECHANGED (0x0020) -> cero bandas en los cuatro
 *     escenarios, y el resto del cliente queda intacto.
 *
 * Por que aca y no en FLYOUT_INIT: los controles de la aplicacion se crean
 * cuando el IDE/HMG arma la ventana, y pueden crearse despues del flyout o con
 * el panel ya cerrado. El censo es una pasada de EnumChildWindows por apertura;
 * el SetWindowPos solo corre en los que todavia no tienen el estilo, o sea una
 * vez por ventana en toda la vida del panel.
 *
 * Por que el censo NO filtra por la banda del panel: medido con
 * %TEMP%\ModernFlyout\Tareas\clip_live_poll.py, el Static del IMAGE del demo es
 * una ventana de area CERO (218,105..218,105) en el momento del primer hover y
 * HMG la agranda a 250x250 despues. Un filtro geometrico en la apertura la
 * dejaba afuera y el rayado seguia igual. Se aplica el estilo a toda ventana
 * hija visible que no lo tenga: es el estilo que Windows ya le pone a la
 * mayoria de los controles y la alternativa es pintar encima del menu.
 *
 * Que toca: ventanas de la aplicacion. Eso es lo que cuesta esta opcion y lo
 * que se acepto. No muta geometry, ni z-order, ni foco (SWP_NOZORDER) y no
 * mueve ni redimensiona nada.
 */

typedef struct {

    HWND hPanel;
    HWND hSidebar;

} MF_HERMANO;


static BOOL CALLBACK MF_RecortaUnHermano(
    HWND   hwnd,
    LPARAM lParam )
{
    MF_HERMANO * p =
        ( MF_HERMANO * ) lParam;

    LONG_PTR estilo;

    if( hwnd == p->hPanel || hwnd == p->hSidebar )
        return TRUE;

    estilo =
        GetWindowLongPtrA(
            hwnd,
            GWL_STYLE );

    if( ! ( estilo & WS_CHILD ) )
        return TRUE;

    /* Las dos ventanas del motor ya nacen con el estilo; las demas son las
       hermanas de la aplicacion, que son las que pueden pintar encima. */

    if( estilo & WS_CLIPSIBLINGS )
        return TRUE;

    if( ! IsWindowVisible( hwnd ) )
        return TRUE;

    SetWindowLongPtrA(
        hwnd,
        GWL_STYLE,
        estilo | WS_CLIPSIBLINGS );

    /* Sin la FRAMECHANGED el cambio de estilo no surte efecto: Windows no
       re-calcula la region de recorte de la ventana. */

    SetWindowPos(
        hwnd,
        NULL,
        0,
        0,
        0,
        0,
        SWP_NOSIZE   |
        SWP_NOMOVE   |
        SWP_NOZORDER |
        SWP_FRAMECHANGED );

    return TRUE;
}


static void MF_RecortaHermanos( void )
{
    MF_HERMANO h;

    if( ! IsWindow( gFlyout.hMain ) ||
        ! IsWindow( gFlyout.hPanel ) )
    {
        return;
    }

    h.hPanel   = gFlyout.hPanel;
    h.hSidebar = gFlyout.hSidebar;

    EnumChildWindows(
        gFlyout.hMain,
        MF_RecortaUnHermano,
        ( LPARAM ) &h );
}

/*-------------------------------------------------------------*/

static void MF_StartOpen( void )
{
    /* El auto-ocultado lo arma el WM_MOUSELEAVE del panel y solo lo desarmaba
     * el WM_MOUSEMOVE del panel: si el cursor pasaba del panel a la barra con
     * el panel ya visible, el timer seguia vivo y a los 800 ms cerraba el
     * panel con el cursor quieto sobre la franja, que no reabria hasta salir
     * y volver a entrar. Va ANTES de las guardas de estado porque justo en
     * MF_STATE_VISIBLE es donde se da el caso (matar un timer inexistente es
     * inofensivo). */

    KillTimer(
        gFlyout.hMain,
        MF_TIMER_AUTOHIDE );

    if( gFlyout.State == MF_STATE_VISIBLE )
        return;

    if( gFlyout.State == MF_STATE_OPENING )
        return;

    MF_Diag(
        "STARTOPEN",
        0,
        0,
        0,
        0 );

    KillTimer(
        gFlyout.hMain,
        MF_TIMER_ANIMATE );

    MF_RecortaHermanos();

    ShowWindow(
        gFlyout.hPanel,
        SW_SHOW );

    gFlyout.State = MF_STATE_OPENING;

    SetTimer(
        gFlyout.hMain,
        MF_TIMER_ANIMATE,
        10,
        NULL );
}

/*-------------------------------------------------------------*/

static void MF_StartClose( void )
{
    if( gFlyout.Pinned )
        return;

    if( gFlyout.State == MF_STATE_HIDDEN )
        return;

    if( gFlyout.State == MF_STATE_CLOSING )
        return;

    KillTimer(
        gFlyout.hMain,
        MF_TIMER_ANIMATE );

    gFlyout.State = MF_STATE_CLOSING;

    SetTimer(
        gFlyout.hMain,
        MF_TIMER_ANIMATE,
        10,
        NULL );
}

/*-------------------------------------------------------------*/
/*                  TECLADO DEL REPLIEGUE                                      */
/*-------------------------------------------------------------*/

/*
 * Medido antes de escribir esto en Tools/toolchain_probe/win14/focus_probe.py
 * (focus_run_m14c_222131.log, 6/6): al arrancar, el foco del hilo de la app YA
 * es MF_SIDEBAR; un clic real dentro del panel no se lo lleva; ocho teclas
 * inyectadas de verdad no mueven nada; y el canal de inyeccion si llega (el
 * EDIT que levanta el propio arnes recibi 'hola'). O sea la entrada de teclado
 * no habia que inventarla: entraba por la barra y DefWindowProc la tiraba. De
 * ahi que el handler este en las DOS ventanas y no solo en el panel, que es la
 * que se ve.
 *
 * El arbol de diseno (FlyoutKeyboard.c) tiene la misma navegacion, pero ahi
 * MF_KeyExpand (238) y MF_KeyCollapse (254) son stubs vacios y el archivo nunca
 * compila, asi que la semantica de VK_LEFT/VK_RIGHT es la que declara el DSL de
 * MEDICION 10: la flecha manda sobre el caret de teclado (SelItem), no sobre el
 * hover del mouse, y lo que pliega o despliega es el grupo dueno de la fila
 * bajo el caret.
 */

/* Oraculo de ruteo. Se anota antes de cualquier guarda, para que desde afuera
   "la tecla no llego a esta ventana" y "llego y el estado la ignoraba" no se
   vean iguales. */

static void MF_NoteKey(
    UINT vk )
{
    gFlyout.LastKey = vk;

    gFlyout.KeyCount++;
}

/*
 * La categoria que envuelve a la fila: en un recorrido pre-order el padre es la
 * primera fila anterior de nivel menor. -1 si la fila cuelga de la raiz, o si el
 * nivel anterior no es categoria (un ITEM dentro de un ITEM, que el DSL no
 * declara).
 */

static int MF_OwnerOf(
    int index )
{
    int level;

    if( index < 0 || index >= gFlyout.ItemCount )
        return -1;

    level = gFlyout.Items[ index ].level;

    while( index > 0 )
    {

        index--;

        if( gFlyout.Items[ index ].level < level )
        {

            if( gFlyout.Items[ index ].Category )
                return index;

            return -1;
        }
    }

    return -1;
}

/* El grupo al que una flecha horizontal puede alcanzar desde esta fila: ella
 * misma si es categoria, si no la categoria que la envuelve. */

static int MF_GroupOwner(
    int index )
{
    if( index >= 0 && index < gFlyout.ItemCount &&
        gFlyout.Items[ index ].Category )
    {

        return index;
    }

    return MF_OwnerOf( index );
}

/* Siguiente fila navegable despues de index: visible y con texto. Sin
 * envoltura, igual que NextVisible en FlyoutKeyboard.c:301-335. Con index = -1
 * (todavia nadie pulso una flecha) arranca desde la primera. */

static int MF_NextVisible(
    int index )
{
    int i;

    for( i = index + 1; i < gFlyout.ItemCount; i++ )
    {

        if( !MF_RowVisible( i ) )
            continue;

        if( gFlyout.Items[ i ].Separator )
            continue;

        return i;
    }

    return -1;
}

/* Anterior navegable, el espejo de arriba. Con index = -1 no hay anterior:
 * FlyoutKeyboard.c:341 devolvia 0, que en un arbol ya seleccionado dejaba el
 * caret donde estaba y en uno vacio pintaba una fila que no existe. */

static int MF_PrevVisible(
    int index )
{
    int i;

    for( i = index - 1; i >= 0; i-- )
    {

        if( !MF_RowVisible( i ) )
            continue;

        if( gFlyout.Items[ i ].Separator )
            continue;

        return i;
    }

    return -1;
}

/* Primera y ultima fila navegable del arbol completo. */

static int MF_FirstVisible( void )
{
    return MF_NextVisible( -1 );
}

static int MF_LastVisible( void )
{
    int i;

    for( i = gFlyout.ItemCount - 1; i >= 0; i-- )
    {

        if( !MF_RowVisible( i ) )
            continue;

        if( gFlyout.Items[ i ].Separator )
            continue;

        return i;
    }

    return -1;
}

/* Escribe el caret y repinta. Devuelve 0 sin tocar nada si la fila no se puede
 * navegar, que es lo que hace inerte una tecla sobre un separador. */

static int MF_SetSel(
    int index )
{
    if( index < 0 || index >= gFlyout.ItemCount )
        return 0;

    if( !MF_RowVisible( index ) || gFlyout.Items[ index ].Separator )
        return 0;

    if( gFlyout.SelItem == index )
        return 1;

    gFlyout.SelItem = index;

    /* El caret puede moverse a una fila que hoy esta fuera de la ventana de
     * filas (rueda usada, o ventana baja). Sin esto la navegacion por teclado
     * sigue el mismo defecto V1 que arregla la rueda. */

    MF_ScrollIntoView( index );

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );
    }

    return 1;
}

/* El caret no puede quedar senalando una fila que dejo de existir a la vista.
 * MEDICION 31 (opcion 1) deja de soltarlo: en vez de dejarlo en -1 lo re-planta en
 * la primera navegable, porque con el caret suelto el filtro dejaba la lista sin
 * cinta y el VK_RETURN inerte (win20/caret_search_probe.py). -1 sigue siendo el
 * resultado cuando no queda nada navegable. */

static void MF_ClampSel( void )
{
    int destino;

    if( gFlyout.SelItem < 0 )
        return;

    if( MF_RowVisible( gFlyout.SelItem ) &&
        !gFlyout.Items[ gFlyout.SelItem ].Separator )
        return;

    /* MF_FirstVisible ya salta separadores y ya devuelve -1 con el arbol vacío,
       que es el unico caso en el que la ausencia de cinta es correcta. */

    destino = MF_FirstVisible();

    gFlyout.SelItem = destino;

    /* El re-apuntado puede caer fuera de la ventana de filas (el filtro dejo de
       coincidir con lo que estaba arriba): es el mismo defecto V1 que arregla la
       rueda y que MF_SetSel cuida desde MEDICION 10. */

    if( destino >= 0 )
        MF_ScrollIntoView( destino );

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );
    }
}

/*
 * La accion de una fila, la misma para el mouse y para VK_RETURN: una categoria
 * alterna su repliegue, cualquier otra fila dispara su codeblock. PanelProc la
 * usaba a mano en WM_LBUTTONDOWN; compartir la funcion es lo que garantiza que
 * entrar con el teclado no pueda significar otra cosa que entrar con el clic.
 */

static void MF_ActivateRow(
    int index )
{
    if( index < 0 || index >= gFlyout.ItemCount )
        return;

    if( gFlyout.Items[ index ].Category )
        MF_ToggleExpanded( index );
    else
        MF_FireItem( index );
}

/*
 * Que le dice la ventana enfocada al gestor de dialogos de HMG. El bucle de
 * c_windows.c reparte el WM_KEYDOWN con IsDialogMessage( GetActiveWindow() )
 * ANTES de DispatchMessage (C:\hmg.3.6\source\c_windows.c:108 y :141) y el
 * gestor se queda con los item messages - flechas y RETURN - si nadie los
 * pide. Medido en win14/key_probe.py:
 *
 *   key_run_console_225511.log  sin este handler:  las flechas FALLO con el
 *                               conteo clavado en 0 y HOME/END verdes (no son
 *                               item messages, el gestor los escupia).
 *   key_run_console_2308*.log   con DLGC_WANTARROWS devuelto PARA TODA consulta:
 *                               HOME y END se murieron tambien. El gestor toma
 *                               posesion del mensaje en cuanto el codigo es
 *                               distinto de cero y solo lo re-entrega si la
 *                               tecla consultada esta pedida.
 *
 * De ahi que se responda por tecla: la consulta trae el VK en wParam y lo que
 * no se reclama devuelve 0, que es el codigo que ya tenia la ventana antes de
 * este core. TAB sigue sin tocar.
 *
 * WIN19 PROBO EL RECLAMO DE CARACTERES Y NO SIRVE: con el bloque default
 * devolviendo DLGC_WANTCHARS para 0x30-0x39 y 0x41-0x5A, la racha h-o-l-a dio los
 * MISMOS numeros que sin reclamo (sbk +4, sbd +12, sbc +0, lch sin tocar), o sea
 * WM_CHAR no nace en estas ventanas y la busqueda tiene que leer el VK del
 * WM_KEYDOWN. El reclamo se quito porque no cambiaba nada medible.
 */

static UINT MF_DlgCodeFor(
    UINT vk )
{
    switch( vk )
    {
        case VK_UP:
        case VK_DOWN:
        case VK_LEFT:
        case VK_RIGHT:
        {
            return DLGC_WANTARROWS;
        }

        case VK_RETURN:
        {
            /* DLGC_WANTMESSAGE por tecla, no DLGC_WANTALLKEYS: lo que vive debajo
               de RETURN es MF_ActivateRow, la misma accion del clic. */

            return DLGC_WANTARROWS | DLGC_WANTMESSAGE;
        }

        case VK_ESCAPE:
        {
            /* Medido en win19/escape_gate.py sobre el core sin este reclamo: la
               consulta del gestor sube sbd y SidebarProc no ve el mensaje (sbk +0,
               n +0), o sea IsDialogMessage se queda con ESC para mandar IDCANCEL. */

            return DLGC_WANTALLKEYS;
        }

        default:
        {
            return 0;
        }
    }
}

/*
 * La busqueda por tipado que abre VK_F3 (MEDICION 29).
 *
 * El arbol de diseno (Source/FlyoutSearch.c, linaje SDK que nunca compilo contra
 * este core) la escriyo sobre WM_CHAR. Ese mensaje no existe para las ventanas
 * propias: win19/char_gate.py midio la racha h-o-l-a con sbk +4 y sbc +0, y los
 * mismos numeros con el bloque default de MF_DlgCodeFor reclamando DLGC_WANTCHARS.
 * O sea el caracter se saca del VK del WM_KEYDOWN, y de ahi el alfabeto acotado:
 * A-Z y 0-9 son los VK que tienen caracter sin ambiguedad de distribucion y sin
 * choque con las teclas de navegacion. Los acentos quedan afuera a proposito.
 */

static int MF_StrContainsI(
    const char * texto,
    const char * aguja )
{
    int i;
    int j;
    char a;

    if( aguja[ 0 ] == 0 )
        return 1;

    for( i = 0; texto[ i ] != 0; i++ )
    {
        for( j = 0; ; j++ )
        {
            if( aguja[ j ] == 0 )
                return 1;

            a = texto[ i + j ];

            if( a >= 'A' && a <= 'Z' )
                a = ( char ) ( a + 0x20 );

            if( a != aguja[ j ] )
                break;
        }
    }

    return 0;
}

static int MF_MatchesRow(
    int index )
{
    if( gFlyout.Search[ 0 ] == 0 )
        return 1;

    if( index < 0 || index >= gFlyout.ItemCount )
        return 1;

    /* Un separador no tiene texto que cotejar: mientras hay busqueda, desaparece,
       que es lo que hace la lista leible. Con la consulta vacia vuelve. */

    if( gFlyout.Items[ index ].Separator )
        return 0;

    return MF_StrContainsI( gFlyout.Items[ index ].text, gFlyout.Search );
}

static void MF_RepaintPanel( void )
{
    if( IsWindow( gFlyout.hPanel ) )
    {
        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );
    }
}

static void MF_BeginSearch( void )
{
    gFlyout.Searching = TRUE;

    gFlyout.Search[ 0 ] = 0;

    MF_RepaintPanel();
}

static void MF_EndSearch( void )
{
    gFlyout.Searching = FALSE;

    gFlyout.Search[ 0 ] = 0;

    /* Primero se suelta el filtro y despues se aprieta el caret: al reves, una fila
       que la busqueda escondia se suelta con el caret arriba y el pintado no la
       vuelve a mostrar. */

    MF_ClampSel();

    /* MEDICION 31 (opcion 1): el desfiltrado no deja la lista sin caret. Si la
       ultima consulta no coincidia con nada, clampear no encuentra fila que soltar
       (SelItem ya era -1) y la cinta seguiria apagada sobre un arbol completo. */

    if( gFlyout.SelItem < 0 )
        MF_SetSel( MF_FirstVisible() );

    MF_RepaintPanel();
}

/* El digito o la letra que corresponde al VK, en minuscula, o 0 si el VK no es
   caracter de busqueda. */

static char MF_SearchChar(
    UINT vk )
{
    if( vk >= 0x41 && vk <= 0x5A )
        return ( char ) ( vk + 0x20 );

    if( vk >= 0x30 && vk <= 0x39 )
        return ( char ) vk;

    return 0;
}

static void MF_SearchKey(
    UINT vk )
{
    char ch;
    int len;

    if( !gFlyout.Searching )
        return;

    if( vk == VK_BACK )
    {
        len = lstrlenA( gFlyout.Search );

        /* Retroceso sobre la consulta vacia: sale del modo en vez de quedarse
           haciendo nada, que es lo que hace el tipado de Explorer. */

        if( len == 0 )
        {
            MF_EndSearch();
            return;
        }

        gFlyout.Search[ len - 1 ] = 0;
    }
    else
    {
        ch = MF_SearchChar( vk );

        if( ch == 0 )
            return;

        len = lstrlenA( gFlyout.Search );

        if( len >= MF_SEARCH_LEN - 1 )
            return;

        gFlyout.Search[ len ] = ch;

        gFlyout.Search[ len + 1 ] = 0;
    }

    MF_ClampSel();

    /* MEDICION 31 (opcion 1): el caret sigue a las coincidencias, no se queda
       suelto. Hace falta aparte del re-apuntado de MF_ClampSel porque clampear sale
       temprano cuando SelItem ya era -1, y ahi el arbol SI puede tener coincidencias
       (la consulta anterior no coincidia con nada). MF_ClampSel no puede tratar el
       -1 aca mismo: el repliegue pedido desde Harbour sobre un arbol al que nadie
       le puso caret tiene que seguir dejando la cinta apagada. */

    if( gFlyout.SelItem < 0 )
        MF_SetSel( MF_FirstVisible() );

    MF_RepaintPanel();
}

/*
 * El cuerpo del teclado. VK_ESCAPE cierra el panel (primero deshace la busqueda,
 * despues el panel) y VK_F3 abre la busqueda por tipado; las letras y los digitos
 * alimentan esa consulta cuando el modo esta puesto.
 */

static void MF_KeyDownVk(
    UINT vk )
{
    int caret;
    int owner;
    int target;

    MF_NoteKey( vk );

    /* ESC antes de la guarda de estado: con el panel abriendose tambien tiene que
       cerrar, y MF_StartClose ya se abstiene si esta fijado, cerrado o cerrandose. */

    if( vk == VK_ESCAPE )
    {
        if( gFlyout.Searching )
            MF_EndSearch();
        else
            MF_StartClose();

        return;
    }

    /* Con el panel cerrado no hay arbol que navegar. La tecla igual quedo
       anotada arriba: es lo que permite distinguir, desde afuera, "llego y la
       guardada del estado la rechazo" de "no llego a esta ventana". */

    if( gFlyout.State != MF_STATE_VISIBLE )
        return;

    target = -1;

    switch( vk )
    {
        case VK_DOWN:
            target = MF_NextVisible( gFlyout.SelItem );
            break;

        case VK_UP:
            target = MF_PrevVisible( gFlyout.SelItem );
            break;

        case VK_HOME:
            target = MF_FirstVisible();
            break;

        case VK_END:
            target = MF_LastVisible();
            break;

        case VK_RETURN:
            MF_ActivateRow( gFlyout.SelItem );
            MF_ClampSel();
            break;

        case VK_F3:
            MF_BeginSearch();
            break;

        case VK_LEFT:
        {
            caret = gFlyout.SelItem;

            if( caret < 0 )
                break;

            /* Categoria ya replegada: la flecha escapa al ancestro, que es lo
               que hace util el repliegue - se sube por el arbol en vez de
               clavarse. */

            if( gFlyout.Items[ caret ].Category &&
                !gFlyout.Items[ caret ].expanded )
            {

                target = MF_OwnerOf( caret );
                break;
            }

            owner = MF_GroupOwner( caret );

            if( owner < 0 )
                break;

            /* MF_SetExpanded ya suelta el caret si la fila donde estaba quedo
               oculta, por eso aqui hace falta solo re-estacionarlo. */

            MF_SetExpanded( owner, FALSE );

            MF_SetSel( owner );
            break;
        }

        case VK_RIGHT:
        {
            caret = gFlyout.SelItem;

            if( caret < 0 )
                break;

            if( gFlyout.Items[ caret ].Category )
            {

                if( !gFlyout.Items[ caret ].expanded )
                {

                    MF_SetExpanded( caret, TRUE );

                    MF_SetSel( caret );

                    break;
                }

                /* Abierta: el caret baja al primer hijo, y solo si de verdad
                   hay un escalon de por medio. Una categoria terminal abierta
                   no mueve nada. */

                target = MF_NextVisible( caret );

                if( target >= 0 &&
                    gFlyout.Items[ target ].level <=
                        gFlyout.Items[ caret ].level )
                {

                    target = -1;
                }

                break;
            }

            owner = MF_OwnerOf( caret );

            if( owner >= 0 && !gFlyout.Items[ owner ].expanded )
            {

                MF_SetExpanded( owner, TRUE );

                MF_SetSel( owner );
            }
            break;
        }

        default:
            /* Letras, digitos y retroceso: MF_SearchKey se abstiene si la busqueda
               no esta abierta, asi que fuera del modo ninguna tecla desconocida
               mueve el arbol. */

            MF_SearchKey( ( UINT ) vk );
            break;
    }

    if( target >= 0 )
        MF_SetSel( target );
}

/*-------------------------------------------------------------*/
/*                  SIDEBAR PROC                                               */
/*-------------------------------------------------------------*/

static LRESULT CALLBACK SidebarProc(
    HWND hWnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam )
{
    switch( msg )
    {
        case WM_MOUSEMOVE:
        {
            MF_Diag(
                "SB-MOVE",
                (DWORD) msg,
                (DWORD) wParam,
                (int) (short) LOWORD( lParam ),
                (int) (short) HIWORD( lParam ) );

            /*
             * Re-entrada. Windows re-manda un WM_MOUSEMOVE a la barra cada vez que
             * la animacion del panel cambia que ventana hay debajo del cursor, o sea
             * con el puntero QUIETO y sin ninguna entrada de mouse. Medido en
             * win13/reentrada_probe.py rama 7: la unica linea del log con estado 0
             * es 'msg=512 flags=0 x=28 y=200' en el punto aparcado, y su STARTOPEN
             * cae en el mismo tick; rama 8, con el cursor lejos, no tiene ninguna.
             * Sin esta bandera el panel jamás se puede quedar cerrado mientras el
             * cursor este encima de la barra.
             *
             * TrackMouseEvent es de un solo disparo: se arma en la entrada y el
             * WM_MOUSELEAVE de abajo lo descarma, asi que la proxima entrada real
             * vuelve a contar como entrada.
             */

            if( gFlyout.MouseTracking )
                return 0;

            {
                TRACKMOUSEEVENT tme;

                tme.cbSize      = sizeof( tme );
                tme.dwFlags     = TME_LEAVE;
                tme.hwndTrack   = hWnd;
                tme.dwHoverTime = HOVER_DEFAULT;

                TrackMouseEvent(
                    &tme );
            }

            gFlyout.MouseTracking = TRUE;

            /*
             * El hover no corta un cierre que ya esta en vuelo. Windows manda
             * WM_MOUSEMOVE cada vez que cambia el estado de los botones, asi que
             * el propio clic de la barra (el UP despues del DOWN) llegaba con su
             * movimiento y llamaba a MF_StartOpen() un tic despues de iniciado el
             * cierre: el panel daba dos pasos afuera y volvia (trayecto medido
             * [56,32,56] en Tools/toolchain_probe/win13/cierre_probe.py). Sin esta
             * guarda ningun clic puede cerrar la flyout, y un MF_HIDE() pedido
             * desde Harbour tampoco si el cursor esta encima de la barra.
             *
             * La guarda vive aca, no en MF_StartOpen(), porque el otro camino de
             * reapertura SI tiene que poder retomar en pleno vuelo: MF_SHOW() desde
             * Harbour (rama 13 de win13/panel_probe.py).
             */

            if( gFlyout.State == MF_STATE_CLOSING )
                return 0;

            MF_StartOpen();
            return 0;
        }

        case WM_GETDLGCODE:
        {
            /* MF_SIDEBAR es la enfocada del hilo al arrancar (rama 1 de
               win14/focus_probe.py leyo MF_SIDEBAR en GetGUIThreadInfo) y se cuenta
               aqui para que la sonda pueda separar "el gestor de dialogos nunca me
               consulto" de "consulto y aun asi el WM_KEYDOWN no se despacho". */

            gFlyout.SidebarDlg++;

            return MF_DlgCodeFor( ( UINT ) wParam );
        }

        case WM_KEYDOWN:
        {
            /* MF_SIDEBAR es la ventana que tiene el foco del hilo al arrancar
               (win14/focus_probe.py rama 1), asi que las flechas entran por
               aqui aunque lo que se navega sea el panel. Se deja seguir la
               tecla con DefWindowProc en vez de tragarla: las que no toca este
               core (ESC, TAB) tienen que comportarse como antes. */

            gFlyout.SidebarKeys++;

            MF_KeyDownVk(
                (UINT) wParam );

            break;
        }

        case WM_CHAR:
        {
            /* Solo el contador: esta linea existe para medir si el caracter llega
               algun dia a MF_SIDEBAR. Ningun comportamiento depende de ella. */

            gFlyout.SidebarChars++;

            gFlyout.LastChar = ( UINT ) wParam;

            break;
        }

        case WM_LBUTTONDOWN:
        {
            MF_Diag(
                "SB-DOWN",
                (DWORD) msg,
                (DWORD) wParam,
                (int) (short) LOWORD( lParam ),
                (int) (short) HIWORD( lParam ) );

            if( gFlyout.State == MF_STATE_VISIBLE )
                MF_StartClose();
            else
                MF_StartOpen();

            return 0;
        }

        case WM_SETCURSOR:
        {
            /* Entra con el mismo disparador que WM_MOUSEMOVE: si el movimiento
               que reabre es de verdad un evento de puntero, aqui se ve la pareja;
               si no hay linea SB-CURSOR junto a la SB-MOVE que abre, el mensaje lo
               fabrico el rastreador del mouse al recalcular la ventana bajo el
               cursor, sin entrada de puntero. */

            MF_Diag(
                "SB-CURSOR",
                (DWORD) msg,
                (DWORD) wParam,
                0,
                0 );

            break;
        }

        case WM_MOUSELEAVE:
        {
            MF_Diag(
                "SB-LEAVE",
                (DWORD) msg,
                (DWORD) wParam,
                0,
                0 );

            /* El puntero salio de verdad: la proxima vez que entre vuelve a ser una
               entrada, no un rebote del rastreador. */

            gFlyout.MouseTracking = FALSE;

            break;
        }

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc;
            RECT rc;
            HBRUSH hbr;

            /* MEDICION 15 (2026-10-22): la barra es SOLO la zona de captacion.
             * Antes de aqui pintaba un rotulo "≡" con TextOutA( hdc, 18, 20,
             * "\xE2\x89\xA1", 3 ): los tres bytes de U+2261 en UTF-8 entregados a
             * la API ANSI, o sea tres caracteres mojibake de 38 px dentro de una
             * franja de 56 - el "texto sucio dentro" que reporto el usuario. La
             * sonda win15/franja_probe.py lo midio trazo por trazo y descarto la
             * otra hipotesis (residuo del panel deslizandose encima): 0 px
             * cambian tras un ciclo SHOW/HIDE. */

            hdc = BeginPaint(
                        hWnd,
                        &ps );

            GetClientRect(
                        hWnd,
                        &rc );

            /* La brush se destruye despues de pintar: con CreateSolidBrush
             * dentro del FillRect se perdia una por cada repintado (el limite
             * de Windows es ~10.000 handles GDI por proceso). */

            hbr =
                CreateSolidBrush(
                    gFlyout.Theme.clrSidebar );

            FillRect(
                hdc,
                &rc,
                hbr );

            DeleteObject(
                hbr );

            EndPaint(
                hWnd,
                &ps );

            return 0;
        }
    }

    return DefWindowProc(
                hWnd,
                msg,
                wParam,
                lParam );
}

/*-------------------------------------------------------------*/
/*            PINTADO DE ITEMS DEL PANEL                       */
/*-------------------------------------------------------------*/

/*
 * Las filas arrancan en MF_ITEMS_TOP, debajo del titulo, y se apilan con
 * MF_ItemTop(): MF_ITEM_HEIGHT las de texto y MF_SEPARATOR_HEIGHT las
 * separador. El item bajo el mouse se pinta con clrHover; el separador
 * pinta su linea y no recibe hover. El click se atiende en PanelProc
 * (WM_LBUTTONDOWN -> MF_ItemHitTest -> MF_FireItem).
 */

static void MF_PaintItems(
    HDC hdc )
{
    int i;

    HFONT hFont;
    HFONT hOldFont;
    HFONT hIconFont;
    HBRUSH hbrHover;
    HBRUSH hbrCaret;
    HBRUSH hbrSel;
    int textLength;

    if( gFlyout.ItemCount <= 0 )
    {

        return;

    }

    /*
     * Dos candidatos para la fuente de glifos, en el orden en que los mide
     * IconGate.c: Segoe Fluent Icons es la familia que nombra el diseno, y MDL2
     * Assets es la que trae Windows desde antes. CreateFontA no sirve aca: los
     * codepoints son de area de uso privado y no caben en la pagina ANSI, por
     * eso el glifo se dibuja con TextOutW. El quality sin antialiasing es a
     * proposito: la tinta del glifo tiene que dar identica en dos capturas de la
     * misma fila, que es como la sonda comprueba el repintado.
     */

    hIconFont = CreateFontW(
        -MF_ICON_SIZE,
        0,
        0,
        0,
        FW_NORMAL,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        NONANTIALIASED_QUALITY,
        DEFAULT_PITCH,
        L"Segoe Fluent Icons" );

    {
        HFONT selectedFont;
        WCHAR cara[ 32 ];

        /* Hay que seleccionar antes de preguntar: GetTextFaceW informa la
         * fuente del DC, no la que se creo sin usarse. */

        selectedFont = (HFONT) SelectObject( hdc, hIconFont );
        GetTextFaceW( hdc, 32, cara );
        SelectObject( hdc, selectedFont );

        if( lstrcmpiW( cara, L"Segoe Fluent Icons" ) != 0 )
        {

            DeleteObject( hIconFont );

            hIconFont = CreateFontW(
                -MF_ICON_SIZE,
                0,
                0,
                0,
                FW_NORMAL,
                FALSE,
                FALSE,
                FALSE,
                DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,
                NONANTIALIASED_QUALITY,
                DEFAULT_PITCH,
                L"Segoe MDL2 Assets" );

        }

    }

    hFont = CreateFontA(
        -15,
        0,
        0,
        0,
        FW_NORMAL,
        FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH,
        "Segoe UI" );

    hOldFont = SelectObject(
        hdc,
        hFont );

    hbrHover = CreateSolidBrush(
        gFlyout.Theme.clrHover );

    /* El caret usa el color del texto: el mismo que la sonda de IconGate
     * considera tinta oscura sobre el fondo claro del panel. */

    hbrCaret = CreateSolidBrush(
        gFlyout.Theme.clrText );

    /* La cinta del caret de teclado usa clrSelected, el color del tema que
     * hasta MEDICION 10 no tenia quien lo pintara. */

    hbrSel = CreateSolidBrush(
        gFlyout.Theme.clrSelected );

    SetBkMode(
        hdc,
        TRANSPARENT );

    SetTextColor(
        hdc,
        gFlyout.Theme.clrText );

    /* Con la rueda usada, la primera fila ya no arranca en el margen: se desliza
     * hacia arriba y terminaria pintando encima del titulo. La banda del titulo
     * se excluye del recorte una sola vez, aca, que es el unico lugar donde se
     * dibuja una fila. */

    if( IsWindow( gFlyout.hPanel ) )
    {
        RECT rcZona;

        GetClientRect(
            gFlyout.hPanel,
            &rcZona );

        ExcludeClipRect(
            hdc,
            0,
            0,
            rcZona.right,
            MF_ITEMS_TOP );
    }

    for( i = 0; i < gFlyout.ItemCount; i++ )
    {
        RECT rc;
        SIZE sz;
        HPEN hPen;
        HPEN hOldPen;
        HBRUSH hOldBrush;
        POINT caret[ 3 ];
        int caretLeft;
        int caretRight;
        int caretTop;
        int caretBottom;
        int lineY;
        int textX;
        int iconX;
        RECT rcSel;

        /*
         * El indentado es propiedad del pintado: la banda sigue ocupando
         * todo el ancho desde x=0, asi que MF_ItemHitTest no cambia y un
         * clic en el margen izquierdo de una fila nivel 1 sigue cayendo
         * sobre esa fila.
         *
         * V3 (2026-10-22): la columna de texto es UNA para todas las filas,
         * MF_TEXT_LEFT (32) + nivel*22. Antes de este arreglo el pintado
         * branchaba por tener-o-no-tener icono y usaba 20 en las filas sin
         * icono, o sea "Acerca de" (nivel 0, sin icono) empezaba 12 px mas a
         * la izquierda que "Archivo" (nivel 0, con icono) - defecto V3 de
         * Docs/MASTER_PLAN.md, nombrado mirando el render de Demo\Bloc y
         * aprobado por error por la rama R8 de Demo\Iconos\verifica.py. El
         * glifo sigue en 8 + nivel*22: la fila sin icono conserva el canal
         * vacio, y asi un ICON declarado despues no mueve el texto.
         */

        iconX = MF_ICON_LEFT + gFlyout.Items[ i ].level * MF_INDENT;

        textX = MF_TEXT_LEFT + gFlyout.Items[ i ].level * MF_INDENT;

        MF_GetItemRect(
            i,
            &rc );

        /* La fila replegada no pinta nada: tampoco la banda de hover, porque
         * el indice de hover quedo -1 al esconderla (MF_SetExpanded). */

        if( !MF_RowVisible( i ) )
        {

            continue;

        }

        if( gFlyout.Items[ i ].Separator )
        {

            /*
             * Una linea a la mitad de la banda, con el color de borde del
             * tema y 12 px de aire a cada lado. Sin texto, sin banda de
             * hover y sin accion: MF_ItemHitTest la salta.
             */

            lineY = rc.top + ( rc.bottom - rc.top ) / 2;

            hPen = CreatePen(
                PS_SOLID,
                1,
                gFlyout.Theme.clrBorder );

            hOldPen = SelectObject(
                hdc,
                hPen );

            MoveToEx(
                hdc,
                12,
                lineY,
                NULL );

            LineTo(
                hdc,
                rc.right - 12,
                lineY );

            SelectObject(
                hdc,
                hOldPen );

            DeleteObject(
                hPen );

            continue;

        }

        if( i == gFlyout.HoverItem )
        {

            FillRect(
                hdc,
                &rc,
                hbrHover );

        }

        /*
         * Cinta del caret de teclado, de MF_SEL_LEFT a MF_SEL_LEFT +
         * MF_SEL_WIDTH y a todo lo alto de la banda. Vive en la unica columna
         * del panel que ninguna sonda anterior reclama: la caja del icono
         * arranca en x=8 y la linea separador se mide desde x=12. Va despues
         * del hover porque si no la banda de clrHover se la come. Con SelItem
         * en -1 (nadie pulso una flecha) esto no corre, y ninguna fila de
         * separador o replegada llega aqui: MF_GetItemRect de una fila oculta
         * da un RECT de 0 px y FillRect no pinta nada.
         */

        if( i == gFlyout.SelItem )
        {

            rcSel.left  = MF_SEL_LEFT;
            rcSel.top   = rc.top;
            rcSel.right = MF_SEL_LEFT + MF_SEL_WIDTH;
            rcSel.bottom = rc.bottom;

            FillRect(
                hdc,
                &rcSel,
                hbrSel );

        }

        if( gFlyout.Items[ i ].Category )
        {

            /*
             * Triangulo de repliegue, en la caja de MF_CARET_WIDTH x
             * MF_CARET_HEIGHT pegada al borde derecho (geometria en
             * FlyoutCore.h). Vertice abajo = abierta, vertice a la derecha =
             * cerrada, igual que MF_RenderArrow en FlyoutRenderer.c:446-521.
             * Con NULL_PEN la figura queda SOLO rellena: con el lapiz del
             * DC el borde de 1 px ensanchaba la caja medida y la tinta del
             * triangulo no calzaba entre dos capturas.
             */

            caretLeft   = gFlyout.PanelWidth - MF_CARET_RIGHT - MF_CARET_WIDTH;
            caretRight  = gFlyout.PanelWidth - MF_CARET_RIGHT;
            caretTop    = rc.top + ( MF_ItemHeight( i ) - MF_CARET_HEIGHT ) / 2;
            caretBottom = caretTop + MF_CARET_HEIGHT;

            if( gFlyout.Items[ i ].expanded )
            {

                caret[ 0 ].x = caretLeft;
                caret[ 0 ].y = caretTop;

                caret[ 1 ].x = caretRight;
                caret[ 1 ].y = caretTop;

                caret[ 2 ].x = ( caretLeft + caretRight ) / 2;
                caret[ 2 ].y = caretBottom;

            }
            else
            {

                caret[ 0 ].x = caretLeft;
                caret[ 0 ].y = caretTop;

                caret[ 1 ].x = caretLeft;
                caret[ 1 ].y = caretBottom;

                caret[ 2 ].x = caretRight;
                caret[ 2 ].y = ( caretTop + caretBottom ) / 2;

            }

            hOldPen = ( HPEN ) SelectObject(
                hdc,
                GetStockObject( NULL_PEN ) );

            hOldBrush = ( HBRUSH ) SelectObject(
                hdc,
                hbrCaret );

            Polygon(
                hdc,
                caret,
                3 );

            SelectObject(
                hdc,
                hOldPen );

            SelectObject(
                hdc,
                hOldBrush );

        }

        if( gFlyout.Items[ i ].icon[ 0 ] != 0 )
        {
            WCHAR glifo[ 2 ];

            /*
             * Idem la caja del diseno (FlyoutIcons.c:318-336): 16x16, al centro
             * vertical de la banda.
             */

            glifo[ 0 ] = ( WCHAR ) MF_IconGlyph( gFlyout.Items[ i ].icon );
            glifo[ 1 ] = 0;

            /* El tinte va y vuelve alrededor del glifo: el rotulo de la misma
             * fila se pinta despues y sigue con clrText, asi que el color por
             * rol no se filtra al texto. */

            SetTextColor(
                hdc,
                gFlyout.Items[ i ].Category
                    ? gFlyout.Theme.clrIconCat
                    : gFlyout.Theme.clrIconItem );

            SelectObject(
                hdc,
                hIconFont );

            TextOutW(
                hdc,
                iconX,
                rc.top + ( MF_ItemHeight( i ) - MF_ICON_SIZE ) / 2,
                glifo,
                1 );

            SelectObject(
                hdc,
                hFont );

            SetTextColor(
                hdc,
                gFlyout.Theme.clrText );

        }

        textLength = lstrlenA(
            gFlyout.Items[ i ].text );

        GetTextExtentPoint32A(
            hdc,
            gFlyout.Items[ i ].text,
            textLength,
            &sz );

        TextOutA(
            hdc,
            textX,
            rc.top + ( MF_ItemHeight( i ) - sz.cy ) / 2,
            gFlyout.Items[ i ].text,
            textLength );
    }

    SelectObject(
        hdc,
        hOldFont );

    DeleteObject(
        hFont );

    DeleteObject(
        hIconFont );

    DeleteObject(
        hbrHover );

    DeleteObject(
        hbrCaret );

    DeleteObject(
        hbrSel );

}

/*-------------------------------------------------------------*/
/*                  PANEL PROC                                                  */
/*-------------------------------------------------------------*/

static LRESULT CALLBACK PanelProc(
    HWND hWnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam )
{
    switch( msg )
    {
        case WM_MOUSEMOVE:
        {
            int hitIndex;

            TRACKMOUSEEVENT tme;

            KillTimer(
                gFlyout.hMain,
                MF_TIMER_AUTOHIDE );

            hitIndex = MF_ItemHitTest(
                ( short ) LOWORD( lParam ),
                ( short ) HIWORD( lParam ) );

            if( hitIndex != gFlyout.HoverItem )
            {

                gFlyout.HoverItem = hitIndex;

                InvalidateRect(
                    hWnd,
                    NULL,
                    TRUE );

            }

            /*
             * Sin este pedido el sistema nunca manda WM_MOUSELEAVE y la
             * rama de auto-ocultado de abajo era codigo muerto. Con la
             * alta del hover hace falta: es lo que limpia el resaltado
             * cuando el mouse sale del panel.
             */

            tme.cbSize      = sizeof( tme );
            tme.dwFlags     = TME_LEAVE;
            tme.hwndTrack   = hWnd;
            tme.dwHoverTime = HOVER_DEFAULT;

            TrackMouseEvent(
                &tme );

            return 0;
        }

        case WM_MOUSELEAVE:
        {
            if( gFlyout.HoverItem != -1 )
            {

                gFlyout.HoverItem = -1;

                InvalidateRect(
                    hWnd,
                    NULL,
                    TRUE );

            }

            if( gFlyout.AutoHide )
            {
                SetTimer(
                    gFlyout.hMain,
                    MF_TIMER_AUTOHIDE,
                    800,
                    NULL );
            }

            return 0;
        }

        case WM_GETDLGCODE:
        {
            /* Mismo gate medido que en SidebarProc: si el panel llega a tener el
               foco, sin el codigo por tecla el gestor de dialogos le come las
               flechas igual. MF_FOCUS deja comprobarlo a la sonda. */

            gFlyout.PanelDlg++;

            return MF_DlgCodeFor( ( UINT ) wParam );
        }

        case WM_KEYDOWN:
        {
            /* El panel no tiene el foco al arrancar (rama 2 de win14: un clic real
               no se lo lleva), pero con MF_FOCUS() si lo tiene, y ahi es DONDE
               llegaron las teclas: win14/ruteo_probe.py mide cuantas ve cada ventana
               por separado, porque el total de MF_KEYCOUNT no distingue. */

            gFlyout.PanelKeys++;

            MF_KeyDownVk(
                (UINT) wParam );

            break;
        }

        case WM_CHAR:
        {
            /* Idem el de SidebarProc: contador, nada de semantica. */

            gFlyout.PanelChars++;

            gFlyout.LastChar = ( UINT ) wParam;

            break;
        }

        case WM_LBUTTONDOWN:
        {
            int hitIndex;

            hitIndex = MF_ItemHitTest(
                ( short ) LOWORD( lParam ),
                ( short ) HIWORD( lParam ) );

            /* MEDICION 29: el clic dentro del panel reclama el foco del hilo. Sin
               esto, en una aplicacion con controles propios (Demo\Tareas, win20) el
               foco sigue en el EDITBOX despues del clic -medido en win20/clic_gate.py
               rama 5- y ninguna tecla llega al core: el WM_KEYDOWN nunca entra, el
               ESC no cierra y F3 no abre la busqueda. El reclamo lo hace el propio
               proceso porque SetFocus solo mueve el foco del hilo que lo llama, y
               aca ese hilo es el de la aplicacion.

               Antes de mover nada se anota quien tenia el foco: WM_SETFOCUS tambien
               lo anota, pero este camino lo necesita garantizado -una ventana sin
               controles propios nunca pierde el foco del hilo, y MF_Hide devuelve
               sobre este campo. */

            if( GetFocus() != hWnd )
            {
                gFlyout.hFocusBack = GetFocus();

                SetFocus(
                    hWnd );
            }

            /*
             * La banda de una categoria no tiene accion que disparar: el DSL
             * nunca le pasa codeblock a MF_CATEGORY y MF_FireItem ya devolveria
             * 0. Se usa para alternar el repliegue, que es lo que el usuario
             * espera del encabezado. Desde MEDICION 10 el arbol de diseno tambien
             * lo ata a VK_LEFT/VK_RIGHT, y ese camino ya existe en este core
             * (MF_KeyDownVk), pero sobre el caret de teclado, no sobre el hover:
             * por eso el clic no mueve SelItem.
             */

            MF_ActivateRow( hitIndex );

            return 0;
        }

        case WM_SETFOCUS:
        {
            /* El foco entra al panel por otra via (el MF_FOCUS() de una sonda, un
               tab del gestor de dialogos). wParam es la ventana que lo pierde, o
               sea a quien hay que devolversela al cerrar. */

            gFlyout.hFocusBack =
                ( HWND ) wParam;

            return 0;
        }

        case WM_MOUSEWHEEL:
        {
            /* Caso raro pero real: alguien le paso el foco al panel con
             * MF_FOCUS y la rueda llega aca. */

            MF_ScrollBy(

                ( ( short ) HIWORD( wParam ) ) / WHEEL_DELTA );

            return 0;
        }

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc;
            RECT rc;
            HBRUSH hbr;
            HPEN hPen;
            HPEN hOldPen;
            /* El ancho del buffer es el peor caso del formato que pueda venir:
             * una etiqueta de MF_SEARCHLABEL_LEN con el %s lleno de una consulta
             * de MF_SEARCH_LEN. El 8 de antes era la longitud literal de
             * "Buscar: ", o sea el unico formato que el pintado conocia. */

            char busca[ MF_SEARCHLABEL_LEN + MF_SEARCH_LEN + 1 ];

            hdc = BeginPaint(
                        hWnd,
                        &ps );

            GetClientRect(
                        hWnd,
                        &rc );

            /* Misma fuga que en la barra: la brush se destruye despues de
             * pintar. */

            hbr =
                CreateSolidBrush(
                    gFlyout.Theme.clrPanel );

            FillRect(
                hdc,
                &rc,
                hbr );

            DeleteObject(
                hbr );

            hPen =
                CreatePen(
                    PS_SOLID,
                    1,
                    gFlyout.Theme.clrBorder );

            hOldPen =
                SelectObject(
                    hdc,
                    hPen );

            MoveToEx(
                hdc,
                0,
                0,
                NULL );

            LineTo(
                hdc,
                0,
                rc.bottom );

            SelectObject(
                hdc,
                hOldPen );

            DeleteObject(
                hPen );

            SetBkMode(
                hdc,
                TRANSPARENT );

            SetTextColor(
                hdc,
                gFlyout.Theme.clrText );

            /* El encabezado es texto de la aplicacion (PANEL TITLE en el DSL,
             * MF_TITLE() desde Harbour). Con el estado vacio no se pinta nada:
             * la banda de arriba queda del color del panel, que es lo que ve
             * una app que no declaro cabecera.
             *
             * Con la busqueda abierta la cabecera es la consulta y cede el
             * puesto del titulo, en las mismas coordenadas: la sonda de
             * MEDICION 17 y 23 mide la banda, no la cuerda, asi que el
             * pintado del filtro no corre a ninguna de esas dos. */

            if( gFlyout.Searching )
            {

                wsprintfA( busca, MF_SearchLabel(), gFlyout.Search );

                TextOutA(
                    hdc,
                    20,
                    20,
                    busca,
                    lstrlenA( busca ) );

            }
            else if( gFlyout.Title[ 0 ] != 0 )
            {

                TextOutA(
                    hdc,
                    20,
                    20,
                    gFlyout.Title,
                    lstrlenA( gFlyout.Title ) );

            }

            MF_PaintItems(
                hdc );

            EndPaint(
                hWnd,
                &ps );

            return 0;
        }
    }

    return DefWindowProc(
                hWnd,
                msg,
                wParam,
                lParam );
}

/*-------------------------------------------------------------*/
/*                 MAIN SUBCLASS                                             */
/*-------------------------------------------------------------*/

static LRESULT CALLBACK MainSubclass(
    HWND hWnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam,
    UINT_PTR uIdSubclass,
    DWORD_PTR dwRefData )
{
    HB_SYMBOL_UNUSED( uIdSubclass );
    HB_SYMBOL_UNUSED( dwRefData );

    switch( msg )
    {

        case WM_SIZE:
        {
            MF_Resize();

            if( wParam == SIZE_MINIMIZED )
                MF_Hide();

            return DefSubclassProc(
                        hWnd,
                        msg,
                        wParam,
                        lParam );
        }

        case WM_MOUSEWHEEL:
        {

            if( MF_CursorOverPanel() )
            {

                MF_ScrollBy(
                    ( ( short ) HIWORD( wParam ) ) / WHEEL_DELTA );

                return 0;
            }

            return DefSubclassProc(
                        hWnd,
                        msg,
                        wParam,
                        lParam );
        }

        case WM_TIMER:
        {

            switch( wParam )
            {

                case MF_TIMER_ANIMATE:
                {

                    switch( gFlyout.State )
                    {

                        case MF_STATE_OPENING:
                        {

                            gFlyout.PosX += MF_SPEED;

                            if( gFlyout.PosX >= gFlyout.SidebarWidth )
                            {

                                gFlyout.PosX =
                                    gFlyout.SidebarWidth;

                                KillTimer(
                                    hWnd,
                                    MF_TIMER_ANIMATE );

                                gFlyout.State =
                                    MF_STATE_VISIBLE;

                                gFlyout.Visible =
                                    TRUE;

                            }

                            MF_MovePanel(
                                gFlyout.PosX );

                            /*
                             * Cierre de la apertura: repintar el panel entero.
                             * Cada paso de MF_SPEED px invalida en el formulario
                             * la franja que el panel acaba de cubrir, y el
                             * hermano que la ocupa (un IMAGE de HMG, por ejemplo)
                             * no tiene WS_CLIPSIBLINGS, o sea que pinta ENCIMA del
                             * panel y deja bandas de ese ancho. Sin este repintado
                             * el daño queda visible hasta la proxima apertura.
                             */

                            if( gFlyout.State == MF_STATE_VISIBLE )
                            {

                                InvalidateRect(
                                    gFlyout.hPanel,
                                    NULL,
                                    TRUE );

                                UpdateWindow(
                                    gFlyout.hPanel );

                            }

                            return 0;
                        }

                        case MF_STATE_CLOSING:
                        {

                            gFlyout.PosX -= MF_SPEED;

                            if(
                                gFlyout.PosX <=
                                -gFlyout.PanelWidth )
                            {

                                KillTimer(
                                    hWnd,
                                    MF_TIMER_ANIMATE );

                                MF_Hide();

                            }
                            else
                            {

                                MF_MovePanel(
                                    gFlyout.PosX );

                            }

                            return 0;

                        }

                    }

                    break;

                }

                case MF_TIMER_AUTOHIDE:
                {

                    KillTimer(
                        hWnd,
                        MF_TIMER_AUTOHIDE );

                    if(
                        !gFlyout.Pinned &&
                        gFlyout.State == MF_STATE_VISIBLE )
                    {

                        MF_StartClose();

                    }

                    return 0;

                }

            }

            break;

        }

        case WM_ACTIVATE:
        {

            if(
                LOWORD( wParam ) ==
                WA_INACTIVE )
            {

                if( !gFlyout.Pinned )
                {

                    MF_StartClose();

                }

            }

            break;

        }

        case WM_DESTROY:
        {

            KillTimer(
                hWnd,
                MF_TIMER_ANIMATE );

            KillTimer(
                hWnd,
                MF_TIMER_AUTOHIDE );

            MF_DestroyWindows();

            RemoveWindowSubclass(
                hWnd,
                MainSubclass,
                1 );

            MF_Reset();

            break;

        }

    }

    return DefSubclassProc(
                hWnd,
                msg,
                wParam,
                lParam );
}

/*-------------------------------------------------------------*/
/*        RESOLUTOR DE LA VENTANA PADRE (sin registro ajeno)             */
/*-------------------------------------------------------------*/

/*
 * MF_PARENT() responde "cual es la ventana raiz de este hilo que esta siendo
 * definida ahora", y es lo unico que necesita el puente para montar el flyout.
 * No pregunta en ningun registro de otro motor: EnumThreadWindows recorre las
 * ventanas del hilo llamador en orden Z y CreateWindowEx de una ventana nueva
 * la inserta arriba, asi que el primer candidato es el ultimo creado.
 *
 * Los filtros dejan afuera lo que no puede ser: los hijos (nuestro sidebar y
 * panel son WS_CHILD, caen aca), las ventanas con owner (un popup modal no es
 * la principal) y las de rect vacio (la basura del hilo: IME y MSCTFIME UI).
 *
 * MF_ROOTS() devuelve cuantos candidatos pasaron los filtros. Es el universo
 * del predicado de arriba: mientras sea 1 no hay ambiguedad, y si un dia da
 * mas de 1 la eleccion "el primero es el mas nuevo" pasa a ser una apuesta.
 */

typedef struct {

    HWND hTop;
    int  nCandidatos;

} MF_RAIZ;

static BOOL CALLBACK MF_ApuntaRaiz(
    HWND    hwnd,
    LPARAM  lParam )
{
    MF_RAIZ * p =
        ( MF_RAIZ * ) lParam;

    RECT rc;

    if( GetWindowLongPtrA(
            hwnd,
            GWL_STYLE ) & WS_CHILD )
    {

        return TRUE;

    }

    if( GetWindow(
            hwnd,
            GW_OWNER ) != NULL )
    {

        return TRUE;

    }

    if( ! GetWindowRect(
            hwnd,
            &rc ) ||
        rc.right  <= rc.left ||
        rc.bottom <= rc.top )
    {

        return TRUE;

    }

    p->nCandidatos++;

    if( p->hTop == NULL )
    {

        p->hTop = hwnd;

    }

    return TRUE;
}

static MF_RAIZ MF_MiraRaices( void )
{
    MF_RAIZ b;

    b.hTop =
        NULL;

    b.nCandidatos = 0;

    EnumThreadWindows(
        GetCurrentThreadId(),
        MF_ApuntaRaiz,
        ( LPARAM ) &b );

    return b;
}

HB_FUNC( MF_PARENT )
{

    hb_retnint(
        ( HB_MAXINT )
        ( HB_PTRUINT )
        MF_MiraRaices().hTop );

}

HB_FUNC( MF_ROOTS )
{

    hb_retni(
        MF_MiraRaices().nCandidatos );

}

/*-------------------------------------------------------------*/
/*                     HARBOUR API                                             */
/*-------------------------------------------------------------*/

HB_FUNC( FLYOUT_INIT )
{

    INITCOMMONCONTROLSEX icc;

    int width;

    HWND hMain =
        ( HWND )
        ( HB_PTRUINT )
        hb_parnint( 1 );

    if( !IsWindow( hMain ) )
    {

        hb_retl( HB_FALSE );

        return;

    }

    MF_Reset();

    gFlyout.hMain = hMain;

    /*
     * Segundo parametro opcional: ancho del panel. Sin el, sigue
     * valiendo MF_DEFAULT_WIDTH.
     */

    width = hb_parni( 2 );

    if( width > 0 )
    {

        gFlyout.PanelWidth = width;

    }

    icc.dwSize = sizeof( icc );

    icc.dwICC  =
        ICC_STANDARD_CLASSES;

    InitCommonControlsEx(
        &icc );

    MF_RegisterClasses();

    MF_CreateWindows(
        hMain );

    SetWindowSubclass(

        hMain,

        MainSubclass,

        1,

        0 );

    hb_retl( HB_TRUE );

}

HB_FUNC( FLYOUT_END )
{

    if(
        IsWindow(
            gFlyout.hMain ) )
    {

        RemoveWindowSubclass(

            gFlyout.hMain,

            MainSubclass,

            1 );

    }

    MF_DestroyWindows();

    MF_UnregisterClasses();

    MF_Reset();

}

/*-------------------------------------------------------------*/
/*                 API INTERNA                                                   */
/*-------------------------------------------------------------*/

void MF_Pin( BOOL pinRequested )
{

    gFlyout.Pinned = pinRequested;

}

BOOL MF_IsPinned( void )
{

    return gFlyout.Pinned;

}

void MF_EnableAnimation(
    BOOL enableRequested )
{

    gFlyout.Animation = enableRequested;

}

void MF_EnableAutoHide(
    BOOL enableRequested )
{

    gFlyout.AutoHide = enableRequested;

}

HWND MF_GetSidebar( void )
{

    return gFlyout.hSidebar;

}

HWND MF_GetPanel( void )
{

    return gFlyout.hPanel;

}

HWND MF_GetMain( void )
{

    return gFlyout.hMain;

}

FLYOUT * MF_GetFlyout( void )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        return NULL;

    }

    return &gFlyout;

}

void MF_SetDefaultPanelWidth(
    int width )
{

    if( width > 0 )
    {

        gPanelWidthDefault = width;

    }

}

void MF_SetPanelWidth(
    int width )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL || width <= 0 )
    {

        return;

    }

    p->PanelWidth = width;

    if( p->State == MF_STATE_HIDDEN )
    {

        p->PosX = -width;

    }

    MF_MovePanel( p->PosX );

    InvalidateRect( p->hPanel, NULL, TRUE );

}

/*-------------------------------------------------------------*/
/*                 MOSTRAR / OCULTAR EL PANEL                  */
/*-------------------------------------------------------------*/

int MF_ShowPanel( void )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL )
        return 0;

    if( p->State == MF_STATE_VISIBLE ||
        p->State == MF_STATE_OPENING )
        return 0;

    MF_Diag(
        "API-SHOW",
        0,
        0,
        0,
        0 );

    MF_StartOpen();

    return 1;

}

/*-------------------------------------------------------------*/

int MF_HidePanel( void )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL )
        return 0;

    if( p->State == MF_STATE_HIDDEN ||
        p->State == MF_STATE_CLOSING )
        return 0;

    MF_StartClose();

    /* MF_StartClose() puede rechazar el cierre si el panel esta fijado:
     * el estado no cambio, y ahi se ve el rechazo. */

    if( p->State != MF_STATE_CLOSING )
        return 0;

    return 1;

}

/*-------------------------------------------------------------*/

int MF_PanelState( void )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL )
        return -1;

    return (int) p->State;

}

/*-------------------------------------------------------------*/

int MF_PanelX( void )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL )
        return MF_PANELX_NONE;

    return p->PosX;

}

/*-------------------------------------------------------------*/
/*                      ENCABEZADO                                       */
/*-------------------------------------------------------------*/

/*
 * El texto de la cabecera es dato de la aplicacion. Antes de V2 el pintado
 * tenia un literal ("Modern Flyout", FlyoutCore.c:1959 antes del cambio) y por
 * eso CUALQUIER app que montara el panel mostraba el nombre del motor; ahora
 * el estado nace vacio con el ZeroMemory de MF_Reset() y quien no declara
 * encabezado no pinta ninguno.
 */

int MF_SetTitle(
    const char * text )
{

    FLYOUT * p = MF_GetFlyout();

    char nuevo[ MF_TITLE_LEN ];

    if( p == NULL || text == NULL )
        return 0;

    /* Se compara contra una copia ya truncada, no contra el parametro: si no,
     * dos textos que pasan los 63 caracteres dan 1 (cambio) en cada llamada
     * aunque el pintado dibuje siempre los mismos 63. */

    lstrcpynA( nuevo, text, MF_TITLE_LEN );

    if( lstrcmpA( p->Title, nuevo ) == 0 )
        return 0;

    lstrcpynA( p->Title, nuevo, MF_TITLE_LEN );

    if( IsWindow( p->hPanel ) )
    {

        InvalidateRect(
            p->hPanel,
            NULL,
            TRUE );

    }

    return 1;

}

const char * MF_Title( void )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL )
        return "";

    return p->Title;

}

/*
 * La etiqueta del modo busqueda. El default es el literal que el pintado tuvo
 * desde que existe VK_F3, y vive en un solo lugar: mientras el campo este vacio
 * -que es como lo deja el ZeroMemory de MF_Reset()- MF_SearchLabel() lo
 * devuelve, asi que ninguna aplicacion que no llame al setter cambia de
 * pintado ni un pixel. El formato tiene que llevar %s porque lo que se pinta es
 * la etiqueta CON la consulta adentro; si no lo lleva, la planta no muestra
 * nada de lo tipeado y se descarta.
 */

#define MF_DEFAULT_SEARCH_LABEL   "Buscar: %s"

int MF_SetSearchLabel(
    const char * text )
{

    FLYOUT * p = MF_GetFlyout();

    char nuevo[ MF_SEARCHLABEL_LEN ];

    if( p == NULL || text == NULL )
        return 0;

    if( strstr( text, "%s" ) == NULL )
        return 0;

    /* Se compara contra la copia ya truncada, igual que MF_SetTitle: dos
     * formatos de mas de 63 caracteres darian cambio en cada llamada cuando el
     * pintado dibuja siempre los mismos 63. */

    lstrcpynA( nuevo, text, MF_SEARCHLABEL_LEN );

    if( lstrcmpA( p->SearchLabel, nuevo ) == 0 )
        return 0;

    lstrcpynA( p->SearchLabel, nuevo, MF_SEARCHLABEL_LEN );

    if( IsWindow( p->hPanel ) )
    {

        InvalidateRect(
            p->hPanel,
            NULL,
            TRUE );

    }

    return 1;

}

const char * MF_SearchLabel( void )
{

    FLYOUT * p = MF_GetFlyout();

    if( p == NULL || p->SearchLabel[ 0 ] == 0 )
        return MF_DEFAULT_SEARCH_LABEL;

    return p->SearchLabel;

}

/*-------------------------------------------------------------*/
/*                      ICONOS                                            */
/*-------------------------------------------------------------*/

/*
 * Tabla de nombres. El DSL declara ICON "folder" (Flyout.ch:94-96 pasa el
 * nombre, no una ruta ni un recurso), y cada nombre resuelve contra un glifo de
 * area de uso privado de Segoe Fluent Icons, medido en
 * Tools\toolchain_probe\icon_gate\IconGate.c: los cuatro codepoints de abajo
 * dan tinta distinta en Segoe Fluent Icons y en Segoe MDL2 Assets, mientras que
 * los mismos codepoints en Segoe UI dan siempre la misma caja de glifo ausente.
 *
 * Fuente de glifo y no bitmap por el linker: CMakeLists.txt:34-73 enlaza
 * user32, gdi32, comctl32, ole32, shell32 y uxtheme, sin gdiplus ni WIC, y el
 * unico cargador SVG del repo (SvgEngine.c:200-207) tiene el cargador marcado
 * como futuro. Tampoco viola la politica de iconografia:
 * Docs/PROJECT_GOAL.md:530-538 prohibe ICO y BMP, y Docs/ModernFlyout.md:417-431
 * lista Segoe Fluent Icons entre los permitidos.
 *
 * Agregar un icono es una linea aqui y un nombre en el DSL; no hay ruta de
 * recursos que descubrir.
 */

typedef struct
{

    const char * name;

    unsigned short glyph;

} MFICONNAME;

static const MFICONNAME gIconNames[] = {

    { "folder", 0xE8B7 },

    { "new",    0xE7C3 },

    { "open",   0xE8DA },

    { "exit",   0xE7E8 }

};

#define MF_ICON_NAMES ( (int) ( sizeof( gIconNames ) / sizeof( gIconNames[ 0 ] ) ) )

unsigned short MF_IconGlyph(
    const char * name )
{

    int i;

    if( name == NULL || name[ 0 ] == 0 )
    {

        return 0;

    }

    for( i = 0; i < MF_ICON_NAMES; i++ )
    {

        if( lstrcmpiA( name, gIconNames[ i ].name ) == 0 )
        {

            return gIconNames[ i ].glyph;

        }

    }

    return 0;

}

int MF_IsIconName(
    const char * name )
{

    return MF_IconGlyph( name ) != 0;

}

/*-------------------------------------------------------------*/
/*                 API HARBOUR DE ITEMS                                */
/*-------------------------------------------------------------*/

/*
 * MF_ITEM( cTexto [, nAccion | { || accion }] ) -> indice del item
 * creado, -1 si fallo. Con numero se guarda en command (inerte: el motor no
 * tiene puente de comandos); con codeblock se guarda como accion viva y
 * el click en esa fila lo ejecuta.
 * Nombres elegidos para no chocar con los que ya estan declarados en
 * FlyoutAPI.c (MF_ADDITEM) y FlyoutBridge.c (__MF_ITEM), que aun no
 * compilan: cuando se recuperen, esos deben llamar aqui, no duplicar
 * el storage.
 */

HB_FUNC( MF_ITEM )
{

    PHB_ITEM action;

    if( HB_ISBLOCK( 2 ) )
    {

        /*
         * hb_itemNew( origen ) copia el item SUMANDOLE una referencia al
         * codeblock: es la manera de quedarnos con el tras la llamada.
         * NO sirve hb_itemParamStore( 2, pItem ): escribe el cuerpo de
         * pItem DENTRO del parametro y solo actua si vino por referencia
         * (harbour64/ChangeLog.txt:190634). Medido con introspeccion
         * temporal: con ParamStore el item guardado salia tipo 0 y
         * referencias 0, nunca bloque.
         */

        action = hb_itemNew( hb_param( 2, HB_IT_BLOCK ) );

        hb_retni(
            MF_AddItemLevel(
                hb_parc( 1 ),
                0,
                action,
                hb_parni( 3 ) ) );

    }
    else
    {

        hb_retni(
            MF_AddItemLevel(
                hb_parc( 1 ),
                hb_parni( 2 ),
                NULL,
                hb_parni( 3 ) ) );

    }

}

/*
 * Alta de fila de categoria: ( texto, nivel ). Devuelve el indice de la fila,
 * que es lo que la sonda lee para verificar que la categoria OCUPA una fila
 * del arreglo y no un adorno del pintado.
 */

HB_FUNC( MF_CATEGORY )
{

    hb_retni(
        MF_AddCategory(
            hb_parc( 1 ),
            hb_parni( 2 ) ) );

}

HB_FUNC( MF_SEPARATOR )
{

    /* El nivel es opcional: sin argumento hb_parni() da 0 y la fila queda
     * exactamente donde la dejo MEDICION 6. */

    hb_retni(
        MF_AddSeparator( hb_parni( 1 ) ) );

}

HB_FUNC( MF_CLEARITEMS )
{

    MF_ClearItems();

    hb_retni(
        MF_ItemCount() );

}

/*
 * Instrumento de medicion: 1 si la fila tiene codeblock guardado, 0 si no
 * (incluida la rama de accion numerica). Sin el, un click que no dispara
 * no se puede distinguir de un codeblock que nunca se almaceno.
 */

HB_FUNC( MF_ITEMHASACTION )
{

    int itemIndex = hb_parni( 1 );

    if( !IsWindow( gFlyout.hMain ) ||
        itemIndex < 0 ||
        itemIndex >= gFlyout.ItemCount )
    {

        hb_retni( 0 );

        return;

    }

    hb_retni(
        gFlyout.Items[ itemIndex ].action != NULL ? 1 : 0 );

}

/*
 * Instrumento de medicion: tipo de la fila. 0 item, 1 separador, 2 categoria,
 * -1 indice invalido. Sin esto, una categoria que se declaro pero cayo como
 * item plano se ve identica en el hit-test (ambas devuelven el indice) y la
 * unica diferencia medible es la altura.
 */

HB_FUNC( MF_ITEMKIND )
{

    int itemIndex = hb_parni( 1 );

    if( !IsWindow( gFlyout.hMain ) ||
        itemIndex < 0 ||
        itemIndex >= gFlyout.ItemCount )
    {

        hb_retni( -1 );

        return;

    }

    if( gFlyout.Items[ itemIndex ].Separator )
        hb_retni( 1 );
    else
    if( gFlyout.Items[ itemIndex ].Category )
        hb_retni( 2 );
    else
        hb_retni( 0 );

}

/*
 * Instrumento de medicion: nivel guardado en la fila, -1 si el indice no
 * existe. Es lo que prueba que el arbol declarado en el DSL llego al core y
 * no se aplano.
 */

HB_FUNC( MF_ITEMLVL )
{

    int itemIndex = hb_parni( 1 );

    if( !IsWindow( gFlyout.hMain ) ||
        itemIndex < 0 ||
        itemIndex >= gFlyout.ItemCount )
    {

        hb_retni( -1 );

        return;

    }

    hb_retni(
        gFlyout.Items[ itemIndex ].level );

}

/*
 * MF_SETICON( nFila, cNombre ) -> 1 si la fila tomo el icono, 0 si no (fila
 * inexistente, separador, o nombre fuera de la tabla).
 */

HB_FUNC( MF_SETICON )
{

    hb_retni(
        MF_SetItemIcon( hb_parni( 1 ), hb_parc( 2 ) ) );

}

/*
 * MF_ISICON( cNombre ) -> 1 si el nombre esta en la tabla. Pura a proposito: no
 * pide el flyout montado, porque el DSL la usa para validar toda la declaracion
 * ANTES de FLYOUT_INIT.
 */

HB_FUNC( MF_ISICON )
{

    hb_retni(
        MF_IsIconName( hb_parc( 1 ) ) );

}

/* MF_ICONGLYPH( cNombre ) -> codepoint resuelto, 0 si no esta en la tabla. */

HB_FUNC( MF_ICONGLYPH )
{

    hb_retni(
        ( int ) MF_IconGlyph( hb_parc( 1 ) ) );

}

/* MF_ICONOF( nFila ) -> nombre guardado en la fila, cadena vacia si no tiene. */

HB_FUNC( MF_ICONOF )
{

    hb_retc(
        MF_ItemIcon( hb_parni( 1 ) ) );

}

/*
 * Repliegue de categorias. MF_VISIBLE( nFila ) es el oraculo de la sonda: dice
 * si la fila entra en el recorrido, sin tener que contar pixeles. Los nombres
 * MF_EXPAND/MF_COLLAPSE son los del arbol de diseno (FlyoutAPI.c:268-286), que
 * nunca se enlaza junto a este core.
 */

HB_FUNC( MF_EXPAND )
{

    hb_retni(
        MF_SetExpanded( hb_parni( 1 ), TRUE ) );

}

HB_FUNC( MF_COLLAPSE )
{

    hb_retni(
        MF_SetExpanded( hb_parni( 1 ), FALSE ) );

}

HB_FUNC( MF_TOGGLE )
{

    hb_retni(
        MF_ToggleExpanded( hb_parni( 1 ) ) );

}

HB_FUNC( MF_ISEXPANDED )
{

    hb_retni(
        MF_IsExpanded( hb_parni( 1 ) ) );

}

HB_FUNC( MF_VISIBLE )
{

    hb_retni(
        MF_RowVisible( hb_parni( 1 ) ) );

}

/*
 * Dispara la accion SIN mensaje de raton: sirve para separar "el motor no
 * ejecuta el codeblock" de "el WM_LBUTTONDOWN no llega al panel".
 */

HB_FUNC( MF_FIREITEM )
{

    hb_retni(
        MF_FireItem( hb_parni( 1 ) ) );

}

HB_FUNC( MF_ITEMCOUNT )
{

    hb_retni(
        MF_ItemCount() );

}

HB_FUNC( MF_ITEMHITTEST )
{

    hb_retni(
        MF_ItemHitTest(
            hb_parni( 1 ),
            hb_parni( 2 ) ) );

}

/*
 * Mostrar/ocultar el panel por programa. MF_SHOW/MF_HIDE son los nombres del
 * arbol de diseno (FlyoutAPI.c:66-79) y aca apuntan a la animacion, no al
 * salto: MF_Show() y MF_Hide() instantaneos siguen siendo internos. La
 * gramatica de Flyout.ch no tiene __MF_SHOW ni __MF_HIDE (los 40 simbolos
 * unicos estan entre las lineas 24 y 204), asi que este tramo es API
 * procedural de Harbour y no clause del DSL.
 *
 * MF_PANELSTATE y MF_PANELX son el oraculo con el que la sonda prueba la
 * maquina sin depender del timing de un barrido de pixeles.
 */

HB_FUNC( MF_SHOW )
{

    hb_retni(
        MF_ShowPanel() );

}

HB_FUNC( MF_HIDE )
{

    hb_retni(
        MF_HidePanel() );

}

HB_FUNC( MF_PANELSTATE )
{

    hb_retni(
        MF_PanelState() );

}

HB_FUNC( MF_PANELX )
{

    hb_retni(
        MF_PanelX() );

}

/*
 * MF_TITLE( cTexto ) escribe el encabezado y dice si movio algo: 1 si cambio,
 * 0 si ya estaba igual o si no hay flyout montado. MF_GETTITLE() es la lectura,
 * y devuelve cadena vacia sin flyout (no -1 como los otros oraculos: aca el
 * vacio es un estado legitimo, el de "no hay encabezado").
 */

HB_FUNC( MF_TITLE )
{

    hb_retni(
        MF_SetTitle( hb_parc( 1 ) ) );

}

HB_FUNC( MF_GETTITLE )
{

    hb_retc(
        MF_Title() );

}

/*
 * MF_SETSEARCHLABEL( cFormato ) planta el texto con el que la cabecera pinta la
 * consulta durante el modo busqueda; tiene que llevar %s y devuelve 1 si movio
 * algo, 0 si ya estaba igual, si no hay flyout o si el formato trae %s.
 * MF_GETSEARCHLABEL() lee la etiqueta EFECTIVA, o sea el default "Buscar: %s"
 * cuando nadie seteo nada: la sonda puede juzgar el default sin leer memoria del
 * proceso.
 */

HB_FUNC( MF_SETSEARCHLABEL )
{

    hb_retni(
        MF_SetSearchLabel( hb_parc( 1 ) ) );

}

HB_FUNC( MF_GETSEARCHLABEL )
{

    hb_retc(
        MF_SearchLabel() );

}

/*
 * MF_TEXTLEFT() es la columna de texto de TODAS las filas. Es geometria del
 * pintado, no estado del flyout: responde aunque todavia no haya ningun DEFINE
 * FLYOUT montado, y por eso no devuelve -1 como los oraculos que leen el arreglo
 * de filas. V3 lo expone porque la columna era el numero que cada sonda tenia
 * escrito a mano: con el accessor, una fila sin icono y una con icono se juzgan
 * contra la misma fuente. Ademas es el testigo de era del binario: MF_TEXTLEFT
 * no existe en ningun exe anterior a V3.
 */

HB_FUNC( MF_TEXTLEFT )
{

    hb_retni(
        MF_TEXT_LEFT );

}

/*
 * Oraculos del scroll. MF_SCROLLY responde cuanto esta desplazada la lista
 * ahora, y MF_CONTENTHEIGHT cuanto pide; la diferencia contra el alto del
 * cliente es el recorrido que tiene la rueda. Sin los dos, desde afuera no se
 * puede distinguir "la rueda no llego a esta ventana" de "llego y el tope no
 * la dejaba mover". Devuelven -1 sin flyout montado, como MF_PANELSTATE.
 */

HB_FUNC( MF_SCROLLY )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retni( -1 );

        return;

    }

    hb_retni(
        gFlyout.ScrollY );

}

HB_FUNC( MF_CONTENTHEIGHT )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retni( -1 );

        return;

    }

    hb_retni(
        MF_ContentHeight() );

}

/*
 * Oraculos del teclado, en dos sabores: MF_LASTKEY y MF_KEYCOUNT responden de
 * ruteo (que una ventana enfocada le paso un VK al core y cual), sin decir si
 * hizo algo; MF_SELCUR y MF_ISEXPANDED responden de semantica. MF_FOCUS es el
 * unico que escribe: le pasa el foco al panel, que hace falta porque el sidebar
 * lo tiene de fabrica (win14/focus_probe.py rama 1) y el clic no se lo lleva
 * (rama 2), asi que sin esta llamada no hay manera de probar el handler de
 * PanelProc por separado. MF_SELCUR y MF_FOCUS devuelven -1 sin flyout montado,
 * como MF_PANELSTATE.
 */

HB_FUNC( MF_LASTKEY )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retni( 0 );

        return;

    }

    hb_retni(
        (int) gFlyout.LastKey );

}

HB_FUNC( MF_KEYCOUNT )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retni( -1 );

        return;

    }

    hb_retni(
        gFlyout.KeyCount );

}

HB_FUNC( MF_KEYROUTER )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retc( "sbk -1 pkk -1 sbd -1 pkd -1 sbc -1 pck -1 lch -1" );

        return;

    }

    /* Siete pares clave-valor, el mismo formato que ya cortan las sondas con el
     * corte de a dos tokens: sbk/pkk son los WM_KEYDOWN vistos por cada handler y
     * sbd/pkd las consultas WM_GETDLGCODE. sbd sin sbk es la firma del gestor de
     * dialogos quedarse con el mensaje antes de DispatchMessage. sbc/pck/lch son
     * los WM_CHAR, agregados para medir el gate de la busqueda por tipado: las
     * sondas que ya leen los cuatro primeros siguen leyendo lo mismo. */

    char texto[ 160 ];

    sprintf(
        texto,
        "sbk %d pkk %d sbd %d pkd %d sbc %d pck %d lch %d",
        gFlyout.SidebarKeys,
        gFlyout.PanelKeys,
        gFlyout.SidebarDlg,
        gFlyout.PanelDlg,
        gFlyout.SidebarChars,
        gFlyout.PanelChars,
        ( int ) gFlyout.LastChar );

    hb_retc(
        texto );

}

/* El modo de busqueda, para las sondas: Searching dice si la cabecera esta
   filtrando y SearchText la consulta tal como la arma el core desde los VK.
   Devolver la cuerda y no el largo es lo que permite cotejar el alfabeto acotado
   (minusculas, sin acentos) sin tener que leer el pintura. */

HB_FUNC( MF_SEARCHING )
{

    hb_retl(
        IsWindow( gFlyout.hMain ) && gFlyout.Searching );

}

HB_FUNC( MF_SEARCHTEXT )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retc( "" );

        return;

    }

    hb_retc(
        gFlyout.Search );

}

HB_FUNC( MF_SELCUR )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retni( -1 );

        return;

    }

    hb_retni(
        gFlyout.SelItem );

}

HB_FUNC( MF_SETSEL )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        hb_retni( 0 );

        return;

    }

    hb_retni(
        MF_SetSel( hb_parni( 1 ) ) );

}

HB_FUNC( MF_FOCUS )
{
    HWND destino;

    if( !IsWindow( gFlyout.hPanel ) )
    {

        hb_retni( -1 );

        return;

    }

    /* MF_FOCUS( 0 ) pide MF_SIDEBAR y cualquier otra cosa pide MF_PANEL, que es lo
     * que pedia MF_FOCUS() sin argumentos. El parametro existe porque SetFocus solo
     * mueve el foco de la ventana del HILO que lo llama: la sonda de python NO puede
     * enfocar ninguna de las dos (medido: su SetFocus cruzado dejo el foco donde
     * estaba y las cinco ramas salieron con el conteo en 0), asi que el foco tiene
     * que pedirlo Harbour. */

    destino = ( hb_pcount() > 0 && hb_parnl( 1 ) == 0 ) ?
                  gFlyout.hSidebar : gFlyout.hPanel;

    if( !IsWindow( destino ) )
    {

        hb_retni( -1 );

        return;

    }

    SetFocus(
        destino );

    /* Devuelve 1 si de verdad se movio: GetFocus se vuelve a preguntar en vez
     * de confiar en que SetFocus no falle, que es exactamente el supuesto que
     * la sonda no quiere heredar. */

    hb_retni(
        GetFocus() == destino ? 1 : 0 );

}

/*
 * Fijar el panel. Pinned es el veto de MF_StartClose(): mientras esta fijado,
 * ni el click en la barra lateral, ni perder la activacion, ni el auto-hide lo
 * cierran. Antes de este puente Pinned no era alcanzable desde Harbour
 * (MF_Pin() no tenia HB_FUNC ni declaration en FlyoutCore.h), asi que el
 * rechazo de MF_HIDE no podia medirse. MF_ISPINNED devuelve -1 sin flyout,
 * como MF_PANELSTATE.
 */

HB_FUNC( MF_PIN )
{

    if( MF_GetFlyout() == NULL )
    {

        hb_retni( 0 );

    }
    else
    {

        MF_Pin( TRUE );

        hb_retni( (int) MF_IsPinned() );

    }

}

HB_FUNC( MF_UNPIN )
{

    if( MF_GetFlyout() == NULL )
    {

        hb_retni( 0 );

    }
    else
    {

        MF_Pin( FALSE );

        hb_retni( (int) MF_IsPinned() );

    }

}

HB_FUNC( MF_ISPINNED )
{

    if( MF_GetFlyout() == NULL )
    {

        hb_retni( -1 );

    }
    else
    {

        hb_retni( (int) MF_IsPinned() );

    }

}

/*
 *=================================================================
 *  MF_SetCaptionColor( colorref ) -> HRESULT
 *=================================================================
 *
 * Pinta la barra de titulo de la ventana raiz del propio proceso.
 *
 * Medido en §1.14-§1.16 y §1.19: el atributo 35 (DWMWA_CAPTION_COLOR)
 * existe desde Windows 11 build 22000, pinta los 30 renglones de la banda
 * no-cliente cuando lo llama el dueno de la ventana, y una vez plantado NO
 * hay vuelta atras: el centinela DWMWA_COLOR_DEFAULT (0x01000000) lo
 * rechaza el propio atributo con E_INVALIDARG (0x80070057).
 *
 * El precio, tambien medido en §1.19: el caption del sistema tiene DOS
 * colores segun el foco (activo RGB 238,241,249 con titulo negro /
 * inactivo 243,243,243 sin glifos oscuros) y el valor plantado se muestra
 * igual en los dos estados. Pintar el caption es perder el indicador de
 * ventana activa. Por eso la firma lleva UN valor y no dos.
 *
 * Se aplica sobre MF_MiraRaices().hTop y no sobre el panel o la barra
 * lateral: §1.16 midio que las ventanas hijas devuelven
 * ERROR_INVALID_HANDLE (0x80070006) y cero px pintados.
 *
 * dwmapi se carga en caliente. Treinta de los treinta y cinco .hbp del
 * arbol compilan FlyoutCore.c sin -ldwmapi, asi que una llamada directa a
 * DwmSetWindowAttribute les rompería el link a todos. Sin el export
 * (dll ausente o Windows anterior a 22000) devuelve E_NOTIMPL y no toca
 * nada, que es el mismo resultado observable que antes de esta funcion.
 */

#define MF_DWMWA_CAPTION_COLOR  35
#define MF_DWMWA_COLOR_DEFAULT  0x01000000
#define MF_E_NOTIMPL            ( ( HRESULT ) 0x80004001L )
#define MF_E_HANDLE             ( ( HRESULT ) 0x80070006L )

typedef HRESULT ( WINAPI * MF_PFN_DWMSET )( HWND hwnd,
                                            DWORD atributo,
                                            const void * valor,
                                            DWORD talla );

static MF_PFN_DWMSET MF_PuntoDwmSet( void )
{

    static MF_PFN_DWMSET pfn = NULL;

    static BOOL resuelto = FALSE;

    if( !resuelto )
    {

        HMODULE dwmapi = LoadLibraryA( "dwmapi.dll" );

        if( dwmapi != NULL )
        {

            pfn = ( MF_PFN_DWMSET ) GetProcAddress(
                dwmapi,
                "DwmSetWindowAttribute" );

        }

        resuelto = TRUE;

    }

    return pfn;

}

HB_FUNC( MF_SETCAPTIONCOLOR )
{

    COLORREF valor = ( COLORREF ) hb_parnl( 1 );

    MF_PFN_DWMSET poner = MF_PuntoDwmSet();

    HWND hwnd = MF_MiraRaices().hTop;

    HRESULT hr;

    if( poner == NULL )
    {

        hb_retni( (int) MF_E_NOTIMPL );

        return;

    }

    if( hwnd == NULL )
    {

        hb_retni( (int) MF_E_HANDLE );

        return;

    }

    hr = poner( hwnd, MF_DWMWA_CAPTION_COLOR, &valor, sizeof( valor ) );

    hb_retni( (int) hr );

}

/*-------------------------------------------------------------*/
/*                          ITEMS                                      */
/*-------------------------------------------------------------*/

int MF_AddItem(
    const char * text,
    int command )
{

    return MF_AddItemEx( text, command, NULL );

}

/*
 * Unico punto que engorda el arreglo. Escribe TODOS los campos de la fila
 * porque MF_ClearItems() no los borra: solo baja ItemCount, asi que una
 * fila reutilizada hereda el Separator y el texto de la corrida anterior
 * si aqui se deja de escribir alguno.
 */

static int MF_AppendRow(
    const char * text,
    int command,
    void * action,
    BOOL rowIsSeparator,
    BOOL rowIsCategory,
    int level )
{

    int itemIndex;

    BOOL accepted;

    if( level < 0 )
        level = 0;

    if( level > MF_MAX_LEVELS )
        level = MF_MAX_LEVELS;

    accepted =
        IsWindow( gFlyout.hMain ) &&
        gFlyout.ItemCount < MF_MAX_ITEMS &&
        ( rowIsSeparator || ( text != NULL && text[ 0 ] != 0 ) );

    if( !accepted )
    {

        /* el item era nuestro: sin alta, hay que devolverlo al VM */

        if( action != NULL )
        {

            hb_itemRelease( ( PHB_ITEM ) action );

        }

        return -1;

    }

    itemIndex = gFlyout.ItemCount;

    lstrcpynA(
        gFlyout.Items[ itemIndex ].text,
        ( text != NULL ) ? text : "",
        sizeof( gFlyout.Items[ itemIndex ].text ) );

    gFlyout.Items[ itemIndex ].command = command;

    gFlyout.Items[ itemIndex ].action = action;

    gFlyout.Items[ itemIndex ].Separator = rowIsSeparator;

    gFlyout.Items[ itemIndex ].Category = rowIsCategory;

    gFlyout.Items[ itemIndex ].level = level;

    gFlyout.Items[ itemIndex ].expanded = TRUE;

    gFlyout.Items[ itemIndex ].icon[ 0 ] = 0;

    gFlyout.ItemCount++;

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );

    }

    return itemIndex;

}

int MF_AddItemEx(
    const char * text,
    int command,
    void * action )
{

    return MF_AddItemLevel( text, command, action, 0 );

}

int MF_AddItemLevel(
    const char * text,
    int command,
    void * action,
    int level )
{

    return MF_AppendRow( text, command, action, FALSE, FALSE, level );

}

int MF_AddSeparator(
    int level )
{

    return MF_AppendRow( "", 0, NULL, TRUE, FALSE, level );

}

int MF_AddCategory(
    const char * text,
    int level )
{

    return MF_AppendRow( text, 0, NULL, FALSE, TRUE, level );

}

int MF_SetItemIcon(
    int itemIndex,
    const char * name )
{

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount ||
        gFlyout.Items[ itemIndex ].Separator )
    {

        return 0;

    }

    /*
     * El nombre se guarda tal cual lo declaro el DSL, pero la guarda es la
     * resolucion: si el nombre no esta en la tabla no se escribe nada, asi que
     * una fila nunca puede quedar con un icono que el pintado no sepa dibujar.
     */

    if( MF_IconGlyph( name ) == 0 )
    {

        return 0;

    }

    lstrcpynA(
        gFlyout.Items[ itemIndex ].icon,
        name,
        sizeof( gFlyout.Items[ itemIndex ].icon ) );

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );

    }

    return 1;

}

const char * MF_ItemIcon(
    int itemIndex )
{

    static const char emptyName[] = "";

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return emptyName;

    }

    return gFlyout.Items[ itemIndex ].icon;

}

/*
 * Visibilidad de la fila, en el mismo recorrido pre-order que usa MF_ItemTop.
 * Se calcula desde el principio del arreglo porque el estado "oculta" de un
 * ancestro tiene que verse antes de decidir sobre el nieto: un grupo replegado
 * adentro de otro replegado no puede re-abrir al segundo.
 *
 * suppress es el nivel del ancestro replegado mas cercano (-1 = ninguno). Una
 * fila de nivel <= suppress cierra el repliegue y vuelve a ser visible; la
 * categoria replegada EN SI sigue visible, porque es la unica que queda para
 * volver a abrirse, por eso suppress se pone despues de decidir.
 *
 * Limite medido: MF_MAX_LEVELS recorta el nivel al dar de alta, asi que con
 * dos categorias de nivel 3 anidadas el nieto queda con el mismo nivel que el
 * padre y no se esconde. Con los 3 niveles que admite el DSL no pasa.
 */

int MF_RowVisible(
    int itemIndex )
{

    int i;

    int suppress;

    int visible;

    if( !IsWindow( gFlyout.hMain ) )
    {

        return 0;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return 0;

    }

    /* Con consulta en el buffer la expansion no cuenta: se muestra toda fila cuyo
       texto la contiene, en cualquier nivel, y nada mas. Sin consulta el lazo de
       abajo queda intacto - es el mismo que midieron MEDICION 10, 13 y 14. */

    if( gFlyout.Search[ 0 ] != 0 )
    {

        return MF_MatchesRow( itemIndex );

    }

    suppress = -1;

    for( i = 0; i <= itemIndex; i++ )
    {

        if( suppress >= 0 && gFlyout.Items[ i ].level <= suppress )
            suppress = -1;

        visible = ( suppress < 0 );

        if( visible && gFlyout.Items[ i ].Category &&
            !gFlyout.Items[ i ].expanded )
        {

            suppress = gFlyout.Items[ i ].level;

        }

        if( i == itemIndex )
            return visible;

    }

    return 0;

}

/*
 * Escribe el repliegue. La guarda es el tipo de fila, no el indice: un ITEM no
 * tiene subarbol, asi que replegarlo no tendria que medir. Devuelve 0 sin tocar
 * nada si el indice esta fuera, es separador o no es categoria.
 */

int MF_SetExpanded(
    int itemIndex,
    BOOL expanded )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        return 0;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return 0;

    }

    if( !gFlyout.Items[ itemIndex ].Category )
    {

        return 0;

    }

    if( gFlyout.Items[ itemIndex ].expanded == expanded )
    {

        return 1;

    }

    gFlyout.Items[ itemIndex ].expanded = expanded;

    /* El hover no se revalida solo: si la fila resaltada quedo oculta, el
     * indice seguiria pintando una banda de 0 px y el siguiente movimiento del
     * mouse no lo limpiaria (no cambia, porque hit-test ya devuelve -1 ahi). */

    if( gFlyout.HoverItem >= 0 && !MF_RowVisible( gFlyout.HoverItem ) )
    {

        gFlyout.HoverItem = -1;

    }

    /* Idem con el caret del teclado: un MF_COLLAPSE pedido desde Harbour sobre
     * un ancestro puede dejarlo senalando una fila que ya no esta a la vista. */

    MF_ClampSel();

    /* Replegar achica el contenido: el tope del scroll baja y hay que
     * re-topenarlo, si no queda desplazamiento fantasma sobre una lista corta. */

    MF_ClampScroll();

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );

    }

    return 1;

}

/* El campo guardado, sin interpretar: -1 si el indice no existe. */

int MF_IsExpanded(
    int itemIndex )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        return -1;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return -1;

    }

    return gFlyout.Items[ itemIndex ].expanded ? 1 : 0;

}

/* Alterna la categoria. Devuelve 1 si la cambi y 0 si la fila no es de
 * categoria (PanelProc la usa en WM_LBUTTONDOWN, donde el click sobre una
 * categoria no tiene accion que disparar). */

int MF_ToggleExpanded(
    int itemIndex )
{

    int actual;

    actual = MF_IsExpanded( itemIndex );

    if( actual < 0 )
        return 0;

    return MF_SetExpanded( itemIndex, actual ? FALSE : TRUE );

}

/*
 * Libera los codeblocks de todas las filas SIN tocar ItemCount: lo usan
 * MF_Reset() (que a continuacion hace ZeroMemory) y MF_ClearItems().
 */

static void MF_ReleaseActions( void )
{

    int itemIndex;

    for( itemIndex = 0; itemIndex < gFlyout.ItemCount; itemIndex++ )
    {

        if( gFlyout.Items[ itemIndex ].action != NULL )
        {

            hb_itemRelease(
                ( PHB_ITEM ) gFlyout.Items[ itemIndex ].action );

            gFlyout.Items[ itemIndex ].action = NULL;

        }

    }

}

int MF_FireItem(
    int itemIndex )
{

    PHB_ITEM action;
    PHB_ITEM heldAction;

    if( !IsWindow( gFlyout.hMain ) )
    {

        return 0;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return 0;

    }

    action = ( PHB_ITEM ) gFlyout.Items[ itemIndex ].action;

    if( action == NULL )
    {

        /* rama inerte: sin accion */

        return 0;

    }

    if( !HB_IS_BLOCK( action ) )
    {

        /*
         * Rama inerte: accion numerica guardada como command. El test de tipo
         * no es decorativo: hb_vmEvalBlock sobre un item que no es bloque
         * aborta silenciosamente el script Harbour que nos llamo (medido).
         */

        return 0;

    }

    /*
     * Referencia extra durante la ejecucion: una accion puede llamar a
     * MF_CLEARITEMS (o a FLYOUT_END) y liberar su propio codeblock con la
     * pila de ejecucion encima. Con esta referencia de mas, el bloque
     * sobrevive hasta que volvemos de hb_vmEvalBlock.
     */

    heldAction = hb_itemNew( action );

    hb_vmEvalBlock( heldAction );

    hb_itemRelease( heldAction );

    return 1;

}

void MF_ClearItems( void )
{

    MF_ReleaseActions();

    gFlyout.ItemCount = 0;

    gFlyout.HoverItem = -1;

    /* Un caret apuntando a una fila que ya no existe no pinta nada, pero MF_SELCUR
       lo seguiria devolviendo, y la sonda no tiene forma de saber que esa fila
       ya no esta. */

    gFlyout.SelItem = -1;

    /* Sin filas el contenido vuelve al margen: el scroll no puede quedar
     * colgado de una lista que ya no esta. */

    gFlyout.ScrollY = 0;

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );

    }

}

int MF_ItemCount( void )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        return 0;

    }

    return gFlyout.ItemCount;

}

void MF_GetItemRect(
    int itemIndex,
    PRECT outRect )
{

    if( outRect == NULL )
    {

        return;

    }

    SetRect( outRect, 0, 0, 0, 0 );

    if( !IsWindow( gFlyout.hMain ) )
    {

        return;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return;

    }

    outRect->left   = 0;

    outRect->right  = gFlyout.PanelWidth;

    outRect->top    = MF_ItemTop( itemIndex );

    outRect->bottom = outRect->top + MF_ItemHeight( itemIndex );

}

int MF_ItemHeight(
    int itemIndex )
{

    if( !IsWindow( gFlyout.hMain ) )
    {

        return 0;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return 0;

    }

    /* Fila oculta por el repliegue de un ancestro: mide 0 y asi MF_ItemTop
     * la salta al acumular, MF_GetItemRect le da una banda vacia y
     * MF_ItemHitTest no la puede encontrar (y < rc.bottom es falso con
     * bottom == top). Un solo seam para las tres. */

    if( !MF_RowVisible( itemIndex ) )
    {

        return 0;

    }

    if( gFlyout.Items[ itemIndex ].Separator )
    {

        return MF_SEPARATOR_HEIGHT;

    }

    if( gFlyout.Items[ itemIndex ].Category )
    {

        return MF_CATEGORY_HEIGHT;

    }

    return MF_ITEM_HEIGHT;

}

/*
 * Las filas ya no miden todas igual, asi que la Y se acumula desde
 * MF_ITEMS_TOP en vez de multiplicar el indice por la altura. Es O(n) con
 * n <= MF_MAX_ITEMS (32), y lo llaman el pintado y el hit-test sobre
 * filas contiguas: si algún dia esto crece, se guarda la Y en la fila.
 */

int MF_ItemTop(
    int itemIndex )
{

    int i;

    int y;

    if( !IsWindow( gFlyout.hMain ) )
    {

        return 0;

    }

    if( itemIndex < 0 || itemIndex >= gFlyout.ItemCount )
    {

        return MF_ITEMS_TOP - gFlyout.ScrollY;

    }

    y = MF_ITEMS_TOP - gFlyout.ScrollY;

    for( i = 0; i < itemIndex; i++ )
    {

        y += MF_ItemHeight( i );

    }

    return y;

}

/*
 * Cuanto pide la lista entera. Se mide sumando las alturas reales, no
 * multiplicando ItemCount: con categorias, separadores y filas ocultas por el
 * repliegue no hay un alto comun que multiplicar.
 */

int MF_ContentHeight( void )
{

    int i;

    int alto = MF_ITEMS_TOP;

    for( i = 0; i < gFlyout.ItemCount; i++ )
    {

        alto += MF_ItemHeight( i );

    }

    return alto;

}

/*
 * El desplazamiento no puede llevarse por delante el margen del titulo ni
 * dejar aire debajo de la ultima fila: el tope es exactamente el exceso del
 * contenido sobre el cliente. Se llama despues de cualquier cosa que cambie el
 * alto del cliente o la cantidad de filas (rueda, WM_SIZE, repliegue, alta).
 */

static void MF_ClampScroll( void )
{

    int excedente = MF_ContentHeight() - gFlyout.rcClient.bottom;

    if( excedente < 0 )
    {

        excedente = 0;

    }

    if( gFlyout.ScrollY > excedente )
    {

        gFlyout.ScrollY = excedente;

    }

    if( gFlyout.ScrollY < 0 )
    {

        gFlyout.ScrollY = 0;

    }

}

/* Desplaza la lista N muescas de la rueda. El signo lo decide Windows: delta
 * positivo es "girar hacia arriba", y ahi el contenido baja, o sea ScrollY
 * disminuye. Lo llaman los dos handlers de WM_MOUSEWHEEL - el del panel cuando
 * el panel tiene el foco, y el de la ventana principal cuando lo tiene HMG -,
 * y un giro fisico produce UN solo desplazamiento porque Windows entrega el
 * mensaje a una unica ventana. */

static void MF_ScrollBy(
    int muescas )
{

    if( muescas == 0 )
    {

        return;

    }

    gFlyout.ScrollY -= muescas * MF_SCROLL_STEP;

    MF_ClampScroll();

    if( IsWindow( gFlyout.hPanel ) )
    {

        InvalidateRect(
            gFlyout.hPanel,
            NULL,
            TRUE );

    }

}

/* La rueda la entrega Windows a la ventana enfocada, y bajo HMG la enfocada es
 * la principal aunque el puntero este sobre el panel. La guarda es para no
 * comernos la rueda del EDITBOX de la aplicacion: solo se desplaza la lista
 * cuando el puntero esta encima del panel. */

static BOOL MF_CursorOverPanel( void )
{

    RECT rc;

    POINT pt;

    if( !IsWindow( gFlyout.hPanel ) ||
        !IsWindowVisible( gFlyout.hPanel ) )
    {

        return FALSE;

    }

    if( !GetCursorPos( &pt ) )
    {

        return FALSE;

    }

    if( !GetWindowRect( gFlyout.hPanel, &rc ) )
    {

        return FALSE;

    }

    return pt.x >= rc.left && pt.x < rc.right &&
           pt.y >= rc.top  && pt.y < rc.bottom;

}

/* Lleva el scroll justo lo necesario para que la fila index quede dentro de la
 * zona de filas. Lo llama MF_SetSel: una navegacion con el teclado que
 * terminara en una fila invisible es el mismo defecto que V1, solo que con
 * otra tecla. */

static void MF_ScrollIntoView(
    int index )
{

    int arriba;

    int abajo;

    if( index < 0 || index >= gFlyout.ItemCount )
    {

        return;

    }

    arriba = MF_ItemTop( index );

    abajo = arriba + MF_ItemHeight( index );

    if( arriba < MF_ITEMS_TOP )
    {

        gFlyout.ScrollY += arriba - MF_ITEMS_TOP;

    }
    else if( abajo > gFlyout.rcClient.bottom )
    {

        gFlyout.ScrollY += abajo - gFlyout.rcClient.bottom;

    }

    MF_ClampScroll();

}

int MF_ItemHitTest(
    int x,
    int y )
{

    int itemIndex;

    RECT rc;

    for( itemIndex = 0; itemIndex < gFlyout.ItemCount; itemIndex++ )
    {

        MF_GetItemRect(
            itemIndex,
            &rc );

        if(
            x >= rc.left &&
            x <  rc.right &&
            y >= rc.top  &&
            y <  rc.bottom )
        {

            /*
             * El separador ocupa banda pero no es seleccionable: mismo
             * criterio que el motor de diseno, que salta p->separator en
             * el recorrido de teclado (FlyoutKeyboard.c:172).
             */

            if( gFlyout.Items[ itemIndex ].Separator )
            {

                return -1;

            }

            return itemIndex;

        }

    }

    return -1;

}

/*---------------------- FIN FlyoutCore.c ----------------------*/