/*
==========================================================
FlyoutDSL.ch

Complemento de Flyout.ch. No reemplaza ninguna clause del
archivo original: agrega solamente la forma que nombra la
ventana, que es la unica manera de que el DSL consiga el
HWND del padre sin depender de internos de HMG.

    DEFINE FLYOUT OF "MainWin"
        PANEL WIDTH 320
        PANEL TITLE "MainWin"
        ITEM "Nuevo" ACTION { || Nuevo() }
        SEPARATOR
    END FLYOUT

END FLYOUT, PANEL WIDTH, ITEM y SEPARATOR los define ya
Flyout.ch. Aqui viven las dos clause que ese archivo no
define: la que nombra la ventana y PANEL TITLE, que es la
unica manera de que el encabezado del panel sea texto de la
aplicacion y no el nombre del motor.
==========================================================
*/

#ifndef _FLYOUTDSL_CH_
#define _FLYOUTDSL_CH_

#xcommand DEFINE FLYOUT OF <name> ;
=> ;
   __MF_BEGIN(<name>)

#xcommand PANEL TITLE <txt> ;
=> ;
   __MF_TITLE(<txt>)

#endif
