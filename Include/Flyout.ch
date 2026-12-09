/*
==========================================================
Flyout.ch   (Versión 2)

Lenguaje declarativo HMG

La idea es que el programador NO llame funciones.

Debe escribir como si DEFINE WINDOW hubiera
tenido un DEFINE FLYOUT.

==========================================================
*/

#ifndef _FLYOUT_CH_
#define _FLYOUT_CH_

/*----------------------------------------------------------
    DEFINICION
----------------------------------------------------------*/

#xcommand DEFINE FLYOUT ;
=> ;
   __MF_BEGIN()

#xcommand END FLYOUT ;
=> ;
   __MF_END()

/*----------------------------------------------------------
    PANEL
----------------------------------------------------------*/

#xcommand PANEL WIDTH <n> ;
=> ;
   __MF_WIDTH(<n>)

#xcommand PANEL MINWIDTH <n> ;
=> ;
   __MF_MINWIDTH(<n>)

#xcommand PANEL MAXWIDTH <n> ;
=> ;
   __MF_MAXWIDTH(<n>)

#xcommand PANEL AUTOHIDE ;
=> ;
   __MF_AUTOHIDE()

#xcommand PANEL PIN ;
=> ;
   __MF_PIN()

#xcommand PANEL UNPIN ;
=> ;
   __MF_UNPIN()

#xcommand PANEL DOCK LEFT ;
=> ;
   __MF_DOCKLEFT()

#xcommand PANEL DOCK RIGHT ;
=> ;
   __MF_DOCKRIGHT()

#xcommand PANEL DOCK TOP ;
=> ;
   __MF_DOCKTOP()

#xcommand PANEL DOCK BOTTOM ;
=> ;
   __MF_DOCKBOTTOM()

/*----------------------------------------------------------
    MENU
----------------------------------------------------------*/

#xcommand CATEGORY <text> ;
=> ;
   __MF_CATEGORY(<text>)

#xcommand END CATEGORY ;
=> ;
   __MF_ENDCATEGORY()

#xcommand ITEM <text> ACTION <action> ;
=> ;
   __MF_ITEM(<text>,<action>)

#xcommand ITEM <text> ;
=> ;
   __MF_ITEM(<text>,NIL)

#xcommand ICON <name> ;
=> ;
   __MF_ICON(<name>)

#xcommand SVG <name> ;
=> ;
   __MF_SVG(<name>)

#xcommand PNG <name> ;
=> ;
   __MF_PNG(<name>)

#xcommand TOOLTIP <text> ;
=> ;
   __MF_TOOLTIP(<text>)

#xcommand SHORTCUT <text> ;
=> ;
   __MF_SHORTCUT(<text>)

#xcommand CHECKED ;
=> ;
   __MF_CHECK()

#xcommand DISABLED ;
=> ;
   __MF_DISABLE()

#xcommand FAVORITE ;
=> ;
   __MF_FAVORITE()

#xcommand SEPARATOR ;
=> ;
   __MF_SEPARATOR()

/*----------------------------------------------------------
    APARIENCIA
----------------------------------------------------------*/

#xcommand THEME LIGHT ;
=> ;
   __MF_THEME_LIGHT()

#xcommand THEME DARK ;
=> ;
   __MF_THEME_DARK()

#xcommand THEME OFFICE ;
=> ;
   __MF_THEME_OFFICE()

#xcommand THEME FLUENT ;
=> ;
   __MF_THEME_FLUENT()

#xcommand THEME CUSTOM <theme> ;
=> ;
   __MF_THEME(<theme>)

/*----------------------------------------------------------
    BUSCADOR
----------------------------------------------------------*/

#xcommand SEARCH ENABLE ;
=> ;
   __MF_SEARCHON()

#xcommand SEARCH DISABLE ;
=> ;
   __MF_SEARCHOFF()

#xcommand SEARCH PLACEHOLDER <txt> ;
=> ;
   __MF_PLACEHOLDER(<txt>)

/*----------------------------------------------------------
    WORKSPACE
----------------------------------------------------------*/

#xcommand PANEL EXPLORER ;
=> ;
   __MF_EXPLORER()

#xcommand PANEL SEARCH ;
=> ;
   __MF_SEARCHPANEL()

#xcommand PANEL OUTPUT ;
=> ;
   __MF_OUTPUT()

#xcommand PANEL TERMINAL ;
=> ;
   __MF_TERMINAL()

#xcommand PANEL PROPERTIES ;
=> ;
   __MF_PROPERTIES()

#xcommand PANEL BOOKMARKS ;
=> ;
   __MF_BOOKMARKS()

#xcommand PANEL GIT ;
=> ;
   __MF_GIT()

#xcommand PANEL AI ;
=> ;
   __MF_AI()

#endif

/*
==============================================================

Con este archivo un programa HMG se escribiría así:

FUNCTION Main()

DEFINE WINDOW Main ;
    AT 0,0 ;
    WIDTH 1400 ;
    HEIGHT 900 ;
    MAIN

    DEFINE FLYOUT

        PANEL WIDTH 300

        PANEL DOCK LEFT

        PANEL AUTOHIDE

        THEME FLUENT

        SEARCH ENABLE

        SEARCH PLACEHOLDER "Buscar comando..."

        CATEGORY "Archivo"

            ICON "folder"

            ITEM "Nuevo"

                SHORTCUT "Ctrl+N"

                ICON "new"

                TOOLTIP "Crear documento"

                ACTION Nuevo()

            ITEM "Abrir"

                ICON "open"

                SHORTCUT "Ctrl+O"

                ACTION Abrir()

            SEPARATOR

            ITEM "Salir"

                ICON "exit"

                ACTION Main.Release

        END CATEGORY

        CATEGORY "Editar"

            ITEM "Copiar"

            ITEM "Pegar"

            ITEM "Buscar"

        END CATEGORY

        CATEGORY "Herramientas"

            ITEM "Terminal"

            ITEM "Git"

            ITEM "IA"

        END CATEGORY

    END FLYOUT

END WINDOW

ACTIVATE WINDOW Main

RETURN NIL

==============================================================

Pero todavía no me convence.

Creo que podemos hacer algo MUCHO mejor.

HMG usa DEFINE/END.

Yo haría que el Flyout tenga un compilador propio de
descripción (DSL), donde cada ITEM sea realmente un objeto
Harbour y no una sucesión de llamadas a funciones C.

Eso permitiría agregar propiedades como:

    COLOR

    FONT

    BADGE

    TAG

    GROUP

    HOTKEY

    ROLE

    VISIBILITY

    CONDITION

    ONINIT

    ONSHOW

    ONCLICK

    ONCHECK

    ONEXPAND

    ONCOLLAPSE

sin modificar nunca el código C.

Esa arquitectura sería muchísimo más potente y, en mi opinión,
colocaría a ModernFlyout al nivel de los grandes frameworks RAD.
==============================================================
*/
