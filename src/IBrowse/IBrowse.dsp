# Microsoft Developer Studio Project File - Name="IBrowse" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=IBrowse - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "IBrowse.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "IBrowse.mak" CFG="IBrowse - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "IBrowse - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# dfsrc: IBrowse.dll, NovaLogic's in-game web browser ("IBrowse 2.0",
# revision 2.0.0.2 of 17 December 2003; docs/IBROWSE.md). Written for this
# project: a "Win32 Dynamic-Link Library" project with its Release settings
# (/MT, /O2, C++ exceptions), for the toolchain that the retail image shows
# -- Visual C++ .NET 2003 (cl 13.10.3077, link 7.10.3077) and its static
# multithread C runtime (progress/COMPILERS.md; build/build.mk sets the
# toolchain). The retail code has no /GS checks. libpng 1.2.1 and zlib
# 1.1.3 (libpng/, zlib/) are static libraries of Visual C++ 6.0 SP5: the
# Rich header's 19 C objects of cl 12.00.8966.
#
# The link order is the retail one: NovaLogic's objects, the import thunks
# of wsock32.lib (the browser calls Winsock without __declspec(dllimport)),
# then libpng and zlib, then the C runtime.
#
# /FORCE:UNRESOLVED: until every function is written, the link leaves the
# calls of the functions that are not written unresolved. The scorer reads
# the map and the objects; the DLL does not run. /OPT:NOREF keeps the
# functions that nothing calls yet in the image (and /OPT:ICF folds the
# empty functions into one, as retail does). All of it goes when the DLL is
# complete.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "IBrowse - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\IBrowse"
# PROP Intermediate_Dir "..\built\Release\IBrowse"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "IBROWSE_EXPORTS" /FD /c
# ADD CPP /nologo /MT /W3 /GX /O2 /I "libpng" /I "zlib" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "IBROWSE_EXPORTS" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib shell32.lib wsock32.lib /nologo /dll /machine:I386 /out:"..\built\Release\IBrowse\IBrowse.dll"
# ADD LINK32 kernel32.lib user32.lib gdi32.lib shell32.lib wsock32.lib /nologo /dll /machine:I386 /out:"..\built\Release\IBrowse\IBrowse.dll" /FORCE:UNRESOLVED /OPT:NOREF /OPT:ICF

!ENDIF 

# Begin Target

# Name "IBrowse - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\browser.cpp
# End Source File
# Begin Source File

SOURCE=.\control.cpp
# End Source File
# Begin Source File

SOURCE=.\fonts.cpp
# End Source File
# Begin Source File

SOURCE=.\layout.cpp
# End Source File
# Begin Source File

SOURCE=.\parse.cpp
# End Source File
# Begin Source File

SOURCE=.\image.cpp
# End Source File
# Begin Source File

SOURCE=.\object.cpp
# End Source File
# Begin Source File

SOURCE=.\http.cpp
# End Source File
# Begin Source File

SOURCE=.\socket.cpp
# End Source File
# Begin Source File

SOURCE=.\table.cpp
# End Source File
# Begin Source File

SOURCE=.\textrun.cpp
# End Source File
# Begin Source File

SOURCE=.\draw.cpp
# End Source File
# Begin Source File

SOURCE=.\cookie.cpp
# End Source File
# Begin Source File

SOURCE=.\cache.cpp
# End Source File
# Begin Source File

SOURCE=.\timer.cpp
# End Source File
# Begin Source File

SOURCE=.\ibrowse.cpp
# End Source File
# Begin Source File

SOURCE=.\errlog.cpp
# End Source File
# Begin Source File

SOURCE=.\ibcrypt.cpp
# End Source File
# Begin Source File

SOURCE=.\novax.cpp
# End Source File
# Begin Source File

SOURCE=.\pcx.cpp
# End Source File
# Begin Source File

SOURCE=.\quant.cpp
# End Source File
# Begin Source File

SOURCE=.\ibwake.cpp
# End Source File
# Begin Source File

SOURCE=.\sysdump.cpp
# End Source File
# Begin Source File

SOURCE=.\ibutil.cpp
# End Source File
# Begin Source File

SOURCE=.\ibcfg.cpp
# End Source File
# Begin Source File

SOURCE=.\url.cpp
# End Source File
# Begin Source File

SOURCE=.\ibdll.cpp
# End Source File
# Begin Source File

SOURCE=.\IBrowse.def
# End Source File
# End Group
# End Target
# End Project
