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
#include "netlib.h"
#include "menustack.h"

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
// The code uses the indices 1..4 only. Thus [0] of each array is not used,
// and in retail the arrays overlap (0xaa7e60 + 5 * 8 is after 0xaa7e7c).
char g_GrenadeText[5][8];                                    // 0xaa7e60, of the weapons dialog
int g_GrenadeMax[5];                                         // 0xaa7e7c
int g_Grenades[5];                                           // 0xaa7e88 (the next global is at 0xaa7f8c)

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
void Unknown4e9340(void);                                    // 0x4e9340
void Unknown4e1b90(void);                                    // 0x4e1b90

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
        } else if (g_Multiplayer && g_Replay) {
            if (g_9f219c == 1 || g_9f219c == 2) {
                if (g_9f219c == 2)
                    NameListNext(g_9f1f62, &g_9f1fc4);
                g_aa7a4c = 7;
                SetGameMenu("PreMenu");
                return 1;
            }
        }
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
    SetGameMenu("MainMenu");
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
int Unknown485640(void);                                     // 0x485640, the login to NovaWorld
void Unknown4daf30(void);                                    // 0x4daf30 (menus.cpp)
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
            if (g_9f218c == 1)
                g_a78f30 = 0;
            g_aa7a6c = 0;
            ServerShutdown();
            CloseClient();
            g_NetAPI.Leave();
            Unknown4a49b0();
            InitClient();
            g_a34714 = 1;
            if (!menus_Load()) {
                ShowErrorBox("Menu init error", "MNU_POST: Unable to initialize menu system");
                SetGameMenu(0);
                return 1;
            }
            SetGameMenu("MainMenu");
            return 1;
        case 4:
            g_aa7a4c = 0;
            SetGameMenu("Game Loop");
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
            SetGameMenu("MainMenu");
            return 1;
        }
    }
    if (CurrentMenu())
        return 1;
    if (g_aa7a6c == 0) {
        if (g_Replay)
            g_aa7a6c = 1;
        else {
            g_aa7a58 = 0;
            g_aa7a6c = 2;
        }
    } else if (g_aa7a6c == 1) {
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
    if (g_Options.mp_service == 1 && Unknown485640() < 0)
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
    Unknown4daf30();
    Unknown4a49b0();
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
    Unknown4daf30();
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
        SetGameMenu("PreMenu");
        g_Menus.unknown = 1;
        break;
    }
}

// The text of a string of the menus, else its name.
inline char *MenuString(char *name)
{
    MNUSTRING *s = (MNUSTRING *)string_Find(name);

    if (s)
        return s->text;
    return name;
}

// 0x4e9040: the start of the screen before the game: the title (hosting
// or joining), the status and the windows of the passwords.
void initPreGame(void)
{
    char *t;

    // near: retail tests the name of the title again when string_Find
    // finds nothing (mov $name,%ecx; test %ecx,%ecx); ours knows that it is
    // not 0.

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
            if ((t = MenuString("HOSTING_GAME_TITLE")) != 0) {
                g_aa7a70 = t;
                txt_SetBuffer("tGameStatusLbl", t, 0x80, menus_TextDone, menus_TextDone);
            }
            if ((t = *GetText(g_ErrText, "Generic Strings", "PRE_STARTINGSESSION")) != 0) {
                g_GameStatus = t;
                txt_SetBuffer("tGameStatus", t, 0x80, menus_TextDone, menus_TextDone);
            }
        } else {
            if ((t = MenuString("JOINING_GAME_TITLE")) != 0) {
                g_aa7a70 = t;
                txt_SetBuffer("tGameStatusLbl", t, 0x80, menus_TextDone, menus_TextDone);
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
    Unknown4e9340();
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
        Unknown4e9340();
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
    if (g_a78f9c && browse_UpdateImage())
        g_a78f9c--;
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
    if (g_a78f9c && browse_UpdateImage())
        g_a78f9c--;
    mnu_Draw();
}

// 0x4ea530: the pump of the menus; 1 when they end.
int Unknown4ea530(void)
{
    sys_Pump();
    if (g_a78fa0) {
        g_a78fa0 = 0;
        Unknown4e1b90();
    }
    mnu_Update();
    if (g_af65550) {
        SetGameMenu(0);
        return 1;
    }
    return 0;
}
