# Microsoft Developer Studio Project File - Name="nlascexp" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=nlascexp - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "nlascexp.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "nlascexp.mak" CFG="nlascexp - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "nlascexp - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# dfsrc: nlascexp.dle, NovaLogic's 3ds Max 5.1 ASCII scene exporter (the
# mod tools). NovaLogic's version of the SDK sample AsciiExp: the sample's
# Release settings (/G6 /MD /O2), with /GX, against the 3ds Max 5.1 SDK
# (t:\maxsdk-5.1, ext/toolchains). The retail image shows Visual C++ 6.0
# RTM (cl 12.00.8168) and link 6.00.8447 (build/build.mk), and the C
# runtime as MSVCRT.dll.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "nlascexp - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\nlascexp"
# PROP Intermediate_Dir "..\built\Release\nlascexp"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /G6 /MD /W3 /GX /O2 /I "t:\maxsdk-5.1\include" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /c
# ADD CPP /nologo /G6 /MD /W3 /GX /O2 /I "t:\maxsdk-5.1\include" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib comctl32.lib /nologo /subsystem:windows /dll /machine:I386 /out:"..\built\Release\nlascexp\nlascexp.dle"
# ADD LINK32 comctl32.lib kernel32.lib user32.lib maxutil.lib geom.lib core.lib mesh.lib /nologo /subsystem:windows /dll /machine:I386 /def:".\nlascexp.def" /out:"..\built\Release\nlascexp\nlascexp.dle" /libpath:"t:\maxsdk-5.1\lib"

!ENDIF 

# Begin Target

# Name "nlascexp - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\animout.cpp
# End Source File
# Begin Source File

SOURCE=.\bones.cpp
# End Source File
# Begin Source File

SOURCE=.\export.cpp
# End Source File
# Begin Source File

SOURCE=.\nlascexp.cpp
# End Source File
# Begin Source File

SOURCE=.\physique.cpp
# End Source File
# Begin Source File

SOURCE=.\nlascexp.def
# End Source File
# Begin Source File

SOURCE=.\nlascexp.rc
# End Source File
# End Group
# End Target
# End Project
