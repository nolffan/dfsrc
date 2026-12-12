# Microsoft Developer Studio Project File - Name="UPDATE" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=UPDATE - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "UPDATE.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "UPDATE.mak" CFG="UPDATE - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "UPDATE - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE 

# dfsrc: UPDATE.EXE, the online updater (NovaLogic Update Wizard). Written
# for this project: a "Win32 Application" project with the Release settings
# of a Visual C++ .NET 2002 project (/MT, /O2), and the toolchain that the
# retail image shows -- Visual C++ .NET 2002 (cl 13.00.9466, msvc-7.00-9466)
# and its multi-thread static C runtime. The three C files are compiled with
# Visual C++ 6.0 (cl 12.00.8168): build/build.mk sets their compiler.

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "UPDATE - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\UPDATE"
# PROP Intermediate_Dir "..\built\Release\UPDATE"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /EHsc /O2 /Ob1 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /c
# ADD CPP /nologo /MT /W3 /EHsc /O2 /Ob1 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:windows /machine:I386 /out:"..\built\Release\UPDATE\UPDATE.EXE"
# ADD LINK32 kernel32.lib user32.lib gdi32.lib comctl32.lib wsock32.lib lz32.lib /nologo /subsystem:windows /machine:I386 /out:"..\built\Release\UPDATE\UPDATE.EXE"

!ENDIF 

# Begin Target

# Name "UPDATE - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\ini.c
# End Source File
# Begin Source File

SOURCE=.\novaftp.c
# End Source File
# Begin Source File

SOURCE=.\wizard.c
# End Source File
# Begin Source File

SOURCE=.\process.c
# End Source File
# Begin Source File

SOURCE=.\xfer.c
# End Source File
# Begin Source File

SOURCE=.\items.cpp
# End Source File
# Begin Source File

SOURCE=.\update.cpp
# End Source File
# Begin Source File

SOURCE=.\UPDATE.rc
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\update.h
# End Source File
# End Group
# End Target
# End Project
