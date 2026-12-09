# Tareas.ws

Archivo de conocimiento Workspace para una copia segura de un proyecto Harbour/HMG legacy importado.

- Project file: Tareas.hbp
- Original path: E:\Proyectos\Tareas\Tareas.hbp
- Copia preservada en Sample Legacy. El proyecto original no se modifica.














[WorkspaceBuildKnowledge:Begin]
[BuildSession]
Id=20261208-235311-212663587991080
Target=E:\WorkSpace\examples\Tareas\Tareas.hbp
ExitCode=7
RawLog=E:\WorkSpace\logs\build\20261208-235311-212663587991080\raw.log
IssueCount=3
Errors=3
Warnings=0
Notes=0

[Issue:1]
Type=Error
Tool=linker
File=
Line=0
Column=0
Code=
Message=undefined reference to `hmg_FrameU16Encode'
Raw=E:/WorkSpace/mingw64/bin/../lib/gcc/x86_64-w64-mingw32/16.2.0/../../../../x86_64-w64-mingw32/bin/ld.exe: .hbmk/win/mingw64/ToolTipText.o:ToolTipText.c:(.text+0x34): undefined reference to `hmg_FrameU16Encode'

[Issue:2]
Type=Error
Tool=linker
File=
Line=0
Column=0
Code=
Message=error: ld returned 1 exit status
Raw=collect2.exe: error: ld returned 1 exit status

[Issue:3]
Type=Error
Tool=hbmk2
File=
Line=0
Column=0
Code=
Message=Error: Ejecutando enlazador. 1
Raw=hbmk2[Tareas]: Error: Ejecutando enlazador. 1

[WorkspaceBuildKnowledge:End]
