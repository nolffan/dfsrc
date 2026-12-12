# Microsoft Developer Studio Project File - Name="IBGL" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=IBGL - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "IBGL.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "IBGL.mak" CFG="IBGL - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "IBGL - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# dfsrc: IBGL.dll, the game list library of the in-game browser
# (IBrowse.dll loads it for a page that names it: docs/IBGL.md). Written
# for this project: a "Win32 Dynamic-Link Library" project with its Release
# settings (/MT, /O2), for the toolchain that the retail image shows --
# Visual C++ .NET 2003 (cl 13.10.3077, link 7.10.3077) and its static
# multithread C runtime (progress/COMPILERS.md; build/build.mk sets the
# toolchain). The retail Rich header has no PDB and no /GS code. NovaLogic's
# network library ("xn", xn/xn.dsp) is a static library of Visual C++ 6.0
# SP4 (cl 12.00.8799): the Rich header's 13 C objects of that build.
#
# /FORCE:UNRESOLVED: until every function is written, the link leaves the
# calls of the functions that are not written unresolved. The scorer reads
# the map and the objects; the DLL does not run. /OPT:NOREF and the
# /INCLUDE: of one symbol of each xn object keep the functions that
# nothing calls yet in the image, so the scorer finds them in the map.
# All three go when the DLL is complete.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "IBGL - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\IBGL"
# PROP Intermediate_Dir "..\built\Release\IBGL"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "IBGL_EXPORTS" /FD /c
# ADD CPP /nologo /MT /W3 /O2 /I "xn" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "IBGL_EXPORTS" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib ws2_32.lib /nologo /dll /machine:I386 /out:"..\built\Release\IBGL\IBGL.dll"
# ADD LINK32 kernel32.lib ws2_32.lib /nologo /dll /machine:I386 /out:"..\built\Release\IBGL\IBGL.dll" /FORCE:UNRESOLVED /OPT:NOREF /include:"_xnstr_Copy" /include:"_xnmem_Create" /include:"_xnet_Init" /include:"_xnmutex_Create" /include:"_xnfile_Open" /include:"_xndate_Now" /include:"_xntcp_Startup" /include:"_xndir_Exists" /include:"_xntcp_Create" /include:"_xnlog_Write" /include:"_xncookie_Set" /include:"_xnthread_Create" /include:"_xnhttp_Create"

!ENDIF 

# Begin Target

# Name "IBGL - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\buf.c
# End Source File
# Begin Source File

SOURCE=.\crypt.c
# End Source File
# Begin Source File

SOURCE=.\gl.c
# End Source File
# Begin Source File

SOURCE=.\ibgl.cpp
# End Source File
# Begin Source File

SOURCE=.\ibgldll.cpp
# End Source File
# Begin Source File

SOURCE=.\ping.cpp
# End Source File
# End Group
# End Target
# End Project
