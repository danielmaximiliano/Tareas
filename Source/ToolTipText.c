/* Keep HMG Unicode tooltip strings alive for the native Windows tooltip control. */
#include "SET_COMPILE_HMG_UNICODE.ch"
#include "HMG_UNICODE.h"
#include <windows.h>
#include <commctrl.h>
#include <tchar.h>
#include <string.h>
#include "hbapi.h"

#define TASK_TOOLTIP_SLOTS 16

static TCHAR *s_taskToolTips[TASK_TOOLTIP_SLOTS] = { 0 };

HB_FUNC( TASK_SET_PERSISTENT_TOOLTIP )
{
   HWND hControl = (HWND) HMG_parnl( 1 );
   HWND hToolTip = (HWND) HMG_parnl( 2 );
   TCHAR *source = (TCHAR *) HMG_parc( 3 );
   int slot = hb_parni( 4 ) - 1;
   size_t chars;
   TCHAR *text;
   TCHAR *old;
   TOOLINFO toolInfo;
   LRESULT result;

   if( hControl == NULL || hToolTip == NULL || source == NULL ||
       slot < 0 || slot >= TASK_TOOLTIP_SLOTS )
   {
      hb_retl( FALSE );
      return;
   }

   chars = _tcslen( source ) + 1;
   text = (TCHAR *) hb_xgrab( chars * sizeof( TCHAR ) );
   _tcscpy( text, source );

   /* El texto viejo se libera DESPUES de re-apuntar el tooltip. El control
    * solo guarda el puntero, asi que liberarlo antes lo dejaba leyendo
    * memoria ya devuelta (use-after-free). Y la consulta GETTOOLINFO se hace
    * con lpszText en NULL: si ya venia apuntando al texto nuevo, comctl32
    * puede copiar el texto viejo encima del nuevo antes del SET. */
   old = s_taskToolTips[ slot ];
   s_taskToolTips[ slot ] = text;

   ZeroMemory( &toolInfo, sizeof( toolInfo ) );
   toolInfo.cbSize = sizeof( toolInfo );
   toolInfo.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
   toolInfo.hwnd = GetParent( hControl );
   toolInfo.uId = (UINT_PTR) hControl;
   toolInfo.lpszText = NULL;

   if( SendMessage( hToolTip, TTM_GETTOOLINFO, 0, (LPARAM) &toolInfo ) )
   {
      toolInfo.lpszText = text;
      result = SendMessage( hToolTip, TTM_SETTOOLINFO, 0, (LPARAM) &toolInfo );
   }
   else
   {
      toolInfo.lpszText = text;
      result = SendMessage( hToolTip, TTM_ADDTOOL, 0, (LPARAM) &toolInfo );
   }

   if( old != NULL )
      hb_xfree( old );

   hb_retl( result != 0 );
}
