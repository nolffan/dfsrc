// mnumain.cpp -- the menu "MainMenu" of the game loop: its start (the text
// buffers of the screens, the first screen), its pump and its end; the
// resolutions that the options allow.
// Reconstructed for dfsrc from dfbhd.exe (0x4dbc10..0x4dc940). The name of
// the file is ours. It starts after menus.cpp: menus.cpp's functions inline
// the later functions of their file, but LoadOptions (0x4d87d0) calls
// SetResolutions (0x4dbc10) and menus_Start (0x4dbce0) calls menus_Init
// (0x4d7620); its .data starts with the menu "MainMenu" (0x647cf0).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"
#include "pilot.h"
#include "netlib.h"
#include "menustack.h"
#include "display.h"
#ifdef DFSRC_MODERN
extern int g_VideoCard;                                      // 0x95b84c (main.cpp)
#endif

extern int g_VideoMode;                                         // 0x95b850
extern int g_DefBits;                                       // 0x95b8b4
extern int g_Device;                                          // 0x95b8b8
extern int g_HaveCD;                                        // 0x95b8cc
#define g_CursorW (g_Sys.screenW)                            // 0xf65520 (nlib.h)
#define g_CursorH (g_Sys.screenH)                            // 0xf65524
extern char g_9f2470[];                                      // 0x9f2470 (not savegame.cpp's g_LoadName, 0x7f5a30)
extern short g_9f246e;                                       // 0x9f246e
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9f218c;                                         // 0x9f218c
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_9f21a0;                                         // 0x9f21a0
extern int g_GameType;                                       // 0x9f21a4
extern int g_MissionsOver;                                   // 0x9f52bc
extern int g_9f25a4;                                         // 0x9f25a4
extern int g_9f210c;                                         // 0x9f210c
extern int g_9f2110;                                         // 0x9f2110
extern int g_9f20dc;                                         // 0x9f20dc
extern int g_JoyOn;                                          // 0x9f20f0
extern int g_9f2114;                                         // 0x9f2114
extern int g_9f20e0;                                         // 0x9f20e0
extern int g_InvertAxis1;                                    // 0x9f20f4
extern int g_9f20f8;                                         // 0x9f20f8
extern int g_9f2100;                                         // 0x9f2100
extern char g_9f2f0d;                                        // 0x9f2f0d
extern int g_aa7a48;                                         // 0xaa7a48
extern char g_PlayerName[];                                  // 0x9f1f28, a block of 0x1334 bytes
extern int g_AutoRes;                                        // 0x95d4ac
extern int g_9f1fc4;                                         // 0x9f1fc4

// The globals of this file (.bss 0xa3483c..0xa357fc; the part before
// 0xa35378 is used by this file and mnusingle.cpp).
int g_NumSaves;                                              // 0xa3483c (menu.h)
int g_a34840;                                                // 0xa34840 (menu.h)
int g_a3484c;                                                // 0xa3484c (menu.h; only mnusingle.cpp uses it)
char g_a34850[0x80];                                         // 0xa34850 (menu.h; the size: the next global)
int g_a348d0;                                                // 0xa348d0
int g_a348d4;                                                // 0xa348d4 (menu.h; only mnusingle.cpp uses it)
int g_a348d8;                                                // 0xa348d8
char g_Eula[10][0x100];                                      // 0xa348e8
char g_PilotName[0x80];                                      // 0xa352f8 (menu.h); initloadgame writes more than 0x10
int g_a35378;                                                // 0xa35378 (menu.h)
char g_a3537c[0x200];                                        // 0xa3537c
int g_EulaLines;                                             // 0xa3557c
int g_a35580;                                                // 0xa35580 (the next global is at 0xa35594)
int g_a35594;                                                // 0xa35594
char g_RecMaxPL[0x80];                                       // 0xa35598
int g_a35618;                                                // 0xa35618, the most of the variable control
char g_TeamLives[8];                                         // 0xa3561c
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
char g_FFKills[0x20];                                        // 0xa35624
SCROLLPRIM *g_a35644;                                        // 0xa35644
char g_PlayerLimit[8];                                       // 0xa35648
int *g_a35650;                                               // 0xa35650, the value of the variable control
int g_a35654;                                                // 0xa35654
char g_SearchStat[0x80];                                     // 0xa35658
char g_ScoreLimit[8];                                        // 0xa356d8
int g_a356e0;                                                // 0xa356e0
int g_a356e8;                                                // 0xa356e8
char g_a356ec[0x40];                                         // 0xa356ec
char g_RespawnTime[0x20];                                    // 0xa3572c
char g_TimeLimit[0x20];                                      // 0xa3574c
char g_HostStatus[0x80];                                     // 0xa3576c
int g_a357ec;                                                // 0xa357ec
int g_a357f0;                                                // 0xa357f0
int g_SearchDots;                                            // 0xa357f4
int g_SearchTime;                                            // 0xa357f8

// A STRINGDATA of string_Find (pilot.h): the text is at +0x24.
struct MNUSTRING {
    char unknown00[0x24];
    char *text;                                 // +0x24
};
extern "C" int ClientOpenDriver(int type, char **phone, int *serial, char **address, int port); // 0x425ae0 (P1)
extern "C" {
void NameListNew(int max);                                   // 0x499240 (server.cpp)
void NameListAdd(char *name, int value);                     // 0x4992c0 (server.cpp)
void NameListFind(char *name);                               // 0x499320 (server.cpp)
}

// 0x4dbc10: the resolutions that the options allow; game_res is one of
// them (else 800x600, or 640x480).
void SetResolutions(void)
{
#ifdef DFSRC_MODERN
    /* the modern build: game_res is an index of the list of the modes of
     * the adapter (display.cpp), from screen_width and screen_height */
    g_Options.game_res = display_SetResolutions(g_VideoCard, g_Options.game_res);
    return;
#endif
    memset(g_ResAvail, 0, sizeof(g_ResAvail));
    if (g_Options.res512x384)
        g_ResAvail[3] = 1;
    if (g_Options.res640x480)
        g_ResAvail[4] = 1;
    if (g_Options.res800x600)
        g_ResAvail[5] = 1;
    if (g_Options.res1024x768)
        g_ResAvail[6] = 1;
    if (g_Options.res1280x1024)
        g_ResAvail[7] = 1;
    if (g_Options.res1600x1200)
        g_ResAvail[8] = 1;
    if (g_Options.res1920x1440)
        g_ResAvail[9] = 1;
    if (g_Options.res2048x1536)
        g_ResAvail[10] = 1;
    if (g_Options.game_res < 1 || g_Options.game_res > 10)
        g_Options.game_res = (g_ResAvail[5] != 0) + 4;
    else if (!g_ResAvail[g_Options.game_res])
        g_Options.game_res = (g_ResAvail[5] != 0) + 4;
}

// 0x4dbcc0
void menus_Unknown4dbcc0(void)
{
    FreeLightShaders();
}

// 0x4dbcd0
void menus_Unknown4dbcd0(void)
{
    RestoreLightShaders();
}

// 0x4dbce0: the start of the menu "MainMenu": the text buffers of the
// screens, then the first screen.
void menus_Start(void)
{
    STRINGPRIM *status;
    STRINGPRIM *nothing;

    g_a35580 = 0;
    g_Menus.unknown = 0;
    g_af65550 = 0;
    g_a35378 = 0;
    if (!g_a34708)
        menus_Init();
    Ghw_SetE9eeb8((int)menus_Unknown4dbcc0, (int)menus_Unknown4dbcd0);
    txt_SetBuffer("tServerMsg", g_Options.servermsg, 0x80, menus_TextDone, menus_TextDone);
    txt_SetBuffer("mpgamename", g_Options.game_name, 0x20, menus_TextDone, menus_TextDone);
    txt_SetBuffer("mphostpw", g_Options.host_password, 0x11, menus_TextDone, menus_TextDone);
    txt_SetBuffer("mpjoinpw", g_Options.join_password, 0x11, menus_TextDone, menus_TextDone);
    txt_SetBuffer("mplocation", g_Options.country, 3, menus_TextDone, menus_TextDone);
    txt_SetBuffer("blue_pwd", g_Options.blue_password, 0x11, menus_TextDone, menus_TextDone);
    txt_SetBuffer("red_pwd", g_Options.red_password, 0x11, menus_TextDone, menus_TextDone);
    txt_SetBuffer("team_pwd", g_Options.team_password, 0x11, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tCOMP_Pilot", g_PilotName, 0x10, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tCOMP_Version", g_VersionText, 0x20, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tCP_Tab0", g_Players[0].name, 0x10, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tCP_Tab1", g_Players[1].name, 0x10, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tCP_Tab2", g_Players[2].name, 0x10, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tCP_Tab3", g_Players[3].name, 0x10, menus_TextDone, menus_TextDone);
    txt_SetBuffer("tGameStatus", g_GameStatus, 0x80, menus_TextDone, menus_TextDone);
    txt_SetBuffer("TXTHOST_Status", g_HostStatus, 0x80, NULL, NULL);
    txt_SetBuffer("TXTMP_PlayerLimit", g_PlayerLimit, 8, NULL, NULL);
    txt_SetBuffer("TXTMP_RecMaxPL", g_RecMaxPL, 0x80, NULL, NULL);
    txt_SetBuffer("TXTMP_TimeLimit", g_TimeLimit, 0x20, NULL, NULL);
    txt_SetBuffer("TXTMP_RespawnTime", g_RespawnTime, 0x20, NULL, NULL);
    txt_SetBuffer("TXTMP_ScoreLimit", g_ScoreLimit, 8, NULL, NULL);
    txt_SetBuffer("TXTHTEAM_FFKills", g_FFKills, 0x20, NULL, NULL);
    txt_SetBuffer("tCOMP_SPLoadoutPrimary", g_SPLoadoutPrimary, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_SPLoadoutSecondary", g_SPLoadoutSecondary, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_SPLoadoutAccessory", g_SPLoadoutAccessory, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_LOPrimary", g_LOPrimary, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_LOSecondary", g_LOSecondary, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_LOAccessory", g_LOAccessory, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_LOPrimaryDesc", g_LOPrimaryDesc, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_LOSecondaryDesc", g_LOSecondaryDesc, 0x80, NULL, NULL);
    txt_SetBuffer("tCOMP_LOAccessoryDesc", g_LOAccessoryDesc, 0x80, NULL, NULL);
    txt_SetBuffer("tMaxSavesAvail", g_MaxSavesAvail, 0x80, NULL, NULL);
    Unknown4e7730();
    txt_SetBuffer("TXTMP_SearchStat", g_SearchStat, 0x80, NULL, NULL);
    status = (STRINGPRIM *)string_Find("MP_STATUS_STRING");
    nothing = (STRINGPRIM *)string_Find("MP_STATUS_NOTHING");
    g_SearchStat[0] = 0;
    if (status)
        sprintf(g_SearchStat, "%s %s", status->text, nothing->text);
    menus_Unknown4e92a0();
    if (g_a34714) {
        g_Menus.top = g_a34718;
        screen_Open(g_Menus.rec[g_a34718].next, 0);
        g_a34714 = 0;
    } else {
        screen_Open("Startup", 0);
    }
}

// 0x4dc0e0: the pump of the menu "MainMenu": not 0 ends it.
int menus_Pump(void)
{
    if (g_GameState == 2) {
        SetGameMenu(NULL);
        return 1;
    }
    if (Unknown4ea530())
        return 1;
    if (g_a11728 && credits_Unknown4d6eb0())
        return 1;
    if (g_Menus.unknown == 1)
        return 1;
    return g_a35580 == 1;
}

// 0x4dc140
void menus_Unknown4dc140(void)
{
    if (g_a11728)
        credits_Unknown4d6ed0();
    else
        Unknown4ea490();
}

// 0x4dc160
void menus_Unknown4dc160(void)
{
    if (!g_a11728) {
        if (g_GameState == 2)
            SetGameMenu(NULL);
        else if (!Unknown4ea530() && g_a11728)
            credits_Unknown4d6eb0();
    }
    Unknown4ea4f0();
}

// 0x4dc1a0: the end of the menu "MainMenu".
void menus_End(void)
{
    screen_Close("Startup");
    if (g_a35594) {
        screen_Close("Startup");
        g_a35594 = 0;
        mnu_DestroyAll();
        ClipCursorToMenu();
    } else {
        menus_Free();
    }
    credits_Unknown4d6e80();
}

// 0x4dc1f0: loads the menus of a file (init: after the callbacks are
// bound) and opens its screen "Startup".
void menus_LoadMenu(char *file, void (*init)(void))
{
    RECT r;

    g_a35580 = 0;
    g_Menus.unknown = 0;
    g_af65550 = 0;
    g_a35378 = 0;
    mnu_Init(g_ScreenW, g_ScreenH);
    if (mnu_Load(file)) {
        mnu_Bind(g_MenuCallbacks);
        init();
        screen_Open("Startup", 0);
        g_a35594 = 1;
    }
    r.left = 0;
    r.right = g_CursorW;
    r.top = 0;
    r.bottom = g_CursorH;
    ClipCursor(&r);
}

// 0x4dc280
void menus_FreeMenu(void)
{
    screen_Close("Startup");
    g_a35594 = 0;
    mnu_DestroyAll();
    ClipCursorToMenu();
}

// 0x4dc2b0
int menus_Loaded(void)
{
    return g_a35594;
}

// 0x4dc2c0: the button "change_screen": PARAM1 is the screen; the single
// and multiplayer buttons are grey if 0x95b8cc is 0. Retail does not
// inline it into menus_JoinSelected (0x4de860).
#pragma auto_inline(off)
int change_screen(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (!g_HaveCD && (!_stricmp(b->param1, "SINGLEPLAYER") || !_stricmp(b->param1, "MULTIPLAYER")))
            b->state = 3;
#ifdef DFSRC_LC
        // dfbhdlc.exe: no host, no single player game but the instant action
        if (!_stricmp(b->param1, "Host_screen1") || !_stricmp(b->param1, "SINGLEPLAYER") ||
            !_stricmp(b->param1, "SP_InstantAction"))
            b->state = 3;
#endif
    } else if (state == 1) {
        ScreenGoto(b->param1);
    } else {
        ScreenGoto(b->param2);
    }
    return 1;
}
#pragma auto_inline(on)

// 0x4dc350: the button "mp_change_screen": PARAM2 until the license of
// the multiplayer game is accepted.
void mp_change_screen(BUTTONPRIM *b, int state)
{
#ifdef DFSRC_LC
    // (change_screen is too large to be inlined here)
    if (state == 0)
        change_screen(b, 0);
    else if (g_Options.mp_eula_accepted != 1)
        change_screen(b, 2);
    else
        change_screen(b, 1);
#else
    if (state == 0) {
        if (!g_HaveCD && (!_stricmp(b->param1, "SINGLEPLAYER") || !_stricmp(b->param1, "MULTIPLAYER")))
            b->state = 3;
    } else if (g_Options.mp_eula_accepted != 1) {
        ScreenGoto(b->param2);
    } else {
        ScreenGoto(b->param1);
    }
#endif
}

// 0x4dc3e0: the button "menus_Back": the options and the players again
// from their files.
void menus_Back(BUTTONPRIM *b, int state)
{
    if (state) {
        LoadOptions();
        Ghw_GetDeviceCaps((GHWCAPS *)g_Options.unknown090);
        DefaultVideo2(g_Options.unknown13c);
        Ghw_SetGammaRamp(g_GameGamma);
        LoadPlayers();
        ScreenBack(b->param1);
    }
}

// 0x4dc430
void menus_BackNR(BUTTONPRIM *b, int state)
{
    if (state)
        ScreenBack(b->param1);
}

// 0x4dc450: the buttons "menus_accept" and "menus_BackAccept": saves the
// options and the players; a new mode of the screen.
void menus_accept(BUTTONPRIM *b, int state)
{
    if (state) {
        SaveOptions();
        SavePlayers();
        if (g_Options.game_res != g_VideoMode || g_Options.bit_depth != g_DefBits
            || g_Options.antialias_mode != g_Device) {
            g_DefBits = g_Options.bit_depth;
            g_Device = g_Options.antialias_mode;
            menus_SetVideo();
        }
        if (g_a34720 && g_Pilot->unknown243c)
            g_a34720 = 0;
        ScreenBack(b->param1);
    }
}

// 0x4dc4e0
void menus_exit(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Menus.unknown = 1;
        SetGameMenu(NULL);
    }
}

// 0x4dc500: runs a command with its output in the file log; with wait,
// waits for its end (exit: its exit code). -1 if it does not start.
int RunProcess(char *cmd, int wait, DWORD *exit, char *log)
{
    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    HANDLE h;
    BOOL ok;

    h = CreateFileA(log, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return -1;
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.lpReserved = NULL;
    si.lpDesktop = NULL;
    si.lpTitle = NULL;
    si.dwX = 0;
    si.dwY = 0;
    si.dwXSize = 0;
    si.dwYSize = 0;
    si.dwXCountChars = 0;
    si.dwYCountChars = 0;
    si.dwFillAttribute = 0;
    si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_SHOWMINNOACTIVE;
    si.cbReserved2 = 0;
    si.lpReserved2 = NULL;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = h;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    ok = CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_SEPARATE_WOW_VDM | NORMAL_PRIORITY_CLASS,
                        NULL, NULL, &si, &pi);
    CloseHandle(h);
    if (!ok)
        return -1;
    if (wait) {
        DWORD code = STILL_ACTIVE;
        while (code == STILL_ACTIVE) {
            sys_Pump();
            if (g_af65550)
                return 0;
            GetExitCodeProcess(pi.hProcess, &code);
        }
        if (exit)
            *exit = code;
    }
    return 0;
}

// 0x4dc610: the button "update_game": runs update.exe.
void update_game(BUTTONPRIM *b, int state)
{
    char cmd[256];

    if (state && !g_a35378) {
        g_a35378 = 1;
        sprintf(cmd, "update.exe %lu /force /log", g_hWnd);
        RunProcess(cmd, 1, NULL, "$$TMPEXE.$$");
        if (!g_af65550) {
            g_a35378 = 0;
            ShowWindow(g_hWnd, SW_RESTORE);
        }
    }
}

// 0x4dc690: the button "loadgame_slct": a saved game (the button's index).
int loadgame_slct(BUTTONPRIM *b, int state)
{
    int i;

    if (!b)
        return 0;
    if (state) {
        if (state == 3) {
            for (i = 0; i < 128; i++)
                g_Saves[i].selected = 0;
            if (file_ExistsEx(g_Saves[b->unknown2ec].name))
                g_Saves[b->unknown2ec].selected = 1;
        }
        return 0;
    }
    return file_ExistsEx(g_Saves[b->unknown2ec].name) != 0;
}

// 0x4dc740: the button "loadgame_del": deletes the selected saved games.
void loadgame_del(BUTTONPRIM *b, int state)
{
    int i;

    if (state) {
        for (i = 0; i < g_NumSaves; i++) {
            if (g_Saves[i].selected && file_ExistsEx(g_Saves[i].name))
                DeleteFileA(g_Saves[i].name);
        }
        g_NumSaves = FindSaves();
        Unknown4e1020(g_a34840, b->param1, 0);
        g_a03394 = g_NumSaves;
        button_SetGroup(b->group & 0x7fffffff, NULL);
    }
}

// 0x4dc7e0: the screen "initloadgame": the current pilot, and the message
// of a game that the server refused.
void initloadgame(void)
{
    STRINGPRIM *s;
    TEXTENTRY *e = NULL;

    g_a357ec = 0;
    g_a78e8c = 0;
    s = (STRINGPRIM *)string_Find("MM_Currentpilot");
    if (s && s->text)
        sprintf(g_PilotName, "%s%s", s->text, g_Pilot->name);
    else
        sprintf(g_PilotName, "%s%s", "!CURRENT PILOT: ", g_Pilot->name);
    if (g_GameState == 9 || g_GameState == 10 || g_GameState == 11) {
        switch (g_GameState) {
        case 9:
            e = text_Find(g_ErrText, "MP Errors", "PING_TOO_LOW");
            break;
        case 10:
            e = text_Find(g_ErrText, "MP Errors", "PING_TOO_HIGH");
            break;
        case 11:
            e = text_Find(g_ErrText, "MP Errors", "BBONLY");
            break;
        }
        if (e && e->text) {
            wnd_Close("MAIN");
            wnd_Close("MAIN_TXT");
            wnd_Close("MAIN_BUTTONS");
            wnd_Open("wPOSTGAME");
            txt_SetBuffer("tPostMsg", e->text, strlen(e->text), menus_TextDone, menus_TextDone);
            g_aa7a40 = 0;
            return;
        }
    }
    wnd_Open("MAIN");
    wnd_Open("MAIN_BUTTONS");
    wnd_Open("MAIN_TXT");
    wnd_Close("wPOSTGAME");
    g_aa7a40 = 0;
}

// 0x4dc940: the saved games (*.bmx), the newest first.
int FindSaves(void)
{
    WIN32_FIND_DATA fd;
    SAVEHDR hdr;
    HANDLE h;
    int n;

    memset(g_Saves, 0, sizeof(g_Saves));
    n = 0;
    file_GetPff(5);
    h = FindFirstFileA("*.bmx", &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            Unknown43c150(fd.cFileName, &hdr);
            strncpy(g_Saves[n].name, fd.cFileName, MAX_PATH);
            strncpy(g_Saves[n].desc, hdr.desc, 0xff);
            g_Saves[n].valid = 1;
            g_Saves[n].time.dwHighDateTime = fd.ftCreationTime.dwHighDateTime;
            g_Saves[n].time.dwLowDateTime = fd.ftCreationTime.dwLowDateTime;
            n++;
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    SortSaves(n);
    return n;
}

// 0x4dca20: sorts the saved games, the newest first.
// near (150 bytes, the size of retail): only registers. Retail keeps
// n - 1 in edx and swapped in ecx (the count of the rep movs); ours keeps
// n - 1 in ecx and swapped in esi. Tried: the order and the types of the
// locals, a local for n - 1, while in place of do, swapped = 1 first,
// memcpy, the compares written the other way, a pointer to the entry,
// unsigned __int64 compares (shorter).
void SortSaves(int n)
{
    SAVEGAME t;
    int swapped;
    int i;

    if (n < 2)
        return;
    do {
        swapped = 0;
        for (i = 0; i < n - 1; i++) {
            if (g_Saves[i].time.dwHighDateTime < g_Saves[i + 1].time.dwHighDateTime
                || (g_Saves[i].time.dwHighDateTime == g_Saves[i + 1].time.dwHighDateTime
                    && g_Saves[i].time.dwLowDateTime < g_Saves[i + 1].time.dwLowDateTime)) {
                t = g_Saves[i];
                g_Saves[i] = g_Saves[i + 1];
                g_Saves[i + 1] = t;
                swapped = 1;
            }
        }
    } while (swapped);
}

// 0x4dcac0: the button "loadgame_play": loads the selected saved game.
void loadgame_play(BUTTONPRIM *b, int state)
{
    int i;
    int sel;
    int found;

    sel = 0;
    i = 0;
    if (state) {
        found = 0;
        for (; i < g_NumSaves; i++) {
            if (g_Saves[i].selected && file_ExistsEx(g_Saves[i].name)) {
                sel = i;
                found = 1;
            }
        }
        if (found) {
            SetGameOptions();
            strcpy(g_9f2470, g_Saves[sel].name);
            g_9f246e = 1;
            g_Multiplayer = 0;
            g_IsHost = 1;
            g_9f2194 = 1;
            g_MaxPlayers = 1;
            g_9f21a0 = 1;
            g_GameType = 2;
            g_MissionsOver = 0;
            Unknown4b8fb0();
            if (g_Multiplayer == 0)
                ApplyServerOptions();
            SetGameMenu(g_GameLoopRec.name);
            g_Menus.unknown = 1;
        }
    }
}

// 0x4dcbd0: the options of the game from the options and the player.
// Retail calls it from loadgame_play (above): not inlined (see "The
// objects of cl 8799" in docs/DFBHD.md).
#pragma auto_inline(off)
void SetGameOptions(void)
{
    g_9f25a4 = g_Options.player_index;
    g_9f218c = g_Options.mp_service;
    g_9f210c = g_Options.AltLockType;   /* retail: +0x174 to g_9f210c */
    g_9f2110 = g_Options.AltLock;
    if (!g_Multiplayer)
        g_9f2194 = 1;
    else if (!g_IsHost)
        g_9f2194 = 1;
    else
        g_9f2194 = g_Options.dedicated == 0;
    g_9f20dc = g_Pilot->unknown23f4;
    g_JoyOn = g_Pilot->unknown2400;
    if (g_Pilot->unknown2400 && g_Pilot->unknown240c)
        g_9f2114 = 1;
    else
        g_9f2114 = 0;
    g_9f20e0 = g_Pilot->unknown23fc;
    g_InvertAxis1 = g_Pilot->unknown2404;
    g_9f20f8 = g_Pilot->unknown2408;
    g_9f2100 = g_Pilot->unknown2418;
    g_9f2f0d = 0;
    SetGameKeys();
    InitHelp();
}
#pragma auto_inline(on)

// 0x4dccc0: the end of a text entry.
void menus_TextDone(void)
{
    button_Lock(0);
}

// 0x4dccd0: the button "textentry": the entry of its text.
void textentry(BUTTONPRIM *b, int state)
{
    TEXTPRIM *t;

    if (state == 0) {
        t = txt_Find(b->string);
        if (txt_Active() == t && txt_IsActive())
            return;
        if (b->state == 2) {
            b->state = 0;
            b->pending &= ~4;
        }
    } else {
        b->pending |= 4;
        b->state = 2;
        txt_Activate(b->string);
    }
}

// 0x4dcd50: the button "PostAccept": back to the main screen.
void PostAccept(BUTTONPRIM *b, int state)
{
    if (state) {
        wnd_Open("MAIN");
        wnd_Open("MAIN_TXT");
        wnd_Open("MAIN_BUTTONS");
        wnd_Close("wPOSTGAME");
    }
}

// 0x4dcd90: the button "hostgame_use_stat_srvr": not there.
int hostgame_use_stat_srvr(BUTTONPRIM *b, int state)
{
    if (b && b->state != 3) {
        b->image[0] = 0;
        b->string[0] = 0;
        b->state = 3;
    }
    return 0;
}

// 0x4dcdc0: the button "disable".
int menus_disable(BUTTONPRIM *b)
{
    if (b)
        b->state = 3;
    return 0;
}

// 0x4dcde0: a line of the license.
int EulaLine(TOKENS *t, int line)
{
    if (!t)
        return 1;
    if (*t->token[0] && g_EulaLines < 10) {
        strcpy(g_Eula[g_EulaLines], t->token[0]);
        g_EulaLines++;
    }
    return 0;
}

// 0x4dce40: the screen "splash_init": the license (its file is the data
// of the callback).
void splash_init(SCREENITEM *s)
{
    g_EulaLines = 0;
    if (file_ExistsEx(s->u.cb.data))
        ParseFile(s->u.cb.data, EulaLine, 0);
}

// 0x4dce80: the screen "initEULA": back if the license is accepted.
void initEULA(SCREENITEM *s)
{
    BUTTONPRIM *b;

    g_a348d8 = 0;
    if (g_Options.mp_eula_accepted == 1) {
        b = button_Find(s->u.cb.data);
        if (b)
            menus_Back(b, 1);
    }
}

// 0x4dcef0: the button "eula_accept".
void eula_accept(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.mp_eula_accepted = 1;
#ifdef DFSRC_LC
        change_screen(b, 1);
#else
        ScreenGoto(b->param1);
#endif
    }
}

// The first network of the multiplayer menus (1 the Internet, 2 the local
// network): dfbhdlc.exe has only the local network. The modern build also
// has only "LAN IP": the NovaWorld lobby is gone (its join waits for ever,
// GitHub issue 7); a master server of network.cfg gives the games of the
// Internet in the list of "LAN IP" (docs/MULTIPLAYER.md).
#if defined(DFSRC_LC) || defined(DFSRC_MODERN)
#define MP_SERVICE_FIRST 2
#else
#define MP_SERVICE_FIRST 1
#endif

// 0x4dcf20: the buttons "EULA_DN" and "EULA_UP".
void EULA_DN(BUTTONPRIM *b, int state)
{
    if (state)
        scroll_Move(b->scroll, state);
}

// 0x4dcf40: the scroll bar "scroll_EULA": the lines of the license.
int scroll_EULA(SCROLLPRIM *s, int pos)
{
    TEXTPRIM *t;
    STRINGPRIM *str;
    FONTPRIM *f;
    int fit;
    int lines;

    if (pos == -1) {
        t = txt_Find(s->button);
        if (t) {
            str = (STRINGPRIM *)string_Find(t->string);
            if (str) {
                f = font_Find(t->font);
                if (f) {
                    t->skip = 0;
                    font_Lines(str->text, f, t->w, t->h, t->scale, &fit, &lines);
                    g_a348d8 = 0;
                    return lines - fit;
                }
            }
        }
    } else if (g_a348d8 != s->pos) {
        g_a348d8 = s->pos;
        t = txt_Find(s->button);
        if (t)
            t->skip = g_a348d8;
    }
    return 0;
}

// 0x4dd010: the screen "initmp".
void initmp(void)
{
    TEXTPRIM *t;

    g_a357ec = 1;
    t = txt_Find("TXTMP_PlayerName");
    if (t)
        t->text = g_Players[g_Options.player_index].name;
    g_a356e8 = 0;
    if (g_Options.mp_service < MP_SERVICE_FIRST)
        g_Options.mp_service = 2;
    else if (g_Options.mp_service > 2)
        g_Options.mp_service = MP_SERVICE_FIRST;
    if (g_Options.mp_service == 1)
        wnd_Close("MP_LAN");
    memset(g_Saves, 0, sizeof(g_Saves));
    g_NumSaves = 0;
    g_a348d0 = -1;
    g_a357f0 = 0;
}

// 0x4dd0c0: the button "hostgame_inc_players": the most players.
void hostgame_inc_players(BUTTONPRIM *b, int state)
{
    STRINGPRIM *s;

    if (state == 0) {
        if (g_Options.mp_service == 1 && g_Options.maxplayers > 50)
            sprintf(g_PlayerLimit, "%d", 50);
        else
            sprintf(g_PlayerLimit, "%d", g_Options.maxplayers);
        s = (STRINGPRIM *)string_Find("HG_RECOMMENDED_MAXPLAYERS");
        if (s)
            sprintf(g_RecMaxPL, s->text, g_Options.mp_service == 1
                    ? NetRateMessages(g_Options.nwisptype, g_Options.unknown3a0, g_Options.dedicated) : 50);
    } else {
        if (g_Options.maxplayers > 51)
            g_Options.maxplayers = 51;
        g_Options.maxplayers += atoi(b->param1);
        if (g_Options.maxplayers < 1)
            g_Options.maxplayers = 50;
        else if (g_Options.maxplayers > 50)
            g_Options.maxplayers = 1;
    }
}

extern "C" void hostgame_inc(BUTTONPRIM *b, int state);

// 0x4dd1b0: the buttons of the game options of the host; the state is the
// option (2 the time limit, 3 the score limit, 8 the team lives, 9 the
// friendly kills, 16 the respawn time: PARAM1 is the step; 4..7, 10..12
// switch a bit of mpattrib). The other states show all the values; then
// the buttons of the score limit are disabled when the game type has none.
void hostgame_inc(BUTTONPRIM *b, int state)
{
    BUTTONPRIM *c;
    int v;

    switch (state) {
    case 2:
        g_Options.time_limit += atoi(b->param1);
        if (g_Options.time_limit < 0)
            g_Options.time_limit = 100;
        else if (g_Options.time_limit > 100)
            g_Options.time_limit = 0;
        if (!g_Options.time_limit)
            strcpy(g_TimeLimit, *GetText(g_GameText, "Menu", "INFINITE"));
        else
            sprintf(g_TimeLimit, "%d", g_Options.time_limit);
        return;
    case 3:
        if (!g_a35650)
            return;
        *g_a35650 += atoi(b->param1);
        if (*g_a35650 > g_a35618)
            *g_a35650 = g_a35654;
        else if (*g_a35650 < g_a35654)
            *g_a35650 = g_a35618;
        sprintf(g_ScoreLimit, "%d", *g_a35650);
        return;
    case 4:
        g_Options.mpattrib ^= 0x200;
        b->unknown2ec = (~(unsigned)g_Options.mpattrib >> 9) & 1;
        return;
    case 5:
        g_Options.mpattrib ^= 0x400;
        b->unknown2ec = (~(unsigned)g_Options.mpattrib >> 10) & 1;
        return;
    case 6:
        g_Options.mpattrib ^= 4;
        b->unknown2ec = (g_Options.mpattrib & 4) == 4;
        return;
    case 7:
        g_Options.mpattrib ^= 8;
        b->unknown2ec = (~(unsigned)g_Options.mpattrib >> 3) & 1;
        return;
    case 8:
        g_Options.max_team_lives += atoi(b->param1);
        if (g_Options.max_team_lives < 1)
            g_Options.max_team_lives = 1;
        sprintf(g_TeamLives, "%d", g_Options.max_team_lives);
        return;
    case 9:
        // RETAIL BUG: the text shows the time limit, not the friendly kills.
        g_Options.numallowablefriendlykills += atoi(b->param1);
        if (g_Options.numallowablefriendlykills < -1)
            g_Options.numallowablefriendlykills = 50;
        else if (g_Options.numallowablefriendlykills > 50)
            g_Options.numallowablefriendlykills = -1;
        if (g_Options.numallowablefriendlykills == -1)
            strcpy(g_FFKills, *GetText(g_GameText, "Menu", "INFINITE"));
        else
#ifdef DFSRC_MODERN
            sprintf(g_FFKills, "%d", g_Options.numallowablefriendlykills);
#else
            sprintf(g_FFKills, "%d", g_Options.time_limit);
#endif
        return;
    case 10:
        g_Options.mpattrib ^= 1;
        b->unknown2ec = ~g_Options.mpattrib & 1;
        return;
    case 11:
        g_Options.mpattrib ^= 0x8000;
        b->unknown2ec = (g_Options.mpattrib & 0x8000) == 0x8000;
        return;
    case 12:
        g_Options.mpattrib ^= 0x10000;
        b->unknown2ec = (g_Options.mpattrib & 0x10000) == 0x10000;
        return;
    case 16:
        g_Options.timeout += atoi(b->param1);
        if (g_Options.timeout < 0)
            g_Options.timeout = 120;
        else if (g_Options.timeout > 120)
            g_Options.timeout = 0;
        sprintf(g_RespawnTime, "%d", g_Options.timeout);
        return;
    default:
        if (!g_Options.time_limit)
            strcpy(g_TimeLimit, *GetText(g_GameText, "Menu", "INFINITE"));
        else
            sprintf(g_TimeLimit, "%d", g_Options.time_limit);
        sprintf(g_RespawnTime, "%d", g_Options.timeout);
        sprintf(g_TeamLives, "%d", g_Options.max_team_lives);
        if (g_Options.numallowablefriendlykills == -1)
            strcpy(g_FFKills, *GetText(g_GameText, "Menu", "INFINITE"));
        else
            sprintf(g_FFKills, "%d", g_Options.numallowablefriendlykills);
        break;
    }
    switch (g_Options.mp_gametype) {
    case 0:
    case 1:
    case 8:
        v = g_Options.max_kills;
        sprintf(g_ScoreLimit, "%d", v);
        break;
    case 3:
    case 4:
        v = g_Options.koth_limit;
        sprintf(g_ScoreLimit, "%d", v);
        break;
    }
    if (!g_a35650) {
        sprintf(g_ScoreLimit, g_NoText);
        button_Find("bMPScoreR")->state = 3;
        button_Find("bMPScoreL")->state = 3;
        button_Find("bHost_MaxScore")->state = 3;
    } else {
        c = button_Find("bMPScoreR");
        if (c->state == 3)
            c->state = 0;
        c = button_Find("bMPScoreL");
        if (c->state == 3)
            c->state = 0;
        c = button_Find("bHost_MaxScore");
        if (c->state == 3)
            c->state = 0;
    }
    switch (atoi(b->param1)) {
    case 4:
        b->unknown2ec = (~(unsigned)g_Options.mpattrib >> 9) & 1;
        return;
    case 5:
        b->unknown2ec = (~(unsigned)g_Options.mpattrib >> 10) & 1;
        return;
    case 6:
        b->unknown2ec = (g_Options.mpattrib & 4) == 4;
        return;
    case 7:
        b->unknown2ec = (~(unsigned)g_Options.mpattrib >> 3) & 1;
        return;
    case 10:
        b->unknown2ec = ~g_Options.mpattrib & 1;
        return;
    case 11:
        b->unknown2ec = (g_Options.mpattrib & 0x8000) == 0x8000;
        return;
    case 12:
        b->unknown2ec = (g_Options.mpattrib & 0x10000) == 0x10000;
        return;
    }
}

// 0x4dd830: the buttons "hostgame_OptionTab": the four tabs of the options
// of the host (PARAM1 is the step; the tab of the teams needs a game type,
// the tab of NovaWorld not the service 2). The first tab shows the score
// limit of the game type, which the variable control 0xa35650 changes.
void hostgame_OptionTab(BUTTONPRIM *b, int state)
{
    TEXTPRIM *t;
    char *s;

    if (!state) {
        b->unknown2ec = g_a356e0;
        return;
    }
    if (b)
        g_a356e0 += atoi(b->param1);
    else
        g_a356e0 = state;
    if (g_a356e0 < 1)
        g_a356e0 = 4;
    else if (g_a356e0 > 4)
        g_a356e0 = 1;
    if (g_a356e0 == 2) {
        if (!g_Options.mp_gametype)
            g_a356e0 += atoi(b->param1);
    } else if (g_a356e0 == 4 && g_Options.mp_service == 2)
        g_a356e0 += atoi(b->param1);
    if (g_a356e0 < 1)
        g_a356e0 = 4;
    else if (g_a356e0 > 4)
        g_a356e0 = 1;
    switch (g_a356e0) {
    case 1:
        wnd_Open("MP_HGAME");
        wnd_Close("MP_HWEAP");
        wnd_Close("MP_HTEAM");
        wnd_Close("MP_HNOVA");
        t = txt_Find("TXTHOPT_VARIABLE");
        s = string_Find("HO_SCORE_DM");
        switch (g_Options.mp_gametype) {
        case 0:
        case 1:
            s = string_Find("HO_SCORE_DM");
            g_a35650 = &g_Options.max_kills;
            g_a35618 = 500;
            g_a35654 = 1;
            break;
        case 8:
            s = string_Find("HO_SCORE_FLAG");
            g_a35650 = &g_Options.max_kills;
            g_a35618 = 500;
            g_a35654 = 1;
            break;
        case 3:
        case 4:
            s = string_Find("HO_SCORE_KOTH");
            g_a35650 = &g_Options.koth_limit;
            g_a35618 = 60;
            g_a35654 = 1;
            break;
        case 5:
        case 6:
        case 7:
            s = string_Find("HO_SCORE_NA");
        default:
            g_a35650 = 0;
            g_a35618 = 0;
            g_a35654 = 0;
            break;
        }
        sprintf(t->string, s);
        t->str = 0;
        t->text = 0;
        break;
    case 2:
        wnd_Close("MP_HGAME");
        wnd_Open("MP_HTEAM");
        wnd_Close("MP_HWEAP");
        wnd_Close("MP_HNOVA");
        break;
    case 3:
        wnd_Close("MP_HGAME");
        wnd_Close("MP_HTEAM");
        wnd_Open("MP_HWEAP");
        wnd_Close("MP_HNOVA");
        break;
    case 4:
        wnd_Close("MP_HGAME");
        wnd_Close("MP_HTEAM");
        wnd_Close("MP_HWEAP");
        wnd_Open("MP_HNOVA");
        break;
    }
}

// 0x4ddab0: the button "hostsrvplay": a dedicated server or not.
void hostsrvplay(BUTTONPRIM *b, int state)
{
    if (state)
        g_Options.dedicated = g_Options.dedicated == 0;
    b->unknown2ec = g_Options.dedicated;
}

// 0x4ddaf0: the buttons "hostslcttype_up" and "hostslcttype_dn": the type
// of the game (2 and 4 are not used).
void hostslcttype_up(BUTTONPRIM *b, int state)
{
    SCREENITEM s;

    if (state) {
        g_Options.mp_gametype += state;
        if (g_Options.mp_gametype == 2 || g_Options.mp_gametype == 4)
            g_Options.mp_gametype += state;
        if (g_Options.mp_gametype >= 9)
            g_Options.mp_gametype = 0;
        else if (g_Options.mp_gametype < 0)
            g_Options.mp_gametype = 8;
        switch (g_Options.mp_gametype) {
        case 0:
        case 1:
        case 8:
            wnd_Open("MP_HGAME_SCORE");
            wnd_Close("MP_HGAME_KOTHTIME");
            break;
        case 3:
        case 4:
            wnd_Close("MP_HGAME_SCORE");
            wnd_Open("MP_HGAME_KOTHTIME");
            break;
        default:
            wnd_Close("MP_HGAME_SCORE");
            wnd_Close("MP_HGAME_KOTHTIME");
            break;
        }
        memset(&s, 0, sizeof(s));
        strcpy(s.u.cb.data, b->param1);
        inithostgame(&s);
        b->unknown2ec = g_Options.mp_gametype;
    }
    b->unknown2ec = g_Options.mp_gametype;
}

// 0x4ddc20: the button "connecttype": the network (1 the Internet, 2 the
// local network).
void connecttype(BUTTONPRIM *b, int state)
{
    BUTTONPRIM *o;

    if (state) {
        g_Options.mp_service += atoi(b->param2);
        if (g_a356e8) {
            o = button_Find(b->param1);
            if (o)
                ((int (*)(BUTTONPRIM *, int))o->callbackFn)(o, 1);
        }
        if (g_Options.mp_service < MP_SERVICE_FIRST)
            g_Options.mp_service = 2;
        else if (g_Options.mp_service > 2)
            g_Options.mp_service = MP_SERVICE_FIRST;
    }
    b->unknown2ec = g_Options.mp_service;
}

// 0x4ddcc0: the button "select_team": the teams of the players.
void select_team(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (b->state == 3) {
            txt_SetState(b->param2, 0);
            b->state = 0;
        }
    } else {
        g_Options.team_req += atoi(b->param2);
        if (g_Options.team_req > 2)
            g_Options.team_req = 0;
        else if (g_Options.team_req < 0)
            g_Options.team_req = 2;
    }
    b->unknown2ec = g_Options.team_req;
}

// 0x4ddd60: the button "starthosting": state 0 shows the status of the host
// (an error, or "select a game"); else the host starts the game that is
// chosen: the options, the list of the saved games for the server, and
// for a restart (g_AutoRes) the state of the menus in autores.bin.
void starthosting(BUTTONPRIM *b, int state)
{
    char name[32];
    MNUSTRING *s;
    FILE *f;
    int i;

    if (!state) {
        if (g_a348d0 >= 0) {
            if (b->state == 3)
                b->state = 0;
        } else {
            b->state = 3;
        }
        if (!g_a357f0) {
            if (b->state == 3)
                s = (MNUSTRING *)string_Find("MP_HO_SELECT_GAME");
            else
                s = (MNUSTRING *)string_Find("MP_HO_NO_ERROR");
        } else {
            sprintf(name, "MP_HO_ERROR_%d", g_a357f0);
            s = (MNUSTRING *)string_Find(name);
            if (!s)
                s = (MNUSTRING *)string_Find("MP_HO_ERROR_UNK");
        }
        if (s)
            sprintf(g_HostStatus, "%s", s->text);
        else
            g_HostStatus[0] = 0;
        return;
    }
    if (g_a348d0 < 0)
        return;
    SaveOptions();
    SetGameOptions();
    g_Multiplayer = 1;
    g_IsHost = 1;
    g_MissionsOver = 0;
    g_9f2194 = !g_Options.dedicated;
    Unknown4b8fb0();
    g_Pilot = &g_Players[g_Options.player_index];
    g_GameType = g_Options.mp_gametype;
    g_MaxPlayers = g_Options.maxplayers;
    if (!g_9f2194)
        g_MaxPlayers++;
    strcpy(g_9f1f62, g_Saves[g_a348d0].name);
    g_9f1fc4 = g_Saves[g_a348d0].valid;
    NameListNew(g_NumSaves);
    for (i = 0; i < g_NumSaves; i++)
        NameListAdd(g_Saves[i].name, g_Saves[i].valid);
    NameListFind(g_Saves[g_a348d0].name);
    if (g_AutoRes) {
        f = fopen("autores.bin", "wb");
        fwrite("autorestartV0.0", 1, 15, f);
        _putw(g_NumSaves, f);
        fwrite(g_PlayerName, 1, 0x1334, f);
        fwrite(&g_Options, 1, sizeof(g_Options), f);
        fwrite(&g_Pilot, 1, sizeof(g_Pilot), f);
        fwrite(g_Saves, 1, sizeof(g_Saves), f);
        fclose(f);
    }
    g_aa7a48 = 0;
    g_a34718 = g_Menus.top;
    change_screen(b, 1);
}

// 0x4de010: reads the state of the menus that a multiplayer game saved
// (autores.bin: the saved games, the options, the pilot); for a server of
// a replay, the list of the names of the saved games. 1 then.
int Unknown4de010(char *name)
{
    fpos_t pos = 15;
    FILE *f;
    int i;

    f = fopen(name, "rb");
    if (!f)
        return 0;
    fsetpos(f, &pos);
    g_NumSaves = _getw(f);
    fread(g_PlayerName, 1, 0x1334, f);
    fread(&g_Options, 1, sizeof(g_Options), f);
    fread(&g_Pilot, 1, sizeof(g_Pilot), f);
    fread(g_Saves, 1, sizeof(g_Saves), f);
    fclose(f);
    if (!g_Multiplayer || !g_IsHost || g_9f2194)
        return 0;
    g_Menus.top = 0;
    NameListNew(g_NumSaves);
    for (i = 0; i < g_NumSaves; i++)
        NameListAdd(g_Saves[i].name, g_Saves[i].valid);
    NameListFind(g_Saves[g_a348d0].name);
    return 1;
}

// 0x4de140: the button "mp_joingame": the status of the search for games
// (with 0..7 dots while it searches); without a press, the button is off
// while it searches or when there is no game; with one, the NovaWorld
// screen or the search.
void mp_joingame(BUTTONPRIM *b, int state)
{
    STRINGPRIM *s;
    int i;

    g_SearchTime++;
    if (!g_a356e8) {
        g_SearchDots = 0;
        s = (STRINGPRIM *)string_Find("MP_STATUS_NOTHING");
        g_SearchStat[0] = 0;
        if (s)
            sprintf(g_SearchStat, "%s", s->text);
    } else {
        s = (STRINGPRIM *)string_Find("MP_STATUS_SEARCHING");
        if (g_SearchTime > 0x100) {
            g_SearchTime = 0;
            g_SearchDots = (g_SearchDots + 1) % 8;
        }
        g_SearchStat[0] = 0;
        if (s)
            sprintf(g_SearchStat, "%s", s->text);
        for (i = g_SearchDots; i; i--)
            strcat(g_SearchStat, ".");
    }
    if (g_Options.mp_service == 1) {
        s = (STRINGPRIM *)string_Find("MP_STATUS_NOVA");
        g_SearchStat[0] = 0;
        if (s)
            sprintf(g_SearchStat, "%s", s->text);
    }
    if (!state) {
        if (g_a356e8) {
            b->unknown2ec = 1;
            b->state = 3;
        } else if (b->state == 3 && (g_a348d0 >= 0 || g_Options.mp_service == 1)) {
            b->unknown2ec = 0;
            b->state = 0;
        }
        if (!g_NumSaves && g_Options.mp_service != 1)
            b->state = 3;
        if (g_Options.mp_service == 1)
            wnd_Close("MP_LAN");
        else
            wnd_Open("MP_LAN");
    } else if (g_Options.mp_service == 1)
        ScreenGoto("NovaWorld");
    else
        menus_JoinSelected(button_Find("bMPSearch"), 1);
}

// 0x4de340: the button "searchgames": starts the search for games of the
// network of the options (2 TCP/IP, 3 the LAN, 4 the Internet, 5 a modem,
// 6 a serial cable); a second press stops it.
void searchgames(BUTTONPRIM *b, int state)
{
    char *address;
#ifndef DFSRC_LC
    char *phone = 0;
    int serial[5] = { 0 };
#endif
    char name[0x100];
    int r;
    int i;
    int n;
    BUTTONPRIM *bt;

    r = 0;
    address = 0;
    if (!state)
        return;
    if (g_a356e8) {
        g_a356e8 = 0;
        b->unknown2ec = 0;
        return;
    }
    memset(g_Saves, 0, sizeof(g_Saves));
    n = g_a34840;
    g_NumSaves = 0;
    g_a348d0 = -1;
    for (i = 0; i < 10; i++) {
        sprintf(name, "%s%d", g_a356ec, i);
        bt = button_Find(name);
        if (bt) {
            if (g_Saves[n + i].text[0])
                strncpy(bt->unknown1e8, g_Saves[n + i].text, 0xff);
            else
                strncpy(bt->unknown1e8, g_Saves[n + i].desc, 0xff);
        }
    }
    b->unknown2ec = 1;
    switch (g_Options.mp_service) {
    case 3:
        r = ClientOpenDriver(3, 0, 0, 0, 0);
        break;
    case 2:
        address = "255.255.255.255";
        if (g_Options.mp_gameport)
            r = ClientOpenDriver(2, 0, 0, &address, g_Options.mp_gameport);
        else
            r = ClientOpenDriver(2, 0, 0, &address, 0x4447);
        break;
#ifndef DFSRC_LC
    case 4:
        address = g_Options.internet_address;
        if (g_Options.mp_gameport)
            r = ClientOpenDriver(4, 0, 0, &address, g_Options.mp_gameport);
        else
            r = ClientOpenDriver(4, 0, 0, &address, 0x4447);
        break;
    case 5:
        phone = g_Options.phone_number;
        r = ClientOpenDriver(5, &phone, 0, 0, 0);
        break;
    case 6:
        serial[0] = g_Options.com_port;
        serial[1] = g_Options.baud_rate;
        r = ClientOpenDriver(6, 0, serial, 0, 0);
        break;
#endif
    }
    g_NetAPI.FreeSessions();
    g_NetAPI.Enum();
    if (r)
        g_a356e8 = 1;
}

// 0x4de530: the screen "pumpmpgamesearch": while the search runs, the
// games of the network (of the service of the options) become the list of
// the saved games (their type and their name), and the ten buttons of the
// list show them.
void pumpmpgamesearch(void)
{
    char name[0x100];
    NETAPISESSION *s;
    BUTTONPRIM *b;
    char *t;
    int n;
    int i;

    if (!g_a356e8)
        return;
    g_NetAPI.Enum();
    memset(g_Saves, 0, sizeof(g_Saves));
    g_NumSaves = 0;
    g_a348d0 = -1;
    for (n = 0, s = g_NetAPI.first; s && n < 128; s = s->next, n++) {
        if (s->user[3] & 0x400) {
            if (g_Options.mp_service == 1)
                goto ok;
            continue;
        }
        if (s->user[3] & 0x100) {
            if (g_Options.mp_service == 2)
                goto ok;
            continue;
        }
        if ((s->user[3] & 0x200) && g_Options.mp_service != 4)
            continue;
    ok:
        switch (s->user[0]) {
        case 0:
            t = *GetText(g_GameText, "MENU", "DEATHMATCH_MP");
            break;
        case 1:
            t = *GetText(g_GameText, "MENU", "TEAM_DEATHMATCH_MP");
            break;
        case 4:
            t = *GetText(g_GameText, "MENU", "KING_OF_THE_HILL_MP");
            break;
        case 3:
            t = *GetText(g_GameText, "MENU", "TEAM_KING_OF_THE_HILL_MP");
            break;
        case 7:
            t = *GetText(g_GameText, "MENU", "CAPTURE_THE_FLAG_MP");
            break;
        case 5:
            t = *GetText(g_GameText, "MENU", "SEARCH_AND_DESTROY_MP");
            break;
        case 6:
            t = *GetText(g_GameText, "MENU", "ATTACK_AND_DEFEND_MP");
            break;
        case 8:
            t = *GetText(g_GameText, "MENU", "FLAGBALL_MP");
            break;
        case 9:
            t = *GetText(g_GameText, "MENU", "FLAGMATCH_MP");
            break;
        default:
            t = *GetText(g_GameText, "MENU", "UNKNOWN_GAME_TYPE_MP");
            break;
        }
        strncpy(g_Saves[g_NumSaves].name, t, 0x104);
        strncpy(g_Saves[g_NumSaves].desc, s->name, 0xff);
        strcpy(g_Saves[g_NumSaves].text, g_Saves[g_NumSaves].desc);
        g_Saves[g_NumSaves].session = s->index;
        g_Saves[g_NumSaves].gametype = s->user[0];
        g_NumSaves++;
    }
    n = g_a34840;
    for (i = 0; i < 10; i++) {
        sprintf(name, "%s%d", g_a356ec, i);
        b = button_Find(name);
        if (b) {
            if (g_Saves[n + i].text[0])
                strncpy(b->unknown1e8, g_Saves[n + i].text, 0xff);
            else
                strncpy(b->unknown1e8, g_Saves[n + i].desc, 0xff);
        }
    }
    if (g_a348d0 > g_NumSaves - 1)
        g_a348d0 = -1;
}

// 0x4de810: the end of the network game of the menus.
void menus_StopNetwork(void)
{
    ServerReport(1);
    g_Multiplayer = 0;
    g_9f218c = g_Options.mp_service;
    g_IsHost = 0;
    g_9f2194 = 0;
    g_MaxPlayers = 0;
    g_GameType = 0;
    ServerShutdown();
    CloseClient();
    g_NetAPI.Leave();
    ServerInit();
    InitClient();
}

// 0x4de860: the button that joins the selected game.
int menus_JoinSelected(BUTTONPRIM *b, int state)
{
    BUTTONPRIM *o;
    int sel;

    sel = g_a348d0 >= 0;
    if (state == 0) {
        if (sel) {
            if (b->state == 3)
                b->state = 0;
        } else {
            b->state = 3;
        }
        return 0;
    }
    if (g_a356e8) {
        o = button_Find(b->param1);
        if (!o)
            return 0;
        ((int (*)(BUTTONPRIM *, int))o->callbackFn)(o, 1);
    }
    if (sel) {
        Unknown4e9290(g_a348d0);
        g_Multiplayer = 1;
        g_9f218c = g_Options.mp_service;
        g_IsHost = 0;
        g_9f2194 = 1;
        g_MissionsOver = 0;
        Unknown4b8fb0();
        g_aa7a48 = 0;
        change_screen(b, 2);
    }
    return 0;
}

// 0x4de930: the buttons "joingame_slct": a game of the list (PARAM1 is
// the line; PARAM2 the button that the choice presses).
int joingame_slct(BUTTONPRIM *b, int state)
{
    int i = atoi(b->param1) + g_a34840;
    SAVEGAME *s = &g_Saves[i];
    BUTTONPRIM *o;

    if (b) {
        switch (state) {
        case 0:
            if (!s->name[0]) {
                b->state = 3;
                return 0;
            }
            if (i == g_a348d0) {
                if (b->state != 2) {
                    b->state = 2;
                    MissionHoverIn(b, 1);
                    return 0;
                }
            } else if (b->state == 3)
                b->state = 0;
            break;
        case 1:
            if (g_a356e8) {
                o = button_Find(b->param2);
                if (!o)
                    return 0;
                ((int (*)(BUTTONPRIM *, int))o->callbackFn)(o, 1);
            }
            g_a348d0 = i;
            return 0;
        }
    }
    return 0;
}

// 0x4dea10: the screen "uninitmp": saves the options and the players.
void uninitmp(SCREENITEM *s)
{
    BUTTONPRIM *b;

    SaveOptions();
    SavePlayers();
    wnd_Close("MP_HGAME");
    wnd_Close("MP_HWEAP");
    wnd_Close("MP_HTEAM");
    if (g_a356e8) {
        b = button_Find(s->u.cb.data);
        if (b)
            ((int (*)(BUTTONPRIM *, int))b->callbackFn)(b, 1);
        g_a356e8 = 0;
    }
}

// 0x4dea80: the screen "inithostgame": the missions of the game type of
// the options in the list (the buttons <data><n>, else bHost_Mis<n>) and
// in its scroll bar.
void inithostgame(SCREENITEM *s)
{
    char name[0x100];
    int i;
    int n;
    unsigned int mask;
    BUTTONPRIM *b;
    SCROLLPRIM *sc;

    g_a356e0 = 0;
    hostgame_OptionTab(0, 1);
    mask = 0;
    switch (g_Options.mp_gametype) {
    case 0:
        mask = 0x2000000;
        break;
    case 1:
        mask = 0x20000000;
        break;
    case 4:
        mask = 0x4000000;
        break;
    case 3:
        mask = 0x40000000;
        break;
    case 7:
        mask = 0x10000000;
        break;
    case 5:
        mask = 0x80000000;
        break;
    case 6:
        mask = 0x800000;
        break;
    case 8:
        mask = 0x8000000;
        break;
    case 9:
        mask = 0xa000000;
        break;
    }
    g_a34840 = 0;
    g_a348d0 = -1;
    g_NumSaves = ListMissions(mask);
    if (s) {
        n = g_a34840;
        for (i = 0; i < 10; i++) {
            sprintf(name, "%s%d", s->u.cb.data, i);
            b = button_Find(name);
            if (b) {
                if (g_Saves[n + i].text[0])
                    strncpy(b->unknown1e8, g_Saves[n + i].text, 0xff);
                else
                    strncpy(b->unknown1e8, g_Saves[n + i].desc, 0xff);
            }
        }
    } else {
        n = g_a34840;
        for (i = 0; i < 10; i++) {
            sprintf(name, "%s%d", "bHost_Mis", i);
            b = button_Find(name);
            if (b) {
                if (g_Saves[n + i].text[0])
                    strncpy(b->unknown1e8, g_Saves[n + i].text, 0xff);
                else
                    strncpy(b->unknown1e8, g_Saves[n + i].desc, 0xff);
            }
        }
    }
    g_a03394 = g_NumSaves;
    sc = scroll_Find(g_a34850);
    if (sc) {
        sc->max = g_NumSaves;
        scroll_Select(sc->name, g_NumSaves);
        g_a34840 = 0;
    }
}

// 0x4dec70: the buttons "ScrollListDown" and "ScrollListUp".
void ScrollListDown(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a34840 = b->scroll->pos;
    }
}

// 0x4decb0: the scroll bar "mpgame_scroll": the list of the games (ten
// buttons, PARAM1 and the index).
int mpgame_scroll(SCROLLPRIM *s, int pos)
{
    char name[256];
    int n;
    BUTTONPRIM *b;
    int i;

    if (pos == -1) {
        s->pos = 0;
        strcpy(g_a34850, s->name);
        strcpy(g_a356ec, s->button);
        return g_NumSaves;
    }
    if (g_a34840 != s->pos) {
        g_a34840 = s->pos;
        n = g_a34840;
        for (i = 0; i < 10; i++) {
            sprintf(name, "%s%d", g_a356ec, i);
            b = button_Find(name);
            if (b) {
                if (g_Saves[n + i].text[0])
                    strncpy(b->unknown1e8, g_Saves[n + i].text, 0xff);
                else
                    strncpy(b->unknown1e8, g_Saves[n + i].desc, 0xff);
            }
        }
    }
    return 0;
}

// 0x4dedb0: the buttons "hostgame_weapavail": PARAM1 is the line of the
// list of the weapons (or "ALL"), PARAM2 the availability that the button
// sets ("ALWAYS", "NEVER", "ARMORY"; else it changes the weapon of the
// line: always, armory, never). State 0 shows the availability of the line.
// Retail bug: with another PARAM2, mode is not set (docs/RETAIL_BUGS.md); and
// the test of the line is a test of n, not of slot.
void hostgame_weapavail(BUTTONPRIM *b, int state)
{
    int slot = -1;
    int n;
    int i;
    int count;
    int mode;

    count = 0;
    if (!g_a35644)
        return;
    if (_stricmp(b->param1, "ALL")) {
        n = atoi(b->param1) + g_a35644->pos;
        for (i = 0; i < 60; i++) {
            if (g_Loadouts[i].selectable) {
                if (count == n) {
                    slot = i;
                    break;
                }
                count++;
            }
        }
    }
    if (!state) {
        if (slot != -1)
            b->unknown2ec = g_Options.avail[slot];
        return;
    }
    if (!_stricmp(b->param1, "ALL")) {
        if (!_stricmp(b->param2, "ALWAYS"))
            mode = 1;
        else if (!_stricmp(b->param2, "NEVER"))
            mode = 0;
        else if (!_stricmp(b->param2, "ARMORY"))
            mode = 2;
#ifdef DFSRC_MODERN
        else
            return;     // retail: mode has no value (RETAIL_BUGS.md)
#endif
        atoi(b->param1);
        for (i = 0; i < 60; i++) {
            if (g_Loadouts[i].selectable)
                g_Options.avail[i] = mode;
        }
        return;
    }
#ifdef DFSRC_MODERN
    if (slot == -1)     // retail tests n (RETAIL_BUGS.md)
#else
    if (n == -1)
#endif
        return;
    if (g_Options.avail[slot] == 1)
        g_Options.avail[slot] = 0;
    else if (g_Options.avail[slot] == 0)
        g_Options.avail[slot] = 2;
    else if (g_Options.avail[slot] == 2)
        g_Options.avail[slot] = 1;
}

// 0x4def40: the buttons "hostgame_WeapDn" and "hostgame_WeapUp".
void hostgame_WeapDn(BUTTONPRIM *b, int state)
{
    if (state)
        scroll_Move(b->scroll, state);
}

// 0x4def60: the scroll bar "hostgame_weap_scroll": the weapons.
int hostgame_weap_scroll(SCROLLPRIM *s, int pos)
{
    int n;
    int i;

    if (pos == -1) {
        n = 0;
        for (i = 0; i < g_NumLoadouts; i++) {
            if (g_Loadouts[i].selectable)
                n++;
        }
        g_a35644 = s;
        s->pos = 0;
        s->max = n;
        return n;
    }
    Unknown4df630();
    return 0;
}

// 0x4defb0: the button "set_replay".
int set_replay(BUTTONPRIM *b, int state)
{
    if (!b)
        return 0;
    switch (state) {
    case 0:
        b->unknown2ec = g_Options.replay;
        break;
    case 1:
        g_Options.replay += atoi(b->param1);
        if (g_Options.replay > 2)
            g_Options.replay = 0;
        else if (g_Options.replay < 0)
            g_Options.replay = 2;
        b->unknown2ec = g_Options.replay;
        break;
    }
    return 1;
}

// 0x4df040: the button "set_delay".
int set_delay(BUTTONPRIM *b, int state)
{
    if (!b)
        return 0;
    switch (state) {
    case 0:
        b->unknown2ec = g_Options.startdelay;
        break;
    case 1:
        g_Options.startdelay += (int)atof(b->param1);
        if (g_Options.startdelay > 3)
            g_Options.startdelay = 0;
        else if (g_Options.startdelay < 0)
            g_Options.startdelay = 3;
        b->unknown2ec = g_Options.startdelay;
        break;
    }
    return 1;
}

// 0x4df0d0: the button "hostgame_SelMisson": a mission of the list.
int hostgame_SelMisson(BUTTONPRIM *b, int state)
{
    int i;

    i = atoi(b->param1) + g_a34840;
    switch (state) {
    case 0:
        if (!g_Saves[i].name[0]) {
            b->state = 3;
            return 0;
        }
        if (i == g_a348d0) {
            if (b->state != 2) {
                b->state = 2;
                MissionHoverIn(b, 1);
            }
        } else if (b->state == 3 || b->state == 2) {
            b->state = 0;
        }
        break;
    case 1:
        g_a348d0 = i;
        break;
    }
    return 0;
}

// 0x647cf0: the record of the main menu, which RunMenus (dbf.cpp) runs:
// its start, its pump, its end, and the screen that it goes to.
MENUREC g_MainMenuRec = {                                    // 0x647cf0
    "MainMenu", (int)menus_Start, (int)menus_Pump, 0,
    (void (*)(void))menus_Unknown4dc140, (int)menus_End, "startup"
};
