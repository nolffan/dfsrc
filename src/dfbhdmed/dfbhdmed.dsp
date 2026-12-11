# Microsoft Developer Studio Project File - Name="dfbhdmed" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=dfbhdmed - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "dfbhdmed.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "dfbhdmed.mak" CFG="dfbhdmed - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "dfbhdmed - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE 

# dfsrc: dfbhdmed.exe, the mission editor. Written for this project. While
# the editor is only partly written it builds a static library of the
# objects that exist; progress/targets.py scores them as partial_objs. It
# compiles the files that the editor shares with the game from ..\dfbhd
# (GLib2, the C library, the fixed-point math), with the flags of the game
# (the same toolchain, VC6 SP5), and the files of the editor from this
# directory (docs/DFBHDMED.md).

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "dfbhdmed - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\dfbhdmed"
# PROP Intermediate_Dir "..\built\Release\dfbhdmed"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /Oy- /Ob2 /G6 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /Oy- /Ob2 /G6 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"..\built\Release\dfbhdmed\dfbhdmed.lib"

!ENDIF 

# Begin Target

# Name "dfbhdmed - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\dfbhd\animmap.c
# End Source File
# Begin Source File

SOURCE=..\dfbhd\fixmath.cpp
# End Source File
# Begin Source File

SOURCE=..\dfbhd\sndbank.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\snddebug.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\snddone.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\sndtrig.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\fastmem.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\memmgr.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\file.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\textmgr.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\config.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\input.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\sysmgr.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\keyboard.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\joystick.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\audiowav.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\reverb.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\pff.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\pcx.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\dsound.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\memmap.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=..\dfbhd\extcall.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\string.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\menures.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\screen.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\wnd.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\button.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\font.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\text.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\scrollbar.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\image.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\cursor.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\elements.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\sprite.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\rgb.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\token.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\glib.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gsnap.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gversion.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gimage.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gfont.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gsysinfo.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gdevice.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gpermute.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gtarget.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gtexture.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gobject.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=..\dfbhd\gateapi.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Group "e01"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\meditems.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e02"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\meddlg.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e03"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\dialogs.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e04"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\map2d.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\fileio.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\dlgloadout.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e05"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\infownd.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\dxt.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\cmdline.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\lod.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\dirlist.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\msglog.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\strutil.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\toolbar.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\vshader.cpp
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\objdefs.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\mapview.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e06"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\itemdefs.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\loadout.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\maptile.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\medexport.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\medview.c
# SUBTRACT CPP /Oy-
# End Source File
# End Group
# Begin Group "e07"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\medmain.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e08"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\medtiler.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\trigtext.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\medmem.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e09"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\mission.c
# SUBTRACT CPP /Oy-
# End Source File
# End Group
# Begin Group "e10"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\gpm.cpp
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\list.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\strlist.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\prefs.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\effects.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\filelist.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\pcxsave.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\surface.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\misdef.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\misedit.c
# SUBTRACT CPP /Oy-
# End Source File
# End Group
# Begin Group "e11"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\textbin.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\tokfile.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\terrdef.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\view3d.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e12"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\view3dwnd.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\wind.cpp
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# Begin Group "e13"

# PROP Default_Filter ""
# End Group
# Begin Group "e14"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\jpeglib.c
# ADD CPP /Od /ZI /GZ /D "_DEBUG" /Fd"../built/Release/dfbhdmed/jpeglib.pdb"
# SUBTRACT CPP /O2 /Oy- /Ob2 /G6 /D "NDEBUG"
# End Source File
# Begin Source File

SOURCE=.\pathpart.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\textload.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# End Group
# End Group
# End Target
# End Project
