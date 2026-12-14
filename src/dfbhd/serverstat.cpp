// serverstat.cpp -- the state of the server for the browser and the
// reports: the game server key ("GameServerBaffleKey"), the players in
// each team, the punt log (punt.log), the cheats that the server finds.
// Reconstructed for dfsrc from dfbhd.exe (0x4ad230..0x4afa70). The name
// of the file is ours.

#include "dfint.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "game.h"
#include "server.h"
#include "objtype.h"

extern int g_GameType;                                       // 0x9f21a4, the kind of the game
extern int g_NumObjects;                                     // 0x683f10
extern SVRTEAM g_Teams[70];                                  // 0x9e06b8
extern char *g_PuntReasons[];                                // 0x63df3c

PUNT g_Punts[256];                                           // 0x9e4bb8


extern EVENTREC g_EventRecs[256];                            // 0x9dae20
extern int g_NumEventRecs;                                   // 0x9dda20
char g_LogText[0x204];                                       // 0x9ea80c (the size: up to 0x9eaa10)
char g_9ed318[0x20];                                         // 0x9ed318, the tag of the game (snapshot.cpp)
struct BANLIST *g_BanList;                                   // 0x9ed5d4 (srvgame.cpp)
int g_9ed5d8;                                                // 0x9ed5d8
int g_9ed5dc;                                                // 0x9ed5dc
int g_9ed5e8;                                                // 0x9ed5e8
int g_PuntLog;                                               // 0x9ed5f4
void *g_9ed5fc;                                              // 0x9ed5fc, a SORTLIST (srvgame.cpp)
SERVER *g_Server;                                            // 0x9ed600

extern "C" {
SORTLIST *NewSortList(int max);                              // 0x4bd200 (sortlist.cpp)
void FreeSortList(void **list);                              // 0x4bd260 (sortlist.cpp)
int EventPriority(EVENTREC *r, SVRPLAYER *pl);               // 0x4a33d0 (srvgame.cpp)
void ServerSendEvents(SVRPLAYER *pl);
int MaxHealth(OBJECT *obj);                                  // 0x441b90 (dlgitems.cpp)
void ServerSendObjects(SVRPLAYER *pl);
void SetPriorities(SVRPLAYER *pl);                           // 0x4ae850
int Distance(int dx, int dy, int dz);                        // 0x55e6a0
int VisibleParts(OBJECT *a, OBJECT *b, VECTOR *from, VECTOR *to, int dz, int c, int d); // 0x4c3fa0 (scan.cpp)
int BuildRoundData(OBJECT *o, char *msg, int size, int n, int *len); // 0x485a40 (novaworld.cpp)
void ServerTeamHurt(OBJECT *obj, OBJECT *src);
void ServerTeamKill(OBJECT *obj, OBJECT *src);
void ScoreEvent(int a, OBJECT *obj, int kind, OBJECT *other, int b); // 0x4c14a0
}

// The player of the object obj, or 0 (a count down).
static inline SVRPLAYER *PlayerOf(OBJECT *obj)
{
    SVRPLAYER *pl;
    int n;

    if (obj && g_Server)
        for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
            if (pl->used && pl->obj == obj)
                return pl;
    return 0;
}

// The object i of the list of the player pl, or -1.
static inline int ListObject(SVRPLAYER *pl, int i)
{
    if (i >= 0 && i < pl->textlen)
        return (unsigned char)pl->text[i];
    return -1;
}

#include "session.h"

// The application side of the network library (netlib.h; its NETSTATS
// is another type than server.h's).
class NetAPI {
public:
    int GetPlayerAddrPort(int id, int *addr, unsigned short *port); // 0x5bb220
    int SendRaw(void *data, int size, int to, short port); // 0x5bb260
};

extern "C" NetAPI g_NetAPI;                                      // 0xecdb98
extern char g_SessionName[];                                 // 0x9f2008 (links.cpp)
extern char g_Unknown9f1fe8[];                               // 0x9f1fe8 (links.cpp)
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698 (items.cpp, 0x268 bytes)
extern "C" char g_NoText[];                                  // 0x71e014, an empty text

extern "C" {
void WebText(char *dst, char *src);                          // 0x4ac880 (psp.cpp)
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
char *MenuTextDefault(char *section, char *key, char *def);  // 0x4b4e10 (gameloop.cpp)
int SameWord(char *a, char *b);                              // 0x431c10
}
#include "nwgate.h"                                     // g_StatusLobby: +0x20 the address, +0x24 the port
#include "dfsrc_net.h"                                  // the master server (modern build only)
extern SVRSTATUS g_ServerStatus;                             // 0x9e4748 (serverlog.cpp)
extern SVRKEYS g_ServerKeys;                                 // 0x9eaa10 (server.cpp)
extern int g_9f2194;                                         // 0x9f2194
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_ReportOn;                                       // 0x9e064c (psp.cpp)
extern int g_ReplayTime;                                     // 0x9f3740
extern char g_9f2028[];                                      // 0x9f2028, the password of the game
extern char g_95d484[];                                      // 0x95d484 (main.cpp), the mod
#define g_9f207d ((char *)((char *)&g_9f2028 + 0x55))        // 0x9f207d
extern char g_CustomText[];                                  // 0x9f2224 (gameloop.cpp)
extern int g_9f21ec;                                         // 0x9f21ec
extern int g_9f22cc;                                         // 0x9f22cc, the time of the day (1..4)
extern unsigned int g_9dda44;                                // 0x9dda44, a random key (srvgame.cpp)
extern unsigned int g_9dda48;                                // 0x9dda48, the echo key (srvgame.cpp)
extern unsigned long g_9dda4c;                               // 0x9dda4c, the start of the game (GetTickCount)
extern int g_9f2204;                                         // 0x9f2204
extern int g_9f21f0;                                         // 0x9f21f0
extern char g_95d3f8[];                                      // 0x95d3f8, the version of the game (main.cpp)
extern int g_9fb3d8;                                         // 0x9fb3d8
struct OPTIONS;
extern "C++" OPTIONS g_Options;
#define g_a34548 (*(int *)((char *)&g_Options + 0x390)) // g_Options+0x390; 0xa34548
// The MI values of the server (cheats.cpp's g_MI 0x9e0664: three arrays of
// five and their index, one structure).
struct MIVALUES {
    unsigned int mi1[5];                        // 0x9e0664
    unsigned int mi2[5];                        // 0x9e0678
    unsigned int mi3[5];                        // 0x9e068c
    int index;                                  // 0x9e06a0
};
extern MIVALUES g_MI;                                        // 0x9e0664 (cheats.cpp)
#define g_9e0664 (g_MI.mi1)
#define g_9e0678 (g_MI.mi2)
#define g_9e068c (g_MI.mi3)
#define g_Unknown71571c (*(int *)((char *)&g_MapHeader + 0x84)) // 0x71571c, the region of the mission
#define g_MissionFile ((char *)&g_MapHeader + 0x4)           // 0x71569c

// Adds a line of the report to buf.
#define REPORT sprintf(buf + strlen(buf),

// 0x4ad230: the report of the server to the lobby (NovaWorld): its name,
// the game, the players and the options as "key = value" pairs; with a
// set (the server closes), only " Port = -1 DELETE" (sent four times).
// near: the tails of " Port = -1 DELETE" and " p=" are not shared, the
// loop of the MI sums has another induction (registers).
void ServerReport(int a)
{
    unsigned int s1 = 0;
    unsigned int s3 = 0;
    unsigned int s2;
    int addr;
    int port;
    int m1, m2, m3;
    int n;
    int found;
    int i;
    unsigned int t;
    unsigned int sec, min, hour;
    char *s;
    SVRPLAYER *pl;
    char buf[0x2000];
    char tmp[0x200];
    char stat[0x20];
    char range[0x20];
    char val[0x200];

    s2 = 0;
#ifdef DFSRC_MODERN
    // A server of another session type than NovaWorld reports to the
    // master server of network.cfg (docs/MULTIPLAYER.md).
    if (!g_Multiplayer)
        return;
    if (g_9f218c == 1) {
        addr = *(int *)(g_StatusLobby + 0x20);
        port = *(int *)(g_StatusLobby + 0x24);
        strcpy(val, g_StatusLobby);
    } else {
        unsigned long ma;
        unsigned short mp;

        if (!DfsrcNetMaster(&ma, &mp))
            return;
        addr = (int)ma;
        port = mp;
        strcpy(val, DfsrcNetLobby());
    }
#else
    if (!g_Multiplayer || g_9f218c != 1)
        return;
    addr = *(int *)(g_StatusLobby + 0x20);
    port = *(int *)(g_StatusLobby + 0x24);
    strcpy(val, g_StatusLobby);
#endif
    buf[0] = 0;
    sprintf(buf, "%s", val);
    if (a)
        REPORT " Port = -1 DELETE");
    else {
        WebText(val, g_SessionName);
        REPORT " ServerName = %s", val);
        switch (g_GameType) {
        case 2:
            strcpy(val, MenuText("GateTypeAbbrev", "COOP"));
            break;
        case 0:
            strcpy(val, MenuText("GateTypeAbbrev", "DM"));
            break;
        case 1:
            strcpy(val, MenuText("GateTypeAbbrev", "TDM"));
            break;
        case 4:
            strcpy(val, MenuText("GateTypeAbbrev", "KOTH"));
            break;
        case 3:
            strcpy(val, MenuText("GateTypeAbbrev", "TKOTH"));
            break;
        case 7:
            strcpy(val, MenuText("GateTypeAbbrev", "CTF"));
            break;
        case 5:
            strcpy(val, MenuText("GateTypeAbbrev", "SD"));
            break;
        case 6:
            strcpy(val, MenuText("GateTypeAbbrev", "AD"));
            break;
        case 8:
            strcpy(val, MenuText("GateTypeAbbrev", "FB"));
            break;
        case 9:
            strcpy(val, MenuText("GateTypeAbbrev", "FM"));
            break;
        default:
            strcpy(val, "?");
            break;
        }
        WebText(tmp, val);
        REPORT " GameType = %s", tmp);
        if (g_GameType == 2)
            WebText(val, g_Unknown9f1fe8);
        else
            WebText(val, g_MissionFile);
        REPORT " MissionName = %s", val);
        switch (g_Unknown71571c) {
        case 0:
            strcpy(val, MenuText("NovaWorld", "STRNOVA07"));
            break;
        case 1:
            strcpy(val, MenuText("NovaWorld", "STRNOVA08"));
            break;
        case 2:
            strcpy(val, MenuText("NovaWorld", "STRNOVA09"));
            break;
        default:
            strcpy(val, "?");
            break;
        }
        REPORT " Region = %s", val);
        n = 0;
        for (i = g_Server->count, pl = g_Server->players; i > 0; i--, pl++)
            if (pl->used && (g_9f2194 || !pl->bot))
                n++;
        REPORT " Players = %ld", n);
        n = g_MaxPlayers;
        if (!g_9f2194)
            n--;
        REPORT " MaxPlayers = %ld", n);
        for (i = 0; i < 5; i++) {
            s1 += g_9e0664[i];
            s2 += g_9e0678[i];
            s3 += g_9e068c[i];
        }
        m2 = s2 / 5;
        m3 = s3 / 5;
        if (g_9fb3d8)
            m1 = 0;
        else {
            m1 = s1 / 5;
            if (m1 < 0)
                m1 = 0;
            else if (m1 > 0xff)
                m1 = 0xff;
        }
        REPORT " MI1 = %ld", m1);
        if (g_9fb3d8)
            m2 = 0;
        else if (m2 < 0)
            m2 = 0;
        else if (m2 > 0xff)
            m2 = 0xff;
        REPORT " MI2 = %ld", m2);
        if (g_9fb3d8)
            m3 = 0;
        else if (m3 < 0)
            m3 = 0;
        else if (m3 > 0xff)
            m3 = 0xff;
        REPORT " MI3 = %ld", m3);
        if (!g_9f2194)
            s = MenuText("NovaWorld", "STRNOVA11");
        else
            s = MenuText("NovaWorld", "STRNOVA12");
        strcpy(val, s);
        REPORT " Dedicated = %s", val);
        if (g_ReportOn)
            s = MenuText("NovaWorld", "STRNOVA11");
        else
            s = MenuText("NovaWorld", "STRNOVA12");
        strcpy(val, s);
        REPORT " Locked = %s", val);
        if (g_a34548)
            s = MenuText("NovaWorld", "STRNOVA11");
        else
            s = MenuText("NovaWorld", "STRNOVA12");
        strcpy(val, s);
        REPORT " Skins = %s", val);
        if (g_ReplayTime >= 0)
            sprintf(val, "%i", g_ReplayTime / 3720);
        else
            strcpy(val, MenuText("NovaWorld", "STRNOVA10"));
        REPORT " TimeLeft = %s", val);
        if (strlen(g_9f2028))
            s = MenuText("NovaWorld", "STRNOVA11");
        else
            s = MenuText("NovaWorld", "STRNOVA12");
        strcpy(val, s);
        REPORT " Password = %s", val);
        if (g_GameFlags & 1)
            s = MenuText("NovaWorld", "STRNOVA12");
        else
            s = MenuText("NovaWorld", "STRNOVA11");
        strcpy(val, s);
        REPORT " Tracers = %s", val);
        if (!g_95d484[0])
            WebText(val, " ");
        else
            WebText(val, g_95d484);
        REPORT " Mod = %s", val);
        if (g_ReportOn)
            WebText(val, "XX");
        else if (SameWord(g_9f207d, "XX"))
            WebText(val, " ");
        else if (SameWord(g_9f207d, g_NoText))
            WebText(val, " ");
        else
            WebText(val, g_9f207d);
        REPORT " Country = %s", val);
        WebText(val, g_CustomText);
        REPORT " Msg = %s", val);
        REPORT " Port = -1");
        strcpy(val, g_9f21ec ? "y" : "n");
        REPORT " AllowPing = %s", val);
        t = (GetTickCount() - g_9dda4c) / 1000;
        sec = t % 60;
        t /= 60;
        min = t % 60;
        t /= 60;
        hour = t % 24;
        t /= 24;
        sprintf(tmp, "%ld %2.2ld:%2.2ld:%2.2ld", t, hour, min, sec);
        WebText(val, tmp);
        REPORT " Age = %s", val);
        if (g_9f22cc == 1)
            s = MenuTextDefault("TimeOfDay", "DAWN", "Dawn");
        else if (g_9f22cc == 2)
            s = MenuTextDefault("TimeOfDay", "DAY", "Day");
        else if (g_9f22cc == 3)
            s = MenuTextDefault("TimeOfDay", "DUSK", "Dusk");
        else if (g_9f22cc == 4)
            s = MenuTextDefault("TimeOfDay", "NIGHT", "Night");
        else
            s = MenuTextDefault("TimeOfDay", "UNKNOWN", "Unknown");
        strcpy(tmp, s);
        WebText(val, tmp);
        REPORT " TimeOfDay = %s", val);
        sprintf(val, "%i", g_9dda44);
        REPORT " AppID = %s", val);
        sprintf(val, "%ld", g_ServerKeys.keys[g_ServerKeys.index]);
        REPORT " PCIDKey = %s", val);
        sprintf(val, "%ld", g_9dda48);
        REPORT " GameServerBaffleKey = %s", val);
        strcpy(stat, "N");
        strcpy(range, "+");
        REPORT " Stat = %s LevelRange = %s", stat, range);
        sprintf(val, "%ld", g_9f2204);
        REPORT " BBMode = %s", val);
        sprintf(val, "%s", g_ServerStatus.text);
        WebText(tmp, val);
        REPORT " GCC = %s", tmp);
        sprintf(val, "%s", g_95d3f8);
        WebText(tmp, val);
        REPORT " GV = %s", tmp);
        sprintf(val, "%s", g_95d3f8);
        WebText(tmp, val);
        REPORT " Version = %s", tmp);
        if (g_9f21f0) {
            found = a;
            for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
                if (pl->used && (g_9f2194 || !pl->bot)) {
                    WebText(val, pl->name);
                    REPORT " p=%s", val);
                    found = 1;
                }
            if (!found)
                REPORT " p=");
        }
    }
    if (a)
        n = 4;
    else
        n = 1;
    do
        g_NetAPI.SendRaw(buf, strlen(buf), addr, port);
    while (--n);
}

// The objects of the paths that the server sends to a player (message
// 0x1c, 0x11c bytes): the first one and the count, then 5 of 10 places.
#pragma pack(push, 1)
struct PATHOBJMSG {
    short start;                                // +0x00
    short count;                                // +0x02
    struct {
        short kind;                             // +0x00, of the definition (0: none)
        int x, y, z;                            // +0x02
        int yaw;                                // +0x0e, >> 16
        char side;                              // +0x12
        int unknown04;                          // +0x13, +0x04 of the object
        char unknowne6;                         // +0x17, +0xe6 of the object
        int pathid;                             // +0x18
    } items[10];                                // +0x04
};
#pragma pack(pop)

extern "C" {
int Hook468460(short *sector, char *buf, int size, int *len);   // 0x468460 (main.cpp; returns the result of BuildSectorMsg)
void ServerCheckMoves(SVRPLAYER *pl);                        // 0x4a20a0 (server.cpp)
int BuildObjectStates(char *buf, int size, SVRPLAYER *pl);   // 0x49df60 (server.cpp)
int BuildObjectFull(char *buf, int size, short id, OBJECT *obj); // 0x49dbe0 (server.cpp)
int BuildObjectInfo(char *buf, int size, DFINT unused, OBJECT *obj); // 0x49d8c0 (server.cpp)
int BuildSettings(char *buf, int size);                      // 0x49efd0 (server.cpp)
int BuildFreeSides(char *buf, int size);                     // 0x4b2bf0 (units.cpp)
}
void ServerSendNearObjects(SVRPLAYER *pl);
extern OBJECT *g_ObjectsB;                                   // 0x715904, 1200 static things
extern int g_NumObjects2;                                    // 0x683f14
extern int g_9dda30;                                         // 0x9dda30 (srvgame.cpp)
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern OBJECT *g_PathObjects;                                // 0x71590c, 768
extern int g_NumPathObjects;                                 // 0x70ddd8 (items.cpp)

extern char g_9f1f62[];                                      // 0x9f1f62, the name of the mission

// A note that the server starts with (0x10 bytes; serverlog.cpp).
struct SVRNOTE {
    int unknown00;
    char note[0x0c];                            // a NOTE (client.h, 10 bytes)
};
extern SVRNOTE g_ServerNotes[6];                             // 0x63dfd0 (serverlog.cpp)

// A NOTE (client.h) as one block of 10 bytes.
struct NOTEBLOCK {
    char data[10];
};

// Copies the structure v to p if it fits before end; moves p past it.
template <class T> inline void PutStruct(char *&p, char *end, T *v)
{
    if (end - p >= (int)sizeof(T)) {
        *(T *)p = *v;
        p += sizeof(T);
    }
}

// The map header (0x268 bytes) as one block.
struct MAPBLOCK {
    int data[0x268 / 4];
};

// 0x4ae070: each frame of the server, the next step of the player pl: in
// the state 4 the data of the game in turn (the session, the settings,
// the notes, then the map, the free sides and the state 5); in the state 6
// the objects in turn (their states, the static things, the objects, the
// objects of the paths, the sectors, then the time and the state 7); in
// the state 8 the objects, the events and the checks of the moves.
// near: registers (retail keeps 0 in esi and 1 in edi) and a frame of 4
// bytes more.
void ServerPlayerStep(SVRPLAYER *pl)
{
    if (!g_9dda30)
        return;
    switch (pl->state) {
    case 4:
        if (g_9f3710 || pl->net.used.count > 1)
            return;
        if (pl->unknown68ee < 8)
            pl->unknown68ee = 8;
        if (pl->unknown68ee < 9) {
            TEXTBUF b;

            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            b.start = g_ServerMsg.data;
            b.size = sizeof(g_ServerMsg.data);
            b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
            b.cur = g_ServerMsg.data;
            if (g_9f218c == 3 || g_9f218c == 2 || g_9f218c == 5 || g_9f218c == 6) {
                if (g_9f218c == 1)
                    PutText(b.cur, b.end, g_SessionName);
                else
                    PutText(b.cur, b.end, g_Unknown9f1fe8);
            } else
                PutText(b.cur, b.end, g_NoText);
            TextBufAdd(&b, g_9f1f62);
            g_ServerMsg.len = b.cur - b.start;
            ServerSend(0x28, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            pl->unknown68ee++;
            return;
        }
        if (pl->unknown68ee < 10) {
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = BuildSettings(g_ServerMsg.data, sizeof(g_ServerMsg.data));
            ServerSend(2, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            pl->unknown68ee++;
            return;
        }
        if (pl->unknown68ee < 16) {
            SVRNOTE *n = &g_ServerNotes[pl->unknown68ee - 10];

            if (n->unknown00 <= pl->unknown68c8) {
                char *p;
                char *end;

                g_SendFlags = SEND_PLAYER;
                g_SendPlayer = pl;
                p = g_ServerMsg.data;
                end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
                PutStruct(p, end, (NOTEBLOCK *)n->note);
                g_ServerMsg.len = p - g_ServerMsg.data;
                ServerSend(0x26, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            }
            pl->unknown68ee++;
            return;
        }
        {
            char *p;
            char *end;

            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = g_ServerMsg.data;
            g_ServerMsg.len = p - g_ServerMsg.data;
            ServerSend(0x17, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = g_ServerMsg.data;
            end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
            PutStruct(p, end, (MAPBLOCK *)&g_MapHeader);
            g_ServerMsg.len = p - g_ServerMsg.data;
            ServerSend(6, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = BuildFreeSides(g_ServerMsg.data, sizeof(g_ServerMsg.data));
            ServerSend(0x63, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = g_ServerMsg.data;
            g_ServerMsg.len = p - g_ServerMsg.data;
            ServerSend(0xc, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            SetPlayerState(pl, 5);
            pl->unknown68ee = 0;
        }
        return;
    case 6:
        if (g_9f3710 || pl->net.used.count > 1)
            return;
        switch (pl->unknown68f2) {
        case 0:
            pl->unknown68f2 = 1;
            pl->unknown68f4 = 0;
            return;
        case 1:
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = BuildObjectStates(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl);
            ServerSend(0xb, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            if (pl->unknown68f4 >= g_NumObjects2) {
                pl->unknown68f4 = 0;
                pl->unknown68f2 = 2;
            }
            return;
        case 2: {
            int i;
            int n;

            for (i = pl->unknown68f4, n = 0; i < 1200; i++) {
                OBJECT *obj;

                if (n >= 8) {
                    if (i < 1200)
                        return;
                    break;
                }
                obj = &g_ObjectsB[i];
                if (obj->used && obj->def) {
                    pl->unknown68f4 = i;
                    g_SendFlags = SEND_PLAYER;
                    g_SendPlayer = pl;
                    g_ServerMsg.len = BuildObjectFull(g_ServerMsg.data, sizeof(g_ServerMsg.data), i, obj);
                    ServerSend(8, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                    n++;
                }
            }
            pl->unknown68f2 = 3;
            pl->unknown68f4 = 0;
            return;
        }
        case 3: {
            int i;
            int n;

            for (i = pl->unknown68f4, n = 0; i < 256; i++) {
                OBJECT *obj;

                if (n >= 6) {
                    if (i < 256)
                        return;
                    break;
                }
                obj = &g_Objects[i];
                if (obj->used && obj->def && obj->info) {
                    pl->unknown68f4 = i;
                    g_SendFlags = SEND_PLAYER;
                    g_SendPlayer = pl;
                    g_ServerMsg.len = BuildObjectInfo(g_ServerMsg.data, sizeof(g_ServerMsg.data), (DFINT)pl, obj);
                    ServerSend(7, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                    n++;
                }
            }
            pl->unknown68f2 = 4;
            pl->unknown68f4 = 0;
            return;
        }
        case 4: {
            PATHOBJMSG m;
            OBJECT *obj;
            int start;
            int n;
            int i;

            start = pl->unknown68f4;
            n = g_NumPathObjects - start;
            memset(&m, 0, sizeof(m));
            if (n > 5)
                n = 5;
            if (n > 0) {
                i = 0;
                do {
                    obj = &g_PathObjects[start + i];
                    if (obj->used && obj->def) {
                        m.items[i].kind = OBJ_FIELD(obj->def, short, 0x30);
                        m.items[i].x = obj->pos.x;
                        m.items[i].y = obj->pos.y;
                        m.items[i].z = obj->pos.z;
                        m.items[i].yaw = (unsigned int)obj->yaw >> 16;
                        m.items[i].unknown04 = OBJ_FIELD(obj, int, 4);
                        m.items[i].unknowne6 = OBJ_FIELD(obj, char, 0xe6);
                        m.items[i].pathid = obj->pathid;
                        m.items[i].side = obj->side;
                    } else
                        m.items[i].kind = 0;
                } while (++i < n);
            }
            m.start = pl->unknown68f4;
            m.count = n;
            pl->unknown68f4 = m.start + m.count;
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            ServerSend(0x1c, 1, -1, &m, sizeof(m));
            if (g_NumPathObjects <= pl->unknown68f4) {
                pl->unknown68f2 = 5;
                pl->unknown68f4 = 0;
            }
            return;
        }
        case 5: {
            char buf[200];
            int len;
            short *sector;
            char *p;
            int r;

            sector = &pl->unknown68f4;
            if (Hook468460(sector, buf, sizeof(buf), &len))
                r = 0;
            else if (len <= 0)
                r = 0;
            else {
                p = g_ServerMsg.data;
                if (len <= (int)sizeof(g_ServerMsg.data)) {
                    memcpy(p, buf, len);
                    p += len;
                }
                r = p - g_ServerMsg.data;
            }
            g_ServerMsg.len = r;
            if (!r) {
                *sector = 0;
                pl->unknown68f2 = 6;
                return;
            }
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            ServerSend(0x42, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            return;
        }
        case 6: {
            int *p;

            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = (int *)g_ServerMsg.data;
            *p++ = GetTickCount();
            g_ServerMsg.len = (char *)p - g_ServerMsg.data;
            ServerSend(0x15, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            SetPlayerState(pl, 7);
            return;
        }
        }
        return;
    case 8:
        if (!pl->bot && !pl->unknownade0b) {
            ServerSendObjects(pl);
            ServerSendEvents(pl);
            if (g_Multiplayer)
                ServerSendNearObjects(pl);
        }
        ServerCheckMoves(pl);
        return;
    }
}

// 0x4ae850: the priorities of the soldiers of the other players in the
// game to the player pl: the players in turn and the soldiers of pl's
// list (at most 2) get the most; the others get more when they are near,
// in the direction of the view of pl's soldier, visible to it or of
// another side. (Retail does not move to the next player after it marks
// one: the same player is marked again, thus only one player in turn
// gets the priority. See RETAIL_BUGS.md.)
// near: registers (retail keeps pl in edx and the first counter in a
// stack slot).
void SetPriorities(SVRPLAYER *pl)
{
    OBJECT *obj = pl->obj;
    int n;
    int left;
    int i;
    int j;
    int k;
    SVRPLAYER *o;
    OBJECT *oo;
    int dx, dy, dz;
    int d;
    int h;
    int pitch;
    unsigned int dir;
    int other;
    int vis;
    int f;
    int p;

    n = pl->textlen;
    if (n > 2)
        n = 2;
    left = 4 - n;
    for (k = g_Server->count, o = g_Server->players; k > 0; k--, o++)
        o->priority = 0;
    if (++pl->turn >= g_Server->count)
        pl->turn = 0;
    j = 0;
    for (i = 1; i <= g_Server->count; i++) {
        o = &g_Server->players[pl->turn];
        if (o->used && o->state == 8 && !(o->obj->flags & 2) && o != pl) {
            o->priority = 0x7ffffff;
            if (++j > left)
                break;
#ifdef DFSRC_MODERN
            // the next player (RETAIL_BUGS.md)
            if (++pl->turn >= g_Server->count)
                pl->turn = 0;
#endif
        } else if (++pl->turn >= g_Server->count)
            pl->turn = 0;
    }
    if (n > 0) {
        i = 0;
        j = 0;
        do {
            o = PlayerOf(&g_Objects[ListObject(pl, i)]);
            if (o && o->used && o->state == 8 && !(o->obj->flags & 2) && o != pl && !o->priority) {
                o->priority = 0x7ffffff;
                if (++j >= n)
                    break;
            }
        } while (++i < pl->textlen);
        pl->textlen = 0;
    }
    for (i = 0, o = g_Server->players; i < g_Server->count; i++, o++) {
        if (!o->used || o->state != 8 || (o->obj->flags & 2) || o == pl || o->priority)
            continue;
        oo = o->obj;
        dx = oo->pos.x - obj->pos.x;
        dy = oo->pos.y - obj->pos.y;
        dz = oo->pos.z - obj->pos.z;
        d = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
        if (d > 1000)
            continue;
        h = (int)sqrt((double)dx * dx + (double)dy * dy);
        pitch = (int)(atan2((double)dz, (double)h) * RAD2ANGLE);
        dir = abs(pitch - obj->angle.y) >> 25;
        dir += abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->angle.x) >> 24;
        other = oo->side != obj->side;
        vis = VisibleParts(obj, oo, &obj->pos, &oo->pos, 0, 0, 0);
        if (dir < 8)
            f = 8;
        else if (dir < 0x10)
            f = 5;
        else if (dir < 0x20)
            f = 4;
        else
            f = dir < 0x40 ? 3 : 2;
        d /= 10;
        if (d > 100)
            d = 100;
        p = (100 - d) * f;
        if (vis)
            p *= 3;
        if (other)
            p = p * 3 >> 1;
        o->priority = p;
    }
}

// 0x4aec00: the status of the player pl (message 5) and the soldiers of
// the other players in the game, the 10 of the largest keys first
// (message 0x12 for each).
// near: retail loads len into ecx and copies it to eax for the end of the
// message; ours loads eax (registers). Tried: the inline SendObjectData
// for the loop body, a nested if, a copy of len (before and after the
// test), the bound as end - p >= len, p + len <= end (this loads ecx first,
// but compares the pointer unsigned) and an inline PutData.
void ServerSendObjects(SVRPLAYER *pl)
{
    char buf[0x400];
    int len;
    int i;
    SORTENTRY *e;
    SVRPLAYER *o;
    int n;
    char *p;

    if (!pl->used)
        return;
    if (pl->bot)
        return;
    if (!pl->obj)
        return;
    if (pl->state != 8)
        return;
    g_ServerCounts.a = pl->obj->pos.x;
    g_ServerCounts.b = pl->obj->pos.y;
    g_ServerCounts.c = pl->obj->pos.z;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildPlayerStatus(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl);
    ServerSend(5, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    SetPriorities(pl);
    n = g_Server->count;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < n)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(n);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    for (i = 0, o = g_Server->players; i < g_Server->count; i++, o++)
        if (o->used && o->state == 8 && o->obj && !(o->obj->flags & 2) && o != pl && o->obj != pl->obj)
            ((SORTLIST *)g_9ed5fc)->Add(o->priority, (DFINT)o, (DFINT)o->obj, 0);
    ((SORTLIST *)g_9ed5fc)->SortDown();
    for (i = 0, e = ((SORTLIST *)g_9ed5fc)->entries; i < ((SORTLIST *)g_9ed5fc)->count; i++, e++) {
        OBJECT *obj;

        if (i >= 10)
            break;
        obj = (OBJECT *)e->b;
        p = g_ServerMsg.data;
        if (BuildRoundData(obj, buf, sizeof(buf), 0xb, &len) >= 0 && len <= 0x400) {
            memcpy(p, buf, len);
            p += len;
        }
        g_ServerMsg.len = p - g_ServerMsg.data;
        if (g_ServerMsg.len > 0) {
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            ServerSend(0x12, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
        }
    }
}

// 0x4aee40: the soldier obj of a player was killed by the soldier src of
// a player of its team. A medic (the classes 6 and 10) revives it, if its
// player can be revived: message 0x51 to the team, the scores, message
// 0x37 to the player and message 0x19 to the players in the game.
void ServerTeamKill(OBJECT *obj, OBJECT *src)
{
    SVRPLAYER *pl, *from;
    char *p;

    pl = PlayerOf(obj);
    if (!pl)
        return;
    from = PlayerOf(src);
    if (!from)
        return;
    if (OBJ_FIELD(src, int, 0x244) != 6 && OBJ_FIELD(src, int, 0x244) != 10)
        return;
    if (!pl->unknown78)
        return;
    if (OBJ_FIELD(pl, int, 0x7c) && !pl->unknown68c9)
        return;
    if (obj->explosion == (int)src || obj->explosion == (int)obj)
        return;
    OBJ_FIELD(obj, int, 0x248) = 1;
    pl->unknownada44 = 1;
    pl->unknown78 = 0;
    pl->unknown70 = 0;
    g_SendFlags = SEND_TEAM | SEND_STATE89 | SEND_CLASS;
    g_SendTeam = pl->obj->side;
    p = g_ServerMsg.data;
    *(short *)p = OBJINDEX(obj);
    p += 2;
    *p++ = 0;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x51, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ScoreEvent(g_GameType, src, 5, 0, 0);
    ScoreEvent(g_GameType, obj, 6, 0, 0);
    OBJ_FIELD(obj, PLACE, 0x24c) = obj->place;
    OBJ_FIELD(obj, int, 0x254) += 0x4000;
    OBJ_FIELD(obj, short, 0x264) = OBJINDEX(src);
    pl->unknown78 = 0;
    pl->unknown68c9 = 0;
    OBJ_FIELD(obj, int, 0xf8) = 1;
    ServerSendObjects(pl);
    g_SendFlags = SEND_PLAYER | SEND_STATE89;
    g_SendPlayer = pl;
    p = g_ServerMsg.data;
    if (p < g_ServerMsg.data + sizeof(g_ServerMsg.data)) {
    }
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x37, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ServerSyncStart(pl, 1);
    if (from->unknownaee24 || from->unknownaee28)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x26,
        OBJINDEX(obj), OBJINDEX(src), obj->pos.x, obj->pos.y);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4af0d0: the soldier obj of a player was hurt by the soldier src of a
// player of its team. A soldier of the classes 6 and 10 (the medics)
// heals it to its full health (message 0x19 to the players in the game).
void ServerTeamHurt(OBJECT *obj, OBJECT *src)
{
    SVRPLAYER *pl, *from;

    if (!obj->def)
        return;
    from = PlayerOf(src);
    if (!from)
        return;
    if (from->charid != 6 && from->charid != 10)
        return;
    pl = PlayerOf(obj);
    if (!pl)
        return;
    obj->health = MaxHealth(obj);
    ServerSendObjects(pl);
    if (from->unknownaee24 || from->unknownaee28)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x2d,
        OBJINDEX(obj), OBJINDEX(src), obj->pos.x, obj->pos.y);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// The data of the object obj (message 0x12) to the player pl.
static inline void SendObjectData(SVRPLAYER *pl, OBJECT *obj)
{
    char buf[0x400];
    int len;
    char *p = g_ServerMsg.data;

    if (BuildRoundData(obj, buf, sizeof(buf), 0xb, &len) >= 0 && len <= 0x400) {
        memcpy(p, buf, len);
        p += len;
    }
    g_ServerMsg.len = p - g_ServerMsg.data;
    if (g_ServerMsg.len > 0) {
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        ServerSend(0x12, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4af220: the data of the objects of both lists (message 0x12) to the
// player pl in the game: at most 8, the nearest first; five of them in
// turn (from pl's index) go first.
// near: retail loads len into ecx and copies it to eax for the copy of
// the data (as ServerSendObjects). Tried in SendObjectData: p = (char *)
// memcpy(p, buf, len) + len, p = g_ServerMsg.data + len, p += len before
// the memcpy.
void ServerSendNearObjects(SVRPLAYER *pl)
{
    int i;
    int j;
    OBJECT *carrier;
    OBJECT *obj;
    OBJECT *o;
    SORTENTRY *e;
    int d;
    int dx, dy, dz;

    if (pl->state != 8)
        return;
    d = g_NumObjectsB + g_NumObjects;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < d)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(d);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    obj = pl->obj;
    if (!obj)
        return;
    carrier = obj->carrier;
    for (i = 0; i < g_NumObjects; i++) {
        o = &g_Objects[i];
        if (!(o->flags & 1) && o->def) {
            dx = abs(obj->pos.x - o->pos.x);
            dy = abs(obj->pos.y - o->pos.y);
            dz = abs(obj->pos.z - o->pos.z);
            d = Distance(dx, dy, dz) >> 16;
            ((SORTLIST *)g_9ed5fc)->Add(d, i, (DFINT)o, 0);
        }
    }
    for (i = 0; i < g_NumObjectsB; i++) {
        o = &g_ObjectsB[i];
        if (o == carrier)
            d = 0;
        else {
            dx = abs(obj->pos.x - o->pos.x);
            dy = abs(obj->pos.y - o->pos.y);
            dz = abs(obj->pos.z - o->pos.z);
            d = Distance(dx, dy, dz) >> 16;
        }
        if (o->def)
            ((SORTLIST *)g_9ed5fc)->Add(d, i, (DFINT)o, 1);
    }
    i = pl->unknownada78;
    if (i >= ((SORTLIST *)g_9ed5fc)->count)
        i = 0;
    e = &((SORTLIST *)g_9ed5fc)->entries[i];
    for (j = 0; j < ((SORTLIST *)g_9ed5fc)->count; j++) {
        if (j > 4)
            break;
        e->key = 0;
        if (++i >= ((SORTLIST *)g_9ed5fc)->count) {
            e = ((SORTLIST *)g_9ed5fc)->entries;
            i = 0;
        } else
            e++;
    }
    pl->unknownada78 = i;
    ((SORTLIST *)g_9ed5fc)->Sort();
    for (i = 0, j = 0, e = ((SORTLIST *)g_9ed5fc)->entries; i < ((SORTLIST *)g_9ed5fc)->count; i++, e++) {
        o = (OBJECT *)e->b;
        if (e->c == 0) {
            if (OBJ_FIELD(o->def, int, 0x13c))
                SendObjectData(pl, o);
        } else if (e->c == 1) {
            if (OBJ_FIELD(o->def, int, 0x13c))
                SendObjectData(pl, o);
        }
        if (++j >= 8)
            break;
    }
}

// 0x4af590: the events since the last call that are not of the soldier
// of the player pl, at most 12, the most important first (message 3).
void ServerSendEvents(SVRPLAYER *pl)
{
    EVENTREC *r;
    SORTENTRY *e;
    int n;
    int i;

    if (!pl->unknownaee34)
        return;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < 0x100)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(0x100);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    for (n = g_NumEventRecs, r = g_EventRecs; n > 0; n--, r++)
        if (r->time > pl->unknownaee34) {
            if (!r->obj || &g_Objects[r->obj - 1] != pl->obj)
                ((SORTLIST *)g_9ed5fc)->Add(EventPriority(r, pl), (DFINT)r, 0, 0);
        } else
#ifdef DFSRC_NOASM
            ;
#else
            __asm nop;
#endif
    ((SORTLIST *)g_9ed5fc)->SortDown();
    if (((SORTLIST *)g_9ed5fc)->count > 0)
        for (i = 0, e = ((SORTLIST *)g_9ed5fc)->entries; i < ((SORTLIST *)g_9ed5fc)->count; i++, e++) {
            char *rec;

            if (i >= 12)
                break;
            rec = (char *)e->a;
            if (e->key < 0)
                break;
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = BuildRecord(g_ServerMsg.data, sizeof(g_ServerMsg.data), rec);
            ServerSend(3, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
        }
    pl->unknownaee34 = g_9ed5e8;
}

// 0x4af6e0: counts the players in the game of each team.
void CountTeams(void)
{
    SVRPLAYER *pl;
    SVRTEAM *t;
    int i;

    if (!g_GameType || g_GameType == 4 || g_GameType == 9)
        return;
    for (i = 70, t = g_Teams; i; i--, t++)
        t->count = 0;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->state == 8 && pl->obj) {
            t = &g_Teams[pl->team];
            if (!(pl->obj->flags & 4) && (pl->unknown68d0 & 1))
                t->count++;
        }
}

// 0x4af9b0: writes the punts to punt.log.
// near (182 of 186 bytes): retail has a frame of 4 bytes (ours 8, with a
// slot that is not used), reads the byte 2 of ip as a byte (ours as a
// dword and 0xff), tests the reason through %al and bases the loop
// pointer on the field ip (+0x18). Tried: casts of the four bytes, a
// PUNT pointer loop, ip in the loop block, other names for ip.
// Wave 5: the 8-byte frame comes from the dword read of the byte 2
// (`mov -0x6(%ebp),%ecx; and $0xff`): VC6 makes the frame larger for the
// read past ip. Retail reads it as `xor %edx,%edx; mov -0x2(%ebp),%dl`.
// No change from: a union with b[4] or with four byte members (all four
// bytes then are dword reads from memory, 198 bytes), ip declared first,
// `*((unsigned char *)&ip + 2)`, ip read before the test of the reason, an
// `if` block in place of `continue`, an int cast or a char local for the
// test, a pointer to the field ip set before the test.
void WritePuntLog(void)
{
    FILE *f;
    unsigned int ip;
    int i;

    f = fopen("punt.log", "w");
    if (!f)
        return;
    for (i = 0; i < 256; i++) {
        if (!g_Punts[i].reason)
            continue;
        ip = g_Punts[i].ip;
        fprintf(f, "Player %s(%d.%d.%d.%d) was punted from mission %s for %s on %s", g_Punts[i].name,
                ip & 0xff, (ip >> 8) & 0xff, ((unsigned char *)&ip)[2], ip >> 24, g_Punts[i].mission,
                g_PuntReasons[g_Punts[i].reason], asctime(localtime(&g_Punts[i].time)));
        fprintf(f, "Player CRC = %X, Server CRC = %X, Filename = %s\n\n", g_Punts[i].crc,
                g_Punts[i].servercrc, g_Punts[i].file);
    }
    fclose(f);
}

// The record of a cheat that the server finds (0x5c bytes).
struct CHEATREC {
    char kind;                                  // +0x00
    int time;                                   // +0x04
    char name[0x10];                            // +0x08, of the player
    unsigned int addr;                          // +0x18, its address
    int a;                                      // +0x1c, the CRC of the player
    int b;                                      // +0x20, the CRC of the server
    char file[0x10];                            // +0x24
    char mission[0x20];                         // +0x34
    int cid;                                    // +0x54, of the player
    int chid;                                   // +0x58
};

extern char g_9f1f62[];                                      // 0x9f1f62, the name of the mission
extern int g_9e0610;                                         // 0x9e0610, the bad CRCs of the maps
extern int g_9e0614;                                         // 0x9e0614, the bad weapons
extern int g_9e0618;                                         // 0x9e0618, the bad clip sizes
extern int g_9e061c;                                         // 0x9e061c, the killings
extern int g_9e0620;                                         // 0x9e0620, the dead too long
extern int g_9e0624[8];                                      // 0x9e0624 (srvgame.cpp)
extern "C" void ServerLogLine(char *text);                   // 0x499080 (serverlog.cpp)

// 0x4af790: the player id (not a bot) cheated (kind: g_PuntReasons; a, b:
// the CRCs of the player and of the server): it is counted and, but for
// kind 7, written to the server log.
void ServerCheat(int id, char kind, int a, int b)
{
    CHEATREC rec;
    char line[0x200];
    SVRPLAYER *pl;
    unsigned short port;

    pl = PlayerAt(id);
    if (!pl || !pl->used || pl->bot || pl->unknownade09)
        return;
    memset(&rec, 0, sizeof(rec));
    rec.kind = kind;
    rec.time = time(0);
    rec.a = a;
    rec.b = b;
    rec.cid = pl->cid;
    rec.chid = pl->chid;
    StrCopy(rec.name, pl->name, sizeof(rec.name));
    g_NetAPI.GetPlayerAddrPort(pl->netid, (int *)&rec.addr, &port);
    strcpy(rec.mission, g_9f1f62);
    switch (kind) {
    case 1:
    case 2:
    case 3:
    case 4:
        g_9e0614++;
        break;
    case 5:
        g_9e0618++;
        break;
    case 6:
        g_9e061c++;
        break;
    case 7:
        g_9e0620++;
        break;
    case 8:
        break;
    case 9:
        g_9e0610++;
        g_9e0624[1]++;
        strcpy(rec.file, "Elev");
        break;
    case 10:
        g_9e0610++;
        g_9e0624[2]++;
        strcpy(rec.file, "Detail");
        break;
    }
    if (kind == 7)
        return;
    sprintf(line,
            "Player %s(%d.%d.%d.%d) (CID = %d CHID = %d) was punted from mission %s for %s\n"
            "Player CRC = %X, Server CRC = %X, Filename = %s",
            rec.name, rec.addr & 0xff, (rec.addr >> 8) & 0xff, (rec.addr >> 16) & 0xff, rec.addr >> 24,
            rec.cid, rec.chid, rec.mission, g_PuntReasons[rec.kind], rec.a, rec.b, rec.file);
    ServerLogLine(line);
}
