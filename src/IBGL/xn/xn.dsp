# Microsoft Developer Studio Project File - Name="xn" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=xn - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "xn.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "xn.mak" CFG="xn - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "xn - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE 

# dfsrc: NovaLogic's network library ("xn": memory, files, mutexes,
# threads, TCP, HTTP), as IBGL.dll links it. Written for this project: a
# "Win32 Static Library" project with the Release settings (/MT,
# /O2), compiled by Visual C++ 6.0 SP4 (cl 12.00.8799; build/build.mk sets
# the toolchain): the 13 C objects of that build in IBGL.dll's Rich header.
# The code reads the C runtime's ctype tables in line (single-thread
# headers) and pads its functions with nop.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "xn - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\..\built\Release\xn"
# PROP Intermediate_Dir "..\..\built\Release\xn"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /FD /c
# ADD CPP /nologo /MT /W3 /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"..\..\built\Release\xn\xn.lib"

!ENDIF 

# Begin Target

# Name "xn - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\xnstr.c
# End Source File
# Begin Source File

SOURCE=.\xnmem.c
# End Source File
# Begin Source File

SOURCE=.\xnet.c
# End Source File
# Begin Source File

SOURCE=.\xnmutex.c
# End Source File
# Begin Source File

SOURCE=.\xnfile.c
# End Source File
# Begin Source File

SOURCE=.\xndate.c
# End Source File
# Begin Source File

SOURCE=.\xnsock.c
# End Source File
# Begin Source File

SOURCE=.\xndir.c
# End Source File
# Begin Source File

SOURCE=.\xntcp.c
# End Source File
# Begin Source File

SOURCE=.\xnlog.c
# End Source File
# Begin Source File

SOURCE=.\xncookie.c
# End Source File
# Begin Source File

SOURCE=.\xnthread.c
# End Source File
# Begin Source File

SOURCE=.\xnhttp.c
# End Source File
# End Group
# End Target
# End Project
