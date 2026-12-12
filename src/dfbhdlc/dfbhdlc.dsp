# Microsoft Developer Studio Project File - Name="dfbhdlc" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=dfbhdlc - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "dfbhdlc.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "dfbhdlc.mak" CFG="dfbhdlc - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "dfbhdlc - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE 

# dfsrc: dfbhdlc.exe, the second build of the game: the LAN client ("Delta
# Force, Lan Client"), without the in-game browser, the NovaWorld login,
# the host of a multiplayer game, the campaigns and the CD check. Written
# for this project. It compiles the files of the game (..\dfbhd) that are
# different in dfbhdlc.exe, with /D DFSRC_LC; build/link.sh links them with
# the other objects of dfbhd in the place of the dfbhd objects of the same
# names. The flags are those of dfbhd.dsp (also the flags of each file).

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "dfbhdlc - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\dfbhdlc"
# PROP Intermediate_Dir "..\built\Release\dfbhdlc"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /Oy- /Ob2 /G6 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /Oy- /Ob2 /G6 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "DFSRC_LC" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"..\built\Release\dfbhdlc\dfbhdlc.lib"

!ENDIF 

# Begin Target

# Name "dfbhdlc - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\dfbhd\farp.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\main.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\novaworld.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\menus.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\mnumain.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\mnucursor.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\mnupost.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gateapi.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\socket.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# End Group
# End Target
# End Project
