# Microsoft Developer Studio Project File - Name="dfbhd" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=dfbhd - Win32 Release
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "dfbhd.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "dfbhd.mak" CFG="dfbhd - Win32 Release"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "dfbhd - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE 

# dfsrc: dfbhd.exe, the game. Written for this project. While the game is
# only partly written it builds a static library of the objects that exist
# (they cannot link into an exe yet); progress/targets.py scores them as
# partial_objs. When every object is here, this becomes the "Win32
# Application" project that links dfbhd.exe.
#
# The compile flags are those that the retail code shows (docs/DFBHD.md):
# the wizard's Release settings with the multithreaded static runtime (/MT;
# the image links libcmt.lib), frame pointers kept (/Oy-) and any suitable
# function inlined (/Ob2), scheduled for the Pentium Pro (/G6). Visual C++
# 6.0 SP5 (cl 12.00.8966).

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "dfbhd - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "..\built\Release\dfbhd"
# PROP Intermediate_Dir "..\built\Release\dfbhd"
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
# ADD LIB32 /nologo /out:"..\built\Release\dfbhd\dfbhd.lib"

!ENDIF 

# Begin Target

# Name "dfbhd - Win32 Release"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\action.cpp
# End Source File
# Begin Source File

SOURCE=.\objtype.cpp
# End Source File
# Begin Source File

SOURCE=.\ainode.cpp
# End Source File
# Begin Source File

SOURCE=.\aipath.cpp
# End Source File
# Begin Source File

SOURCE=.\aibrain.cpp
# End Source File
# Begin Source File

SOURCE=.\aitask.cpp
# End Source File
# Begin Source File

SOURCE=.\aiteam.cpp
# End Source File
# Begin Source File

SOURCE=.\ammodef.cpp
# End Source File
# Begin Source File

SOURCE=.\animmap.c
# End Source File
# Begin Source File

SOURCE=.\items.cpp
# End Source File
# Begin Source File

SOURCE=.\bonefile.cpp
# End Source File
# Begin Source File

SOURCE=.\bone.cpp
# End Source File
# Begin Source File

SOURCE=.\chardefs.cpp
# End Source File
# Begin Source File

SOURCE=.\sight.cpp
# End Source File
# Begin Source File

SOURCE=.\actor.cpp
# End Source File
# Begin Source File

SOURCE=.\dcb.cpp
# End Source File
# Begin Source File

SOURCE=.\clientutil.cpp
# End Source File
# Begin Source File

SOURCE=.\clientmsg.cpp
# End Source File
# Begin Source File

SOURCE=.\clientovr.cpp
# End Source File
# Begin Source File

SOURCE=.\client.cpp
# End Source File
# Begin Source File

SOURCE=.\clientcmd.cpp
# End Source File
# Begin Source File

SOURCE=.\neticon.cpp
# End Source File
# Begin Source File

SOURCE=.\cmap.cpp
# End Source File
# Begin Source File

SOURCE=.\briefing.cpp
# End Source File
# Begin Source File

SOURCE=.\control.cpp
# End Source File
# Begin Source File

SOURCE=.\netmsg.cpp
# End Source File
# Begin Source File

SOURCE=.\airweapons.cpp
# End Source File
# Begin Source File

SOURCE=.\helicopter.cpp
# End Source File
# Begin Source File

SOURCE=.\rotor.cpp
# End Source File
# Begin Source File

SOURCE=.\savegame.cpp
# End Source File
# Begin Source File

SOURCE=.\dlgitems.cpp
# End Source File
# Begin Source File

SOURCE=.\dlgmgr.cpp
# End Source File
# Begin Source File

SOURCE=.\missiondlg.cpp
# End Source File
# Begin Source File

SOURCE=.\radiomsg.cpp
# End Source File
# Begin Source File

SOURCE=.\triggers.cpp
# End Source File
# Begin Source File

SOURCE=.\databuf.cpp
# End Source File
# Begin Source File

SOURCE=.\memlist.cpp
# End Source File
# Begin Source File

SOURCE=.\mutex.cpp
# End Source File
# Begin Source File

SOURCE=.\farp.cpp
# End Source File
# Begin Source File

SOURCE=.\aiplane.cpp
# End Source File
# Begin Source File

SOURCE=.\flares.cpp
# End Source File
# Begin Source File

SOURCE=.\attach.cpp
# End Source File
# Begin Source File

SOURCE=.\guns.cpp
# End Source File
# Begin Source File

SOURCE=.\rockets.cpp
# End Source File
# Begin Source File

SOURCE=.\explode.cpp
# End Source File
# Begin Source File

SOURCE=.\keynames.cpp
# End Source File
# Begin Source File

SOURCE=.\helpmenu.cpp
# End Source File
# Begin Source File

SOURCE=.\loadout.cpp
# End Source File
# Begin Source File

SOURCE=.\pilot.cpp
# End Source File
# Begin Source File

SOURCE=.\overlay.cpp
# End Source File
# Begin Source File

SOURCE=.\rcfile.cpp
# End Source File
# Begin Source File

SOURCE=.\itemdefs.cpp
# End Source File
# Begin Source File

SOURCE=.\main.cpp
# End Source File
# Begin Source File

SOURCE=.\terrain.cpp
# End Source File
# Begin Source File

SOURCE=.\mapfile.cpp
# End Source File
# Begin Source File

SOURCE=.\mission.cpp
# End Source File
# Begin Source File

SOURCE=.\bms.cpp
# End Source File
# Begin Source File

SOURCE=.\netcfg.cpp
# End Source File
# Begin Source File

SOURCE=.\novaworld.cpp
# End Source File
# Begin Source File

SOURCE=.\serverini.cpp
# End Source File
# Begin Source File

SOURCE=.\waypoint.cpp
# End Source File
# Begin Source File

SOURCE=.\player.cpp
# End Source File
# Begin Source File

SOURCE=.\powerup.cpp
# End Source File
# Begin Source File

SOURCE=.\effects.cpp
# End Source File
# Begin Source File

SOURCE=.\rounds.cpp
# End Source File
# Begin Source File

SOURCE=.\glass.cpp
# End Source File
# Begin Source File

SOURCE=.\script.cpp
# End Source File
# Begin Source File

SOURCE=.\serverlog.cpp
# End Source File
# Begin Source File

SOURCE=.\server.cpp
# End Source File
# Begin Source File

SOURCE=.\srvgame.cpp
# End Source File
# Begin Source File

SOURCE=.\snapshot.cpp
# End Source File
# Begin Source File

SOURCE=.\psp.cpp
# End Source File
# Begin Source File

SOURCE=.\serverstat.cpp
# End Source File
# Begin Source File

SOURCE=.\units.cpp
# End Source File
# Begin Source File

SOURCE=.\cheats.cpp
# End Source File
# Begin Source File

SOURCE=.\gameloop.cpp
# End Source File
# Begin Source File

SOURCE=.\sortlist.cpp
# End Source File
# Begin Source File

SOURCE=.\dbf.cpp
# End Source File
# Begin Source File

SOURCE=.\score.cpp
# End Source File
# Begin Source File

SOURCE=.\scan.cpp
# End Source File
# Begin Source File

SOURCE=.\links.cpp
# End Source File
# Begin Source File

SOURCE=.\tokfile.cpp
# End Source File
# Begin Source File

SOURCE=.\sysinfo.cpp
# End Source File
# Begin Source File

SOURCE=.\vidtest.cpp
# End Source File
# Begin Source File

SOURCE=.\weapon.cpp
# End Source File
# Begin Source File

SOURCE=.\wingman.cpp
# End Source File
# Begin Source File

SOURCE=.\projectile.cpp
# End Source File
# Begin Source File

SOURCE=.\arty.cpp
# End Source File
# Begin Source File

SOURCE=.\landmine.cpp
# End Source File
# Begin Source File

SOURCE=.\menuctrl.cpp
# End Source File
# Begin Source File

SOURCE=.\credits.cpp
# End Source File
# Begin Source File

SOURCE=.\menus.cpp
# End Source File
# Begin Source File

SOURCE=.\mnumain.cpp
# End Source File
# Begin Source File

SOURCE=.\mnusingle.cpp
# End Source File
# Begin Source File

SOURCE=.\mnucursor.cpp
# End Source File
# Begin Source File

SOURCE=.\keyremap.cpp
# End Source File
# Begin Source File

SOURCE=.\mnustats.cpp
# End Source File
# Begin Source File

SOURCE=.\mnupost.cpp
# End Source File
# Begin Source File

SOURCE=.\boxes.cpp
# End Source File
# Begin Source File

SOURCE=.\wake.cpp
# End Source File
# Begin Source File

SOURCE=.\dxt.cpp
# End Source File
# Begin Source File

SOURCE=.\cinema.cpp
# End Source File
# Begin Source File

SOURCE=.\lod.cpp
# End Source File
# Begin Source File

SOURCE=.\hull.cpp
# End Source File
# Begin Source File

SOURCE=.\sky.cpp
# End Source File
# Begin Source File

SOURCE=.\grm.cpp
# End Source File
# Begin Source File

SOURCE=.\eyes.cpp
# End Source File
# Begin Source File

SOURCE=.\rendutil.cpp
# End Source File
# Begin Source File

SOURCE=.\gsys.cpp
# End Source File
# Begin Source File

SOURCE=.\texcache.cpp
# End Source File
# Begin Source File

SOURCE=.\mdtcache.cpp
# End Source File
# Begin Source File

SOURCE=.\hud.cpp
# End Source File
# Begin Source File

SOURCE=.\hudmisc.cpp
# End Source File
# Begin Source File

SOURCE=.\logfile.cpp
# End Source File
# Begin Source File

SOURCE=.\lights.cpp
# End Source File
# Begin Source File

SOURCE=.\models.cpp
# End Source File
# Begin Source File

SOURCE=.\gpm.cpp
# End Source File
# Begin Source File

SOURCE=.\scores.cpp
# End Source File
# Begin Source File

SOURCE=.\ocean.cpp
# End Source File
# Begin Source File

SOURCE=.\render.cpp
# End Source File
# Begin Source File

SOURCE=.\scorch.cpp
# End Source File
# Begin Source File

SOURCE=.\shaders.cpp
# End Source File
# Begin Source File

SOURCE=.\vshaders.cpp
# End Source File
# Begin Source File

SOURCE=.\shadow.cpp
# End Source File
# Begin Source File

SOURCE=.\rstream1.cpp
# End Source File
# Begin Source File

SOURCE=.\rstream2.cpp
# End Source File
# Begin Source File

SOURCE=.\rstream3.cpp
# End Source File
# Begin Source File

SOURCE=.\polytrn.cpp
# End Source File
# Begin Source File

SOURCE=.\polytrn2.cpp
# End Source File
# Begin Source File

SOURCE=.\polytrnmp.cpp
# End Source File
# Begin Source File

SOURCE=.\tiles.cpp
# End Source File
# Begin Source File

SOURCE=.\particle.cpp
# End Source File
# Begin Source File

SOURCE=.\ptlfiles.cpp
# End Source File
# Begin Source File

SOURCE=.\fixmath.cpp
# End Source File
# Begin Source File

SOURCE=.\sndbank.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\snddebug.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\snddone.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\sndtrig.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\fastmem.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\memmgr.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\file.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\textmgr.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\config.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\input.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\sysmgr.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\keyboard.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\joystick.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\audiowav.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\reverb.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\pff.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\pcx.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\dsound.c
# SUBTRACT CPP /Oy- /Ob2
# End Source File
# Begin Source File

SOURCE=.\memmap.c
# SUBTRACT CPP /Oy-
# End Source File
# Begin Source File

SOURCE=.\extcall.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\string.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\menures.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\screen.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\wnd.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\button.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\font.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\text.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\scrollbar.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\image.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\cursor.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\elements.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\sprite.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\rgb.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\token.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\glib.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gsnap.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gversion.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gimage.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gfont.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gsysinfo.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gdevice.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gpermute.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gtarget.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gtexture.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gobject.cpp
# SUBTRACT CPP /Oy- /G6
# End Source File
# Begin Source File

SOURCE=.\gateapi.c
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\netapi.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\dplay.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\folded.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\inet.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\netsock.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\socket.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\connect.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\que.cpp
# SUBTRACT CPP /Oy- /Ob2 /G6
# End Source File
# Begin Source File

SOURCE=.\mixc.c
# End Source File
# Begin Source File

SOURCE=.\modcfg.c
# End Source File
# Begin Source File

SOURCE=.\timing.c
# End Source File
# Begin Source File

SOURCE=.\rawmouse.c
# End Source File
# Begin Source File

SOURCE=.\xinput.c
# End Source File
# Begin Source File

SOURCE=.\display.cpp
# End Source File
# Begin Source File

SOURCE=.\mixer.asm
# Begin Custom Build
IntDir=.\..\built\Release\dfbhd
InputPath=.\mixer.asm
InputName=mixer

"$(IntDir)\$(InputName).obj" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	t:\msvc-6.00-9044\BIN\ml.exe /nologo /c /coff /Cp /Fo$(IntDir)\$(InputName).obj $(InputPath)

# End Custom Build
# End Source File
# Begin Source File

SOURCE=.\dfbhd.rc
# End Source File
# End Group
# End Target
# End Project
