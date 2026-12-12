// mnupost.cpp -- the menus around a multiplayer game: the connection
// (modem, serial, TCP/IP), the screen before the game (PreMenu: the
// passwords, the preference of the team), the music of the menus
// (MENUMUS.SBF), the weapons dialog.
// Reconstructed for dfsrc from dfbhd.exe (0x4e7e00..0x4ea570). The name of
// the file is ours (the boundaries of the map, not proven).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"
#include "sound.h"
#include "object.h"
#include "player.h"
#include "playertail.h"
#include "weapon.h"
#include "netlib.h"
#include "menustack.h"

// The menu records (retail passes their names: the records' addresses).
extern MENUREC g_MainMenuRec;                                // 0x647cf0 (mnumain.cpp)
extern MENUREC g_PreMenuRec;                                 // 0x648b30

// The data of a sound that the menus play (PlaySoundSet).
struct MNUSOUND {
    int pitch;                                  // 0x10000 is 1
    int unknown04;
    int volume;                                 // +0x08
    int unknown0c[4];
};

// A STRINGDATA of string_Find (pilot.h): the text is at +0x24.
struct MNUSTRING {
    char unknown00[0x24];
    char *text;                                 // +0x24
};

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_9f218c;                                         // 0x9f218c, the type of the connection
extern int g_95b804;                                         // 0x95b804

// The globals of this file (.bss 0xaa7a48..0xaa82dc).
int g_aa7a48;                                                // 0xaa7a48, the screen before the game is open
int g_aa7a4c;                                                // 0xaa7a4c, the next action of its pump
int g_aa7a54;                                                // 0xaa7a54
int g_aa7a58;                                                // 0xaa7a58
int g_aa7a5c;                                                // 0xaa7a5c, the preference of the team
int g_aa7a60;                                                // 0xaa7a60, the password of the game
int g_aa7a64;                                                // 0xaa7a64, the password of the team
int g_aa7a68;                                                // 0xaa7a68
int g_aa7a6c;                                                // 0xaa7a6c
char *g_aa7a70;                                              // 0xaa7a70, the title
char *g_GameStatus;                                          // 0xaa7a74 (menu.h)
int g_aa7a78;                                                // 0xaa7a78 (the next global is at 0xaa7ddc)
int g_aa7ddc;                                                // 0xaa7ddc, the music of the menus is loaded
// The names of the three grenades of the weapons dialog (3 x 0x20 bytes;
// the last 8 bytes are g_GrenadeText[0], which is not used).
char g_GrenadeLabels[0x58];                                  // 0xaa7e08
// The code uses the indices 1..4 only. Thus [0] of each array is not used,
// and in retail the arrays overlap (0xaa7e60 + 5 * 8 is after 0xaa7e7c).
char g_GrenadeText[5][8];                                    // 0xaa7e60, of the weapons dialog
int g_GrenadeMax[5];                                         // 0xaa7e7c
int g_Grenades[4];                                           // 0xaa7e88 ([4] is g_GrenadeIds[0])
// The grenades that the character can take (the weapon definitions).
int g_GrenadeIds[60];                                        // 0xaa7e98
int g_NumGrenadeIds;                                         // 0xaa7f88

// A list of the weapons of the weapons dialog (0x118 bytes; three at
// 0xaa7f8c: the primary, the secondary and the accessory weapons).
struct WDLIST {
    int ids[60];                                // +0x00, the weapon definitions
    char name[32];                              // +0xf0, of the selected one
    int index;                                  // +0x110, the selected one
    int count;                                  // +0x114
};
WDLIST g_WdLists[3];                                         // 0xaa7f8c
int g_aa82d4;                                                // 0xaa82d4, the character of the weapons dialog
int g_aa82d8;                                                // 0xaa82d8, the weapons dialog is open
extern "C" struct WEAPONDEF *WeaponDef(int i);               // 0x4cab90 (weapon.cpp)
#define WEAPONTITLE(d) (*(char **)((char *)(d) + 0x280))

// OBJECT +0x244 (object.h does not name it): the character.
#define OBJCHARACTER(o) (*(int *)((char *)(o) + 0x244))

int Unknown4e8e90(void);                                     // 0x4e8e90
int StartHost(void);                                         // 0x4e8720
int JoinGame(void);                                          // 0x4e8a60
extern "C" int GetState4(void);                                       // 0x425830 (clientovr.cpp)
void InitWeaponsDialog(void);                                    // 0x4e9340
int Unknown4e1b90(void);                                     // 0x4e1b90

extern "C" int NetOpenDriver(int type, char **phone, int *serial, char **address);  // 0x4a5350

extern "C" {
void ShowErrorBox(char *caption, char *text);                // 0x46a790 (main.cpp)
void NameListNext(char *name, int *value);                   // 0x499380 (server.cpp)
void ServerReset(void);                                      // 0x499010 (serverlog.cpp)
}
extern int g_9f219c;                                         // 0x9f219c, the kind of the session
extern int g_9f1fc4;                                         // 0x9f1fc4

// 0x4e7e00: the start of the menus after a game (the second handler of
// the menu at .data 0x648a98): the errors of the start, the screen before
// the next game of a server, else the main menu.
int menus_PostStart(void)
{
    if (g_GameState == 2) {
        SetGameMenu(0);
        return 1;
    }
    if (g_GameState != 1) {
        if (g_GameState == 5) {
            ShowErrorBox(0, text_Find(g_ErrText, "Generic Error Strings", "STRE_CDTROUBLE")->text);
            SetGameMenu(0);
            return 1;
        }
        if (g_GameState == 6) {
            ShowErrorBox(0, text_Find(g_ErrText, "Generic Error Strings", "STRE_SYSTEM")->text);
            SetGameMenu(0);
            return 1;
        }
        if (g_GameState == 7) {
            ShowErrorBox(0, text_Find(g_ErrText, "Generic Error Strings", "STRE_PIRATE")->text);
            SetGameMenu(0);
            return 1;
        }
        if (g_GameState == 9 || g_GameState == 10 || g_GameState == 11) {
            g_a34714 = 1;
            g_a34718 = 0;
        }
#ifndef DFSRC_LC
        else if (g_Multiplayer && g_Replay) {
            if (g_9f219c == 1 || g_9f219c == 2) {
                if (g_9f219c == 2)
                    NameListNext(g_9f1f62, &g_9f1fc4);
                g_aa7a4c = 7;
                SetGameMenu(g_PreMenuRec.name);
                return 1;
            }
        }
#endif
    }
    if (!menus_Load()) {
        ShowErrorBox("Menu init error", "MNU_POST: Unable to initialize menu system");
        SetGameMenu(0);
    } else {
        menus_Unknown4e92a0();
        if (!g_Multiplayer) {
            if (g_GameState == 1)
                SetMusicVar(2, 2);
            else
                SetMusicVar(2, 1);
        }
        if (g_Replay)
            ServerReset();
        menus_StopNetwork();
    }
    g_aa7a4c = 1;
    g_a34714 = 1;
    SetGameMenu(g_MainMenuRec.name);
    return 1;
}

// 0x4e7f80: the end of the menus before a game: the music, the options.
void Unknown4e7f80(void)
{
    menus_StopSound();
    SetGameOptions();
    SaveOptions();
    if (!g_Multiplayer) {
        g_aa7a6c = 0;
        g_aa7a4c = 4;
    }
}

// The header of the state message of the game (netmsg.cpp).
struct STATEHDR {
    char data[0x40];
};

extern "C" {
int NwGateLogin(void);                                     // 0x485640, the login to NovaWorld
void ApplyGameOptions(void);                                    // 0x4daf30 (menus.cpp)
void input_ShowCursor(void);                                 // 0x5675b0
void input_HideCursor(void);                                 // 0x5675c0
void BuildStateMsg2(STATEHDR *hdr, unsigned int flags);      // 0x431d40 (netmsg.cpp)
int NetRateOfGame(int type, int *kind);                      // 0x431950 (netmsg.cpp)
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
void ServerSetHost(char *name, int a, int b, char charid);   // 0x4ab6a0 (server.h)
}
extern char *g_DefGameName;                                  // 0x646888 (menus.cpp)
extern int g_95bb48;                                         // 0x95bb48 (main.cpp)
extern char g_95d484[];                                      // 0x95d484 (main.cpp)
extern int g_Player9f1f38;                                   // 0x9f1f38 (links.cpp)
extern int g_Player9f1f3c;                                   // 0x9f1f3c
extern char g_9f1f51[];                                      // 0x9f1f51
extern int g_9f21b0;                                         // 0x9f21b0
extern unsigned char g_9f2150;                               // 0x9f2150, the character
extern int g_9f21a0;                                         // 0x9f21a0, the send rate
extern int g_GameType;                                       // 0x9f21a4
extern char g_PlayerName[];                                  // 0x9f1f28 (links.cpp)
extern unsigned short g_7c7244;                              // 0x7c7244 (client.cpp)
extern unsigned short g_7c7246;                              // 0x7c7246
extern unsigned short g_7c7248;                              // 0x7c7248
extern int g_7c725c;                                         // 0x7c725c (client.cpp)
extern int g_a78f30;                                         // 0xa78f30 (mnucursor.cpp)
extern char g_LocalAddr[];                                   // 0x9dda50 (client.cpp)
extern char g_LocalPort[];                                   // 0x9dda70
extern char g_9dda90[];                                      // 0x9dda90
extern "C" {
void ServerShutdown(void);                                   // 0x4a4530 (srvgame.cpp)
char *CurrentMenu(void);                                     // 0x4bf250
int ClientOpenDriver(int type, char **phone, int *serial, char **address, int port); // 0x425ae0
void ClientJoin(int unknown);                                // 0x425c50 (client.cpp)
int ClientWaitJoin(void);                                    // 0x4261f0 (client.cpp)
}
extern struct STATEMSG g_StateMsg;                           // 0x9f3754
extern int g_StateMsgLen;                                    // 0x9fb3ec

// The text key of the label of g_ErrText in the status line of the game.
inline void ShowStatus(char *label, char *key)
{
    char *t = *GetText(g_ErrText, label, key);

    if (t) {
        g_GameStatus = t;
        txt_SetBuffer("tGameStatus", t, 0x80, menus_TextDone, menus_TextDone);
    }
}

// near: retail puts the test of the end of the system after the first step
// and joins more of the status blocks (tail merge).
// 0x4e7fb0: the pump of the menu after a game (the handler at .data
// 0x648b54): the next action g_aa7a4c (1 and 8 the main menu, 4 the game),
// then the steps of the connection g_aa7a6c: 1 the host, 2 the join (for
// TCP/IP the sessions of the master server first), 4 the wait of the
// answer of the server, 5 the end. 1 when the menus change.
int menus_PostPump(void)
{
    char *addr;
    unsigned long t0;
    int k;
    int r;

    g_7c725c = g_aa7a6c == 4;
    if (g_aa7a54)
        g_aa7a4c = g_aa7a54 == 1 ? 8 : 1;
    if (g_aa7a4c) {
        switch (g_aa7a4c) {
        case 1:
            g_aa7a4c = 0;
#ifndef DFSRC_LC
            if (g_9f218c == 1)
                g_a78f30 = 0;
#endif
            g_aa7a6c = 0;
            ServerShutdown();
            CloseClient();
            g_NetAPI.Leave();
            ServerInit();
            InitClient();
            g_a34714 = 1;
            if (!menus_Load()) {
                ShowErrorBox("Menu init error", "MNU_POST: Unable to initialize menu system");
                SetGameMenu(0);
                return 1;
            }
            SetGameMenu(g_MainMenuRec.name);
            return 1;
        case 4:
            g_aa7a4c = 0;
            SetGameMenu(g_GameLoopRec.name);
            g_Menus.unknown = 1;
            return 1;
        case 8:
            g_aa7a4c = 0;
            g_a34714 = 1;
            if (!menus_Load()) {
                ShowErrorBox("Menu init error", "MNU_POST: Unable to initialize menu system");
                SetGameMenu(0);
                return 1;
            }
            SetGameMenu(g_MainMenuRec.name);
            return 1;
        }
    }
    if (CurrentMenu())
        return 1;
    if (g_aa7a6c == 0) {
        if (g_Replay) {
#ifndef DFSRC_LC
            g_aa7a6c = 1;
#endif
        } else {
            g_aa7a58 = 0;
            g_aa7a6c = 2;
        }
    } else if (g_aa7a6c == 1) {
#ifndef DFSRC_LC
        r = StartHost();
        if (!r)
            g_aa7a6c = 5;
        else {
            switch (r) {
            case 1:
                ShowStatus("Generic Error Strings", "STRE_NOINITPRO");
                break;
            case 2:
                ShowStatus("Generic Error Strings", "STRE_CANTHOST");
                break;
            case 3:
                ShowStatus("Generic Error Strings", "STRE_NOCREATEHOST");
                break;
            case 4:
                ShowStatus("MP Errors", "CVUNKNOWN");
                break;
            }
            g_aa7a54 = 3;
            return 0;
        }
#endif
    } else if (g_aa7a6c == 2) {
        ShowStatus("Generic Strings", "PRE_JOININGSESSION");
        if (g_9f218c == 1) {
            addr = g_LocalAddr;
            if (!atol(g_LocalPort) || (int)strlen(addr) < 8) {
                ShowStatus("MP Errors", "CVSTATCLIENTERR");
                g_aa7a54 = 2;
                return 0;
            }
            if (!ClientOpenDriver(1, 0, 0, &addr, atoi(g_LocalPort))) {
                ShowStatus("Generic Error Strings", "STRE_NOINITPRO");
                g_aa7a54 = 2;
                return 0;
            }
            t0 = GetTickCount();
            g_NetAPI.FreeSessions();
            while (!g_NetAPI.count) {
                g_NetAPI.Enum();
                sys_Pump();
                k = key_Any();
                if (k && (char)k == 0x1b) {
                    ShowStatus("MP Errors", "CVNWTIMEOUT");
                    g_aa7a54 = 2;
                    return 0;
                }
                if (GetTickCount() - t0 > 120000) {
                    ShowStatus("MP Errors", "CVNWTIMEOUT");
                    g_aa7a54 = 2;
                    return 0;
                }
            }
            g_aa7a68 = 0;
        }
        if (!JoinGame())
            return 0;
        g_aa7a6c = 4;
        ClientJoin(atoi(g_9dda90));
    } else if (g_aa7a6c == 4) {
        ShowStatus("Generic Strings", "PRE_VERIFYING");
        for (;;) {
            sys_Pump();
            k = key_Any();
            if (k && (char)k == 0x1b) {
                ShowStatus("MP Errors", "CVUNKNOWNJOIN");
                g_aa7a54 = 3;
                return 0;
            }
            r = ClientWaitJoin();
            if (r)
                break;
        }
        if (r == 1)
            g_aa7a6c = 5;
        else {
            switch (r) {
            case -18:
                ShowStatus("MP Errors", "CVBADLOAD");
                break;
            case -2:
                ShowStatus("MP Errors", "CVOLDVERSION");
                break;
            case -5:
                ShowStatus("MP Errors", "CVNEWVERSION");
                break;
            case -3:
                ShowStatus("MP Errors", "CVTIMEOUT");
                break;
            case -4:
                ShowStatus("MP Errors", "CVBADKEY");
                break;
            case -6:
                ShowStatus("MP Errors", "CVBADBUILD");
                break;
            case -7:
                ShowStatus("MP Errors", "CVBADSPASS");
                g_aa7a64 = 1;
                g_aa7a60 = 0;
                g_aa7a54 = 2;
                return 0;
            case -8:
                ShowStatus("MP Errors", "CVBANNED");
                break;
            case -20:
                ShowStatus("MP Errors", "CVBANNED");
                break;
            case -21:
                ShowStatus("MP Errors", "CVBBONLY");
                break;
            case -9:
                ShowStatus("MP Errors", "CVCLOSED");
                break;
            case -10:
                ShowStatus("MP Errors", "CVSTATSERVER");
                break;
            case -11:
                ShowStatus("MP Errors", "CVUSERONLINE");
                break;
            case -12:
                ShowStatus("MP Errors", "CVNOLOGIN");
                break;
            case -13:
                ShowStatus("MP Errors", "CVLOGINMISMATCH");
                break;
            case -14:
                ShowStatus("MP Errors", "CVNOCHARACTER");
                break;
            case -15:
                ShowStatus("MP Errors", "CVBADRANK");
                break;
            case -16:
                ShowStatus("MP Errors", "CVSTATCLIENTERR");
                break;
            case -17:
                ShowStatus("MP Errors", "CVSTATSYASNO");
                break;
            case -19:
                ShowStatus("MP Errors", "CVBADLOGINCREDENTIALS");
                break;
            case -22:
                ShowStatus("MP Errors", "WRONGMOD");
                break;
            default:
                ShowStatus("MP Errors", "CVUNKNOWN");
                break;
            }
            g_aa7a54 = 2;
            return 0;
        }
    } else if (g_aa7a6c == 5) {
        ShowStatus("Generic Strings", "PRE_CONNECTED");
        g_aa7a4c = 4;
        g_aa7a5c = 0;
        g_aa7a60 = 0;
        g_aa7a64 = 0;
        return 0;
    }
    if (g_af65550) {
        menus_Free();
        SetGameMenu(0);
        return 1;
    }
    return 0;
}

#ifndef DFSRC_LC
// 0x4e8720: hosts the multiplayer game: opens the connection, the game
// (its name, the players, the password, the flags of the service and of
// the passwords) and the player of the host. 0, or the error: 1 the
// connection, 2 the game, 3 the player, 4 the login to NovaWorld.
int StartHost(void)
{
    char name[0x40];
    STATEHDR hdr;
    char player[0x10];
    char *password;
    int max;
    unsigned int flags;
    int r;

    if (!Unknown4e8e90())
        return 1;
    if (g_Options.mp_service == 1 && NwGateLogin() < 0)
        return 4;
    if (g_9f218c == 5 || g_9f218c == 6)
        password = 0;
    else
        password = g_Options.host_password;
    if (!strlen(g_Options.game_name))
        strcpy(g_Options.game_name, g_DefGameName);
    strcpy(name, g_Options.game_name);
    if (g_Options.dedicated)
        strcpy(player, "Host");
    else
        StrCopy(player, g_Pilot->name, 0x10);
    max = g_Options.maxplayers;
    if (g_Options.dedicated)
        max++;
    flags = 0;
    if (g_Options.mp_service == 1)
        flags = 0x400;
    else if (g_Options.mp_service == 2)
        flags = 0x100;
    else if (g_Options.mp_service == 4)
        flags = 0x200;
    flags |= 0x800;
    if (g_Options.mp_service == 1 && g_Options.hostrequiresnovaworldlogin)
        flags &= ~0x800;
    if ((g_Options.mp_gametype == 1 || g_Options.mp_gametype == 2) && (g_Options.mpattrib & 4))
        flags |= 4;
    if (g_Options.host_password[0])
        flags |= 8;
    if (g_Options.mp_gametype != 0 && g_Options.mp_gametype != 4 && g_Options.mp_gametype != 9) {
        if (g_Options.red_password[0])
            flags |= 0x10;
        if (g_Options.blue_password[0])
            flags |= 0x20;
        if (g_Options.yellow_password[0])
            flags |= 0x40;
        if (g_Options.violet_password[0])
            flags |= 0x80;
    }
    if (g_9f218c == 6)
        input_ShowCursor();
    do
        r = g_NetAPI.Host(name, (int)player, max, password, g_Options.mp_gametype,
                          g_Options.dedicated, g_95bb48, flags);
    while (r == 1);
    if (g_9f218c == 6)
        input_HideCursor();
    if (r == -1)
        return 2;
    ApplyGameOptions();
    ServerInit();
    memset(&hdr, 0, sizeof(hdr));
    hdr.data[0x11] = (char)g_Player9f1f38;
    hdr.data[0x12] = (char)g_9f21b0;
    *(short *)&hdr.data[0x16] = *(short *)&g_9f2150;
    StrCopy(&hdr.data[0x20], g_95d484, 0x20);
    if (strlen(g_9f1f51))
        strcpy(hdr.data, g_9f1f51);
    if (g_Player9f1f3c)
        hdr.data[0x11] |= 0x80;
    BuildStateMsg2(&hdr, flags);
    if (g_NetAPI.CreatePlayer(player, 1, &g_StateMsg, g_StateMsgLen) == 1) {
        g_NetAPI.Leave();
        return 3;
    }
    ServerSetHost(player, g_Player9f1f38, g_Player9f1f3c, g_9f2150);
    g_9f21a0 = NetRateOfGame(g_9f218c, 0);
    return 0;
}
#endif // DFSRC_LC

// near: retail joins the first error blocks with the last one (tail
// merge); ours keeps a copy of the status of the search.
// 0x4e8a60: joins the game g_aa7a68 of the sessions of the service (the
// flags 0x400 NovaWorld, 0x100 and 0x200 the others) and creates the
// player. 1, or 0 with the error in the status line: g_aa7a54 1 when a
// password is missing (g_aa7a60 the game, g_aa7a64 the team), else 2.
int JoinGame(void)
{
    NETAPISESSION *s;
    int n;
    unsigned int flags;
    int r;
    int k;
    STATEHDR hdr;

    if (!g_NetAPI.count) {
        ShowStatus("MP Errors", "CVUNABLETOCREATE");
        g_aa7a54 = 2;
        return 0;
    }
    if (g_aa7a68 >= g_NetAPI.count) {
        ShowStatus("MP Errors", "CVUNABLETOCREATE");
        g_aa7a54 = 2;
        return 0;
    }
    n = 0;
    for (s = g_NetAPI.first; s; s = s->next) {
        if (s->user[3] & 0x400) {
            if (g_Options.mp_service == 1)
                goto match;
        } else if (s->user[3] & 0x100) {
            if (g_Options.mp_service == 2)
                goto match;
        } else if (!(s->user[3] & 0x200) || g_Options.mp_service == 4) {
        match:
            if (n == g_aa7a68)
                goto found;
            n++;
        }
    }
    ShowStatus("MP Errors", "CVUNABLETOCREATE");
    g_aa7a54 = 2;
    return 0;
found:
    g_GameType = s->user[0];
    flags = s->user[3];
    g_aa7a58 = flags;
    if ((flags & 8) && !g_Options.join_password[0]) {
        ShowStatus("MP Errors", "CVNEEDPW");
        g_aa7a54 = 1;
        g_aa7a60 = 1;
        return 0;
    }
    if (!g_Options.team_password[0] && (flags & 0xf0)) {
        ShowStatus("MP Errors", "CVNEEDPW");
        g_aa7a54 = 1;
        g_aa7a64 = 1;
        return 0;
    }
    InitClient();
    while ((r = g_NetAPI.Join(s, g_Options.join_password)) == 1) {
        sys_Pump();
        k = key_Any();
        if (k && (char)k == 0x1b)
            return 0;
    }
    if (r == -1) {
        ShowStatus("MP Errors", "CVUNKNOWNJOIN");
        g_aa7a54 = 2;
        return 0;
    }
    if (r == -3) {
        ShowStatus("MP Errors", "CVSERVERFULL");
        g_aa7a54 = 2;
        return 0;
    }
    if (r == -2) {
        ShowStatus("MP Errors", "CVINCORRECTPW");
        g_aa7a54 = 2;
        g_aa7a60 = 1;
        g_aa7a64 = 0;
        return 0;
    }
    ApplyGameOptions();
    memset(&hdr, 0, sizeof(hdr));
    hdr.data[0x11] = (char)g_Player9f1f38;
    hdr.data[0x12] = (char)g_9f21b0;
    *(short *)&hdr.data[0x16] = *(short *)&g_9f2150;
    StrCopy(&hdr.data[0x20], g_95d484, 0x20);
    if (strlen(g_9f1f51))
        strcpy(hdr.data, g_9f1f51);
    if (g_Player9f1f3c)
        hdr.data[0x11] |= 0x80;
    if ((flags & 0x402) == 0x402)
        mnu_Nop();
    BuildStateMsg2(&hdr, flags);
    r = g_NetAPI.CreatePlayer(g_PlayerName, 0, &g_StateMsg, g_StateMsgLen);
    if (!r) {
        g_NetAPI.GetLocalId(10);
        g_9f21a0 = NetRateOfGame(g_9f218c, 0);
        g_7c7246 = NetRateOfGame(g_9f218c, 0);
        g_7c7244 = NetRateOfGame(g_9f218c, 0);
        g_7c7248 = 0;
        return 1;
    }
    if (r == -3) {
        ShowStatus("MP Errors", "CVSERVERFULL");
        g_aa7a54 = 2;
        return 0;
    }
    ShowStatus("MP Errors", "CVUNABLETOCREATE");
    g_aa7a54 = 2;
    g_NetAPI.Leave();
    return 0;
}

// 0x4e8e90: opens the connection of the type g_9f218c (1 TCP/IP, 2 the
// broadcast, 3, 4, 5 the modem, 6 the serial port).
int Unknown4e8e90(void)
{
    char *address;
    char *phone;

    switch (g_9f218c) {
    case 1:
        address = g_Options.internet_address;
        return NetOpenDriver(1, 0, 0, &address);
    case 3:
        return NetOpenDriver(3, 0, 0, 0);
    case 2:
        address = "255.255.255.255";
        return NetOpenDriver(2, 0, 0, &address);
    case 4:
        address = g_Options.internet_address;
        return NetOpenDriver(4, 0, 0, &address);
    case 5:
        phone = g_Options.phone_number;
        return NetOpenDriver(5, &phone, 0, 0);
    case 6: {
        int serial[5];

        memset(serial, 0, sizeof(serial));
        serial[0] = g_Options.com_port;
        serial[1] = g_Options.baud_rate;
        return NetOpenDriver(6, 0, serial, 0);
    }
    }
    return 0;
}

// 0x4e8f90: the button "preAccept" (grey without a choice to send).
void preAccept(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_aa7a60 && !g_aa7a5c && !g_aa7a64)
            b->state = 3;
        else if (b->state == 3)
            b->state = 0;
    } else {
        g_aa7a5c = 0;
        g_aa7a4c = 7;
    }
}

// 0x4e8ff0: the pump of the screen before the game.
void pumpPreGame(void)
{
    switch (g_aa7a4c) {
    case 1:
        g_aa7a4c = 0;
        ScreenBack(0);
        break;
    case 7:
        g_aa7a4c = 0;
        SetGameMenu(g_PreMenuRec.name);
        g_Menus.unknown = 1;
        break;
    }
}

// 0x4e9040: the start of the screen before the game: the title (hosting
// or joining), the status and the windows of the passwords.
void initPreGame(void)
{
    char *t;
    MNUSTRING *m;

    // The title: the test of the text and the store are written for the
    // string that string_Find finds and again for the name (retail tests
    // the constant name: mov $name,%ecx; test %ecx,%ecx). An inline
    // function with the two returns does not give this.

    if (g_aa7a48 != 1) {
        g_aa7a48 = 1;
        g_aa7a4c = 0;
        g_aa7a58 = 0;
        g_aa7a5c = 0;
        g_aa7a60 = 0;
        g_aa7a64 = 0;
        g_aa7a6c = 0;
        g_GameStatus = 0;
        g_aa7a78 = 0;
        g_a34718 = g_Menus.top;
        txt_SetBuffer("tGameStatus", 0, 0x80, menus_TextDone, menus_TextDone);
        if (g_Replay) {
#ifndef DFSRC_LC
            m = (MNUSTRING *)string_Find("HOSTING_GAME_TITLE");
            if (m) {
                if ((t = m->text) != 0) {
                    g_aa7a70 = t;
                    txt_SetBuffer("tGameStatusLbl", t, 0x80, menus_TextDone, menus_TextDone);
                }
            } else {
                if ((t = "HOSTING_GAME_TITLE") != 0) {
                    g_aa7a70 = t;
                    txt_SetBuffer("tGameStatusLbl", t, 0x80, menus_TextDone, menus_TextDone);
                }
            }
            if ((t = *GetText(g_ErrText, "Generic Strings", "PRE_STARTINGSESSION")) != 0) {
                g_GameStatus = t;
                txt_SetBuffer("tGameStatus", t, 0x80, menus_TextDone, menus_TextDone);
            }
#endif
        } else {
            m = (MNUSTRING *)string_Find("JOINING_GAME_TITLE");
            if (m) {
                if ((t = m->text) != 0) {
                    g_aa7a70 = t;
                    txt_SetBuffer("tGameStatusLbl", t, 0x80, menus_TextDone, menus_TextDone);
                }
            } else {
                if ((t = "JOINING_GAME_TITLE") != 0) {
                    g_aa7a70 = t;
                    txt_SetBuffer("tGameStatusLbl", t, 0x80, menus_TextDone, menus_TextDone);
                }
            }
            if ((t = *GetText(g_ErrText, "Generic Strings", "PRE_JOININGSESSION")) != 0) {
                g_GameStatus = t;
                txt_SetBuffer("tGameStatus", t, 0x80, menus_TextDone, menus_TextDone);
            }
        }
        g_aa7a4c = 7;
    } else if (g_aa7a4c == 1) {
        if ((t = *GetText(g_ErrText, "Generic Strings", "START_MENU")) != 0) {
            g_GameStatus = t;
            txt_SetBuffer("tGameStatus", t, 0x80, menus_TextDone, menus_TextDone);
        }
    }
    g_aa7a54 = 0;
    if (g_aa7a60)
        wnd_Open("wPREGAMEPASSWORD");
    else
        wnd_Close("wPREGAMEPASSWORD");
    if (g_aa7a5c)
        wnd_Open("wPREGAMETEAMPREF");
    else
        wnd_Close("wPREGAMETEAMPREF");
    if (g_aa7a64)
        wnd_Open("wPRETEAMPASSWORD");
    else
        wnd_Close("wPRETEAMPASSWORD");
}

// 0x4e9290
void Unknown4e9290(int game)
{
    g_aa7a68 = game;
}

// 0x4e92a0: loads the music of the menus (MENUMUS.SBF). Retail calls it
// where our compiler inlines it (menus_PostStart).
#pragma auto_inline(off)
void menus_Unknown4e92a0(void)
{
    if (!g_aa7ddc) {
        PlayMusic("MENUMUS.SBF", "MENUMUS.BIN", "dfvmusic");
        SetMusicVolume(g_Options.music_volume);
        g_aa7ddc = 1;
    }
}

// 0x4e92e0: frees the music of the menus. Retail calls it where our
// compiler inlines it.
void menus_StopSound(void)
{
    CloseBank();
    g_aa7ddc = 0;
}
#pragma auto_inline(on)

// 0x4e92f0: plays a sound of the menus (at the volume of the effects).
void menus_Sound(char *name, char *bank)
{
    MNUSOUND s = {0x10000, 0, g_Options.SFXLevel, 0, 0, 0, 0};


    PlaySoundSet(name, &s, (SNDBANK *)bank);
}

// 0x4e9330
int Unknown4e9330(void)
{
    return g_aa82d8;
}

extern "C" {
WEAPONDEF *FindWeaponByName(char *name);                     // 0x4cad00 (weapon.cpp)
int FindWeaponIndex(char *name);                             // 0x4cacb0 (weapon.cpp)
int WeaponRounds(WEAPONDEF *def, int mode);                  // 0x4c9550 (weapon.cpp)
}
extern int g_SideState[60];                                  // 0x9f316c (gameloop.cpp)
extern int g_Slots[60];                                      // 0x870130 (loadout.cpp)
extern "C" int g_MultiPlayer;                                // 0x95bafc (main.cpp)
// g_96c774: a field of g_PlayerState (player.h)
#define WDEF_FLAGS(d) (*(unsigned int *)((char *)(d) + 0x28))
#define WDEF_CLASSES(d) (*(unsigned int *)((char *)(d) + 0x2c))
#define WDEF_LIST(d) (*(int *)((char *)(d) + 0x288))

// near: 4 bytes over (the registers of the loop over the definitions).
// 0x4e9340: the lists of the weapons dialog for its character: the
// primary, the secondary and the accessory weapons and the grenades that
// the character may take, the selected ones from the loadout of the
// player, and the states of the texts and the buttons of the grenades and
// the accessories.
void InitWeaponsDialog(void)
{
    int i = 0;
    int j;
    int mask;
    int ok;
    int id;
    int *p;
    WEAPONDEF *def;
    char *slot;
    int *max;
    char *label;
    int n;
    BUTTONPRIM *b;

    txt_SetBuffer("TXTWD_GRENADE1LABEL", g_GrenadeLabels, 8, 0, 0);
    txt_SetBuffer("TXTWD_GRENADE2LABEL", g_GrenadeLabels + 0x20, 8, 0, 0);
    txt_SetBuffer("TXTWD_GRENADE3LABEL", g_GrenadeLabels + 0x40, 8, 0, 0);
    txt_SetBuffer("TXTWD_GRENADE1COUNT", g_GrenadeText[1], 8, 0, 0);
    txt_SetBuffer("TXTWD_GRENADE2COUNT", g_GrenadeText[2], 8, 0, 0);
    txt_SetBuffer("TXTWD_GRENADE3COUNT", g_GrenadeText[3], 8, 0, 0);
    txt_SetBuffer("TXTWD_PRIMARY", g_WdLists[0].name, 0x20, 0, 0);
    txt_SetBuffer("TXTWD_SECONDARY", g_WdLists[1].name, 0x20, 0, 0);
    txt_SetBuffer("TXTWD_ACCESSORY", g_WdLists[2].name, 0x20, 0, 0);
    g_WdLists[2].count = 0;
    g_WdLists[0].count = 0;
    g_WdLists[1].count = 0;
    g_NumGrenadeIds = 0;
    memset(g_GrenadeIds, 0, sizeof(g_GrenadeIds));
    memset(g_WdLists[0].ids, 0, sizeof(g_WdLists[0].ids));
    memset(g_WdLists[1].ids, 0, sizeof(g_WdLists[1].ids));
    memset(g_WdLists[2].ids, 0, sizeof(g_WdLists[2].ids));
    mask = 0;
    switch (g_aa82d4) {
    case 1:
    case 2:
    case 3:
    case 4:
        mask = -1;
        break;
    case 5:
    case 9:
        mask = 1;
        break;
    case 6:
    case 10:
        mask = 2;
        break;
    case 7:
    case 11:
        mask = 4;
        break;
    case 8:
    case 12:
        mask = 8;
        break;
    }
    do {
        def = WeaponDef(i);
        if (def && WEAPONTITLE(def) && (WDEF_CLASSES(def) & mask)) {
            ok = 0;
            if (!g_Multiplayer || g_Replay) {
                if (g_SideState[i]) {
                    if (g_SideState[i] != 2 || (g_PlayerState.player->flags & 0x1000000))
                        ok = 1;
                }
            } else if (g_Slots[i]) {
                if (g_Slots[i] != 2)
                    ok = 1;
                else if (g_PlayerState.player && (g_PlayerState.player->flags & 0x1000000))
                    ok = 1;
            }
            if ((g_MultiPlayer || !(WDEF_FLAGS(def) & 0x4000)) && ok) {
                switch (WDEF_LIST(def)) {
                case 0:
                    g_WdLists[2].ids[g_WdLists[2].count++] = i;
                    break;
                case 1:
                    g_WdLists[0].ids[g_WdLists[0].count++] = i;
                    break;
                case 2:
                    g_WdLists[1].ids[g_WdLists[1].count++] = i;
                    break;
                case 3:
                    if (g_NumGrenadeIds < 3)
                        g_GrenadeIds[g_NumGrenadeIds++] = i;
                    break;
                }
            }
        }
        i++;
    } while (i < 60);
    g_Grenades[1] = 0;
    g_Grenades[2] = 0;
    g_Grenades[3] = 0;
    g_WdLists[0].index = 0;
    g_WdLists[1].index = 0;
    g_WdLists[2].index = 0;
    slot = g_96c774 + 1;
    do {
        if (slot[-1] && (def = FindWeaponByName(slot)) != 0) {
            id = FindWeaponIndex(slot);
            switch (WDEF_LIST(def)) {
            case 0:
                if (!g_WdLists[2].index)
                    for (j = 0, p = g_WdLists[2].ids; j < g_WdLists[2].count; j++, p++)
                        if (*p == id) {
                            g_WdLists[2].index = j;
                            break;
                        }
                break;
            case 1:
                if (!g_WdLists[0].index)
                    for (j = 0, p = g_WdLists[0].ids; j < g_WdLists[0].count; j++, p++)
                        if (*p == id) {
                            g_WdLists[0].index = j;
                            break;
                        }
                break;
            case 2:
                if (!g_WdLists[1].index)
                    for (j = 0, p = g_WdLists[1].ids; j < g_WdLists[1].count; j++, p++)
                        if (*p == id) {
                            g_WdLists[1].index = j;
                            break;
                        }
                break;
            }
        }
        slot += 0x28;
    } while (slot < g_96c774 + 0x961);
    if (g_WdLists[0].count > 0)
        strcpy(g_WdLists[0].name, WEAPONTITLE(WeaponDef(g_WdLists[0].ids[g_WdLists[0].index])));
    if (g_WdLists[1].count > 0)
        strcpy(g_WdLists[1].name, WEAPONTITLE(WeaponDef(g_WdLists[1].ids[g_WdLists[1].index])));
    if (g_WdLists[2].count > 0)
        strcpy(g_WdLists[2].name, WEAPONTITLE(WeaponDef(g_WdLists[2].ids[g_WdLists[2].index])));
    for (n = 0, max = &g_GrenadeMax[1], label = g_GrenadeLabels; n < g_NumGrenadeIds; n++, label += 0x20, max++) {
        def = WeaponDef(max[6]);
        if (def) {
            strcpy(label, WEAPONTITLE(def));
            max[0] = max[3] = WeaponRounds(def, g_aa82d4);
        }
    }
    n = g_NumGrenadeIds > 0 ? 0 : 3;
    txt_SetState("LABEL_GRENADE", n);
    txt_SetState("TXTWD_GRENADE1LABEL", n);
    txt_SetState("TXTWD_GRENADE1COUNT", n);
    b = button_Find("GRENADE1_UP");
    if (b)
        b->state = n;
    b = button_Find("GRENADE1_DN");
    if (b)
        b->state = n;
    n = g_NumGrenadeIds > 1 ? 0 : 3;
    txt_SetState("TXTWD_GRENADE2LABEL", n);
    txt_SetState("TXTWD_GRENADE2COUNT", n);
    b = button_Find("GRENADE2_UP");
    if (b)
        b->state = n;
    b = button_Find("GRENADE2_DN");
    if (b)
        b->state = n;
    n = g_NumGrenadeIds > 2 ? 0 : 3;
    txt_SetState("TXTWD_GRENADE3LABEL", n);
    txt_SetState("TXTWD_GRENADE3COUNT", n);
    b = button_Find("GRENADE3_UP");
    if (b)
        b->state = n;
    b = button_Find("GRENADE3_DN");
    if (b)
        b->state = n;
    n = g_WdLists[2].count > 0 ? 0 : 3;
    txt_SetState("LABEL_ACCESSORIES", n);
    txt_SetState("TXTWD_ACCESSORY", n);
    b = button_Find("ACCESSORIES_WEP_UP");
    if (b)
        b->state = n;
    b = button_Find("ACCESSORIES_WEP_DN");
    if (b)
        b->state = n;
}

// 0x4e9990: opens the weapons dialog (the character of the player; only
// the server chooses it).
void Unknown4e9990(void)
{
    BUTTONPRIM *b;
    TEXTPRIM *t;

    g_aa82d8 = 1;
    g_aa82d4 = OBJCHARACTER(g_PlayerState.player);
    if (!g_Multiplayer) {
        b = button_Find("CHARACTERTYPE");
        if (b) {
            b->state = 3;
            b->image[0] = 0;
        }
        t = txt_Find("LABEL_CHARACTERTYPE");
        if (t)
            t->string[0] = 0;
    }
    InitWeaponsDialog();
}

extern "C" {
void ResetCommands(void);                                    // 0x462230 (pilot.h)
void ClientSendKeys(char a, char b, char c, char d, char e, char f, char g, char h, char i, char j); // 0x426250 (client.cpp)
void *FindPlayer(OBJECT *obj);                               // 0x4b1650 (server.cpp)
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, void *list); // 0x4c9160
void SlotsAmmo(WEAPON *slots, int *ammo, int a);             // 0x4c94b0
int SetAmmo(int n, int cls, OBJECT *obj);                    // 0x4cd7e0
int SetWeaponAmmo(WEAPON *w, OBJECT *obj, int n);            // 0x4cd390
void ReloadWeapons(int *unused, WEAPON *slots, OBJECT *obj); // 0x4cd120
void SelectWeaponId(int a);                                  // 0x489570
void SelectWeapon(WEAPON *w);                                // 0x487270
}
extern char g_DefLoadout[6][0x258];                          // 0x643700 (menus.cpp)
extern char g_9f2f11[0x258];                                 // 0x9f2f11 (not defined yet)

// The fields of a weapon definition that the weapons dialog reads.
#define WDEF_NAME(d) ((char *)(d) + 0x1e3)
#define WDEF_VARIANTS(d) (*(int *)((char *)(d) + 0x290))

// The list of the weapons (60 entries of 0x28 bytes: a flag and a name)
// of the choice of the weapons dialog: the knife, the medical kit of a
// medic, the three weapons and their variants, the grenades. Returns the
// count of the entries.
inline int WdFillSlots(char *slots)
{
    int n;
    int i;
    int k;
    int count;
    WEAPONDEF *def;
    WEAPONDEF *v;
    int id;
    char *e;
    int *g;

    memset(slots, 0, 0x960);
    strcpy(slots + 1, "WPN_KNIFE");
    slots[0] = 1;
    n = 1;
    if (g_aa82d4 == 6 || g_aa82d4 == 10) {
        strcpy(slots + 0x29, "WPN_MEDPACK");
        slots[0x28] = 1;
        n = 2;
    }
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            def = WeaponDef(g_WdLists[0].ids[g_WdLists[0].index]);
            id = g_WdLists[0].ids[g_WdLists[0].index];
        } else if (i == 1) {
            def = WeaponDef(g_WdLists[1].ids[g_WdLists[1].index]);
            id = g_WdLists[1].ids[g_WdLists[1].index];
        } else if (i == 2) {
            def = WeaponDef(g_WdLists[2].ids[g_WdLists[2].index]);
            id = g_WdLists[2].ids[g_WdLists[2].index];
        }
        if (def) {
            strncpy(slots + n * 0x28 + 1, WDEF_NAME(def), 0x20);
            slots[n * 0x28] = 1;
            n++;
            if (WDEF_VARIANTS(def)) {
                count = WDEF_VARIANTS(def) + 1;
                e = slots + n * 0x28;
                for (k = 1; k < count; k++) {
                    v = WeaponDef(id + k);
                    if (v) {
                        strncpy(e + 1, WDEF_NAME(v), 0x20);
                        e[0] = 1;
                        n++;
                        e += 0x28;
                    }
                }
            }
        }
    }
    e = slots + n * 0x28;
    for (i = 0, g = &g_Grenades[1]; i < g_NumGrenadeIds; i++, g++) {
        def = WeaponDef(g[3]);
        if (def && *g > 0) {
            strcpy(e + 1, WDEF_NAME(def));
            e[0] = 1;
            n++;
            e += 0x28;
        }
    }
    return n;
}

// The names of the entries of a list of the weapons, one after the other
// (each ends with a zero), into the default loadout.
inline void WdJoinNames(char *slots, int n)
{
    int len = 0;
    int k;
    char *e;

    memset(g_DefLoadout[0], 0, 0x258);
    for (e = slots + 1; n > 0; n--, e += 0x28) {
        if (e[-1]) {
            k = strlen(e) + 1;
            memcpy(g_DefLoadout[0] + len, e, k);
            len += k;
        }
    }
}

// near: 58 bytes over (the registers of the two inline lists).
// 0x4e99f0: the buttons that close the weapons dialog (state 2: accept):
// the loadout of the player from the choice; in a network game the
// client sends it (ClientSendKeys), else the player and his record of the
// server take the weapons, the grenades and the selected weapon.
void wd_accept(BUTTONPRIM *b, int state)
{
    int n;
    char *rec;
    WEAPON *slots;
    int *g;
    WEAPONDEF *def;
    int k;
    WEAPON *w;

    if (!state)
        return;
    g_aa82d8 = 0;
    ResetCommands();
    if (state != 1) {
        if (state != 2)
            goto done;
        n = WdFillSlots(g_96c774);
        WdJoinNames(g_96c774, n);
        ClearWeapons(g_PlayerState.weapons, g_PlayerState.player);
        if (!g_Multiplayer) {
            SetNames((NAMEITEM *)g_96c774, g_DefLoadout[0]);
            memcpy(g_9f2f11, g_DefLoadout[0], 0x258);
            if (g_PlayerState.player) {
                rec = (char *)FindPlayer(g_PlayerState.player);
                n = WdFillSlots(rec + 0x5ea0);
                WdJoinNames(rec + 0x5ea0, n);
                slots = (WEAPON *)(rec + 0xe0);
                ClearWeapons(slots, *(OBJECT **)(rec + 0x18));
                SetNames((NAMEITEM *)(rec + 0x5ea0), g_DefLoadout[0]);
                LoadWeaponSlots(slots, *(OBJECT **)(rec + 0x18), rec + 0x5ea0);
                SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo, OBJCHARACTER(g_PlayerState.player));
                SlotsAmmo(slots, (int *)(rec + 0x6800), OBJCHARACTER(*(OBJECT **)(rec + 0x18)));
                for (g = &g_Grenades[1]; g < &g_Grenades[4]; g++) {
                    if (g[3] > 0 && (def = WeaponDef(g[3])) != 0) {
                        SetAmmo(*g, def->ammoclass, *(OBJECT **)(rec + 0x18));
                        w = g_PlayerState.weapons;
                        for (k = 250; k; k--, w++)
                            if (w->def == def)
                                SetWeaponAmmo(w, g_PlayerState.player, *g);
                    }
                }
                memset(g_PlayerState.slotammo, 0, sizeof(g_PlayerState.slotammo));
                memset(rec + 0x6878, 0, 40);
                ReloadWeapons(g_PlayerState.slotammo, g_PlayerState.weapons, g_PlayerState.player);
                ReloadWeapons((int *)(rec + 0x6878), slots, *(OBJECT **)(rec + 0x18));
                def = WeaponDef(g_WdLists[0].ids[g_WdLists[0].index]);
                if (def)
                    g_PlayerState.unknown14c = def->slot * 25 + def->index;
                SelectWeaponId(g_PlayerState.unknown14c);
                SelectWeapon(*(WEAPON **)((char *)g_PlayerState.player + 0xdc));
            }
        } else {
            ClientSendKeys(g_aa82d4, g_WdLists[1].ids[g_WdLists[1].index], g_WdLists[0].ids[g_WdLists[0].index],
                           g_WdLists[2].ids[g_WdLists[2].index], g_GrenadeIds[0], g_GrenadeIds[1],
                           g_GrenadeIds[2], g_Grenades[1], g_Grenades[2], g_Grenades[3]);
        }
    }
    menus_FreeMenu();
done:
    g_aa82d8 = 0;
    ResetCommands();
}

// 0x4ea1b0: the buttons "wd_*_grenade" (state 1..4 is the type; PARAM1 is
// the step); with another state, the texts of the counts.
void wd_cs_grenade(BUTTONPRIM *b, unsigned int state)
{
    int i;

    if (state <= 0 || state > 4) {
        for (i = 1; i < 4; i++)
            sprintf(g_GrenadeText[i], "%d", g_Grenades[i]);
        return;
    }
    if ((g_Grenades[state] += atoi(b->param1)) < 0)
        g_Grenades[state] = 0;
    else if (g_Grenades[state] > g_GrenadeMax[state])
        g_Grenades[state] = g_GrenadeMax[state];
    sprintf(g_GrenadeText[state], "%d", g_Grenades[state]);
}

// 0x4ea250: the button "wd_charactertypechange" (5..12; 5..8 without
// g_95b804).
void wd_charactertypechange(BUTTONPRIM *b, int state)
{
    b->unknown2ec = g_aa82d4;
    if (state) {
        if (++g_aa82d4 > 12 || (!g_95b804 && g_aa82d4 > 8))
            g_aa82d4 = 5;
        InitWeaponsDialog();
    }
}

// 0x4ea2a0: the buttons "wd_primary_wep_change", "wd_secondary_wep_change"
// and "wd_accessory_wep_change" (state 1..3 is the list; PARAM1 is the
// step): the selected weapon of each list and its name.
void wd_primary_wep_change(BUTTONPRIM *b, int state)
{
    switch (state) {
    case 1:
        g_WdLists[0].index += atoi(b->param1);
        if (g_WdLists[0].index < 0)
            g_WdLists[0].index = g_WdLists[0].count - 1;
        if (g_WdLists[0].index >= g_WdLists[0].count)
            g_WdLists[0].index = 0;
        break;
    case 2:
        g_WdLists[1].index += atoi(b->param1);
        if (g_WdLists[1].index < 0)
            g_WdLists[1].index = g_WdLists[1].count - 1;
        if (g_WdLists[1].index >= g_WdLists[1].count)
            g_WdLists[1].index = 0;
        break;
    case 3:
        g_WdLists[2].index += atoi(b->param1);
        if (g_WdLists[2].index < 0)
            g_WdLists[2].index = g_WdLists[2].count - 1;
        if (g_WdLists[2].index >= g_WdLists[2].count)
            g_WdLists[2].index = 0;
        break;
    }
    if (g_WdLists[0].count > 0)
        strcpy(g_WdLists[0].name, WEAPONTITLE(WeaponDef(g_WdLists[0].ids[g_WdLists[0].index])));
    if (g_WdLists[1].count > 0)
        strcpy(g_WdLists[1].name, WEAPONTITLE(WeaponDef(g_WdLists[1].ids[g_WdLists[1].index])));
    if (g_WdLists[2].count > 0)
        strcpy(g_WdLists[2].name, WEAPONTITLE(WeaponDef(g_WdLists[2].ids[g_WdLists[2].index])));
}

// 0x4ea460: the render callback "render_wep": the menus end when the
// player is dead or the connection is lost.
void render_wep(void)
{
    if (g_PlayerState.player && !(g_PlayerState.player->flags & 0x1000000) && !GetState4())
        menus_FreeMenu();
}

// 0x4ea490: draws the menus (and the picture of the browser).
void Unknown4ea490(void)
{
    GColor black(0);

    if (Ghw_TestDevice())
        return;
    Ghw_SetClearZ(0.99900001f);
    Ghw_SetClearColor(black);
    Ghw_Clear(0, 3);
#ifndef DFSRC_LC
    if (g_a78f9c && browse_UpdateImage())
        g_a78f9c--;
#endif
    if (!Ghw_BeginScene()) {
        mnu_Draw();
        Ghw_EndScene();
        Ghw_Present();
    }
}

// 0x4ea4f0: draws the menus over the game.
void Unknown4ea4f0(void)
{
    if (Ghw_TestDevice())
        return;
    Ghw_SetClearZ(0.99900001f);
    Ghw_Clear(0, 2);
#ifndef DFSRC_LC
    if (g_a78f9c && browse_UpdateImage())
        g_a78f9c--;
#endif
    mnu_Draw();
}

// 0x4ea530: the pump of the menus; 1 when they end.
int Unknown4ea530(void)
{
    sys_Pump();
#ifndef DFSRC_LC
    if (g_a78fa0) {
        g_a78fa0 = 0;
        Unknown4e1b90();
    }
#endif
    mnu_Update();
    if (g_af65550) {
        SetGameMenu(0);
        return 1;
    }
    return 0;
}

// 0x648b30: the record of the menus after a mission, which RunMenus
// (dbf.cpp) runs. Its two last functions are empty ones (retail's link
// folded them into 0x5382e0).
extern "C" void Nothing(void);                               // (folded.cpp)
MENUREC g_PreMenuRec = {                                     // 0x648b30
    "PreMenu", (int)Unknown4e7f80, (int)menus_PostPump, 0,
    Nothing, (int)Nothing, ""
};

// 0x648a78: the record of the menu "Post Menu", which the end of a game
// goes to (gameloop.cpp gives its name to SetGameMenu: the address of the
// record). Its two last functions are netsock_Nop, an empty function.
void Unknown4e7dd0(void);                                    // 0x4e7dd0 (mnustats.cpp)
extern "C" void netsock_Nop(void *msg);                      // 0x5beac0 (netsock.cpp)
MENUREC g_PostMenuRec = {                                    // 0x648a78
    "Post Menu", (int)Unknown4e7dd0, (int)menus_PostStart, 0,
    (void (*)(void))netsock_Nop, (int)netsock_Nop, "no menu"
};
