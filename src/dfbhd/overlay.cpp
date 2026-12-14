// overlay.cpp -- the overlays of the game screen: the logs of text (the
// messages, the chat, the reports), the question of a text to the player,
// the chat of the player and its filter, the state of the commands.
// Reconstructed for dfsrc from dfbhd.exe (0x460550..0x464080).

#include "dfint.h"
#include <stdio.h>
#include <string.h>
#include "pilot.h"
#include "hud.h"

// client.h's message buffer (client.h and menu.h do not go together).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern MSGBUF g_Msg;                                         // 0x71e0b8 (clientmsg.cpp)

CHATLINE g_ChatHist[16];                                     // 0x8723b8
char g_AskHist[5][100];                                      // 0x879818, the last answers
ASK g_Ask;                                                   // 0x879a0c
unsigned int g_LastChat;                                     // 0x879b50

int g_872360;                                                // 0x872360
int g_872364;                                                // 0x872364
int g_ControlKeys;                                           // 0x87236c
int g_PlayerRec872368;                                       // 0x872368, the replay file has ended
short g_CmdAxes[8];                                          // 0x872384
unsigned char g_CmdFilter;                                   // 0x872398 (pilot.h: C linkage; farp.cpp, wingman.cpp)
CMDREC g_ReplayRec;                                          // 0x8723a4, the next command of the replay file
int g_HeldCmds[768];                                         // 0x8727f8 (pilot.h: C linkage)
int g_NumJoyCmds;                                            // 0x8737fc, after g_Cmds (pilot.h: C linkage)
int g_ActiveCmds[768];                                        // 0x878c14, after g_Cmds2 (player.cpp)

int g_KeyFrame;                                              // 0x87a7bc, the frame of the last key times
// The keys of the overlays (OverlayKey).
int g_KeyOvr0;                                               // 0x872370, the question: yes
int g_KeyOvr1;                                               // 0x872374, the question: no
int g_KeyOvr2;                                               // 0x872378, continue
int g_KeyOvr3;                                               // 0x87237c, the marks of the score screen
int g_KeyOvr4;                                               // 0x872380

// gameloop.cpp, links.cpp, clientovr.cpp, neticon.cpp (C++ linkage)
extern int g_Unknown9f36a4;                                  // 0x9f36a4
extern int g_Unknown9f36d4;                                  // 0x9f36d4
extern int g_Unknown9f36cc;                                  // 0x9f36cc
extern int g_Unknown9f3700;                                  // 0x9f3700
extern int g_9f3710;                                         // 0x9f3710
extern int g_9f25a4;                                         // 0x9f25a4
extern int g_GameType;                                       // 0x9f21a4
#include "blk_colors.h"
#include "blk_client.h"
extern int g_ShowHelp;                                       // 0x9f36b4
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f20f8;                                         // 0x9f20f8 (links.cpp)
extern int g_9f2100;                                         // 0x9f2100 (links.cpp)
extern int g_9f2108;                                         // 0x9f2108 (links.cpp: not defined yet)
extern int g_NumActiveCmds;                                  // 0x879bb8 (pilot.cpp)
// 0x9f22d8: the texts of the keys F1..F10 (not defined yet). menus.cpp
// copies the macros of the pilot into it (g_9f22d8, MACROS). Before, this
// file had a name of its own for it (a stub of zeros): the chat macros
// were empty in our link.
struct MACROS;
extern MACROS g_9f22d8;                                      // 0x9f22d8
#define g_ChatMacros ((char (*)[0x28])&g_9f22d8)
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
extern "C" int SaveGame(int slot, DFINT unknown);                         // 0x43c170 (savegame.cpp)
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0

extern "C" {
void KeyCommands(int target);                                // 0x463570
int OverlayKey(int key);                                     // 0x4630e0
void SaveFileName(int slot, char *name, int n, char *out);   // 0x4721d0 (mission.cpp)
void RequestLoad(char *name);                                // 0x43c470 (savegame.cpp)
void Send13(short v);                                        // 0x423f00 (clientmsg.cpp)
void ScrollScores(int n);                                    // 0x51dc30 (scores.cpp)
void ToggleMarks(void);                                      // 0x51d360 (scores.cpp)
void SaveStatsFile(void);                                    // 0x51d380
int NumMarks(void);                                          // 0x441bf0 (dlgitems.cpp)
DFINT GetMark(int n);                                          // 0x441c00 (dlgitems.cpp)
void Toggle9dda38(void);                                     // 0x4ac940 (psp.cpp)
void BriefingPage(int d);                                    // 0x51b240 (scores.cpp)
void AskKey(char ch, int ev);                                // 0x4638e0
void MouseCommands(int target);                              // 0x45fdf0 (pilot.cpp)
void PlayerKeyEvent(int event, int arg);                     // 0x489b00 (player.cpp)
void ClipCursorToMenu(void);                                 // 0x4628b0
void DoCommand(int cmd, int a, int b, int c, int flag);      // 0x460550
}

// DoCommand (0x460550): the globals and the functions of other files.
extern int g_9f20e0;                                         // 0x9f20e0 (links.cpp)
extern int g_MouseSpeed;                                     // 0x9f20e4 (links.cpp; not defined yet)
extern int g_9f2120;                                         // 0x9f2120, the colour of the flags (not defined yet)
extern int g_9f2128;                                         // 0x9f2128 (links.cpp)
extern int g_9f212c;                                         // 0x9f212c (links.cpp), the camera of the player
extern int g_9f2130;                                         // 0x9f2130 (not defined yet)
extern int g_9f21c4;                                         // 0x9f21c4, verbose (not defined yet)
extern short g_9f246c;                                       // 0x9f246c (not defined yet)
extern char g_9f2f0f;                                        // 0x9f2f0f (not defined yet)
extern char g_9f1f62[];                                      // 0x9f1f62 (links.cpp), the name of the mission
extern int g_FlagColor;                                      // 0x9f368c (gameloop.cpp)
extern int g_Unknown9f36c8;                                  // 0x9f36c8 (gameloop.cpp), the friendly tags
extern int g_9f36d8;                                         // 0x9f36d8 (gameloop.cpp), the frame of the last save
extern int g_GameState;                                      // 0x9f3704 (gameloop.cpp)
extern int g_Unknown9fb3f8;                                  // 0x9fb3f8 (gameloop.cpp)
extern int g_ShotFlags;                                      // 0x95b9e8 (main.cpp)
extern int g_95baf4;                                         // 0x95baf4 (main.cpp), save the scores
extern int g_95d478;                                         // 0x95d478 (main.cpp; not defined yet)
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_7fab20;                                         // 0x7fab20, the editor of dlgmgr.cpp is on (not defined yet)
// 0x96c768: a field of g_PlayerState (player.h)
struct PLAYERSTATE;
extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)
#define g_96c768 (*(int *)((char *)&g_PlayerState + 0x4d8))
extern int g_ClientUnknown6239e0;                            // 0x6239e0 (dcb.cpp)
extern DFINT g_Snd_PU_EXIT_CONFIRM;                            // 0xa02214 (dbf.cpp)
extern OBJECT *g_Objects;                                    // 0x715900 (items.cpp)
struct GAMESTATS;
extern GAMESTATS g_Stats;                                    // 0x9eaa30 (srvgame.cpp)
#define g_SaveCounts ((unsigned char *)&g_Stats + 0x7c)     // 0x9eaaac: the saves left, the saves
// Fields of g_PlayerState (player.h) in its unknown gaps.
#define PS_INT(off) (*(int *)((char *)&g_PlayerState + (off)))
#define g_MapZoom2 PS_INT(0x170)                             // 0x96c400
#define g_MapOn PS_INT(0x174)                                // 0x96c404
#define g_96c410 PS_INT(0x180)                               // 0x96c410
#define g_96c418 PS_INT(0x188)                               // 0x96c418
#define g_96c41c PS_INT(0x18c)                               // 0x96c41c
#define g_CamObject (*(OBJECT **)&g_PlayerState.unknown240)  // 0x96c4d0
// The function of the commands of an object type (OBJDEF+0x148).
typedef int (*OBJCMDFN)(int cmd, int a, int b, int c, int flag);
#define OBJDEF_CMDFN(d) (*(OBJCMDFN *)((char *)(d) + 0x148))

extern "C" {
void key_CapsLockOff(void);                                  // 0x56a420 (keyboard.c; it takes one argument)
int GetState4(void);                                         // 0x425830 (clientovr.cpp)
void SendGameOver(int a, int b, int c);                      // 0x425870 (clientovr.cpp)
void NextOverlayMode(void);                                  // 0x425d50 (client.cpp)
void SendPoofState(void);                                    // 0x427df0 (neticon.cpp)
void SendUnknown3b(int a);                                   // 0x427e40 (neticon.cpp)
void SendUnknown41(int a);                                   // 0x427e70 (neticon.cpp)
void SendPoof(void);                                         // 0x427ea0 (neticon.cpp)
int BuildObjId(char *buf, int size, OBJECT *obj);            // 0x423130 (clientmsg.cpp)
int BuildShort(char *buf, int size, int v);                  // 0x423170 (clientmsg.cpp)
void SendMark(int index, int on);                            // 0x423f30 (clientmsg.cpp)
void SetVehicleCamera(OBJECT *obj, int mode);                // 0x43bec0 (rotor.cpp)
void DropObject(OBJECT *obj);                                // 0x43d420 (savegame.cpp)
void EditIncrease1(void);                                    // 0x442130 (dlgmgr.cpp)
void EditPrev(void);                                         // 0x442140
void EditNext(void);                                         // 0x442160
void EditDecrease1(void);                                    // 0x442180
void EditIncreaseBig(void);                                  // 0x4422c0
void EditDecreaseBig(void);                                  // 0x4422d0
void EditIncrease15(void);                                   // 0x442420
void EditDecrease15(void);                                   // 0x442430
void ClearDialogQueue(void);                                 // 0x442c70 (missiondlg.cpp)
void TypedCommand(char *text);                               // 0x460260 (pilot.cpp)
void ResetCamAngle(void);                                    // 0x467860 (main.cpp)
int Hook467ad0(int a, int b, int c, int d, int e);           // 0x467ad0 (main.cpp)
char *ExpandText(char *fmt, char *a, char *b, char *c);      // 0x469890 (main.cpp)
int DeleteSaves(int slot, char *name);                       // 0x471ef0 (mission.cpp)
void CycleCamera(int dir);                                   // 0x487f30 (waypoint.cpp)
int PlayerUse(OBJECT *obj, int arg);                         // 0x489a30 (player.cpp)
void ServerBan(int a);                                       // 0x4a1d90 (server.cpp)
void ShowServerCounts(void);                                 // 0x4a6ab0 (srvgame.cpp)
void ServerKick(int a);                                      // 0x4a8120 (srvgame.cpp)
void ServerResetGame(void);                                  // 0x4a95c0 (srvgame.cpp)
void ServerSetDelay(int a);                                  // 0x4ab750 (srvgame.cpp)
int Toggle9dda34(void);                                      // 0x4ac950 (psp.cpp)
int ToggleReport(void);                                      // 0x4ac960 (psp.cpp)
void WritePuntLog(void);                                     // 0x4af9b0 (serverstat.cpp)
void Toggle9e0650(void);                                     // 0x4afc80 (units.cpp)
void Unknown4b4900(void);                                    // 0x4b4900 (gameloop.cpp)
void Screenshot(void);                                       // 0x4b8360 (gameloop.cpp)
void ToggleMap(void);                                        // 0x4bc720 (gameloop.cpp)
void Unknown4bd7a0(void);                                    // 0x4bd7a0 (dbf.cpp)
void PlayMenuSound(DFINT sound);                               // 0x4be3a0 (dbf.cpp)
int OpenWingmanMenu(OBJECT *obj);                            // 0x4ceb60 (wingman.cpp)
void menus_LoadMenu(char *file, void (*init)(void));         // 0x4dc1f0 (mnumain.cpp)
void menus_FreeMenu(void);                                   // 0x4dc280 (mnumain.cpp)
int menus_Loaded(void);                                      // 0x4dc2b0 (mnumain.cpp)
void Toggle64b504(void);                                     // 0x500980 (mdtcache.cpp)
void Toggle64b508(void);                                     // 0x5009a0 (mdtcache.cpp)
int HudOn(void);                                             // 0x500f80 (hud.cpp)
void ToggleHudMode(void);                                    // 0x501810 (hud.cpp)
void ToggleParticles(void);                                  // 0x55d3c0 (ptlfiles.cpp)
}
extern "C++" void CycleBase(int dir);                        // 0x487a30 (waypoint.cpp)
extern "C++" void Unknown4e9990(void);                       // 0x4e9990 (mnupost.cpp)

// Hides all the overlays (as HideOverlays, rcfile.cpp), then sets the
// overlay *p to on (to def when there is no overlay).
static void ShowOverlay(int *p, int on, int def)
{
    if (!p)
        on = def;
    g_Unknown9f36a4 = 0;
    g_Unknown9f36a8 = 0;
    g_Unknown9f36ac = 0;
    g_ShowHelp = 0;
    g_ShowLegend = 0;
    g_Unknown9f36b0 = 0;
    g_Unknown9f36cc = 0;
    g_ShowMap = 0;
    g_Unknown9f36c0 = 0;
    g_Unknown9f36c4 = 0;
    g_Unknown9f36d0 = 0;
    g_Unknown9f36d4 = 0;
    if (p)
        *p = on;
}

// Sends the mark n (Send of 12 to the server).
static void SendMarkCmd(int n)
{
    g_ClientUnknown6239e0 = 1;
    g_Msg.len = BuildShort(g_Msg.data, 0x400, n);
    NetSend(12, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x460550: does the command cmd (an index of g_KeyCmdDefs) with its
// arguments; flag is 1 for the second direction of a key (for example
// back instead of next).
// near: 0x3f (retail loads g_Unknown9f36cc again after the test of
// g_Multiplayer and keeps 2 in a register), 0x20 and 0x191 (registers),
// the mouse speed (one instruction).
void DoCommand(int cmd, int a, int b, int c, int flag)
{
    char buf[120];
    int vehicle;
    OBJDEF *def;
    OBJECT *o;
    int d;

    vehicle = g_PlayerState.player->flags & 4;
    if ((g_KeyCmdDefs[cmd].flags & 1) && vehicle)
        return;
    if ((g_KeyCmdDefs[cmd].flags & 0x40) && !vehicle)
        return;
    if (cmd == 0xfc || g_KeyCmdDefs[cmd].type == 8)
        g_KeyCmdDefs[cmd].flags &= ~0x400;
    if ((g_KeyCmdDefs[cmd].flags & 0x400) && GetState4())
        return;
    if ((g_KeyCmdDefs[cmd].flags & 1) && g_Unknown7c72bc)
        return;
    if (g_9f3710 && g_Multiplayer && (g_KeyCmdDefs[cmd].flags & 1))
        return;
    if ((g_KeyCmdDefs[cmd].flags & 1) && g_9f3710 && c != 0x12345678)
        return;
    if ((g_KeyCmdDefs[cmd].flags & 0x10) && g_Multiplayer)
        return;
    if (Hook467ad0(cmd, a, b, c, flag))
        return;
    def = g_PlayerState.player->def;
    if (def && OBJDEF_CMDFN(def) && OBJDEF_CMDFN(def)(cmd, a, b, c, flag))
        return;

    switch (cmd) {
    case 0x01:
        ((void (*)(int))key_CapsLockOff)(0);
        AskText(MenuText("Misc", "STRMISC_ENTERCMD"), 0, TypedCommand, 60);
        break;
    case 0x02:
        Screenshot();
        break;
    case 0x03:
        g_GameState = 1;
        PlayMenuSound(g_Snd_PU_EXIT_CONFIRM);
        break;
    case 0x04:
        g_GameState = 2;
        break;
    case 0x08:
        g_9f2f0f ^= 1;
        break;
    case 0x7e:
        TypedCommand(g_Ask.last);
        break;
    case 0x7f:
        g_ShotFlags ^= 2;
        break;
    case 0x80:
        ToggleHudMode();
        break;
    case 0x09:
        ShowOverlay(&g_ShowHelp, g_ShowHelp ^ 1, flag);
        break;
    case 0x0a:
        g_9f20e0 ^= 1;
        break;
    case 0x0b:
        if (++g_9f2120 > 5)
            g_9f2120 = 0;
        g_FlagColor = g_TextColors[g_9f2120];
        break;
    case 0x0c:
        g_Unknown9f3700 ^= 1;
        break;
    case 0x0d:
        if (g_Unknown7c72c0)
            QueueCommand(0x53, 0, 0, 0, 0);
        ClearDialogQueue();
        if (a)
            SendMarkCmd((OBJECT *)GetMark(a - 1) - g_Objects);
        else
            SendMarkCmd(0);
        break;
    case 0x14:
        if (!a)
            a = flag ? g_MouseSpeed - 16 : g_MouseSpeed + 16;
        g_MouseSpeed = a;
        if (a >= 0x200)
            g_MouseSpeed = a = 0x1ff;
        else if (a <= 0)
            g_MouseSpeed = a = 1;
        sprintf(buf, "%i", a);
        Report(ExpandText(MenuText("Misc", "STRMISC_MOUSESCALE"), buf, 0, 0), -1, 0x3a2);
        break;
    case 0x15:
        if (!g_Multiplayer && g_9f3710)
            break;
        if (!g_Unknown7c72bc && !g_Unknown7c72c0) {
            if (g_Unknown9f36d4) {
                g_Unknown9f36d4 = 0;
                break;
            }
            if (g_Unknown9f36a4) {
                g_Unknown9f36a4 = 0;
                break;
            }
            if (g_Unknown9f36c4) {
                g_Unknown9f36c4 = 0;
                break;
            }
            if (g_ShowHelp) {
                g_ShowHelp = 0;
                break;
            }
            if (g_Unknown9f36cc & 2) {
                g_Unknown9f36cc = 0;
                break;
            }
            if (g_MapOn) {
                g_MapOn = 0;
                break;
            }
            if (g_ShowMap && !GetState4()) {
                ToggleMap();
                break;
            }
            ShowOverlay(&g_Unknown9f36a4, 1, flag);
            break;
        }
        g_Unknown7c72c0 = 0;
        g_Unknown7c72bc = 0;
        break;
    case 0x1d:
        g_9f2128 ^= 1;
        break;
    case 0x20:
        if (g_Multiplayer) {
            if (!flag)
                CycleCamera(1);
            else
                CycleCamera(-1);
            break;
        }
        if (!HudOn())
            break;
        o = g_CamObject;
        if (!o)
            break;
        if (!flag) {
            if (*((char *)o + 0x287) || *((char *)o + 0x288))
                CycleCamera(1);
        } else if (o != g_PlayerState.objects[0]) {
            CycleCamera(-1);
            if (!*((char *)g_CamObject + 0x287))
                g_CamObject = o;
        }
        break;
    case 0x3d:
        Unknown4b4900();
        break;
    case 0x21:
        if (!g_Multiplayer)
            DropObject(g_PlayerState.player);
        break;
    case 0x3c:
        if (!g_7c7230)
            PlayerUse(g_PlayerState.player, 1);
        break;
    case 0x22:
        if (!g_Multiplayer) {
            d = g_Unknown7c72bc ^ 1;
            g_Unknown9f36a4 = 0;
            g_Unknown7c72bc = d;
            key_Flush();
            if (g_Unknown7c72bc)
                Unknown4bd7a0();
        }
        break;
    case 0x24:
        g_9f2130 ^= 1;
        break;
    case 0x27:
        g_Unknown9f36c4 ^= 1;
        break;
    case 0x28:
        if (g_Multiplayer && g_9f2194) {
            if (++g_Unknown9f36c8 > 2) {
                g_Unknown9f36c8 = 0;
                Report(MenuText("Misc", "STRMISC_FRIENDLYTAGS_OFF"), -1, 0x3a2);
            } else if (g_Unknown9f36c8 == 0) {
                Report(MenuText("Misc", "STRMISC_FRIENDLYTAGS_OFF"), -1, 0x3a2);
            } else if (g_Unknown9f36c8 == 1) {
                Report(MenuText("Misc", "STRMISC_FRIENDLYTAGS_FULL"), -1, 0x3a2);
            } else {
                Report(MenuText("Misc", "STRMISC_FRIENDLYTAGS_BRIEF"), -1, 0x3a2);
            }
        }
        break;
    case 0x3f:
        if (g_Multiplayer)
            g_Unknown9f36cc = g_Unknown9f36cc ? 0 : 2;
        if (g_Unknown9f36cc == 2) {
            d = 0;
        } else {
            g_Unknown9f36cc = 2;
            BriefingPage(0);
            d = g_Unknown9f36cc;
        }
        ShowOverlay(&g_Unknown9f36cc, d, flag);
        break;
    case 0x29:
        if (!g_Multiplayer)
            ShowOverlay(&g_Unknown9f36d0, g_Unknown9f36d0 ^ 0xff, flag);
        break;
    case 0x2a:
        if (!flag)
            CycleBase(1);
        else
            CycleBase(-1);
        break;
    case 0x2b:
        o = g_PlayerState.player->attached;
        if (!o || !(o->def->flags & 0x20))
            ShowOverlay(&g_Unknown9f36d4, g_Unknown9f36d4 ^ 1, flag);
        break;
    case 0x2c:
        ServerKick(a);
        break;
    case 0x2d:
        SendMark(a, b);
        break;
    case 0x2e:
        g_GameState = 5;
        break;
    case 0x2f:
        if (g_9f21c4 ^= 1)
            Report(MenuText("Misc", "STRMISC_VERBOSE_ON"), -1, 0x3a2);
        else
            Report(MenuText("Misc", "STRMISC_VERBOSE_OFF"), -1, 0x3a2);
        break;
    case 0x30:
        if (g_95baf4 ^= 1)
            Report("Save Scores: On", -1, 0x3a2);
        else
            Report("Save Scores: Off", -1, 0x3a2);
        break;
    case 0x32:
        SendGameOver(a, b, c);
        break;
    case 0x34:
        g_96c410 ^= 1;
        break;
    case 0x38:
        g_96c418 -= a;
        break;
    case 0x37:
        g_96c418 += a;
        break;
    case 0x36:
        g_96c41c += a;
        break;
    case 0x35:
        g_96c41c -= a;
        break;
    case 0x39:
        ShowServerCounts();
        break;
    case 0x3a:
        WritePuntLog();
        break;
    case 0x86:
        ((void (*)(int))key_CapsLockOff)(0);
        if (g_Time7c72c8 - g_LastChat > 8)
            AskText(MenuText("Misc", "STRMISC_TALK"), 0, ChatSend7, 60);
        break;
    case 0x65:
        ((void (*)(int))key_CapsLockOff)(0);
        if (g_Time7c72c8 - g_LastChat > 8)
            AskText(MenuText("Misc", "STRMISC_TALK"), 0, ChatSend1, 60);
        break;
    case 0x64:
        ((void (*)(int))key_CapsLockOff)(0);
        if (g_Time7c72c8 - g_LastChat > 8 && g_Multiplayer)
            AskText(MenuText("Misc", "STRMISC_TALKTEAM"), 0, ChatSend2, 60);
        break;
    case 0x66:
        if (g_9f2194 && g_IsHost && g_Multiplayer) {
            if (g_Unknown9f3700)
                Toggle9e0650();
            else
                NextOverlayMode();
        } else if (g_IsHost && g_Multiplayer) {
            Toggle9e0650();
        } else {
            NextOverlayMode();
        }
        break;
    case 0x67:
        ServerSetDelay(a);
        break;
    case 0x68:
        if (g_Multiplayer && g_IsHost)
            AskText(MenuText("Misc", "STRMISC_TALKRED"), 0, ChatSend4, 60);
        break;
    case 0x69:
        if (g_Multiplayer && g_IsHost)
            AskText(MenuText("Misc", "STRMISC_TALKBLUE"), 0, ChatSend5, 60);
        break;
    case 0x6a:
        if (g_Multiplayer && g_IsHost)
            ServerResetGame();
        break;
    case 0x6b:
        ServerBan(a);
        break;
    case 0x81:
        SendPoofState();
        break;
    case 0x83:
        SendPoof();
        break;
    case 0x84:
        SendUnknown3b(a);
        break;
    case 0x85:
        SendUnknown41(a);
        break;
    case 0x82:
        g_Unknown9fb3f8 = !g_Unknown9fb3f8;
        break;
    case 0x6c:
        if (g_Multiplayer && g_IsHost) {
            if (Toggle9dda34())
                Report(MenuText("Misc", "STRMISC_LASTGAME_ON"), -1, 0x3a2);
            else
                Report(MenuText("Misc", "STRMISC_LASTGAME_OFF"), -1, 0x3a2);
        }
        break;
    case 0x77:
        if (g_Multiplayer && g_IsHost) {
            if (ToggleReport())
                Report(MenuText("Misc", "STRMISC_LOCKGAME_ON"), -1, 0x3a2);
            else
                Report(MenuText("Misc", "STRMISC_LOCKGAME_OFF"), -1, 0x3a2);
        }
        break;
    case 0xa3:
        if (vehicle)
            DoCommand(13, 0, 0, 0, 0);
        else if (g_9f3710)
            DoCommand(13, 0, 0, 0, 0);
        break;
    case 0xea:
        if (!g_IsHost || !g_Unknown9f3700)
            ShowOverlay(&g_ShowLegend, g_ShowLegend ^ 1, flag);
        break;
    case 0xd8:
        o = g_PlayerState.player;
        if (g_Multiplayer && o && (o->flags & 4) && !g_96c768) {
            g_Msg.len = BuildObjId(g_Msg.data, 0x400, o);
            NetSend(0x2e, 1, 0x50, g_Msg.data, g_Msg.len);
            g_96c768 = 0x136;
        }
        break;
    case 0xd9:
        o = g_PlayerState.player;
        if (o && ((o->flags & 0x1000000) || GetState4())) {
            if (menus_Loaded())
                menus_FreeMenu();
            else
                menus_LoadMenu("dfvovrly.mnu", Unknown4e9990);
        }
        break;
    case 0x168:
        if (!g_ShowMap && !g_Unknown9f36c0) {
            g_PlayerState.cmapzoom = (int)(g_PlayerState.cmapzoom * 0.98);
            if (g_PlayerState.cmapzoom < 0x1000)
                g_PlayerState.cmapzoom = 0x1000;
        } else {
            g_MapZoom2 = (int)(g_MapZoom2 * 0.98);
            if (g_MapZoom2 < 0x1000)
                g_MapZoom2 = 0x1000;
        }
        break;
    case 0x169:
        if (!g_ShowMap && !g_Unknown9f36c0) {
            g_PlayerState.cmapzoom = (int)(g_PlayerState.cmapzoom * 1.02);
            if (g_PlayerState.cmapzoom > 0x40000)
                g_PlayerState.cmapzoom = 0x40000;
        } else {
            g_MapZoom2 = (int)(g_MapZoom2 * 1.02);
            if (g_MapZoom2 > 0x40000)
                g_MapZoom2 = 0x40000;
        }
        break;
    case 0x16a:
        if (!g_PlayerState.cmapperm) {
            g_MapOn ^= 1;
        } else {
            g_PlayerState.cmapperm = 0;
            g_MapOn = 1;
        }
        break;
    case 0x16b:
        if (g_PlayerState.cmapperm == 1) {
            g_MapOn ^= 1;
        } else {
            g_MapOn = 1;
            g_PlayerState.cmapperm = 1;
        }
        break;
    case 0x17c:
        g_7fab20 ^= 1;
        break;
    case 0x17d:
        if (g_7fab20)
            EditIncrease1();
        break;
    case 0x17e:
        if (g_7fab20)
            EditDecrease1();
        break;
    case 0x17f:
        if (g_7fab20)
            EditIncrease15();
        break;
    case 0x180:
        if (g_7fab20)
            EditDecrease15();
        break;
    case 0x181:
        if (g_7fab20)
            EditPrev();
        break;
    case 0x182:
        if (g_7fab20)
            EditNext();
        break;
    case 0x183:
        if (g_7fab20)
            EditDecreaseBig();
        break;
    case 0x184:
        if (g_7fab20)
            EditIncreaseBig();
        break;
    case 0x12c:
        OpenWingmanMenu(g_PlayerState.player);
        break;
    case 0x185:
        g_95d478 ^= 1;
        break;
    case 0x1a6:
        if (!g_Multiplayer)
            ShowOverlay(&g_Unknown9f36b0, !g_Unknown9f36b0, flag);
        break;
    case 0x1a4:
        if (!g_Multiplayer && !g_9f246c && g_Frame - g_9f36d8 >= 0xba) {
            g_9f36d8 = g_Frame;
            if (g_SaveCounts[0] == g_SaveCounts[1])
                DeleteSaves(g_9f25a4, g_9f1f62);
            ((int (*)(int, char *))SaveGame)(-1, MenuText("Overlays", "STROVER_SLOT"));
        }
        break;
    case 0x191:
        if (!g_CamMode) {
            g_9f212c &= ~1;
            g_ControlKeys |= 0x4000000;
        } else {
            g_9f212c &= ~1;
            SetVehicleCamera(g_PlayerState.player, 0);
            g_ControlKeys |= 0x4000000;
        }
        break;
    case 0x192:
        if (!g_CamMode) {
            if (g_9f212c & 1)
                g_9f212c ^= 4;
            else
                g_9f212c |= 1;
        } else {
            g_9f212c |= 1;
            SetVehicleCamera(g_PlayerState.player, 0);
        }
        g_ControlKeys |= 0x10000000;
        break;
    case 0x193:
        if (!(g_PlayerState.player->flags & 0x10))
            SetVehicleCamera(g_PlayerState.player, 1);
        g_ControlKeys |= 0x8000000;
        break;
    case 0x194:
        if (!(g_PlayerState.player->flags & 0x10))
            SetVehicleCamera(g_PlayerState.player, 2);
        break;
    case 0x195:
        if (!(g_PlayerState.player->flags & 0x10))
            SetVehicleCamera(g_PlayerState.player, 3);
        break;
    case 0x19a:
        if (!g_7fab20)
            g_ControlKeys |= 0x10;
        break;
    case 0x19b:
        if (!g_7fab20)
            g_ControlKeys |= 0x40;
        break;
    case 0x19c:
    case 0x19d:
        if (!g_7fab20) {
            g_CamDist += cmd == 0x19c ? -0x800000 : 0x800000;
            if ((unsigned int)g_CamDist > 0x80000000) {
                if ((unsigned int)g_CamDist < 0xd0000000)
                    g_CamDist = 0xd0000000;
            } else if ((unsigned int)g_CamDist > 0x40000000) {
                g_CamDist = 0x40000000;
            }
            g_ControlKeys |= cmd == 0x19c ? 0x100 : 4;
        }
        break;
    case 0x1a0:
        ResetCamAngle();
        break;
    case 0x19e:
        d = g_CamHeight >> 6;
        if (!g_7fab20) {
            if (d < 0x800)
                d = 0x800;
            g_CamHeight -= d;
            if (g_CamHeight < 0x8000)
                g_CamHeight = 0x8000;
            g_ControlKeys |= 0x80;
        }
        break;
    case 0x19f:
        d = g_CamHeight >> 6;
        if (!g_7fab20) {
            if (d < 0x800)
                d = 0x800;
            g_CamHeight += d;
            if (g_CamHeight > 0x2000000)
                g_CamHeight = 0x2000000;
            g_ControlKeys |= 0x200;
        }
        break;
    case 0x1ea:
        Toggle64b504();
        break;
    case 0x1eb:
        Toggle64b508();
        break;
    case 0x1ec:
        ToggleParticles();
        break;
    case 0x1ed:
        o = g_PlayerState.player;
        if (o && ((o->flags & 0x1000000) || GetState4())) {
            if (menus_Loaded())
                menus_FreeMenu();
            else
                menus_LoadMenu("dfvovrly.mnu", Unknown4e9990);
        }
        break;
    }
}

// 0x461f90: the commands of the frame: those of the keys, the joystick and
// the mouse, then those that wait for this frame (and those of the replay
// file, which are written to the record file). near: retail clears the
// bits of g_ControlKeys through edi (a load, and, store) and keeps frame
// in edi and the zero in esi; ours uses `andl` on the global and the other
// registers. 0x872360..0x872394 are perhaps one structure. More of retail:
// n is in esi and esi is also the zero of the first part (`xor esi,esi` at
// the top, after the copy loop of g_Cmds2 and after DoCommand); cmd (ebx)
// gets frame before the loop (`mov 8(%ebp),%ebx`); the tests after the loop
// have no zero register. Tried (wave 3): `n = 0` at the top and at the end
// of the loop body (two zero registers, 663 to 666 bytes), `n = 0` before
// the loop, `cmd = frame` before the loop, the stores as `= n`, the mask in
// two statements, through a local in a block (all `andl`), through n, i,
// cmd, a or flag (load, and, store, but other registers), a bit field.
void Unknown461f90(int frame)
{
    CMDREC rec;
    int a, b, c, flag;
    int cmd;
    int n, i;

    g_ControlKeys &= ~0x50;
    g_872360 = 0;
    g_872364 = 0;
    g_CmdAxes[0] = 0;
    g_CmdAxes[1] = 0;
    g_CmdAxes[2] = 0;
    g_CmdAxes[3] = 0;
    g_CmdAxes[5] = 0;
    g_CmdAxes[6] = 0;
    g_CmdAxes[7] = 0;
    KeyCommands(frame);
    if (!g_CmdReplay) {
        MouseCommands(frame);
        JoyCommands(frame);
    }
    if (key_ScrollLock())
        QueueCommand(0x98, frame, 0, 1, 1);
    if (!g_Ask.active)
        HeldKeyCommands(frame);
    for (; g_Cmds2.count; g_Cmds2.count--) {
        QueueCommand(g_Cmds2.cmds[0].cmd, frame, g_Cmds2.cmds[0].a, g_Cmds2.cmds[0].b, 0xffffeeee);
        for (i = 0; i < g_Cmds2.count - 1; i++)
            g_Cmds2.cmds[i] = g_Cmds2.cmds[i + 1];
    }
    for (;;) {
        n = 0;
        if (!frame) {
            n = g_Cmds.count;
        } else {
            for (i = 0; i < g_Cmds.count; i++) {
                if (g_Cmds.cmds[i].target > frame)
                    break;
                n++;
            }
        }
        if (!n)
            break;
        if (g_Cmds.count) {
            a = g_Cmds.cmds[0].a;
            cmd = g_Cmds.cmds[0].cmd;
            b = g_Cmds.cmds[0].b;
            flag = (unsigned)cmd >> 31;
            c = g_Cmds.cmds[0].c;
            cmd &= 0x7fffffff;
            for (i = 0; i < g_Cmds.count - 1; i++)
                g_Cmds.cmds[i] = g_Cmds.cmds[i + 1];
            g_Cmds.count--;
        }
        DoCommand(cmd, a, b, c, flag);
    }
    if (g_CmdReplay && !g_PlayerRec872368) {
        while (frame >= g_ReplayRec.target) {
            if (g_CmdRecord) {
                rec.cmd = cmd;
                rec.target = frame;
                rec.a = a;
                rec.b = b;
                rec.c = c;
                fwrite(&rec, sizeof(rec), 1, g_CmdRecord);
            }
            DoCommand(g_ReplayRec.cmd, g_ReplayRec.a, g_ReplayRec.b, g_ReplayRec.c, 0);
            if (!fread(&g_ReplayRec, sizeof(g_ReplayRec), 1, g_CmdReplay)) {
                g_PlayerRec872368 = 1;
                break;
            }
        }
    }
    if (g_PlayerState.player->def && *(void (**)(void))((char *)g_PlayerState.player->def + 0x14c))
        (*(void (**)(void))((char *)g_PlayerState.player->def + 0x14c))();
}

// 0x462230: forgets the keys and the commands that wait.
void ResetCommands(void)
{
    key_Flush();
    key_Clear();
    g_Cmds.count = 0;
    memset(&g_Cmds, 0, sizeof(g_Cmds));
    memset(&g_Cmds2, 0, sizeof(g_Cmds2));
    memset(g_CmdBuf, 0, sizeof(g_CmdBuf));
    if (g_f65504 && g_AppActive)
        mouse_Read();
}

// 0x462290
char *AskTitle(void)
{
    return g_Ask.active ? g_Ask.title : 0;
}

// 0x4622a0
char *AskAnswer(void)
{
    return g_Ask.active ? g_Ask.text : 0;
}

// 0x4622b0: asks the player a text of at most max (100) characters; fn
// gets it.
void AskText(char *title, char *text, ASKFN fn, int max)
{
    int i;

    if (fn && max > 0) {
        if (max > 100)
            max = 100;
        g_Ask.max = max;
        for (i = 0; i < 100; i++) {
            g_Ask.title[i] = 0;
            g_Ask.text[i] = 0;
        }
        if (title)
            strcpy(g_Ask.title, title);
        if (text)
            strcpy(g_Ask.text, text);
        g_Ask.fn = fn;
        g_Ask.active = 1;
    }
}

// 0x462360: starts the commands: the handler of the mouse, the axes, the
// logs and the queues; the lists of the commands that keys hold
// (g_HeldCmds), of the active commands and of the joystick commands, first
// those with a second key, then the others; the keys of the questions.
// near: in the loops of the active and joystick commands, retail loads the
// two operands of the `or` (`and`) in the other order (the induction pointer
// of the active commands is at key2).
void InitCommands(void)
{
    char *s;
    int i;

    g_CmdMode = 0;
    mouse_SetHandler((MOUSEHANDLER)PlayerKeyEvent);
    g_KeyFrame = g_Frame;
    g_AxisMask = 0xff000;
    if (!g_9f20f8)
        g_AxisMask = 0xfb000;
    if (!g_9f2100)
        g_AxisMask ^= 0x8000;
    ClipCursorToMenu();
    memset(g_TextLogs[0].lines, 0, sizeof(g_TextLogs[0].lines));
    g_TextLogs[0].count = 0;
    memset(g_TextLogs[1].lines, 0, sizeof(g_TextLogs[1].lines));
    g_TextLogs[1].count = 0;
    memset(g_TextLogs[2].lines, 0, sizeof(g_TextLogs[2].lines));
    g_TextLogs[2].count = 0;
    memset(g_TextLogs[3].lines, 0, sizeof(g_TextLogs[3].lines));
    g_TextLogs[3].count = 0;
    ResetCommands();
    g_LastChat = g_Time7c72c8;
    memset(g_HeldCmds, 0, sizeof(g_HeldCmds));
    memset(g_ActiveCmds, 0, sizeof(g_ActiveCmds));
    memset(g_JoyCmds, 0, 768 * sizeof(int));
    g_NumHeldCmds = 0;
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && (g_KeyCmdDefs[i].flags & 4)
            && (g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4 | g_KeyCmdDefs[i].button2))
            g_HeldCmds[g_NumHeldCmds++] = i;
    }
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && (g_KeyCmdDefs[i].flags & 4)
            && !(g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4 | g_KeyCmdDefs[i].button2))
            g_HeldCmds[g_NumHeldCmds++] = i;
    }
    g_NumActiveCmds = 0;
    {
    i = 0;
    while (i < 768)
    {
        int keys;
        keys = (g_KeyCmdDefs[i].key2 | (g_KeyCmdDefs[i].flags & 0x300000));
        if (g_KeyCmdDefs[i].id && keys
            && (g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4))
            g_ActiveCmds[g_NumActiveCmds++] = i;
        i++;
    }
    }
    for (i = 0; 768 > i; i++) {
        int keys2 = (g_KeyCmdDefs[i].key2 | (g_KeyCmdDefs[i].flags & 0x300000));
        if (g_KeyCmdDefs[i].id && keys2
            && ((g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4) == 0))
            g_ActiveCmds[g_NumActiveCmds++] = i;
    }
    g_NumJoyCmds = 0;
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && ((g_KeyCmdDefs[i].flags & g_AxisMask) | g_KeyCmdDefs[i].button)
            && (g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].button2)) {
            if (g_9f2108 || g_KeyCmdDefs[i].button < 0x81 || g_KeyCmdDefs[i].button > 0x84)
                g_JoyCmds[g_NumJoyCmds++] = i;
        }
    }
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && ((g_KeyCmdDefs[i].flags & g_AxisMask) | g_KeyCmdDefs[i].button)
            && !(g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].button2)) {
            if (g_9f2108 || g_KeyCmdDefs[i].button < 0x81 || g_KeyCmdDefs[i].button > 0x84)
                g_JoyCmds[g_NumJoyCmds++] = i;
        }
    }
    memset(g_ChatHist, 0, sizeof(g_ChatHist));
    g_KeyOvr0 = 'Y';
    g_KeyOvr1 = 'N';
    g_KeyOvr2 = 'R';
    g_KeyOvr3 = 'A';
    g_KeyOvr4 = 'S';
    s = MenuText("KeyPress", "STRKEYPRESS_YES");
    if (*s)
        g_KeyOvr0 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_NO");
    if (*s)
        g_KeyOvr1 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_RESTART");
    if (*s)
        g_KeyOvr2 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_ADVANCED");
    if (*s)
        g_KeyOvr3 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_SAVE");
    if (*s)
        g_KeyOvr4 = *s;
}

// 0x462790: puts each command of the keyboard at the index of its id.
void SortKeyCmds(void)
{
    KEYCMD tmp;
    int id;
    int i;
    int j;

    for (i = 0; i < 768; i++) {
        id = g_KeyCmdDefs[i].id;
        if (id < 0x300 && id != i) {
            for (j = 0; j < 768; j++) {
                if (g_KeyCmdDefs[j].id == i) {
                    tmp = g_KeyCmdDefs[i];
                    g_KeyCmdDefs[i] = g_KeyCmdDefs[j];
                    g_KeyCmdDefs[j] = tmp;
                    break;
                }
            }
        }
    }
}

// 0x462820
int Asking(void)
{
    return g_Ask.active;
}

// 0x462830: a key, a joystick button or a mouse button of the command i
// is down. (Retail tests the key in memory and loads it again: the test
// reads it as volatile.)
int CmdActive(int i)
{
    int b;

    if (*(volatile short *)&g_KeyCmdDefs[i].key) {
        if (g_KeyDown[g_KeyCmdDefs[i].key])
            return 1;
    }
    if (g_KeyCmdDefs[i].key2 & g_JoyButtons)
        return 1;
    b = g_KeyCmdDefs[i].button;
#ifdef DFSRC_MODERN
    if (b < 1)      // no mouse button (RETAIL_BUGS.md)
        return 0;
#endif
    return (g_JoyState.bits[(b - 1) >> 5] & (1 << ((b - 1) & 31))) != 0;
}

// 0x4628b0: keeps the cursor in the 640x480 menu.
void ClipCursorToMenu(void)
{
    RECT r;

    GetWindowRect(GetDesktopWindow(), &r);
    r.left = 0;
    r.top = 0;
    r.right = 639;
    r.bottom = 479;
    ClipCursor(&r);
}

// 0x4628f0: the chat of the player to the others (channel 2).
void ChatSend2(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_ChatColor, 0x3a2);
            return;
        }
        sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
        g_Msg.len = BuildCharText(g_Msg.data, 0x400, 2, buf);
        NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
        g_LastChat = g_Time7c72c8;
    }
}

// 0x4629a0 (channel 5)
void ChatSend5(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_TeamColor, 0x3a2);
            return;
        }
        if (!g_9f2194) {
            sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
            g_Msg.len = BuildCharText(g_Msg.data, 0x400, 5, buf);
            NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
            g_LastChat = g_Time7c72c8;
        }
    }
}

// 0x462a50 (channel 1)
void ChatSend1(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_TeamColor, 0x3a2);
            return;
        }
        sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
        g_Msg.len = BuildCharText(g_Msg.data, 0x400, 1, buf);
        NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
        g_LastChat = g_Time7c72c8;
    }
}

// 0x462b00 (channel 7)
void ChatSend7(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            Report(text, g_ReportColor, 0x3a2);
            return;
        }
        sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
        g_Msg.len = BuildCharText(g_Msg.data, 0x400, 7, buf);
        NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
        g_LastChat = g_Time7c72c8;
    }
}

// 0x462bb0 (channel 4)
void ChatSend4(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_TeamColor, 0x3a2);
            return;
        }
        if (!g_9f2194) {
            sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
            g_Msg.len = BuildCharText(g_Msg.data, 0x400, 4, buf);
            NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
            g_LastChat = g_Time7c72c8;
        }
    }
}

#include "gamefont.h"
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
extern "C" {
int CountLines(GAMEFONT *font, char *text, int width, int indent); // 0x4f6fa0 (grm.cpp)
void GetScoreTab(int i, int *a, int *b);                     // 0x51de20
}

// 0x462cb0: a text in the log of the messages (log 0) and, broken into
// lines of the width of the score tab, in log 2; the new lines stay at
// least 0xba frames longer than the last one. near: registers (retail
// keeps time in ebx), and retail walks the lines of log 2 with an offset in
// the home slot of text.
void ShowText(char *text, int color, int time)
{
    LOGLINE *l;
    char *p, *dst;
    int x1, x2, y;
    int n, i, count;

    for (i = 39; i >= 1; i--)
        g_TextLogs[0].lines[i] = g_TextLogs[0].lines[i - 1];
    memset(&g_TextLogs[0].lines[0], 0, sizeof(LOGLINE));
    n = strlen(text);
    if (n >= 0x78)
        n = 0x77;
    for (i = 0; i < n; i++)
        g_TextLogs[0].lines[0].text[i] = text[i];
    g_TextLogs[0].lines[0].color = color;
    g_TextLogs[0].lines[0].time = time;
    GetScoreTab(2, &x2, &y);
    GetScoreTab(1, &x1, &y);
    x1 -= 4;
    count = CountLines(&g_GameFonts[1], text, x2 - x1, 0);
    for (i = 39 - count; i >= 0; i--)
        g_TextLogs[2].lines[i + count] = g_TextLogs[2].lines[i];
    memset(g_TextLogs[2].lines, 0, count * sizeof(LOGLINE));
    g_TextLogs[2].lines[0].time = time;
    if (time < g_TextLogs[2].lines[1].time + 0xba)
        g_TextLogs[2].lines[0].time = g_TextLogs[2].lines[1].time + 0xba;
    p = text;
    for (x1 = count; x1; x1--) {
        n = strlen(p) + 1;
        if (n >= 0x78)
            n = 0x77;
        l = &g_TextLogs[2].lines[x1 - 1];
        if (x1 == count) {
            dst = l->text;
        } else {
            strcpy(l->text, "  ");
            dst = l->text + strlen("  ");
        }
        for (i = 0; i < n; i++)
            dst[i] = *p++;
        l->color = color;
    }
}

// 0x462eb0: a report. In a single player game it goes to log 0 (as
// ShowText, in the colour 0xffffe080). Else it goes to log 1 and, broken
// into lines of the width of the score tabs 3 and 4, to log 3.
// near: as ShowText (retail keeps the text pointer and the line offset in
// the home slots of time and text).
void Report(char *text, int color, int time)
{
    LOGLINE *l;
    char *p, *dst;
    int x1, x2, y;
    int n, i, count, k;

    if (!g_Multiplayer) {
        ShowText(text, 0xffffe080, time);
        return;
    }
    if (!*text)
        return;
    for (i = 39; i >= 1; i--)
        g_TextLogs[1].lines[i] = g_TextLogs[1].lines[i - 1];
    memset(&g_TextLogs[1].lines[0], 0, sizeof(LOGLINE));
    n = strlen(text);
    if (n >= 0x78)
        n = 0x77;
    for (i = 0; i < n; i++)
        g_TextLogs[1].lines[0].text[i] = text[i];
    g_TextLogs[1].lines[0].color = color;
    g_TextLogs[1].lines[0].time = time;
    GetScoreTab(4, &x2, &y);
    GetScoreTab(3, &x1, &y);
    x1 -= 4;
    count = CountLines(&g_GameFonts[1], text, x2 - x1, 0);
    for (i = 39 - count; i >= 0; i--)
        g_TextLogs[3].lines[i + count] = g_TextLogs[3].lines[i];
    memset(g_TextLogs[3].lines, 0, count * sizeof(LOGLINE));
    g_TextLogs[3].lines[0].time = time;
    if (time < g_TextLogs[3].lines[1].time + 0xba)
        g_TextLogs[3].lines[0].time = g_TextLogs[3].lines[1].time + 0xba;
    p = text;
    for (k = count; k; k--) {
        n = strlen(p) + 1;
        if (n >= 0x78)
            n = 0x77;
        l = &g_TextLogs[3].lines[k - 1];
        if (k == count) {
            dst = l->text;
        } else {
            strcpy(l->text, "  ");
            dst = l->text + strlen("  ");
        }
        for (i = 0; i < n; i++)
            dst[i] = *p++;
        l->color = color;
    }
}

// 0x4630e0: the keys of the overlays: the question of a load (the keys
// 1..9 load a saved game), the choice of a number (Send13), the end of a
// mission, the pages of the lists, the marks, the help and the briefing.
// 1 when the key is used.
extern "C" int OverlayKey(int key)
{
    OBJECT *mark;
    int n;

    if (g_Unknown9f36a4) {
        if (key == g_KeyOvr0) {
            DoCommand(3, 0, 0, 0, 0);
            return 1;
        }
        if (key == g_KeyOvr1) {
            g_Unknown9f36a4 = 0;
            return 1;
        }
        if (key == g_KeyOvr2) {
            QueueCommand(13, 0, 0, 0, 0);
            return 1;
        }
        if (key >= '1' && key <= ':') {
            char name[0x104];

            SaveFileName(g_9f25a4, g_9f1f62, key - '0', name);
            RequestLoad(name);
            return 1;
        }
    } else if (g_Unknown9f36d4) {
        if (key == '1') {
            Send13(1);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '2') {
            Send13(2);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '3') {
            Send13(3);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '4') {
            Send13(4);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '5') {
            Send13(5);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '6') {
            Send13(6);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '7') {
            Send13(7);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '8') {
            Send13(8);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '9') {
            Send13(9);
            g_Unknown9f36d4 = 0;
            return 1;
        }
    } else if (g_9f3710) {
        if (g_Multiplayer && g_GameType != 2) {
            if (key == VK_PRIOR) {
                ScrollScores(-1);
                return 1;
            }
            if (key == VK_NEXT) {
                ScrollScores(1);
                return 1;
            }
            if (key == g_KeyOvr3)
                ToggleMarks();
            if (key == g_KeyOvr4)
                SaveStatsFile();
        } else {
            if (key >= '1' && key <= ':') {
                char name[0x104];

                SaveFileName(g_9f25a4, g_9f1f62, key - '0', name);
                RequestLoad(name);
                return 1;
            }
            if (key == g_KeyOvr2) {
                g_Unknown7c72c0 = 0;
                QueueCommand(13, 0, 0, 0, 0);
                return 1;
            }
            if (key == VK_RETURN) {
                g_GameState = 1;
                return 1;
            }
            if (key == VK_ESCAPE)
                return 1;
        }
    } else if (g_Multiplayer) {
        if (g_OverlayMode == 1) {
            if (key == VK_PRIOR) {
                if (--g_7c656c < 0)
                    g_7c656c = 1;
                return 1;
            }
            if (key == VK_NEXT) {
                if (++g_7c656c > 1)
                    g_7c656c = 0;
                return 1;
            }
        }
        if (g_PlayerState.player->flags & 4) {
            if (key == VK_SPACE) {
                QueueCommand(13, 0, 0, 0, 0);
                return 1;
            }
            if (key >= 'A' && key <= 'Z') {
                n = key - 'A';
                if (n < NumMarks()) {
                    mark = (OBJECT *)GetMark(n);
                    if (mark && mark->side == g_PlayerState.player->side) {
                        QueueCommand(13, 0, n + 1, 0, 0);
                        return 1;
                    }
                }
            }
        }
        if (g_Unknown9f3700 && g_IsHost && key == VK_RETURN) {
            Toggle9dda38();
            return 1;
        }
        if (!g_9f2194 && key == VK_RETURN) {
            Toggle9dda38();
            return 1;
        }
    }
    if (g_ShowHelp) {
        if (key == VK_PRIOR) {
            TurnHelpPage(0);
            return 1;
        }
        if (key == VK_NEXT) {
            TurnHelpPage(1);
            return 1;
        }
    } else if (g_Unknown9f36cc & 2) {
        if (key == VK_PRIOR) {
            BriefingPage(-1);
            return 1;
        }
        if (key == VK_NEXT) {
            BriefingPage(1);
            return 1;
        }
    }
    return 0;
}

// 0x463570: the commands of the keyboard and of the mouse buttons of the
// frame. First the times that the keys and the buttons are held (3 for
// each frame, at most 0xff and 0x1ff). Then the commands of the keys that
// are released (flag 0x800000). Then, for each key event: the answer of
// the question to the player, or the command of the key and a held second
// key (key3), else the command of the key alone (flag 0x100: only with
// control). Flag 1: not when the player crouches (OBJECT flag 4); flag
// 0x40: only then.
// Retail bug: the released keys read the flag 0x200 of the command of the
// key's index and the time of the command's index (docs/RETAIL_BUGS.md).
// The first search loop reads the flags of the command again for the
// test of 4: the base of the pointer that VC6 makes is then the flags.
extern "C" void KeyCommands(int target)
{
    int ev;
    int k;
    int ask;
    int shift;
    int d;
    int i, j;
    unsigned int hi;
    unsigned int flags;
    int evflags;
    unsigned char type;
    unsigned int bits;
    int t;

    shift = g_PlayerState.player->flags & 4;
    if (g_KeyFrame != g_Frame) {
        d = (g_Frame - g_KeyFrame) * 3;
        for (i = 0; i < 255; i++) {
            if (g_KeyDown[i]) {
                t = g_KeyTime[i] + d;
                if (t > 0xff)
                    t = 0xff;
                g_KeyTime[i] = t;
            } else {
                g_KeyTime[i] = 0;
            }
        }
        for (i = 0; i < 5; i++) {
            bits = g_JoyState.bits[i];
            for (j = 0; j < 5; j++) {
                if (bits & (1 << j)) {
                    t = g_MouseCount[i][j] + d;
                    if (t > 0x1ff)
                        t = 0x1ff;
                    g_MouseCount[i][j] = t;
                } else {
                    g_MouseCount[i][j] = 0;
                }
            }
        }
        g_KeyFrame = g_Frame;
    }
    ask = g_Ask.active;
    for (i = 0; i < 512; i++) {
        if (((char *)g_CmdBuf)[i] && !g_KeyDown[i]) {
            for (j = 0; j < 768; j++) {
                if (g_KeyCmdDefs[j].key == i && (g_KeyCmdDefs[j].flags & 0x800000)) {
#ifdef DFSRC_MODERN
                    // the flags of the command j, the time of the key i
                    // (retail exchanges the indices: RETAIL_BUGS.md)
                    if (g_KeyDown[0x10] || (g_KeyCmdDefs[j].flags & 0x200))
                        hi = 0x80000000;
                    else
                        hi = 0;
                    if (!ask)
                        QueueCommand(g_KeyCmdDefs[j].id | hi, target, ask, g_KeyTime[i], ask);
#else
                    if (g_KeyDown[0x10] || (g_KeyCmdDefs[i].flags & 0x200))
                        hi = 0x80000000;
                    else
                        hi = 0;
                    if (!ask)
                        QueueCommand(g_KeyCmdDefs[j].id | hi, target, ask, g_KeyTime[j], ask);
#endif
                    ((char *)g_CmdBuf)[i] = 0;
                    break;
                }
            }
        }
    }
    while ((ev = key_Any()) != 0) {
        k = ev & 0xff;
        ((char *)g_CmdBuf)[k] = 1;
        if (!(((KEYEVENT *)&ev)->flags & 0x80))
            g_KeyTime[k] = 3;
        if (!g_Ask.active) {
            if (OverlayKey(k))
                goto next;
            for (j = 0; j < 768; j++) {
                flags = g_KeyCmdDefs[j].flags;
                if ((flags & 1) && shift)
                    continue;
                if ((flags & 0x40) && !shift)
                    continue;
                if (flags & 0x800000)
                    continue;
                if (g_CmdFilter && g_KeyCmdDefs[j].type != g_CmdFilter)
                    continue;
                type = g_KeyCmdDefs[j].type;
                if ((type == 8 || type == 12) && type != g_CmdFilter)
                    continue;
                if (g_KeyCmdDefs[j].key3 && !(g_KeyCmdDefs[j].flags & 4) && g_KeyDown[g_KeyCmdDefs[j].key3]
                    && g_KeyCmdDefs[j].key == k) {
                    QueueCommand(g_KeyCmdDefs[j].id, target, 0, g_KeyTime[k], 0);
                    goto next;
                }
            }
            evflags = *(int *)&((KEYEVENT *)&ev)->flags;
            for (j = 0; j < 768; j++) {
                flags = g_KeyCmdDefs[j].flags;
                if ((flags & 1) && shift)
                    continue;
                if ((flags & 0x40) && !shift)
                    continue;
                if (flags & 0x800000)
                    continue;
                if (g_CmdFilter && g_KeyCmdDefs[j].type != g_CmdFilter)
                    continue;
                type = g_KeyCmdDefs[j].type;
                if ((type == 8 || type == 12) && type != g_CmdFilter)
                    continue;
                if (!g_KeyCmdDefs[j].key3 && g_KeyCmdDefs[j].key == k && !(flags & 4)
                    && (!(flags & 0x100) || (evflags & 0x800))) {
                    if (g_KeyDown[0x10] || (g_KeyCmdDefs[j].flags & 0x200))
                        hi = 0x80000000;
                    else
                        hi = 0;
                    QueueCommand(g_KeyCmdDefs[j].id | hi, target, 0, g_KeyTime[k], 0);
                    break;
                }
            }
        } else {
            AskKey(((KEYEVENT *)&ev)->ch, ev);
        }
next:
        ;
    }
}

// 0x462c60: the lines of the logs stay one frame less.
void TickTextLogs(void)
{
    int i;

    for (i = 0; i < 40; i++) {
        if (g_TextLogs[0].lines[i].time)
            g_TextLogs[0].lines[i].time--;
        if (g_TextLogs[2].lines[i].time)
            g_TextLogs[2].lines[i].time--;
        if (g_TextLogs[1].lines[i].time)
            g_TextLogs[1].lines[i].time--;
        if (g_TextLogs[3].lines[i].time)
            g_TextLogs[3].lines[i].time--;
    }
}

// The end of a question.
#define ASKRESET() \
    g_Ask.active = 0; \
    g_Ask.fn = 0; \
    g_Ask.unknown04 = 0; \
    g_Ask.title[0] = 0; \
    g_Ask.text[0] = 0; \
    g_Ask.max = 100; \
    g_Ask.hist = -1

// 0x4638e0: a key of the question: a character, the backspace, the return
// (the answer goes to the function of the question, or is the name of a
// save in the mode 3, and to the history) or the escape; in the mode 1 the
// arrows give the last answers and F1..F10 the texts of the keys.
// near: retail has an epilogue of its own at more returns (28 bytes).
void AskKey(char ch, int ev)
{
    int n;
    int i;

    if (!g_Ask.active)
        return;
    if (g_Ask.active == 1) {
        n = strlen(g_Ask.text);
        switch (ch) {
        case 0:
            switch ((char)ev) {
            case 0x70:
                strcpy(g_Ask.text, g_ChatMacros[0]);
                return;
            case 0x71:
                strcpy(g_Ask.text, g_ChatMacros[1]);
                return;
            case 0x72:
                strcpy(g_Ask.text, g_ChatMacros[2]);
                return;
            case 0x73:
                strcpy(g_Ask.text, g_ChatMacros[3]);
                return;
            case 0x74:
                strcpy(g_Ask.text, g_ChatMacros[4]);
                return;
            case 0x75:
                strcpy(g_Ask.text, g_ChatMacros[5]);
                return;
            case 0x76:
                strcpy(g_Ask.text, g_ChatMacros[6]);
                return;
            case 0x77:
                strcpy(g_Ask.text, g_ChatMacros[7]);
                return;
            case 0x78:
                strcpy(g_Ask.text, g_ChatMacros[8]);
                return;
            case 0x79:
                strcpy(g_Ask.text, g_ChatMacros[9]);
                return;
            case 0x26:
                strcpy(g_Ask.text, g_Ask.last);
                return;
            case 0x28:
                if (++g_Ask.hist > 4)
                    g_Ask.hist = 0;
                strcpy(g_Ask.text, g_AskHist[g_Ask.hist]);
                return;
            }
            break;
        case 8:
            if (n)
                g_Ask.text[n - 1] = 0;
            break;
        case 13:
            g_Ask.active = 0;
            for (i = 0; i < 5; i++)
                if (!_stricmp(g_AskHist[i], g_Ask.text))
                    break;
            if (i >= 5) {
                for (i = 4; i > 0; i--)
                    strcpy(g_AskHist[i], g_AskHist[i - 1]);
                strcpy(g_AskHist[0], g_Ask.text);
            }
            strcpy(g_Ask.last, g_Ask.text);
            g_Ask.fn(g_Ask.text);
            ASKRESET();
            return;
        case 27:
            g_Ask.fn(0);
            ASKRESET();
            return;
        default:
            if (n < g_Ask.max) {
                g_Ask.text[n] = ch;
                g_Ask.text[n + 1] = 0;
                return;
            }
            break;
        }
    } else if (g_Ask.active == 2) {
    } else if (g_Ask.active == 3) {
        n = strlen(g_Ask.text);
        if (ch == 8) {
            if (n)
                g_Ask.text[n - 1] = 0;
        } else if (ch == 13) {
            g_Ask.active = 0;
            for (i = 0; i < 5; i++)
                if (!_stricmp(g_AskHist[i], g_Ask.text))
                    break;
            if (i >= 5) {
                for (i = 4; i > 0; i--)
                    strcpy(g_AskHist[i], g_AskHist[i - 1]);
                strcpy(g_AskHist[0], g_Ask.text);
            }
            strcpy(g_Ask.last, g_Ask.text);
            SaveGame(g_Ask.slot, (DFINT)g_Ask.text);
            g_Ask.active = 0;
            g_Ask.fn = 0;
            g_Ask.unknown04 = 0;
            g_Unknown7c72c0 = 0;
            g_Unknown7c72bc = 0;
            g_Ask.title[0] = 0;
            g_Ask.text[0] = 0;
            g_Ask.max = 100;
            g_Ask.hist = -1;
        } else if (ch == 27) {
            g_Ask.fn(0);
            g_Ask.active = 0;
            g_Ask.fn = 0;
            g_Ask.unknown04 = 0;
            g_Unknown7c72c0 = 0;
            g_Unknown7c72bc = 0;
            g_Ask.title[0] = 0;
            g_Ask.text[0] = 0;
            g_Ask.max = 100;
            g_Ask.hist = -1;
        } else if (n < g_Ask.max) {
            g_Ask.text[n] = ch;
            g_Ask.text[n + 1] = 0;
        }
    }
}

// 0x463f50: a text that the player says: 0 if he said it in the last
// 0x500 ticks, else it goes to the history.
// Retail bug: the shift reads one entry after the end of the history
// (docs/RETAIL_BUGS.md).
int ChatFilter(char *text)
{
    unsigned int now;
    int i;
    int j;

    if (strlen(text) > 59)
        text[59] = 0;
    for (i = 0; i < 16; i++) {
        if (!strcmp(text, g_ChatHist[i].text)) {
            now = g_Time7c72c8;
            if (now - g_ChatHist[i].time > 0x500) {
#ifdef DFSRC_MODERN
                for (j = i; j < 15; j++)    // 16 entries (RETAIL_BUGS.md)
#else
                for (j = i; j < 16; j++)
#endif
                    g_ChatHist[j] = g_ChatHist[j + 1];
                g_ChatHist[15].time = now;
                strcpy(g_ChatHist[15].text, text);
                return 1;
            }
            return 0;
        }
    }
#ifdef DFSRC_MODERN
    for (j = 0; j < 15; j++)
#else
    for (j = 0; j < 16; j++)
#endif
        g_ChatHist[j] = g_ChatHist[j + 1];
    g_ChatHist[15].time = g_Time7c72c8;
    strcpy(g_ChatHist[15].text, text);
    return 1;
}

// 0x464060
void LoadPlayerRec(char *name)
{
    ReadPlayerRec(name);
}
