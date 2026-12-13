# Microsoft Developer Studio Project File - Name="df4oed" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=df4oed - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "df4oed.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "df4oed.mak" CFG="df4oed - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "df4oed - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE 

# dfsrc: df4oed.exe, the object editor ("Graphic Object Editor", a Team
# Sabre mod tool: docs/DF4OED.md). Written for this project. The toolchain
# is the one that the retail image shows: Visual C++ .NET 2002 (cl
# 13.00.9466, msvc-7.00-9466) with its static multithread C runtime
# (libcmt.lib: progress/COMPILERS.md; build/build.mk sets the toolchain),
# /O2, and D3DX 8.1 (dxsdk-8.1). It builds a static library of the objects
# while the editor is incomplete, as dfbhdmed.dsp does; progress/targets.py
# scores the editor from it. The files that the editor shares with the game
# (GLib2, the C library) compile from ..\dfbhd when the editor's version is
# the game's; the others are copies in this directory, changed to the
# editor's older version.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "df4oed - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\df4oed"
# PROP Intermediate_Dir "..\built\Release\df4oed"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /EHsc /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /c
# ADD CPP /nologo /MT /W3 /EHsc /O2 /Gy /I "../dfbhd" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "DFSRC_OED" /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"..\built\Release\df4oed\df4oed.lib"

!ENDIF 

# Begin Target

# Name "df4oed - Win32 Release"
# Begin Group "Editor"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\oedskin.cpp
# End Source File
# Begin Source File

SOURCE=.\oeddestroy.cpp
# End Source File
# Begin Source File

SOURCE=.\oedreg.cpp
# End Source File
# Begin Source File

SOURCE=.\oeddlg.cpp
# End Source File
# Begin Source File

SOURCE=.\oedmatdlg.cpp
# End Source File
# Begin Source File

SOURCE=.\oedmodeless.cpp
# End Source File
# Begin Source File

SOURCE=.\oedfile.cpp
# End Source File
# Begin Source File

SOURCE=.\oedinfo.cpp
# End Source File
# Begin Source File

SOURCE=.\oedrender.cpp
# End Source File
# Begin Source File

SOURCE=.\oedctrl.cpp
# End Source File
# Begin Source File

SOURCE=.\oedfuncs.cpp
# End Source File
# Begin Source File

SOURCE=.\oedmain.cpp
# End Source File
# Begin Source File

SOURCE=.\oedpmesh.cpp
# End Source File
# Begin Source File

SOURCE=.\oedgame.cpp
# End Source File
# Begin Source File

SOURCE=.\oedprev.cpp
# End Source File
# Begin Source File

SOURCE=.\oedcad.cpp
# End Source File
# Begin Source File

SOURCE=.\oedmodel.cpp
# End Source File
# Begin Source File

SOURCE=.\oed3da.cpp
# End Source File
# Begin Source File

SOURCE=.\oedase.cpp
# End Source File
# Begin Source File

SOURCE=.\oed3di.cpp
# End Source File
# Begin Source File

SOURCE=.\oedconv.cpp
# End Source File
# Begin Source File

SOURCE=.\oededit.cpp
# End Source File
# Begin Source File

SOURCE=.\exp3di.cpp
# End Source File
# Begin Source File

SOURCE=.\oedstart.cpp
# End Source File
# Begin Source File

SOURCE=.\oed.h
# End Source File
# End Group
# Begin Group "Game"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\chardefs.cpp
# End Source File
# Begin Source File

SOURCE=.\dxt.cpp
# End Source File
# Begin Source File

SOURCE=.\fixmath.cpp
# End Source File
# Begin Source File

SOURCE=.\texcache.cpp
# End Source File
# Begin Source File

SOURCE=.\mdtcache.cpp
# End Source File
# Begin Source File

SOURCE=.\lights.cpp
# End Source File
# Begin Source File

SOURCE=.\lod.cpp
# End Source File
# Begin Source File

SOURCE=.\eyes.cpp
# End Source File
# Begin Source File

SOURCE=.\vshaders.cpp
# End Source File
# Begin Source File

SOURCE=.\tokfile.cpp
# End Source File
# Begin Source File

SOURCE=.\rstream1.cpp
# End Source File
# Begin Source File

SOURCE=.\tristrip.cpp
# End Source File
# End Group
# Begin Group "GLib2"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\glib.cpp
# End Source File
# Begin Source File

SOURCE=.\gpm.cpp
# End Source File
# Begin Source File

SOURCE=.\gsys.cpp
# SUBTRACT CPP /EHsc
# End Source File
# Begin Source File

SOURCE=.\gsysinfo.cpp
# End Source File
# Begin Source File

SOURCE=.\gfont.cpp
# End Source File
# Begin Source File

SOURCE=.\gpermute.cpp
# End Source File
# Begin Source File

SOURCE=.\gdevice.cpp
# End Source File
# Begin Source File

SOURCE=.\gtexture.cpp
# End Source File
# Begin Source File

SOURCE=.\gobject.cpp
# End Source File
# Begin Source File

SOURCE=.\gtarget.cpp
# End Source File
# End Group
# Begin Group "C library"

# PROP Default_Filter ""
# Begin Source File

SOURCE=.\fastmem.c
# End Source File
# Begin Source File

SOURCE=.\file.c
# End Source File
# Begin Source File

SOURCE=.\memmap.c
# End Source File
# Begin Source File

SOURCE=.\pff.c
# End Source File
# End Group
# End Target
# End Project
