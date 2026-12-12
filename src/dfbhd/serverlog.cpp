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
void PlayerStatusReport(SVRPLAYER *pl);                      // 0x4985a0
void ServerStatusStart(void);                                // 0x498f10
void Scramble(unsigned char *buf, int len, char *key);      // 0x43b400 (helicopter.cpp)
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

// The handlers of the messages that the server receives, by their type
// (ServerInit: BuildIndex). The list ends with a type 0 and no text.
// Without this table the server handled no message of a client: in a
// game of one player the player did not join (state 8), and the map
// had no marks.
struct SVRMSGFN {
    int type;                                   // +0x00
    char *text;                                 // +0x04, not 0
    void *fn;                                   // +0x08
    int unknown0c;
};
extern "C" {
extern char g_NoText[];                                      // 0x71e014 (dcb.cpp)
void dplay_Nop(void);                                        // 0x5382e0
void MsgAskControl(void);                                    // 0x4310e0 (control.cpp)
void MsgAskLeave(void);                                      // 0x431280 (control.cpp)
void SendObjLinks(void);                                     // 0x431580 (control.cpp)
}
void ServerPingAnswer(SVRPLAYER *pl, char *msg);             // 0x49bf30 (server.cpp)
void ServerFireObject(SVRPLAYER *pl, char *msg);             // 0x49af80 (server.cpp)
void ServerLoadoutRequest(SVRPLAYER *pl, char *msg);         // 0x49ccb0 (server.cpp)

SVRMSGFN g_ServerTable[] = {                                 // 0x63e030
    { 0x3, g_NoText, (void *)ServerFireMsg, 0 },
    { 0x4, g_NoText, (void *)dplay_Nop, 0 },
    { 0x5, g_NoText, (void *)ServerPingAnswer, 0 },
    { 0x6, g_NoText, (void *)ServerJoinMsg, 0 },
    { 0x7, g_NoText, (void *)ServerPlayerWait, 0 },
    { 0x8, g_NoText, (void *)ServerPlayerSync, 0 },
    { 0x9, g_NoText, (void *)ServerJoinRequest, 0 },
    { 0xa, g_NoText, (void *)Unknown499d20, 0 },
    { 0xb, g_NoText, (void *)ServerChatMsg, 0 },
    { 0x1f, g_NoText, (void *)ServerSpawnReset, 0 },
    { 0xc, g_NoText, (void *)ServerRespawnRequest, 0 },
    { 0xd, g_NoText, (void *)ServerObjectRequest, 0 },
    { 0x10, g_NoText, (void *)ServerArtyRequest, 0 },
    { 0xf, g_NoText, (void *)ServerThrowRequest, 0 },
    { 0x18, g_NoText, (void *)ServerFireObject, 0 },
    { 0x1d, g_NoText, (void *)ServerPlayerAnim, 0 },
    { 0x1c, g_NoText, (void *)ServerCharCheck, 0 },
    { 0x1b, g_NoText, (void *)ServerSetChar, 0 },
    { 0x19, g_NoText, (void *)ServerPickupRequest, 0 },
    { 0x11, g_NoText, (void *)ServerSetTarget, 0 },
    { 0x13, g_NoText, (void *)ServerPlayerEmote, 0 },
    { 0x14, g_NoText, (void *)ServerMuteRequest, 0 },
    { 0x20, g_NoText, (void *)ServerCrcCheck, 0 },
    { 0x21, g_NoText, (void *)ServerAmmoCrcCheck, 0 },
    { 0x15, g_NoText, (void *)ServerPlayerName, 0 },
    { 0x17, g_NoText, (void *)ServerPlayerTextPlace, 0 },
    { 0x16, g_NoText, (void *)ServerSetWeapons, 0 },
    { 0x1a, g_NoText, (void *)ServerDoorRequest, 0 },
    { 0x1e, g_NoText, (void *)dplay_Nop, 0 },
    { 0x22, g_NoText, (void *)ServerPlayerInfoRequest, 0 },
    { 0x23, g_NoText, (void *)ServerSendState, 0 },
    { 0x24, g_NoText, (void *)ServerCommand2, 0 },
    { 0x25, g_NoText, (void *)ServerWeaponMsg, 0 },
    { 0x26, g_NoText, (void *)MsgAskControl, 0 },
    { 0x27, g_NoText, (void *)MsgAskLeave, 0 },
    { 0x28, g_NoText, (void *)ServerSoundRequest, 0 },
    { 0x29, g_NoText, (void *)ServerLinkRequest, 0 },
    { 0x2a, g_NoText, (void *)SendObjLinks, 0 },
    { 0x2b, g_NoText, (void *)ServerBlockRequest, 0 },
    { 0x2c, g_NoText, (void *)ServerPingTime, 0 },
    { 0x2d, g_NoText, (void *)ServerScoreRequest, 0 },
    { 0x2e, g_NoText, (void *)ServerMedicRequest, 0 },
    { 0x2f, g_NoText, (void *)ServerLoadoutRequest, 0 },
    { 0x30, g_NoText, (void *)ServerSendEmpty59, 0 },
    { 0x31, g_NoText, (void *)dplay_Nop, 0 },
    { 0x32, g_NoText, (void *)ServerFreeObjects, 0 },
    { 0x33, g_NoText, (void *)ServerDataRequest, 0 },
    { 0x34, g_NoText, (void *)ServerPlayerTime, 0 },
    { 0x35, g_NoText, (void *)ServerPlayerTextMsg, 0 },
    { 0x36, g_NoText, (void *)dplay_Nop, 0 },
    { 0x37, g_NoText, (void *)ServerPlayerTime2, 0 },
    { 0x38, g_NoText, (void *)dplay_Nop, 0 },
    { 0x39, g_NoText, (void *)ServerSessionRequest, 0 },
    { 0x3a, g_NoText, (void *)dplay_Nop, 0 },
    { 0x3b, g_NoText, (void *)dplay_Nop, 0 },
    { 0x3c, g_NoText, (void *)ServerPlayerStats, 0 },
    { 0x3d, g_NoText, (void *)ServerMoveMsg, 0 },
    { 0x3e, g_NoText, (void *)ServerPlaceMsg, 0 },
    { 0x3f, g_NoText, (void *)CheckCheats, 0 },
    { 0x40, g_NoText, (void *)CheckCrcs, 0 },
    { 0x41, g_NoText, (void *)dplay_Nop, 0 },
    { 0, 0, 0, 0 },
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

// The network library (netlib.h): the send of raw data.
class NetAPI {
public:
    int SendRaw(void *data, int size, int to, short port); // 0x5bb260
};
extern "C" NetAPI g_NetAPI;                                      // 0xecdb98
// SendRaw with the port as an int: retail pushes a 32-bit load of
// g_StatusPort (the call of a prototype with `int port`).
typedef int (NetAPI::*SENDRAWINT)(void *data, int size, int to, int port);
extern int g_GameType;                                       // 0x9f21a4
extern int g_9f218c;                                         // 0x9f218c, 1: the server
extern char g_95d3f8[];                                      // 0x95d3f8, the version of the game (main.cpp)

// The address of the status reports of the server and the texts of the
// reports.
#ifdef DFSRC_MODERN
#include "dfsrc_net.h"      // the fields of novaworld.cpp's g_NwGate, as in retail
#else
char g_StatusLobby[0x6c];                                    // 0x9ddc10
int g_StatusPort;                                            // 0x9ddc7c
char g_StatusLabel[0x20];                                    // 0x9ddc80
int g_StatusAddr;                                            // 0x9ddca0
#endif

// The name of the game type t (in tmp).
static inline void GameTypeText(char *tmp, int t)
{
    switch (t) {
    case 0:
        strcpy(tmp, "DM");
        break;
    case 1:
        strcpy(tmp, "TDM");
        break;
    case 2:
        strcpy(tmp, "COOP");
        break;
    case 3:
        strcpy(tmp, "TKOTH");
        break;
    case 4:
        strcpy(tmp, "KOTH");
        break;
    case 5:
        strcpy(tmp, "SD");
        break;
    case 6:
        strcpy(tmp, "AD");
        break;
    case 7:
        strcpy(tmp, "CTF");
        break;
    case 8:
        strcpy(tmp, "FB");
        break;
    default:
        strcpy(tmp, "NA");
        break;
    }
}

// 0x4985a0: the status of the player pl (a block "PLAYER": the times in
// each state, the versions and the ids) to the address of the reports,
// scrambled.
// SendRaw is called through SENDRAWINT (the port as an int). The time of
// the call in a local t gives retail's load of the start time.
void PlayerStatusReport(SVRPLAYER *pl)
{
    char buf[0x4000];
    char tmp[0x200];
    int n;
    DWORD t;

    if (!pl || !g_Multiplayer || g_9f218c != 1 || pl->bot || pl->unknownade0b || !g_StatusAddr)
        return;
    buf[0] = 0;
    sprintf(buf + strlen(buf), "METPROTOCOL %ld\r\n", 1);
    sprintf(buf + strlen(buf), "BLOCK \"PLAYER\"\r\n");
    sprintf(buf + strlen(buf), "\tLABEL \"%s\"\r\n", g_StatusLabel);
    strcpy(tmp, g_StatusLobby);
    sprintf(buf + strlen(buf), "\tLOBBY \"%s\"\r\n", tmp);
    GameTypeText(tmp, g_GameType);
    sprintf(buf + strlen(buf), "\tGAMETYPE \"%s\"\r\n", tmp);
    t = GetTickCount();
    sprintf(buf + strlen(buf), "\tRUNNING %ld\r\n", (t - pl->status.start) / 1000);
    sprintf(buf + strlen(buf), "\tLOADINGMISSION %ld\r\n", (unsigned int)pl->status.times[0] / 1000);
    sprintf(buf + strlen(buf), "\tWAITINGTOBEGIN %ld\r\n", (unsigned int)pl->status.times[1] / 1000);
    sprintf(buf + strlen(buf), "\tPLAYING %ld\r\n", (unsigned int)pl->status.times[2] / 1000);
    sprintf(buf + strlen(buf), "\tGAMEOVERSTATS %ld\r\n", (unsigned int)pl->status.times[3] / 1000);
    sprintf(buf + strlen(buf), "\tNUMMISSIONCOMPLETES %ld\r\n", pl->status.count4);
    sprintf(buf + strlen(buf), "\tNUMCYCLES %ld\r\n", pl->status.count1);
    sprintf(buf + strlen(buf), "\tPCC \"%s\"\r\n", pl->pcc);
    sprintf(buf + strlen(buf), "\tGCC \"%s\"\r\n", g_ServerStatus.text);
    sprintf(buf + strlen(buf), "\tPV \"%s\"\r\n", pl->pv);
    sprintf(buf + strlen(buf), "\tGV \"%s\"\r\n", g_95d3f8);
    sprintf(buf + strlen(buf), "\tPID \"%s\"\r\n", pl->pcid);
    sprintf(buf + strlen(buf), "ENDBLOCK\r\n");
    n = strlen(buf);
    Scramble((unsigned char *)buf, n, "1010101");
    (g_NetAPI.*(SENDRAWINT)&NetAPI::SendRaw)(buf, n, g_StatusAddr, g_StatusPort);
}

// 0x498a80: the status of the server (a block "SERVER": the times in each
// state, the version and the players) to the address of the reports,
// scrambled.
// The time of the call is in the local t, as in PlayerStatusReport: with
// it VC6 also inlines GameTypeText here, as retail does (without the local
// it calls a copy of it).
void ServerStatusReport(void)
{
    char buf[0x4000];
    char tmp[0x200];
    int n;
    DWORD t;

    if (!g_Multiplayer || g_9f218c != 1 || !g_StatusAddr)
        return;
    buf[0] = 0;
    sprintf(buf + strlen(buf), "METPROTOCOL %ld\r\n", 1);
    sprintf(buf + strlen(buf), "BLOCK \"SERVER\"\r\n");
    sprintf(buf + strlen(buf), "\tLABEL \"%s\"\r\n", g_StatusLabel);
    strcpy(tmp, g_StatusLobby);
    sprintf(buf + strlen(buf), "\tLOBBY \"%s\"\r\n", tmp);
    GameTypeText(tmp, g_GameType);
    sprintf(buf + strlen(buf), "\tGAMETYPE \"%s\"\r\n", tmp);
    t = GetTickCount();
    sprintf(buf + strlen(buf), "\tRUNNING %ld\r\n", (t - g_ServerStatus.start) / 1000);
    sprintf(buf + strlen(buf), "\tLOADINGMISSION %ld\r\n", (unsigned int)g_ServerStatus.times[0] / 1000);
    sprintf(buf + strlen(buf), "\tWAITINGTOBEGIN %ld\r\n", (unsigned int)g_ServerStatus.times[1] / 1000);
    sprintf(buf + strlen(buf), "\tPLAYING %ld\r\n", (unsigned int)g_ServerStatus.times[2] / 1000);
    sprintf(buf + strlen(buf), "\tGAMEOVERSTATS %ld\r\n", (unsigned int)g_ServerStatus.times[3] / 1000);
    sprintf(buf + strlen(buf), "\tNUMMISSIONCOMPLETES %ld\r\n", g_ServerStatus.count4);
    sprintf(buf + strlen(buf), "\tNUMCYCLES %ld\r\n", g_ServerStatus.count1);
    sprintf(buf + strlen(buf), "\tGCC \"%s\"\r\n", g_ServerStatus.text);
    sprintf(buf + strlen(buf), "\tGV \"%s\"\r\n", g_95d3f8);
    sprintf(buf + strlen(buf), "\tMAXPLAYERS %ld\r\n", g_ServerStatus.unknown44);
    sprintf(buf + strlen(buf), "\tMOSTPLAYERS %ld\r\n", g_ServerStatus.unknown48);
    sprintf(buf + strlen(buf), "ENDBLOCK\r\n");
    n = strlen(buf);
    Scramble((unsigned char *)buf, n, "1010101");
    (g_NetAPI.*(SENDRAWINT)&NetAPI::SendRaw)(buf, n, g_StatusAddr, g_StatusPort);
}

extern "C" void ReadCCBin(char *out, int size);              // 0x469d80 (main.cpp)
extern int g_9f2194;                                         // 0x9f2194
struct OPTIONS;
extern OPTIONS g_Options;                                    // 0xa341b8 (menus.cpp)
#define g_OptMaxPlayers (*(int *)((char *)&g_Options + 0x2c8))  // 0xa34480

// Copies the text src into dst (n bytes with the end). The copies d and k
// of the parameters, set before the test of d, give retail's order.
static inline void CopyText(char *dst, char *src, int n)
{
    char *d;
    int k;

    *dst = 0;
    if (!src)
        return;
    d = dst;
    k = n;
    if (!d)
        return;
    for (; k > 1 && *src; k--)
        *d++ = *src++;
    *d = 0;
}

// 0x498f10: the state of the server starts again: the code of the CD
// (CC.BIN), the most players and the players that are in the server now
// (the bots only with g_9f2194). The loop skips with `continue` and sets
// its pointer before its count: this gives retail's registers.
void ServerStatusStart(void)
{
    char cc[0x20];
    SVRPLAYER *pl;
    int n;
    int num;

    g_ServerStatus.Reset();
    ReadCCBin(cc, sizeof(cc));
    CopyText(g_ServerStatus.text, cc, sizeof(g_ServerStatus.text));
    g_ServerStatus.unknown44 = g_OptMaxPlayers;
    num = 0;
    if (g_Server)
        for (pl = g_Server->players, n = g_Server->count; n > 0; n--, pl++) {
            if (!pl->used)
                continue;
            if (pl->bot) {
                if (!g_9f2194)
                    continue;
            } else if (pl->unknownade0b)
                continue;
            num++;
        }
    if (num > g_ServerStatus.unknown48)
        g_ServerStatus.unknown48 = num;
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
