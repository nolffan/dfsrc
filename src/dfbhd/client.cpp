// client.cpp -- the session of the network client: the start and the end
// of the client, the join request, the wait for the answers of the server
// (leave, connect), the statistics of the end of the game.
// Reconstructed for dfsrc from dfbhd.exe (0x4258d0..0x427100); the
// twenty-first object of the link. The name of the file is ours (the
// strings name "ClientGameOverStats").

#include <stdio.h>
#include "dfsrc_blocks.h"
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "client.h"
#include "game.h"

// A list of files (fileutil.cpp).
class CFileList {
public:
    void Free();                                // 0x432e90
    void Reset();                               // 0x432f30
};

#include "databuf.h"
#include "netqueue.h"
// The data buffer of 0x4467e0..0x446c00 (databuf.cpp).
typedef CDataBuf CLock;

class CNetSession {
public:
    void Open(int mode);                        // 0x432510
};

extern "C" {
void ClientNetFrame(void);                                    // 0x4255d0
int Unknown423f90(void);                                     // 0x423f90
int BuildJoin(char *buf, int size, JOININFO *join);          // 0x422cd0
int InitPlayerList(int n);                                   // 0x428a70
void FreePlayerList(void);                                   // 0x428ac0
void BuildIndex(int *a, int *b, void *table);             // 0x431ac0
int Unknown44dbe0(void);                                     // 0x44dbe0
void LoadProgress(int n);                                   // 0x4b8f10
void LoadProgressNow(void);                                    // 0x4b8f30
void sys_Pump(void);                                         // 0x568fc0
int key_Any(void);                                            // 0x56a320
void InitClient(void);
void ClientReplayLevel(void);
void FreeClientStats(void);
void DrawGameOverStats(void *stats);                         // 0x426670
void DrawClientText(void);
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int b); // 0x52dd90
void CloseClient(void);
void ResetClientOverlay(void);
void ClientJoin(int unknown);
void NextOverlayMode(void);
int ClientLeave(void);
int ClientConnect(void);
int SendKeyCommand(char *text);
int PlayBells(char *text);
int BuildKeyMsg(char *buf, int size, int id, char *text);  // 0x423370
void PlayMenuSound(int sound);                                  // 0x4be3a0
int toupper(int c);                                          // 0x5c3035
int isdigit(int c);                                          // 0x5c32a2
int isupper(int c);                                          // 0x5c327a
void ClientPoll(void);
int ClientWaitJoin(void);
void ClientSendDone(void);
void ClientSendKeys(char a, char b, char c, char d, char e, char f, char g, char h, char i, char j);
int IsMarked2(OBJECT *obj);
int IsMarked1(OBJECT *obj);
void ClearMark(OBJECT *obj);
void SendUseDoor(OBJECT *obj, int door);
int ClientIdle(void);
void ApplyServerOptions(void);
}
#pragma auto_inline(on)

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);
// A weapon definition (weapon.h): the field at the offset o.
struct WEAPONDEF {
    char unknown00[0x2c];
    int unknown2c;                              // +0x2c, the game types (bits)
};
#define WDEF(w, o) (*(int *)((char *)(w) + (o)))

extern unsigned char g_9f2150;                               // 0x9f2150, the character; here read as an int
extern "C" {
WEAPONDEF *FindWeaponByName(char *name);                     // 0x4cad00 (weapon.cpp)
int FindWeaponIndex(char *name);                             // 0x4cacb0 (weapon.cpp)
void SendLoadout(char id, char *list);
}

extern "C" unsigned long __stdcall inet_addr(const char *cp); // 0x560c30

// The announce to a master server (netlib.h, which this file cannot
// include).
struct NETMASTER {
    int on;                                     // +0x00
    int key;                                    // +0x04
    int addr;                                   // +0x08
    int port;                                   // +0x0c
    int localaddr;                              // +0x10
    int localport;                              // +0x14
};

// The application side of the network library (netlib.h).
struct NETOPEN;
typedef void (*NETNOTIFY)(void);
class NetAPI {
public:
    char unknown00[0x28];
    NETNOTIFY u28;                              // +0x28
    NETNOTIFY onsys52;                          // +0x2c, the message 0x1052
    char unknown30[0x74 - 0x30];
    NETMASTER master;                           // +0x74

    int Open(int driver);                       // 0x5bada0
    int OpenTcp(NETOPEN *o);                    // 0x5baf40
    void Disconnect(void);                      // 0x5bafc0
    int SetPorts(short server, unsigned short local); // 0x5bb1a0
    int SetPortMode(int mode);                  // 0x5bb1c0
};
extern "C" NetAPI g_NetAPI;                                      // 0xecdb98

// The options of the game (menu.h): the two ports.
struct OPTIONS {
    char unknown000[0x1dc];
    int mp_gameport;                            // +0x1dc
    char unknown1e0[0x38c - 0x1e0];
    int mp_ClientGamePort;                      // +0x38c
};
extern OPTIONS g_Options;                                    // 0xa341b8

// The login of the master server (mnucursor.cpp: browse_ParseLogin
// writes them, 0x20 bytes each).
char g_LocalAddr[0x20];                                      // 0x9dda50
extern char g_LocalPort[];                                   // 0x9dda70
char g_MasterAddr[0x20];                                     // 0x9ddab0
char g_MasterPort[0x20];                                     // 0x9ddad0
char g_MasterKey[0x20];                                      // 0x9ddaf0
extern "C" {
void NetSessionLost(void);                                   // 0x4ab650 (P6): g_SessionLost = 1
void ReportNoStrikes(void);                                  // 0x4ab660 (srvgame.cpp)
int ClientOpenDriver(int kind, char **phone, int *serial, NETOPEN *tcp, int port);
}

extern OBJECT *g_Objects;                                    // 0x715900
// The client block 0x71f4b8..0x7c724c (0xa7d94 bytes), which InitClient
// clears: from g_ClientDone (dcb.cpp) to g_Poof, over the globals of
// dcb.cpp, clientmsg.cpp, clientovr.cpp and this file.
#define g_ClientBlock ((char *)&g_ClientDone)                // 0x71f4b8
#define CLIENTBLOCK_SIZE 0xa7d94
extern int g_ClientDone;                                     // 0x71f4b8
extern int g_ClientConnected;                                // 0x71f4c0
extern int g_ClientLevel;                                    // 0x71f4c8
extern int g_Ping;                                           // 0x71f4d0
extern CFileList g_ClientFiles;                              // 0x71f3a8
extern CLock g_ClientLock1;                                  // 0x71f3e0
#define g_NetSession (*(CNetClient *)&g_Net)                 // 0x71f4d4
extern NOTE g_Notes[16];                                     // 0x71e018
extern int g_Bell0;                                          // 0xa02218
extern int g_Bell1;                                          // 0xa0221c

// 0x71e8d4, in dcb.cpp's .bss after g_ClientLock2.
// Not ocean.cpp's g_Marks (0xd068f8).
extern MARK g_ClientMarks[64];
extern int g_OverlayMode;                                    // 0x7c6568
extern int g_7c656c;                                         // 0x7c656c
extern int g_7c6570;                                         // 0x7c6570
extern int g_ClientJoined;                                   // 0x7c71c8
extern int g_7c71f0;                                         // 0x7c71f0
extern OBJECT *g_7c721c;                                     // 0x7c721c
extern unsigned long g_ClientTime0;                          // 0x7c7220
extern unsigned long g_ClientTime1;                          // 0x7c7224
extern unsigned long g_ClientTime2;                          // 0x7c7228
extern unsigned char g_7c7234;                               // 0x7c7234
extern char g_7c7235;                                        // 0x7c7235
extern char g_7c7236;                                        // 0x7c7236
extern int g_ClientPolls;                                    // 0x7c7258
extern void *g_ClientStats1;                                 // 0x7c7278
extern int g_ClientStats1Count;                              // 0x7c727c
extern void *g_ClientStats2;                                 // 0x7c7280
extern int g_ClientStats2Count;                              // 0x7c7284
extern VIEWPORT g_Viewport;                                  // 0x9f72c0
extern GAMEFONT g_GameFonts[4];                                  // 0x95b9b0
extern void *g_ClientStats3;                                 // 0x7c7294
extern int g_7c729c;                                         // 0x7c729c
extern int g_7c72a4;                                         // 0x7c72a4
extern int g_7c72a8;                                         // 0x7c72a8
extern int g_ClientUnknown6239e0;                            // 0x6239e0
extern CLIENTMSGFN g_ClientTable[];                          // 0x6239e8 (dcb.cpp)
extern int g_Version;                                        // 0x625530
extern "C" int g_NetPlayerId;                                // 0x65dcb0 (netapi.cpp)
extern int g_7f2c28;                                         // 0x7f2c28
extern char g_95bb00[];                                      // 0x95bb00
extern char g_95d3f8[];                                      // 0x95d3f8
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_SessionLost;                                    // 0x9f369c
extern int g_Abort;                                          // 0x9f36a0
extern int g_9f3710;                                         // 0x9f3710
extern int g_LoadProgress;                                   // 0x9fb424
extern int g_7c7230;                                         // 0x7c7230
extern int g_OptionNoFlags;                                  // 0x9f2154
extern int g_OptionNoRecoil;                                 // 0x9f2158
extern int g_OptionNoXhair;                                  // 0x9f215c
extern int g_OptionNoScope;                                  // 0x9f2160

extern DOOR g_Doors[];                                       // 0x87a7d8 (itemdefs.cpp)

JOININFO g_Join;                                             // 0x71f418

// The index of the next link (control.cpp); VC6 reads it as a dword.
union NEXTLINK {
    unsigned short i;
    int align;
};

// The globals 0x7c7200..0x7c721c: clientmsg.cpp and hudmisc.cpp use
// them; they are after the .bss of clientovr.cpp and before that of this
// file, thus they are put here.
int g_7c7200;                                                // 0x7c7200
OBJECT *g_CounterObj;                                        // 0x7c7204: what the player takes over
int g_CounterKind;                                           // 0x7c7208
int g_CounterState;                                          // 0x7c720c
int g_CounterTime;                                           // 0x7c7210
int g_CounterTime2;                                          // 0x7c7214
int g_CounterTime3;                                          // 0x7c7218
OBJECT *g_7c721c;                                            // 0x7c721c
unsigned long g_ClientTime0;                                 // 0x7c7220
unsigned long g_ClientTime1;                                 // 0x7c7224
unsigned long g_ClientTime2;                                 // 0x7c7228
int g_7c7230;                                                // 0x7c7230
unsigned char g_7c7234;                                      // 0x7c7234, the slot of the player
char g_7c7235;                                               // 0x7c7235
char g_7c7236;                                               // 0x7c7236
NEXTLINK g_NextLink;                                         // 0x7c7238
int g_MsCount;                                               // 0x7c723c, the ping time
int g_7c7240;                                                // 0x7c7240
unsigned short g_7c7244;                                     // 0x7c7244
unsigned short g_7c7246;                                     // 0x7c7246
unsigned short g_7c7248;                                     // 0x7c7248
int g_Poof;                                                  // 0x7c724c
int g_7c7250;                                                // 0x7c7250
int g_7c7254;                                                // 0x7c7254
int g_ClientPolls;                                           // 0x7c7258
int g_7c725c;                                                // 0x7c725c
unsigned long g_7c7264;                                      // 0x7c7264
unsigned long g_7c7268;                                      // 0x7c7268
int g_7c726c;                                                // 0x7c726c
int g_7c7270;                                                // 0x7c7270
int g_7c7274;                                                // 0x7c7274
void *g_ClientStats1;                                        // 0x7c7278, STATENTRY (clientmsg.cpp)
int g_ClientStats1Count;                                     // 0x7c727c
void *g_ClientStats2;                                        // 0x7c7280, PLAYERREF (clientmsg.cpp)
int g_ClientStats2Count;                                     // 0x7c7284
int g_ClientLossIn;                                          // 0x7c7288
int g_ClientLossOut;                                         // 0x7c728c
void *g_ClientStats3;                                        // 0x7c7294, GAMEINFO (clientmsg.cpp)
int g_7c7298;                                                // 0x7c7298
int g_7c729c;                                                // 0x7c729c
struct SORTLIST *g_NearList;                                 // 0x7c72a0
int g_7c72a4;                                                // 0x7c72a4
int g_7c72a8;                                                // 0x7c72a8
int g_7c72ac;                                                // 0x7c72ac (clientmsg.cpp)

// 0x4258d0
void InitClient(void)
{
    unsigned long t = GetTickCount();
    int i;

    g_ClientFiles.Reset();
    BuildIndex(&g_7c72a4, &g_7c72a8, g_ClientTable);
#ifdef DFSRC_MODERN
    DfsrcClearBlock(0x71f4b8);  /* a block in retail (dfsrc_blocks.h) */
#else
    memset(g_ClientBlock, 0, CLIENTBLOCK_SIZE);
#endif
    g_ClientTime0 = t;
    g_ClientTime1 = t;
    g_ClientTime2 = t;
    g_LoopQueue.Reset();
    if (g_Replay)
        g_NetSession.Open(6);
    else
        g_NetSession.Open(2);
    g_NetPlayerId = 0;
    for (i = 0; i < 16; i++)
        g_Notes[i].used = 0;
    memset(g_ClientMarks, 0, sizeof(g_ClientMarks));
    g_ClientLock1.Init(0x400, "ClientGameOverStats");
}

// 0x425980
void ClientReplayLevel(void)
{
    int n;

    if (g_Replay && g_9f2194) {
        n = g_MaxPlayers;
        if (n > 0x33)
            n = 0x33;
        g_7c7235 = n;
        g_7c7234 = 0;
        InitPlayerList(g_7c7235);
    }
}

// 0x4259c0
void FreeClientStats(void)
{
    if (g_ClientStats1) {
        free(g_ClientStats1);
        g_ClientStats1 = 0;
    }
    g_ClientStats1Count = 0;
    if (g_ClientStats2) {
        free(g_ClientStats2);
        g_ClientStats2 = 0;
    }
    g_ClientStats2Count = 0;
    if (g_ClientStats3) {
        free(g_ClientStats3);
        g_ClientStats3 = 0;
    }
    g_ClientLock1.Free();
}

// 0x425a30
void CloseClient(void)
{
    BuildIndex(&g_7c72a4, &g_7c72a8, 0);
    FreePlayerList();
    FreeClientStats();
    g_ClientFiles.Free();
}

// 0x425ac0
void ResetClientOverlay(void)
{
    g_7c6570 = 0;
    g_7c71f0 = 0;
    g_7c7236 = (char)0xff;
    g_7c721c = 0;
}

// 0x425ae0: opens the sockets of the client. Kind 1: through the master
// server of the settings (its address, port and key; and the local
// address and port), kind 2: directly to the game port (0x4447 when the
// options give none). The other kinds open nothing. 1 if it opened.
int ClientOpenDriver(int kind, char **phone, int *serial, NETOPEN *tcp, int port)
{
    int local = g_Options.mp_ClientGamePort;
    int server;

    g_NetAPI.Disconnect();
    switch (kind) {
    case 1:
        g_NetAPI.Open(2);
        if (g_MasterAddr[0] && g_MasterPort[0] && g_MasterKey[0]) {
            g_NetAPI.master.key = atol(g_MasterKey);
            g_NetAPI.master.addr = inet_addr(g_MasterAddr);
            g_NetAPI.master.port = atol(g_MasterPort);
            g_NetAPI.master.localaddr = inet_addr(g_LocalAddr);
            g_NetAPI.master.localport = atol(g_LocalPort);
            g_NetAPI.master.on = 1;
        } else
            g_NetAPI.master.on = 0;
        g_NetAPI.SetPorts(port, local);
        g_NetAPI.SetPortMode(0);
        if (g_NetAPI.OpenTcp(tcp))
            return 0;
        break;
    case 2:
        server = g_Options.mp_gameport;
        if (!server)
            server = 0x4447;
        g_NetAPI.Open(2);
        g_NetAPI.master.on = 0;
        g_NetAPI.SetPorts(server, local);
        g_NetAPI.SetPortMode(0);
        if (g_NetAPI.OpenTcp(tcp))
            return 0;
        break;
    default:
        return 0;
    }
    g_NetAPI.u28 = ReportNoStrikes;
    g_NetAPI.onsys52 = NetSessionLost;
    g_SessionLost = 0;
    g_Abort = 0;
    return 1;
}

// 0x425c50: sends the join request.
void ClientJoin(int unknown)
{
    memset(&g_Join, 0, sizeof(g_Join));
    g_Join.unknown00 = 0;
    g_Join.unknown04 = 1;
    g_Join.unknown08 = 1;
    g_Join.unknown0c = 0;
    g_Join.unknown10 = 0x3b;
    g_Join.version = g_Version;
    g_Join.unknown18 = unknown;
    g_Join.unknown1c = Unknown44dbe0();
    g_Join.unknown20 = Unknown44dbe0();
    g_Join.unknown24 = Unknown44dbe0();
    StrCopy(g_Join.name, g_95bb00, 8);
    StrCopy(g_Join.player, g_95d3f8, 0x20);
    g_ClientJoined = 0;
    sys_Pump();
    g_ClientTime1 = GetTickCount();
    g_ClientTime2 = GetTickCount();
    g_7f2c28 = 0;
    g_Msg.len = BuildJoin(g_Msg.data, 0x400, &g_Join);
    g_Net.Send(6, 1, -1, g_Msg.data, g_Msg.len);
    ClientNetFrame();
    sys_Pump();
}

// 0x425d50
void NextOverlayMode(void)
{
    if (++g_OverlayMode > 2)
        g_OverlayMode = 0;
    else if (g_OverlayMode == 1)
        g_7c656c = 0;
}

// 0x425d80: leaves the server and waits for its answer. 0: done, 1, 4:
// the game ends, 3: aborted.
int ClientLeave(void)
{
    unsigned long t;
    int key;

    sys_Pump();
    SendEmptyMsg(7);
    ClientNetFrame();
    sys_Pump();
    g_ClientDone = 0;
    t = GetTickCount();
    while (!g_ClientDone) {
        LoadProgressNow();
        sys_Pump();
        key = key_Any();
        if (key && (char)key == 0x1b)
            return 3;
        Unknown423f90();
        if ((int)(GetTickCount() - t) > 100) {
            t = GetTickCount();
            ClientNetFrame();
        }
        if (g_9f3710)
            return 1;
        if (g_SessionLost)
            return 4;
        if (g_Abort)
            return 3;
    }
    return 0;
}

// 0x425e40: connects to the server and waits for its answer.
int ClientConnect(void)
{
    int base;
    unsigned long t;
    int key;

    g_Ping = 0;
    g_ClientUnknown6239e0 = 1;
    g_7c729c = 0;
    sys_Pump();
    SendEmptyMsg(8);
    ClientNetFrame();
    sys_Pump();
    g_ClientConnected = 0;
    g_ClientLevel = 0;
    base = g_LoadProgress;
    t = GetTickCount();
    while (!g_ClientConnected) {
        LoadProgress(g_ClientLevel + base);
        sys_Pump();
        key = key_Any();
        if (key && (char)key == 0x1b)
            return 3;
        if ((int)(GetTickCount() - t) >= 0x32) {
            t = GetTickCount();
            Unknown423f90();
            ClientNetFrame();
            if (g_9f3710)
                return 1;
            if (g_SessionLost)
                return 4;
            if (g_Abort)
                return 3;
        }
    }
    return 0;
}

// 0x425f40: a text that starts with a key word of the server (its
// letters are stored xor 0xfe) goes to the server as that command.
int SendKeyCommand(char *text)
{
    int i;
    int j;
    int ok;

    while (*text == ' ')
        text++;
    for (i = 0; i < 16; i++) {
        if (g_Notes[i].used) {
            ok = 1;
            for (j = 0; j < g_Notes[i].used; j++)
                if (toupper(text[j]) != (g_Notes[i].unknown02[j] ^ 0xfe))
                    ok = 0;
            if (ok) {
                text += j;
                while (*text == ' ')
                    text++;
                g_Msg.len = BuildKeyMsg(g_Msg.data, 0x400, g_Notes[i].id, text);
                g_Net.Send(4, 1, 0x50, g_Msg.data, g_Msg.len);
                return 1;
            }
        }
    }
    return 0;
}

// Moves the text s (with its end) to d.
inline void MoveText(char *d, char *s)
{
    int n = strlen(s) + 1;
    int i;

    for (i = 0; i < n; i++)
        d[i] = s[i];
}

// 0x426020: removes the bell codes (7 and two hexadecimal digits) from
// the text and plays their sounds. 1: a code was found. The search goes
// on after the removed code, thus it skips the next three letters.
// near: registers of the copy loops: retail keeps the destination pointer in edx
// and s - d in eax (ours: the reverse). Tried: a pointer loop (*d++ =
// *s++, worse), *(d + i), a copy of d in a local, the loop in place of the
// inline function, the parameters of MoveText in the other order.
int PlayBells(char *text)
{
    int found = 0;
    char *s;
    int code;

    if (!text)
        return 0;
    s = text;
    while (*s) {
        if (*s == 7) {
            text = s;
            s++;
            if (!*s) {
                MoveText(text, s);
                return found;
            }
            if (isdigit(*s))
                code = *s - '0';
            else if (isupper(*s))
                code = *s - 'A' + 10;
            else
                code = *s - 'a' + 10;
            s++;
            if (!*s) {
                MoveText(text, s);
                return found;
            }
            if (isdigit(*s))
                code = code * 16 + *s - '0';
            else if (isupper(*s))
                code = code * 16 + *s - 'A' + 10;
            else
                code = code * 16 + *s - 'a' + 10;
            s++;
            MoveText(text, s);
            if (code == 0)
                PlayMenuSound(g_Bell0);
            else if (code == 1)
                PlayMenuSound(g_Bell1);
            else if (code == 2)
                PlayMenuSound(g_Bell1);
            found = 1;
        } else {
            s++;
        }
    }
    return found;
}

// 0x4261c0
void ClientPoll(void)
{
    if (!g_Multiplayer || g_Replay)
        return;
    sys_Pump();
    ClientNetFrame();
    sys_Pump();
}

// 0x4261f0
int ClientWaitJoin(void)
{
    if (!g_ClientJoined) {
        sys_Pump();
        Unknown423f90();
        ClientNetFrame();
        g_ClientPolls++;
    }
    return g_ClientJoined;
}

// 0x426220
void ClientSendDone(void)
{
    int *p = (int *)g_Msg.data;

    *p++ = 0;
    SendMsgEnd(0x16, p);
}

// 0x426250
#pragma auto_inline(off)
void ClientSendKeys(char a, char b, char c, char d, char e, char f, char g, char h, char i, char j)
{
    char *p = g_Msg.data;

    *p++ = a;
    *p++ = c;
    *p++ = b;
    *p++ = d;
    *p++ = e;
    *p++ = f;
    *p++ = g;
    *p++ = h;
    *p++ = i;
    *p++ = j;
    SendMsgEnd(0x2f, p);
}

// 0x4262d0: sends the weapons of the player id that the list (names, each
// ended by a 0, the list by an empty name) gives: the first weapon of each
// of the slots 1, 2 and 0, and the first three of slot 3 (the items).
// In multiplayer only the weapons of the game type (a bit of +0x2c).
void SendLoadout(char id, char *list)
{
    int mask;
    int first0;
    int first1;
    int n;
    int first2;
    int pos;
    int items[10];
    char name[128];
    WEAPONDEF *w;
    int i;

    first1 = 0;
    first2 = 0;
    first0 = 0;
    n = 0;
    items[0] = 0;
    items[1] = 0;
    items[2] = 0;
    mask = -1;
    if (!list)
        return;
    if (g_Multiplayer) {
        switch (*(int *)&g_9f2150) {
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
        default:
            mask = 0;
            break;
        }
    }
    pos = 0;
    while (list[pos]) {
        strcpy(name, list + pos);
        pos += strlen(name) + 1;
        w = FindWeaponByName(name);
        if (w && WDEF(w, 0x28c) && (mask & w->unknown2c)) {
            i = FindWeaponIndex(name);
            switch (WDEF(w, 0x288)) {
            case 1:
                if (!first1)
                    first1 = i;
                break;
            case 2:
                if (!first2)
                    first2 = i;
                break;
            case 0:
                if (!first0)
                    first0 = i;
                break;
            case 3:
                if (n < 3) {
                    items[n] = i;
                    n++;
                }
                break;
            }
        }
    }
    ClientSendKeys(id, first2, first1, first0, items[0], items[1], items[2], 5, 5, 5);
}

// 0x426490
// near: retail loads the mark byte with xor %ecx,%ecx; mov ...,%cl; mov
// %ecx,%eax (8 forms of the bit read give mov ...,%al). Also tried: a MARK
// pointer, an int or unsigned local, an inline helper, ?:, a volatile
// read, a positive if. Only a signed % 2 gives the xor form. Wave 5 (no
// change): a MARK copy as a local, a MARK argument by value of an inline
// function, an inline function that returns the byte as an unsigned int,
// two unsigned locals, an unsigned % 2. Wave 6 (all give `mov ...,%al`):
// an unsigned char array with `(b >> 1) & 1`, `(b & 2) >> 1`, `(b & 2) !=
// 0`, `(b / 2) & 1`; an int or unsigned local of the byte; bit fields of
// unsigned int and unsigned short at the byte; a volatile byte and a
// volatile MARK. VC6 narrows each load that only a shift and a mask read.
// SendUseDoor 0x426510 has the same cause (a load that is not narrowed).
int IsMarked2(OBJECT *obj)
{
    if (!obj)
        return 0;
    if (!(obj->flags & 1))
        return 0;
    return g_ClientMarks[OBJF(obj, char, 0x124)].marked2;
}

// 0x4264c0
// near: as IsMarked2 0x426490 (the load of the mark byte).
int IsMarked1(OBJECT *obj)
{
    if (!obj)
        return 0;
    if (!(obj->flags & 1))
        return 0;
    return g_ClientMarks[OBJF(obj, char, 0x124)].marked;
}

// 0x4264f0
void ClearMark(OBJECT *obj)
{
    if (obj && (obj->flags & 1))
        *(unsigned char *)&g_ClientMarks[OBJF(obj, char, 0x124)] = 0;
}

// 0x426510: asks the server to use the door door (1..) of obj.
// near: retail loads the state of the door as a dword and stores it before
// the index of the object. Tried (no change): int locals for the state and
// the index, the state written first, a DOOR pointer, a short pointer,
// MSGTRACE after the state. Wave 6: retail has `mov g_Doors(,%ecx,8),%ecx`
// after the division, then the stores `%cx` to +2, `%dx` to +0. Tried (all
// load a word, `mov ...,%dx`): an inline writer with an int parameter (in
// the two orders), an inline reader of the state, one inline function for
// the two words, a volatile read of the state, a cast to unsigned short.
void SendUseDoor(OBJECT *obj, int door)
{
    int i;

    if (obj) {
        i = obj->firstdoor + door - 1;
        if (i > -1 && door && door <= obj->def->numdoors) {
            char *p = g_Msg.data;

            *(short *)p = obj - g_Objects;
            p += 2;
            *(short *)p = g_Doors[i].state;
            p += 2;
            *p++ = door;
            SendMsgEnd(0x1a, p);
        }
    }
}

// 0x4265a0
int ClientIdle(void)
{
    return g_7c7230 == 0;
}

// 0x4265b0: the attributes of the classes that the options of the server
// turn off.
void ApplyServerOptions(void)
{
    if (g_OptionNoFlags)
        ClearCharValue(0);
    if (g_OptionNoRecoil)
        ClearCharValue(5);
    if (g_OptionNoXhair)
        ClearCharValue(6);
    if (g_OptionNoScope)
        ClearCharValue(7);
}

// 0x426670: draws the statistics of the player and of his team at the end
// of the game, then the list of the players (a debug view).
// RETAIL BUG: the line "flags saved" is drawn twice, and the values +0x58,
// +0x68, +0x9c and +0xac are not drawn.
void DrawGameOverStats(void *stats)
{
    PLAYER *pl;
    int y;
    char name[0x200];
    char text[0x200];

    sprintf(text, "player #: %ld", ((int *)stats)[0]);
    DrawViewText(&g_Viewport, 0x20, 0x64, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "name: \"%s\"", (char *)((int *)stats + 1));
    DrawViewText(&g_Viewport, 0x20, 0x74, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "rank: \"%s\"", (char *)((int *)stats + 9));
    DrawViewText(&g_Viewport, 0x20, 0x84, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "experience points: #%ld", ((int *)stats)[0x11]);
    DrawViewText(&g_Viewport, 0x20, 0x94, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "item points: #%ld", ((int *)stats)[0x12]);
    DrawViewText(&g_Viewport, 0x20, 0xa4, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# suicides: #%ld", ((int *)stats)[0x13]);
    DrawViewText(&g_Viewport, 0x20, 0xb4, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# friendly kills: #%ld", ((int *)stats)[0x14]);
    DrawViewText(&g_Viewport, 0x20, 0xc4, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# enemy kills: #%ld", ((int *)stats)[0x15]);
    DrawViewText(&g_Viewport, 0x20, 0xd4, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# secs in zone: #%ld", ((int *)stats)[0x17]);
    DrawViewText(&g_Viewport, 0x20, 0xe4, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# flags captured: #%ld", ((int *)stats)[0x18]);
    DrawViewText(&g_Viewport, 0x20, 0xf4, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# flags saved: #%ld", ((int *)stats)[0x19]);
    DrawViewText(&g_Viewport, 0x20, 0x104, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# flags saved: #%ld", ((int *)stats)[0x19]);
    DrawViewText(&g_Viewport, 0x20, 0x114, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# shots fired: #%ld", ((int *)stats)[0x1b]);
    DrawViewText(&g_Viewport, 0x20, 0x124, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# medic saves: #%ld", ((int *)stats)[0x1c]);
    DrawViewText(&g_Viewport, 0x20, 0x134, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# revives: #%ld", ((int *)stats)[0x1d]);
    DrawViewText(&g_Viewport, 0x20, 0x144, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# psp attempts: #%ld", ((int *)stats)[0x1e]);
    DrawViewText(&g_Viewport, 0x20, 0x154, 0, text, &g_GameFonts[1], -1, 0);
    sprintf(text, "# psp takeovers: #%ld", ((int *)stats)[0x1f]);
    DrawViewText(&g_Viewport, 0x20, 0x164, 0, text, &g_GameFonts[1], -1, 0);
    if (((int *)stats)[0x20]) {
        if (((int *)stats)[0x21] == 0)
            strcpy(name, "Neutral/Green");
        else if (((int *)stats)[0x21] == 1)
            strcpy(name, "Blue");
        else if (((int *)stats)[0x21] == 2)
            strcpy(name, "Red");
        else if (((int *)stats)[0x21] == 3)
            strcpy(name, "Yellow");
        else if (((int *)stats)[0x21] == 4)
            strcpy(name, "Violet");
        else
            sprintf(name, "<%ld>", ((int *)stats)[0x21]);
        sprintf(text, "Team: %s", name);
        DrawViewText(&g_Viewport, 0x20, 0x17c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "experience points: #%ld", ((int *)stats)[0x22]);
        DrawViewText(&g_Viewport, 0x20, 0x18c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "item points: #%ld", ((int *)stats)[0x23]);
        DrawViewText(&g_Viewport, 0x20, 0x19c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# suicides: #%ld", ((int *)stats)[0x24]);
        DrawViewText(&g_Viewport, 0x20, 0x1ac, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# friendly kills: #%ld", ((int *)stats)[0x25]);
        DrawViewText(&g_Viewport, 0x20, 0x1bc, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# enemy kills: #%ld", ((int *)stats)[0x26]);
        DrawViewText(&g_Viewport, 0x20, 0x1cc, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# secs in zone: #%ld", ((int *)stats)[0x28]);
        DrawViewText(&g_Viewport, 0x20, 0x1dc, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# flags captured: #%ld", ((int *)stats)[0x29]);
        DrawViewText(&g_Viewport, 0x20, 0x1ec, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# flags saved: #%ld", ((int *)stats)[0x2a]);
        DrawViewText(&g_Viewport, 0x20, 0x1fc, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# flags saved: #%ld", ((int *)stats)[0x2a]);
        DrawViewText(&g_Viewport, 0x20, 0x20c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# shots fired: #%ld", ((int *)stats)[0x2c]);
        DrawViewText(&g_Viewport, 0x20, 0x21c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# medic saves: #%ld", ((int *)stats)[0x2d]);
        DrawViewText(&g_Viewport, 0x20, 0x22c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# revives: #%ld", ((int *)stats)[0x2e]);
        DrawViewText(&g_Viewport, 0x20, 0x23c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# psp attempts: #%ld", ((int *)stats)[0x2f]);
        DrawViewText(&g_Viewport, 0x20, 0x24c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# psp takeovers: #%ld", ((int *)stats)[0x30]);
        DrawViewText(&g_Viewport, 0x20, 0x25c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# players in zone: #%ld", ((int *)stats)[0x31]);
        DrawViewText(&g_Viewport, 0x20, 0x26c, 0, text, &g_GameFonts[1], -1, 0);
        sprintf(text, "# secs zone is occupied: #%ld", ((int *)stats)[0x32]);
        DrawViewText(&g_Viewport, 0x20, 0x27c, 0, text, &g_GameFonts[1], -1, 0);
    }
    if (g_PlayerList) {
        y = 100;
        for (pl = g_PlayerList->used.head; pl; pl = pl->next) {
            sprintf(text, "#%ld : %s %s (%ld)", pl->index, pl->name, pl->text18, (unsigned char)pl->unknown11);
            DrawViewText(&g_Viewport, 0x200, y, 0, text, &g_GameFonts[1], -1, 0);
            y += 0x10;
        }
    }
}

// 0x427010: draws the end of the game statistics, then the text messages
// of the server (a line goes after 8 seconds).
void DrawClientText(void)
{
    int y;
    int i;
    int n;
    TEXTLINE *l;
    char text[0x200];

    if (g_ClientStats3)
        DrawGameOverStats(g_ClientStats3);
    if (g_ClientState.count > 0 && g_ClientState.show) {
        if (GetTickCount() - g_ClientState.lines[0].time > 8000)
            g_ClientState.RemoveFirst();
        y = 100;
        n = g_ClientState.count;
        for (i = 0, l = g_ClientState.lines; i < n; i++, l++) {
            sprintf(text, "%5.5ld : %s", l->seq, l->text);
            DrawViewText(&g_Viewport, 0x20, y, 0, text, &g_GameFonts[1], -1, 0);
            y += 16;
        }
    }
}
