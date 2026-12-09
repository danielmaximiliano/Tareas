/*
==========================================================
Tasks.prg

The menu tree:

  Panel                 category, icon "open"
    New task            icon "new"
    Save the list
    Reload the file
    Empty the list
    --
    Pin/Unpin the panel
    Hide the panel
    Show/Hide the done tasks
    Collapse the groups
    --
  <project>             one category per project, icon "folder"
    o title             one row per task: o pending, > in
    > title               progress, x done
    + N more            only if the group does not fit whole
    --
  Help
    About Tasks
    Exit                icon "exit"

File: ..\Tareas\Source\Tasks.prg
==========================================================
*/

#include "gui.ch"
#include "Flyout.ch"
#include "FlyoutDSL.ch"

#define LEFT_MARGIN     330



#define ROW_BUDGET   30
#define GROUP_CAP    5
#define ROW_LENGTH    34
#define GROUP_LENGTH   28

#define DATA_FILE       "task.dat"

#define PENDING     1
#define IN_PROGRESS       2
#define DONE         3



#define NO_STATE     4

STATIC tasks     := {}   && { { titulo, estado, proyecto, nota }, ... }
STATIC selectedTask  := 0    && number of the chosen task; 0 is none
STATIC taskRows  := {}   && pairs { number, row index }
STATIC categories := {}   && row indexes of the menu categories
STATIC expandedProjects := {}   && projects shown in full
STATIC showDone  := .F.
STATIC stateFilter := 0   && 0 is "all"; 1, 2, 3 one state and 4 the ones with none


FUNCTION Main()
   SET TOOLTIPFORECOLOR { 0, 0, 0 }

   SET DEFAULT ICON TO "Tasks"

   DEFINE WINDOW TasksWin ;
      AT 0,0 ;
      WIDTH 1000 ;
      HEIGHT 640 ;
      TITLE "Tasks" ;
      MAIN ;
      ON INIT StartApp() ;
      ON RELEASE FLYOUT_END()

      DEFINE FLYOUT OF "TasksWin"

         PANEL WIDTH 300

         PANEL TITLE "Tasks"

      END FLYOUT


      @ 4,350 LABEL legendPending ;
         VALUE "o Pending" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 240, 165, 0 } ;
         FONTCOLOR { 0, 0, 0 } ;
         TOOLTIP "Show only the pending (click again: show all)" ;
         ACTION { || ApplyFilter( PENDING ) }

      @ 4,500 LABEL legendProgress ;
         VALUE "> In progress" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 0, 120, 215 } ;
         FONTCOLOR { 255, 255, 255 } ;
         TOOLTIP "Show only the ones in progress (click again: show all)" ;
         ACTION { || ApplyFilter( IN_PROGRESS ) }

      @ 4,650 LABEL legendDone ;
         VALUE "x Done" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 16, 140, 70 } ;
         FONTCOLOR { 255, 255, 255 } ;
         TOOLTIP "Show only the done (click again: show all)" ;
         ACTION { || ApplyFilter( DONE ) }

      @ 4,800 LABEL legendNone ;
         VALUE "- No state" ;
         WIDTH 150 ;
         HEIGHT 18 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         BACKCOLOR { 128, 128, 128 } ;
         FONTCOLOR { 255, 255, 255 } ;
         TOOLTIP "Show only the tasks with none of the three states" ;
         ACTION { || ApplyFilter( NO_STATE ) }

      @ 24,LEFT_MARGIN LABEL header ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 16 ;
         BOLD

      @ 58,LEFT_MARGIN LABEL details ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 22 ;
         FONT "Segoe UI" ;
         SIZE 10

      @ 92,LEFT_MARGIN LABEL noteLabel ;
         VALUE "Task note" ;
         WIDTH 620 ;
         HEIGHT 20 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ITALIC

      DEFINE EDITBOX noteEditor
         ROW 116
         COL LEFT_MARGIN
         WIDTH 620
         HEIGHT 240
         FONTNAME "Segoe UI"
         FONTSIZE 11
         MAXLENGTH 4096
      END EDITBOX


      @ 112,326 LABEL frameTop ;
         VALUE "" ;
         WIDTH 628 ;
         HEIGHT 4 ;
         BACKCOLOR { 128, 128, 128 }

      @ 356,326 LABEL frameBottom ;
         VALUE "" ;
         WIDTH 628 ;
         HEIGHT 4 ;
         BACKCOLOR { 128, 128, 128 }

      @ 116,326 LABEL frameLeft ;
         VALUE "" ;
         WIDTH 4 ;
         HEIGHT 240 ;
         BACKCOLOR { 128, 128, 128 }

      @ 116,950 LABEL frameRight ;
         VALUE "" ;
         WIDTH 4 ;
         HEIGHT 240 ;
         BACKCOLOR { 128, 128, 128 }

      @ 372,LEFT_MARGIN BUTTON btnSaveNote ;
         CAPTION "Save the note" ;
         TOOLTIP "Updates the note in memory; click Save the list to store it in task.dat." ;
         WIDTH 150 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || DispatchMenuAction( "note" ) }

      @ 372,490 BUTTON btnPending ;
         CAPTION "Pending" ;
         TOOLTIP "Marks the task as pending; click Save the list to keep the change." ;
         WIDTH 120 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || SetTaskStatus( 1 ) }

      @ 372,620 BUTTON btnInProgress ;
         CAPTION "In progress" ;
         TOOLTIP "Marks the task as in progress; click Save the list to keep the change." ;
         WIDTH 120 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || SetTaskStatus( 2 ) }

      @ 372,750 BUTTON btnDone ;
         CAPTION "Done" ;
         TOOLTIP "Marks the task as done; click Save the list to keep the change." ;
         WIDTH 120 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || SetTaskStatus( 3 ) }

      @ 410,LEFT_MARGIN BUTTON btnNewTask ;
         CAPTION "New task" ;
         TOOLTIP "Creates a task in the selected project; save the list to keep it." ;
         WIDTH 150 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || DispatchMenuAction( "new_task" ) }

      @ 410,490 BUTTON btnSaveList ;
         CAPTION "Save the list" ;
         TOOLTIP "Saves all tasks and notes to task.dat." ;
         WIDTH 160 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || DispatchMenuAction( "save" ) }

      @ 410,660 BUTTON btnReload ;
         CAPTION "Reload the file" ;
         TOOLTIP "Reloads task.dat and discards unsaved changes." ;
         WIDTH 180 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || DispatchMenuAction( "reload" ) }

      @ 410,850 BUTTON btnAbout ;
         CAPTION "About" ;
         TOOLTIP "Shows information about the application." ;
         WIDTH 100 ;
         HEIGHT 30 ;
         FONT "Segoe UI" ;
         SIZE 9 ;
         ACTION { || DispatchMenuAction( "about" ) }

      @ 460,LEFT_MARGIN LABEL state ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 26 ;
         FONT "Segoe UI" ;
         SIZE 10

      @ 492,LEFT_MARGIN LABEL hint ;
         VALUE "" ;
         WIDTH 620 ;
         HEIGHT 26 ;
         FONT "Segoe UI" ;
         ITALIC ;
         SIZE 10

@ 10,20 IMAGE Image_1 PICTURE 'Resource\Tareas.png' WIDTH 250 HEIGHT 250 TRANSPARENT

   END WINDOW

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnSaveNote", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnSaveNote", "TOOLTIP" ), 1 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnPending", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnPending", "TOOLTIP" ), 2 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnInProgress", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnInProgress", "TOOLTIP" ), 3 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnDone", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnDone", "TOOLTIP" ), 4 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnNewTask", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnNewTask", "TOOLTIP" ), 5 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnSaveList", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnSaveList", "TOOLTIP" ), 6 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnReload", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnReload", "TOOLTIP" ), 7 )

   TASK_SET_PERSISTENT_TOOLTIP( GetControlHandle( "btnAbout", "TasksWin" ), ;
      GetFormToolTipHandle( "TasksWin" ), ;
      GetProperty( "TasksWin", "btnAbout", "TOOLTIP" ), 8 )

   CENTER WINDOW TasksWin

   ACTIVATE WINDOW TasksWin

RETURN NIL


FUNCTION StartApp()

   LoadTasks()


   MF_SETSEARCHLABEL( "Search: %s" )

   selectedTask := 1

   PaintLegend()

   BuildMenu()
   ShowTask()

   SetProperty( "TasksWin", "hint", "VALUE", ;
      "Move the mouse over the left edge of the window; the four small labels on top are filters by state." )

   UpdateStatusLine( Summary() )

RETURN NIL


FUNCTION BuildMenu()

LOCAL menuPlan
LOCAL row
LOCAL rowIndex
LOCAL groupCount
LOCAL groupLimit
LOCAL addedCount
LOCAL number
LOCAL i

   MF_CLEARITEMS()

   taskRows  := {}
   categories := {}

   groupCount := Len( GetProjects() )
   groupLimit   := GROUP_CAP


   DO WHILE .T.

      menuPlan := BuildMenuPlan( groupCount, groupLimit )

      IF Len( menuPlan ) <= ROW_BUDGET
         EXIT
      ENDIF

      IF Len( expandedProjects ) > 0

         expandedProjects := {}

      ELSEIF groupLimit > 0

         groupLimit--

      ELSEIF groupCount > 1

         groupCount--

      ELSE
         EXIT
      ENDIF

   ENDDO

   addedCount := 0

   FOR i := 1 TO Len( menuPlan )

      row   := menuPlan[ i ]
      rowIndex := -1

      DO CASE

      CASE row[ 1 ] == "S"

         rowIndex := MF_SEPARATOR( row[ 3 ] )

      CASE row[ 1 ] == "C"

         rowIndex := MF_CATEGORY( row[ 2 ], row[ 3 ] )

         IF rowIndex >= 0 .AND. Len( row[ 5 ] ) > 0
            MF_SETICON( rowIndex, row[ 5 ] )
         ENDIF

         IF rowIndex >= 0
            AAdd( categories, rowIndex )
         ENDIF

      OTHERWISE

         rowIndex := MF_ITEM( row[ 2 ], MenuActionBlock( row[ 4 ] ), row[ 3 ] )

         IF rowIndex >= 0

            IF Len( row[ 5 ] ) > 0
               MF_SETICON( rowIndex, row[ 5 ] )
            ENDIF

            number := row[ 6 ]

            IF number > 0
               AAdd( taskRows, { number, rowIndex } )
            ENDIF

         ENDIF

      ENDCASE

      IF rowIndex < 0
         EXIT
      ENDIF

      addedCount++

   NEXT


   MF_TITLE( "Tasks - " + AllTrim( Str( CountPending(), 0 ) ) + " pending" )


   IF selectedTask > 0

      rowIndex := GetTaskRowIndex( selectedTask )

      IF rowIndex >= 0
         MF_SETSEL( rowIndex )
      ENDIF

   ENDIF

RETURN addedCount



FUNCTION BuildMenuPlan( groupCount, groupLimit )

LOCAL menuPlan     := {}
LOCAL names  := GetProjects()
LOCAL project
LOCAL number
LOCAL limit
LOCAL placed
LOCAL remaining
LOCAL i

   AAdd( menuPlan, { "C", "Panel", 0, "", "open", 0 } )
   AAdd( menuPlan, { "I", "New task", 1, "new_task", "new", 0 } )
   AAdd( menuPlan, { "I", "Save the list", 1, "save", "", 0 } )
   AAdd( menuPlan, { "I", "Reload the file", 1, "reload", "", 0 } )
   AAdd( menuPlan, { "I", "Empty the list", 1, "clear", "", 0 } )
   AAdd( menuPlan, { "S", "", 1, "", "", 0 } )

   IF MF_ISPINNED() == 1
      AAdd( menuPlan, { "I", "Unpin the panel", 1, "unpin", "", 0 } )
   ELSE
      AAdd( menuPlan, { "I", "Pin the panel", 1, "pin", "", 0 } )
   ENDIF

   AAdd( menuPlan, { "I", "Hide the panel", 1, "hide", "", 0 } )

   IF showDone
      AAdd( menuPlan, { "I", "Hide the done tasks", 1, "toggle_done", "", 0 } )
   ELSE
      AAdd( menuPlan, { "I", "Show the done tasks", 1, "toggle_done", "", 0 } )
   ENDIF

   AAdd( menuPlan, { "I", "Collapse the groups", 1, "collapse", "", 0 } )
   AAdd( menuPlan, { "S", "", 1, "", "", 0 } )

   i := 0

   FOR EACH project IN names

      i++

      IF i > groupCount
         EXIT
      ENDIF

      AAdd( menuPlan, { "C", TruncateText( project, GROUP_LENGTH ), 0, "", "folder", 0 } )

      limit := groupLimit

      IF IsProjectExpanded( project )
         limit := Len( tasks )
      ENDIF

      placed := 0
      remaining   := 0

      FOR number := 1 TO Len( tasks )

         IF tasks[ number ][ 3 ] == project .AND. IsTaskVisible( number )

            IF placed < limit

               AAdd( menuPlan, { "I", ;
                  TruncateText( StatusMarker( number ) + " " + tasks[ number ][ 1 ], ROW_LENGTH ), ;
                  1, "t:" + AllTrim( Str( number, 0 ) ), "", number } )

               placed++

            ELSE
               remaining++
            ENDIF

         ENDIF

      NEXT

      IF remaining > 0
         AAdd( menuPlan, { "I", "+ " + AllTrim( Str( remaining, 0 ) ) + " more", ;
            1, "more:" + project, "", 0 } )
      ELSEIF IsProjectExpanded( project ) .AND. placed > 0
         AAdd( menuPlan, { "I", "- Take the rest away", 1, "less:" + project, "", 0 } )
      ENDIF

      AAdd( menuPlan, { "S", "", 1, "", "", 0 } )

   NEXT

   AAdd( menuPlan, { "C", "Help", 0, "", "", 0 } )
   AAdd( menuPlan, { "I", "About Tasks", 1, "about", "", 0 } )
   AAdd( menuPlan, { "I", "Exit", 1, "exit", "exit", 0 } )

RETURN menuPlan


FUNCTION MenuActionBlock( key )

RETURN { || DispatchMenuAction( key ) }


FUNCTION DispatchMenuAction( key )

LOCAL message
LOCAL separator
LOCAL project
LOCAL collapseGroups  := .F.
LOCAL addedCount
LOCAL number
LOCAL i

   separator := At( ":", key )

   project := ""

   IF separator > 0
      project := Substr( key, separator + 1 )
   ENDIF

   message := ""

   DO CASE

   CASE key == "new_task"

      message := AddTask()

   CASE key == "note"

      message := SaveNote()

   CASE key == "save"

      message := SaveList()

   CASE key == "reload"

      message := ReloadList()

   CASE key == "clear"

      tasks    := {}
      selectedTask := 0
      message   := "List emptied"

   CASE key == "pin"

      MF_PIN()
      message := "Panel pinned: it stays open"

   CASE key == "unpin"

      MF_UNPIN()
      message := "Panel loose: it closes when the cursor leaves"

   CASE key == "hide"

      MF_HIDE()
      message := "Panel hidden"

   CASE key == "toggle_done"

      showDone := !showDone


      stateFilter := 0

      PaintLegend()

      IF showDone
         message := "The done tasks are visible"
      ELSE
         message := "The done tasks are hidden"
      ENDIF

   CASE key == "collapse"

      collapseGroups  := .T.
      message := "Groups collapsed"

   CASE key == "about"

      AboutTasks()
      message := ""

   CASE key == "exit"

      RELEASE WINDOW TasksWin
      RETURN NIL

   CASE Left( key, 2 ) == "t:"

      number := Val( project )

      IF number >= 1 .AND. number <= Len( tasks )
         selectedTask := number
         message   := "Task selected: " + tasks[ number ][ 1 ]
      ELSE
         message := "Task " + project + " is no longer in the list"
      ENDIF

   CASE Left( key, 5 ) == "more:"

      AAdd( expandedProjects, project )
      message := "Group opened: " + project

   CASE Left( key, 5 ) == "less:"

      CollapseProject( project )
      message := "Group closed: " + project

   ENDCASE

   addedCount := BuildMenu()

   IF collapseGroups

      FOR i := 1 TO Len( categories )
         MF_COLLAPSE( categories[ i ] )
      NEXT

   ENDIF

   IF Left( key, 5 ) == "more:" .AND. !IsProjectExpanded( project )
      message := "There was no room in the menu: something else was collapsed"
   ENDIF

   ShowTask()

   UpdateStatusLine( message + " (" + AllTrim( Str( addedCount, 0 ) ) + " rows in the menu) | " + FilterName() )

RETURN NIL


FUNCTION AddTask()

LOCAL title
LOCAL project

   title := "Task " + AllTrim( Str( Len( tasks ) + 1, 0 ) )

   DO CASE

   CASE selectedTask > 0
      project := tasks[ selectedTask ][ 3 ]

   CASE Len( tasks ) > 0
      project := tasks[ 1 ][ 3 ]

   OTHERWISE
      project := "No project"

   ENDCASE

   AAdd( tasks, { title, PENDING, project, "" } )

   selectedTask := Len( tasks )

RETURN "Added " + title + " in " + project


FUNCTION SaveNote()

LOCAL body

   IF selectedTask == 0
      RETURN "No task selected"
   ENDIF

   body := GetProperty( "TasksWin", "noteEditor", "VALUE" )

   tasks[ selectedTask ][ 4 ] := body

RETURN "Note for " + tasks[ selectedTask ][ 1 ] + " saved (" + ;
   AllTrim( Str( Len( body ), 0 ) ) + " characters)"


FUNCTION SetTaskStatus( newState )

LOCAL name

   IF selectedTask == 0
      UpdateStatusLine( "No task selected" )
      RETURN NIL
   ENDIF

   tasks[ selectedTask ][ 2 ] := newState

   name := StatusName( newState )

   BuildMenu()
   ShowTask()

   UpdateStatusLine( tasks[ selectedTask ][ 1 ] + " moved to " + name + ". " + Summary() )

RETURN NIL


FUNCTION SaveList()

LOCAL written

   written := WriteFile( DATA_FILE, SerializeTasks() )

   IF written
      RETURN AllTrim( Str( Len( tasks ), 0 ) ) + " tasks saved to " + DATA_FILE
   ENDIF

RETURN "Could not write " + DATA_FILE


FUNCTION ReloadList()

LOCAL previousCount

   previousCount := Len( tasks )

   LoadTasks()

   IF Len( tasks ) == 0
      selectedTask := 0
   ELSEIF selectedTask > Len( tasks )
      selectedTask := 1
   ENDIF

   BuildMenu()
   ShowTask()

RETURN "From " + AllTrim( Str( previousCount, 0 ) ) + " to " + ;
   AllTrim( Str( Len( tasks ), 0 ) ) + " tasks, read from " + DATA_FILE


FUNCTION AboutTasks()

   MsgInfo( ;
      "Tasks - a task tracker with the ModernFlyout side panel." + ;
      CHR( 13 ) + CHR( 10 ) + ;
      "The menu is not declared: it is built from the task list and " + ;
      "built again after every action." + CHR( 13 ) + CHR( 10 ) + ;
      "The data lives in " + DATA_FILE + ", next to the executable." , ;
      "About Tasks" )

RETURN ""


*-----------------------------------------------------------
*  What shows on the window side.
*-----------------------------------------------------------

FUNCTION ShowTask()

   IF selectedTask < 1 .OR. selectedTask > Len( tasks )

      SetProperty( "TasksWin", "header", "VALUE", "No task selected" )
      SetProperty( "TasksWin", "details", "VALUE", ;
         "Pick a row of the side menu, or press New task." )
      SetProperty( "TasksWin", "noteEditor", "VALUE", "" )

      PaintFrame( 0 )

      RETURN NIL

   ENDIF

   SetProperty( "TasksWin", "header", "VALUE", tasks[ selectedTask ][ 1 ] )

   SetProperty( "TasksWin", "details", "VALUE", ;
      tasks[ selectedTask ][ 3 ] + " - " + StatusName( tasks[ selectedTask ][ 2 ] ) + ;
      " - task " + AllTrim( Str( selectedTask, 0 ) ) + " of " + ;
      AllTrim( Str( Len( tasks ), 0 ) ) )

   SetProperty( "TasksWin", "noteEditor", "VALUE", tasks[ selectedTask ][ 4 ] )

   PaintFrame( tasks[ selectedTask ][ 2 ] )

RETURN NIL


FUNCTION StatusName( state )

DO CASE

   CASE state = PENDING
      RETURN "Pending"

   CASE state = IN_PROGRESS
      RETURN "In progress"

   CASE state = DONE
      RETURN "Done"

ENDCASE

RETURN "No state"

FUNCTION StatusMarker( number )

DO CASE

   CASE tasks[ number ][ 2 ] = PENDING
      RETURN "o"

   CASE tasks[ number ][ 2 ] = IN_PROGRESS
      RETURN ">"

   CASE tasks[ number ][ 2 ] = DONE
      RETURN "x"

ENDCASE

RETURN "-"


FUNCTION StatusColor( state )

DO CASE

   CASE state = PENDING
      RETURN { 240, 165, 0 }

   CASE state = IN_PROGRESS
      RETURN { 0, 120, 215 }

   CASE state = DONE
      RETURN { 16, 140, 70 }

ENDCASE

RETURN { 128, 128, 128 }


FUNCTION ColorRefStatus( state )

LOCAL color

   color := StatusColor( state )

RETURN color[ 3 ] * 65536 + color[ 2 ] * 256 + color[ 1 ]


FUNCTION PaintFrame( state )

LOCAL color

   color := StatusColor( state )

   SetProperty( "TasksWin", "frameTop",    "BACKCOLOR", color )
   SetProperty( "TasksWin", "frameBottom", "BACKCOLOR", color )
   SetProperty( "TasksWin", "frameLeft",   "BACKCOLOR", color )
   SetProperty( "TasksWin", "frameRight",  "BACKCOLOR", color )

   MF_SetCaptionColor( ColorRefStatus( state ) )

RETURN NIL


FUNCTION ApplyFilter( code )

   IF stateFilter == code
      stateFilter := 0
   ELSE
      stateFilter := code
   ENDIF

   PaintLegend()


   IF selectedTask > 0 .AND. !IsTaskVisible( selectedTask )
      selectedTask := FirstOfFilter()
   ENDIF

   IF selectedTask == 0


      selectedTask := FirstOfFilter()
   ENDIF

   BuildMenu()
   ShowTask()

   UpdateStatusLine( Summary() )

RETURN NIL


FUNCTION FirstOfFilter()

LOCAL number

   FOR number := 1 TO Len( tasks )

      IF IsTaskVisible( number )
         RETURN number
      ENDIF

   NEXT

RETURN 0



FUNCTION CountStatus( code )

LOCAL total := 0
LOCAL row

   FOR EACH row IN tasks

      IF code == NO_STATE

         IF row[ 2 ] < PENDING .OR. row[ 2 ] > DONE
            total++
         ENDIF

      ELSEIF row[ 2 ] == code
         total++
      ENDIF

   NEXT

RETURN total

FUNCTION MatchesFilter( number )

   IF stateFilter == NO_STATE
      RETURN tasks[ number ][ 2 ] < PENDING .OR. ;
             tasks[ number ][ 2 ] > DONE
   ENDIF

RETURN tasks[ number ][ 2 ] == stateFilter


FUNCTION FilterName()

   IF stateFilter == 0
      RETURN "filter: all"
   ENDIF

RETURN "filter: " + StatusName( stateFilter )


FUNCTION Summary()

   RETURN AllTrim( Str( Len( tasks ), 0 ) ) + " tasks | " + ;
          "pending: " + AllTrim( Str( CountStatus( PENDING ), 0 ) ) + " | " + ;
          "in progress: " + AllTrim( Str( CountStatus( IN_PROGRESS ), 0 ) ) + " | " + ;
          "done: " + AllTrim( Str( CountStatus( DONE ), 0 ) ) + " | " + ;
          "no state: " + AllTrim( Str( CountStatus( NO_STATE ), 0 ) ) + " | " + ;
          FilterName() + " | Menu with " + ;
          AllTrim( Str( MF_ITEMCOUNT(), 0 ) ) + " rows."


/* The legend is at once the color key and the selector, and both come out of the
   same filter: with stateFilter 0 the four blocks are painted; with one active the
   chosen one keeps its block and the other three go to the window background with
   the text in the color of the state. */

FUNCTION PaintLegend()

   PaintSwatch( "legendPending",  PENDING )
   PaintSwatch( "legendProgress", IN_PROGRESS )
   PaintSwatch( "legendDone",     DONE )
   PaintSwatch( "legendNone",     NO_STATE )

RETURN NIL


FUNCTION PaintSwatch( name, code )

LOCAL color

   color := StatusColor( code )

   IF stateFilter == 0 .OR. stateFilter == code

      SetProperty( "TasksWin", name, "BACKCOLOR", color )

      IF code == PENDING
         SetProperty( "TasksWin", name, "FONTCOLOR", { 0, 0, 0 } )
      ELSE
         SetProperty( "TasksWin", name, "FONTCOLOR", { 255, 255, 255 } )
      ENDIF

   ELSE

 

      SetProperty( "TasksWin", name, "BACKCOLOR", { 240, 240, 240 } )
      SetProperty( "TasksWin", name, "FONTCOLOR", color )

   ENDIF

RETURN NIL


FUNCTION IsTaskVisible( number )

   IF stateFilter > 0
      RETURN MatchesFilter( number )
   ENDIF

   IF !showDone .AND. tasks[ number ][ 2 ] == DONE
      RETURN .F.
   ENDIF

RETURN .T.


FUNCTION CountPending()

LOCAL total := 0
LOCAL row

   FOR EACH row IN tasks
      IF row[ 2 ] == PENDING
         total++
      ENDIF
   NEXT

RETURN total

FUNCTION GetProjects()

LOCAL names := {}
LOCAL row
LOCAL candidate
LOCAL seen
LOCAL i

   FOR EACH row IN tasks

      candidate := row[ 3 ]
      seen     := .F.

      FOR i := 1 TO Len( names )
         IF names[ i ] == candidate
            seen := .T.
            EXIT
         ENDIF
      NEXT

      IF !seen
         AAdd( names, candidate )
      ENDIF

   NEXT

RETURN names


FUNCTION IsProjectExpanded( project )

LOCAL i

   FOR i := 1 TO Len( expandedProjects )
      IF expandedProjects[ i ] == project
         RETURN .T.
      ENDIF
   NEXT

RETURN .F.


FUNCTION CollapseProject( project )

LOCAL newItems := {}
LOCAL i

   FOR i := 1 TO Len( expandedProjects )
      IF expandedProjects[ i ] != project
         AAdd( newItems, expandedProjects[ i ] )
      ENDIF
   NEXT

   expandedProjects := newItems

RETURN NIL


FUNCTION GetTaskRowIndex( number )

LOCAL pair
LOCAL i

   FOR i := 1 TO Len( taskRows )

      pair := taskRows[ i ]

      IF pair[ 1 ] == number
         RETURN pair[ 2 ]
      ENDIF

   NEXT

RETURN -1


FUNCTION TruncateText( text, length )

   IF Len( text ) <= length
      RETURN text
   ENDIF

RETURN Left( text, length - 3 ) + "..."


FUNCTION UpdateStatusLine( text )

   SetProperty( "TasksWin", "state", "VALUE", text )

RETURN NIL


FUNCTION LoadTasks()

LOCAL text

   text := ReadFile( DATA_FILE )

   IF Len( text ) == 0

      tasks := SeedTasks()
      WriteFile( DATA_FILE, SerializeTasks() )

      RETURN NIL

   ENDIF

   tasks := DeserializeTasks( text )

RETURN NIL


FUNCTION ReadFile( name )

LOCAL handle
LOCAL chunk
LOCAL text
LOCAL bytesRead

   IF !File( name )
      RETURN ""
   ENDIF

   handle := FOPEN( name )

   IF handle < 0
      RETURN ""
   ENDIF

   text  := ""
   chunk := Space( 4096 )

   DO WHILE .T.

      bytesRead := FREAD( handle, @chunk, 4096 )

      IF bytesRead <= 0
         EXIT
      ENDIF

      text += Left( chunk, bytesRead )

      IF bytesRead < 4096
         EXIT
      ENDIF

   ENDDO

   FCLOSE( handle )

RETURN text


FUNCTION WriteFile( name, content )

LOCAL handle

   handle := FCREATE( name, 0 )

   IF handle < 0
      RETURN .F.
   ENDIF

   FWRITE( handle, content, Len( content ) )
   FCLOSE( handle )

RETURN .T.


FUNCTION SerializeTasks()

LOCAL text := ""
LOCAL row

   FOR EACH row IN tasks

      text += Str( row[ 2 ], 0 ) + "|" + EscapeField( row[ 3 ] ) + "|" + ;
              EscapeField( row[ 1 ] ) + "|" + EscapeField( row[ 4 ] ) + ;
              CHR( 13 ) + CHR( 10 )

   NEXT

RETURN text


FUNCTION DeserializeTasks( content )

LOCAL list  := {}
LOCAL lines := SplitLines( content )
LOCAL parts
LOCAL line
LOCAL state

   FOR EACH line IN lines

      parts := SplitFields( line )

      IF Len( parts ) >= 4

         state := Val( parts[ 1 ] )

         IF state >= 1 .AND. state <= 3

            AAdd( list, { UnescapeField( parts[ 3 ] ), state, ;
               UnescapeField( parts[ 2 ] ), UnescapeField( parts[ 4 ] ) } )

         ENDIF

      ENDIF

   NEXT

RETURN list


FUNCTION SplitLines( content )

LOCAL lines := {}
LOCAL current := ""
LOCAL i
LOCAL character

   FOR i := 1 TO Len( content )

      character := Substr( content, i, 1 )

      IF character == Chr( 10 )

         AAdd( lines, RemoveTrailingCR( current ) )
         current := ""

      ELSE
         current += character
      ENDIF

   NEXT

   IF Len( current ) > 0
      AAdd( lines, RemoveTrailingCR( current ) )
   ENDIF

RETURN lines


FUNCTION RemoveTrailingCR( text )

   IF Right( text, 1 ) == Chr( 13 )
      RETURN Left( text, Len( text ) - 1 )
   ENDIF

RETURN text


FUNCTION SplitFields( line )

LOCAL parts := {}
LOCAL current := ""
LOCAL i

   FOR i := 1 TO Len( line )

      IF Substr( line, i, 1 ) == "|"

         AAdd( parts, current )
         current := ""

      ELSE
         current += Substr( line, i, 1 )
      ENDIF

   NEXT

   AAdd( parts, current )

RETURN parts


FUNCTION EscapeField( text )

   text := StrTran( text, "~", "~~" )
   text := StrTran( text, "|", "~p" )
   text := StrTran( text, CHR( 13 ) + CHR( 10 ), "~n" )
   text := StrTran( text, CHR( 10 ), "~n" )
   text := StrTran( text, CHR( 13 ), "" )

RETURN text


FUNCTION UnescapeField( text )

   && First set aside the "~~" pairs (a literal "~"). With the old order,
   && a "~n" or "~p" the user typed as text (saved as "~~n" or "~~p") was
   && expanded like a real newline or pipe: "~~n" ended up as "~" + CRLF
   && and the note got corrupted when task.dat was reloaded. CHR( 1 ) is
   && a marker EscapeField never produces and real text can hardly hold.

   text := StrTran( text, "~~", CHR( 1 ) )
   text := StrTran( text, "~n", CHR( 13 ) + CHR( 10 ) )
   text := StrTran( text, "~p", "|" )

RETURN StrTran( text, CHR( 1 ), "~" )


FUNCTION SeedTasks()

LOCAL list := {}

   AAdd( list, { "Solder the sensor connector", PENDING, "Workshop", ;
      "The wire lifts off with the heat. Try the hotter iron " + ;
      "and clean the track first." } )

   AAdd( list, { "Measure the idle draw", IN_PROGRESS, "Workshop", ;
      "Write down the board's mA with no radios on." } )

   AAdd( list, { "Buy the 5 V supply", PENDING, "Workshop", "" } )

   AAdd( list, { "Renew the car insurance", PENDING, "Home", ;
      "Expires next month. Ask for the green card." } )

   AAdd( list, { "Sort the cable box", DONE, "Home", "" } )

RETURN list
