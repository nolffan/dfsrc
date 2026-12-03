// serverlog.cpp -- the log of the game server: the globals of the server
// that have constructors, the state of the server and the time in each
// state, the punt log (_PUNT.TXT) and the server log (_svrlog.txt, 20
// lines at a time).
// Reconstructed for dfsrc from dfbhd.exe (0x498260..0x4991e0). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "game.h"
#include "server.h"

extern "C" {
void ServerStatusReport(void);                               // 0x498a80
void ServerLog(SVRPLAYER *pl, char *a, char *b);
void ServerReset(void);
void ServerLogLine(char *text);
void ServerClearPlayers(void);
}

// 0x498260 (its destructor 0x498280)
CLINKS g_ServerLinks;                                        // 0x9e4728
// 0x498290 (its destructor 0x4982b0)
CPtrArray g_ServerLinks2;                                     // 0x9eab08
// 0x4982c0 (its destructor 0x4982e0)
CLock g_ServerLock;                                          // 0x9eaad0
// 0x4982f0 (its destructor 0x498310)
CLock g_ServerLock2;                                         // 0x9ea7b8
// 0x498320 (its destructor 0x498390)
SVRSTATUS g_ServerStatus;                                    // 0x9e4748

// 0x4983f0: three values that start at 0.

SVRCOUNTS g_ServerCounts;                                    // 0x9e06a8

// The behaviour of the bots (srvgame.cpp's UpdateBots): 1 turn, 2 turn
// to the nearest enemy, 3 also fire.
int g_BotMode = 1;                                           // 0x63df38

// The reasons of a punt (serverstat.cpp: punt.log). The array and its
// literals are in .data 0x63df3c..0x63e6d4, after the literals of
// script.cpp and before those of this file, thus it is put here. The
// next dword (0x63dfd0) is the first field of g_ServerNotes.
char *g_PuntReasons[] = {                                    // 0x63df3c
    "NULL",
    "bad weapon ammo type",
    "bad weapon fire delay",
    "bad weapon scope mag",
    "bad weapon attribs",
    "bad ammo clip size",
    "player killing",
    "player being dead too long",
    "bad color map CRC",
    "bad height map CRC",
    "bad tilestrip CRC",
    "bad detail map CRC",
    "bad height scale",
    "bad water CRC",
    "bad sky CRC",
    "bad fog CRC",
    "attrib request not received",
    "attrib received doesnt match servers",
    "bad move Z",
    "bad move XY",
    "bad ammo CRC",
    "bad weapon CRC",
    "bad Z Prolonged flight",
    "bad Z Prolonged paraglide",
    "timestamp request not received",
    "timestamp error",
    "squirrely things afoot",
    "crc mismatch",
    "need a quicker CRC response",
    "bad weapon fire rate",
    "bad game frame number",
    "mole",
    "skin",
    "CPT",
    "need a quicker skin response",
    "XRAY",
    "Items.def",
};

// The notes that the server starts with (ServerInit 0x4a49b0 gives each
// NOTE, +4, to AddNote): six copies of the note 0, used 4. After them
// (0x63e030) comes the table of the messages of the server.
struct SVRNOTE {
    int unknown00;
    char note[0x0c];                            // a NOTE (client.h)
};
SVRNOTE g_ServerNotes[6] = {                                 // 0x63dfd0
    { 0, { 0, 4, (char)0xb0, (char)0xab, (char)0xb2, (char)0xb2, (char)0xbf, (char)0xbc, (char)0xbd, (char)0xba } },
    { 0, { 0, 4, (char)0xb0, (char)0xab, (char)0xb2, (char)0xb2, (char)0xbf, (char)0xbc, (char)0xbd, (char)0xba } },
    { 0, { 0, 4, (char)0xb0, (char)0xab, (char)0xb2, (char)0xb2, (char)0xbf, (char)0xbc, (char)0xbd, (char)0xba } },
    { 0, { 0, 4, (char)0xb0, (char)0xab, (char)0xb2, (char)0xb2, (char)0xbf, (char)0xbc, (char)0xbd, (char)0xba } },
    { 0, { 0, 4, (char)0xb0, (char)0xab, (char)0xb2, (char)0xb2, (char)0xbf, (char)0xbc, (char)0xbd, (char)0xba } },
    { 0, { 0, 4, (char)0xb0, (char)0xab, (char)0xb2, (char)0xb2, (char)0xbf, (char)0xbc, (char)0xbd, (char)0xba } },
};

extern SERVER *g_Server;                                     // 0x9ed600
int g_LogCount;                                              // 0x9ed604
int g_LogOn;                                                 // 0x9ed608
char g_LogLines[20][512];                                    // 0x9eab18


// near: retail computes the end pointer of the time after its test of the
// length.
// 0x498410: a line of the punt log: the time, the player and two texts.
void ServerLog(SVRPLAYER *pl, char *a, char *b)
{
    PuntLog(pl, a, b);
}

// 0x498510: the server changes to the state s; it adds the time of the
// last state.
void SVRSTATUS::SetState(int s)
{
    int now;

    if (state == s)
        return;
    now = GetTickCount();
    switch (state) {
    case 1:
        times[0] += now - time;
        break;
    case 2:
        times[1] += now - time;
        break;
    case 3:
        times[2] += now - time;
        break;
    case 4:
        times[3] += now - time;
        if (s == 1)
            count1++;
        break;
    }
    state = s;
    time = now;
    if (s == 4)
        count4++;
}

// 0x499010: the end of the server: the last report of its state.
void ServerReset(void)
{
    g_ServerStatus.SetState(0);
    ServerStatusReport();
    g_ServerStatus.Reset();
}

// 0x499080: keeps a line of the server log; each 20 lines go to the file
// with the date and the time.
void ServerLogLine(char *text)
{
    SYSTEMTIME st;
    FILE *f;
    int n;
    int i;

    if (!g_LogOn)
        return;
    n = strlen(text);
    if (n >= 512)
        n = 511;
    strncpy(g_LogLines[g_LogCount], text, n);
    if (++g_LogCount < 20)
        return;
    f = fopen("_svrlog.txt", "a");
    if (!f)
        return;
    for (i = 0; i < 20; i++) {
        fwrite(g_LogLines[i], 1, strlen(g_LogLines[i]), f);
        GetLocalTime(&st);
        fprintf(f, " - %i/%i/%i, %i:%02i:%02i\n", st.wMonth, st.wDay, st.wYear, st.wHour,
                st.wMinute, st.wSecond);
    }
    fclose(f);
    g_LogCount = 0;
    memset(g_LogLines, 0, sizeof(g_LogLines));
}

// 0x4991a0: clears three values of each player.
void ServerClearPlayers(void)
{
    SVRPLAYER *pl;
    int i;

    if (!g_Server)
        return;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        OBJ_FIELD(pl, int, 0xadb40) = 0;
        OBJ_FIELD(pl, short, 0xadb44) = 0;
        OBJ_FIELD(pl, short, 0xadb46) = 0;
    }
}
