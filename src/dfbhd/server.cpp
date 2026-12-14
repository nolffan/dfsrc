// server.cpp -- the game server: the keys of the session, a list of
// names with values, the requests of the clients and the checks of the
// players (the CRC checks, the speed hack), the bans.
// Reconstructed for dfsrc from dfbhd.exe (0x4991e0..0x4a3320). The name
// of the file is ours.

#include "dfint.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "server.h"
#include "objtype.h"
#include "ammodef.h"
#include "player.h"
#include "stats.h"

extern "C" {
void NameListNew(int max);
void NameListAdd(char *name, int value);
void NameListFind(char *name);
void NameListNext(char *name, int *value);
}

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
void Report(char *text, unsigned int color, int time);       // 0x462eb0
}

// 0x4991e0
SVRKEYS g_ServerKeys;                                        // 0x9eaa10

// An entry of the list of names (0x24 bytes).
struct NAMEENTRY {
    char name[32];
    int value;                                  // +0x20
};

// A list of names with a value (in one block with the entries).
struct NAMELIST {
    NAMEENTRY *entries;                         // +0x00
    int count;                                  // +0x04
    int max;                                    // +0x08
    int cur;                                    // +0x0c, of NameListNext
    int Save(char *file);                       // 0x4868e0 (serverini.cpp: the ban list, world.h's NAMELIST)
};

NAMELIST *g_NameList;                                        // 0x9ed5f8

// 0x499240: a new list for max names.
void NameListNew(int max)
{
    NAMELIST *list;
    int size;

    if (g_NameList) {
        free(g_NameList);
        g_NameList = 0;
    }
    if (max < 1)
        max = 1;
    size = max * sizeof(NAMEENTRY) + sizeof(NAMELIST);
    list = (NAMELIST *)malloc(size);
    if (!list)
        return;
    memset(list, 0, size);
    list->entries = (NAMEENTRY *)(list + 1);
    list->max = max;
    list->count = 0;
    list->cur = -1;
    g_NameList = list;
}

// A copy of a text of at most size characters with its end.
static inline void CopyText(char *d, char *s, int size)
{
    if (d) {
        while (size > 1 && *s) {
            *d++ = *s++;
            size--;
        }
        *d = 0;
    }
}

// 0x4992c0: adds a name and its value to the list.
void NameListAdd(char *name, int value)
{
    NAMEENTRY *e;

    if (!name || !g_NameList || g_NameList->count >= g_NameList->max)
        return;
    e = &g_NameList->entries[g_NameList->count++];
    CopyText(e->name, name, 32);
    e->value = value;
}

// 0x499320: the next name of NameListNext is name.
void NameListFind(char *name)
{
    NAMEENTRY *e;
    int i;

    if (!g_NameList)
        return;
    g_NameList->cur = -1;
    if (!name)
        return;
    for (i = 0, e = g_NameList->entries; i < g_NameList->max; e++, i++)
        if (!_stricmp(e->name, name)) {
            g_NameList->cur = i;
            return;
        }
}

// 0x499380: the next name of the list and its value, from the first
// after the last.
void NameListNext(char *name, int *value)
{
    NAMEENTRY *e;

    if (!g_NameList || !g_NameList->count)
        return;
    if (++g_NameList->cur >= g_NameList->count)
        g_NameList->cur = 0;
    e = &g_NameList->entries[g_NameList->cur];
    strcpy(name, e->name);
    *value = e->value;
}

extern "C" {
void ServerRoundData(int a, int b, int c);                     // 0x485b30
}

extern int g_9ed5d8;                                         // 0x9ed5d8
extern int g_9ed5dc;                                         // 0x9ed5dc

int g_SendFlags;                                             // 0x9e4798
SVRPLAYER *g_SendPlayer;                                     // 0x9e479c
int g_SendTeam;                                              // 0x9e47a0
int g_SendMaskIndex;                                         // 0x9e47a4
int g_SendMask;                                              // 0x9e47a8
DFINT g_SendKey;                                               // 0x9e47ac
MSGBUF g_ServerMsg;                                          // 0x9e47b0

// Sends the message of the server to the player pl only.
inline void SendToPlayer(SVRPLAYER *pl, int type, void *end)
{
    g_ServerMsg.len = (char *)end - g_ServerMsg.data;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(type, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// The application side of the network library (netlib.h, which this file
// cannot include, as srvgame.cpp).
class NetAPI {
public:
    int GetPlayerAddrPort(int id, int *addr, unsigned short *port); // 0x5bb220
};
extern "C" NetAPI g_NetAPI;                                      // 0xecdb98
extern int g_9e0644;                                         // 0x9e0644, the names are coded
extern int g_9e0648;                                         // 0x9e0648, the key of the code of the names
extern "C++" int g_Version;                                  // (its file)
#define g_625530 (*(int *)((char *)&g_Version))              // 0x625530
extern int g_9ed5e0;                                         // 0x9ed5e0
extern unsigned int g_9dda44;                                // 0x9dda44, a random key (srvgame.cpp)
extern int g_ReportOn;                                       // 0x9e064c (psp.cpp)
extern "C" {
char *MenuTextDefault(char *section, char *key, char *def);  // 0x4b4e10 (gameloop.cpp)
}

// The code of the name of a player (8 digits) in out.
static inline void NameCode(char *name, char *out)
{
    unsigned int v;
    int n;
    int i;

    if (name && out) {
        n = strlen(name);
        v = name[0];
        for (i = 1; i < n; i++)
            v += name[i - 1] * name[i];
        v += n + g_9e0648;
        for (i = 0; i < 8; i++) {
            v = (v << 4 | v >> 28) ^ 1;
            out[i] = abs((int)v % 10) + '0';
        }
        out[8] = 0;
    }
}

// 0x4993f0: the join of the player pl (msg: the kind, the version, the
// protocol, the CRCs, the key, the PCC, the PV): its checks (the version,
// the password, the key of the server, the code of the name, the banned
// addresses and names); a player that is denied entry gets the reason
// (message 0x1a, a line to the report); else its state is 2 and its
// network statistics start (message 0x66).
// near: written from the decompilation.
void ServerJoinMsg(SVRPLAYER *pl, int *msg)
{
    int kind, ver, proto, crc, len, key, sk;
    int r;
    int i;
    int *p;
    char *s;
    SVRPLAYER *q;
    unsigned int addr;
    unsigned short port;
    int tag;
    char code[12];
    char line[0x80];

    if (pl->state != 1)
        return;
    kind = msg[0];
    ver = msg[1];
    proto = msg[2];
    crc = msg[3];
    len = msg[4];
    key = msg[5];
    sk = msg[6];
    s = (char *)(msg + 10);
    p = (int *)(s + strlen(s) + 1 + 4);
    StrCopy(pl->pcc, s, 8);
    tag = p[-1];
    pl->unknown7c = p[0];
    StrCopy(pl->pv, (char *)(p + 1), 0x20);
    if (pl->state != 1)
        return;
    pl->unknownaddd4 = crc;
    r = 1;
    *(int *)((char *)pl + 0xaddd8) = len;
    pl->unknownaddc8 = kind;
    *(int *)((char *)pl + 0xaddcc) = ver;
    *(int *)((char *)pl + 0xaddd0) = proto;
    *(int *)((char *)pl + 0xadddc) = key;
    if (proto != 1)
        r = -2;
    if (ver < 1)
        r = -2;
    else if (ver > 1)
        r = -5;
    if (kind == 2)
        r = -6;
    else if (pl->unknownb0 == 2)
        r = -0x16;
    else if (pl->unknownb0 == 1)
        r = -7;
    else if (g_ReportOn)
        r = -9;
    if (len != 0x3b || key != g_625530)
        r = -2;
    if (tag != 0xb0)
        r = -2;
    if (g_9f218c == 1 && sk != (int)g_9dda44)
        r = -4;
    else if (pl->id < 0 || pl->id >= g_Server->count || !(q = &g_Server->players[pl->id]) || !q->used)
        r = -7;
    else {
        // Retail compares the code of the name only when the names are
        // coded (g_9e0644); before, our code compared a code that was not
        // set, and each join of a LAN game failed with -7 ("incorrect team
        // password").
        if (g_9e0644) {
            NameCode(q->name, code);
            if (strcmp(code, q->joinname))
                r = -7;
        }
        if ((g_9f218c == 2 || g_9f218c == 4 || g_9f218c == 1) && r == 1) {
            addr = 0;
            port = 0;
            g_NetAPI.GetPlayerAddrPort(pl->netid, (int *)&addr, &port);
            for (i = 0; i < g_Addr.count; i++)
                if (addr == g_Addr.addrs[i])
                    r = -8;
            for (i = 0; i < g_Addr.count; i++)
                if (!strcmp(g_Addr.names[i], pl->name))
                    r = -8;
        }
    }
    pl->unknownada7c[0] = 0;
    pl->unknownada7c[1] = 0;
    pl->unknownada7c[2] = 0;
    pl->unknownada7c[3] = 0;
    if (kind == 1)
        r = 1;
    if (pl->joincheck && r == 1) {
        if (pl->joincheck == 1)
            r = -0x13;
        else if (pl->joincheck == 2)
            r = -0x14;
    }
    if (!pl)
        r = -0x12;
    switch (r) {
    case 0:
    case 1:
        line[0] = 0;
        goto done;
    case -0x15:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV36", "was denied entry because the connection between you and the server did not meet the servers minimum specifications."));
        break;
    case -0x14:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV32", "was denied entry because client has been banned from this server."));
        break;
    case -0x13:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV35", "was denied entry because NovaWorld login credentials are absent, expired, or invalid."));
        break;
    case -0x12:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV34", "was denied entry due to incompatible weapon configuration.."));
        break;
    case -9:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV33", "was denied entry because game is closed."));
        break;
    case -8:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV32", "was denied entry because client has been banned from this server."));
        break;
    case -7:
        sprintf(line, "%s %s (%s)", pl->name, MenuTextDefault("Server", "STRSRV31", "was denied entry because client provided incorrect team password."), pl->joinname);
        break;
    case -6:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV30", "was denied entry because client is incompatible with server."));
        break;
    case -5:
        sprintf(line, "%s %s (%i)", pl->name, MenuTextDefault("Server", "STRSRV29", "was denied entry because client has a newer version."), ver);
        break;
    case -4:
        sprintf(line, "%s %s (%i)", pl->name, MenuTextDefault("Server", "STRSRV28", "was denied entry because client provided incorrect key."), sk);
        break;
    case -3:
        sprintf(line, "%s %s", pl->name, MenuTextDefault("Server", "STRSRV27", "was denied entry because demo time has expired."));
        break;
    case -2:
        sprintf(line, "%s %s (%i)", pl->name, MenuTextDefault("Server", "STRSRV26", "was denied entry because client has an older version."), ver);
        break;
    }
    if (line[0])
        Report(line, 0xff0000, 0x3a2);
done:
    if (r != 1) {
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        g_ServerMsg.len = BuildPlayerPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), r, pl);
        ServerSend(0x1a, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        SetPlayerState(pl, -1);
        return;
    }
    SetPlayerState(pl, 2);
    pl->unknownaee30 = 0;
    pl->frames = 0;
    pl->movetime = 0;
    *(short *)((char *)pl + 0xaee86) = 0;
    pl->stats.count8 = 0;
    pl->stats.countc = 0;
    pl->stats.count10 = 0;
    pl->stats.count = 0;
    pl->stats.min = 0;
    pl->stats.max = 0;
    pl->stats.rate8 = 0;
    pl->stats.ratec = 0;
    pl->stats.rate10 = 0;
    pl->stats.rate = 0;
    pl->stats.mid = 0;
    if (!pl->stats.recs) {
        pl->stats.recs = (NETREC *)malloc(0x2000);
        if (!pl->stats.recs)
            pl->stats.maxrecs = 0;
        else
            pl->stats.maxrecs = 0x200;
    }
    pl->stats.nrecs = 0;
    pl->stats.start = GetTickCount();
    *(int *)((char *)pl + 0xaee80) = 0;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildRandom(g_ServerMsg.data, sizeof(g_ServerMsg.data), (DFINT)pl, g_9ed5e0, 0x200, 0x100);
    ServerSend(0x66, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    pl->stats.count8 += 0x200;
    pl->stats.count10++;
}

// 0x499c50: the player waits (state 4).
void ServerPlayerWait(SVRPLAYER *pl)
{
    if (pl->state != 1)
        SetPlayerState(pl, 4);
}

// 0x499c70: the player waits for the server (state 6): it gets the time
// of the server (message 0x14).
void ServerPlayerSync(SVRPLAYER *pl)
{
    int *p;

    if (pl->state == 1)
        return;
    SetPlayerState(pl, 6);
    p = (int *)g_ServerMsg.data;
    *p++ = GetTickCount();
    SendToPlayer(pl, 0x14, p);
    pl->unknown68f2 = 0;
}

// 0x499cd0: the request of a player to join: its name and three values.
void ServerJoinRequest(SVRPLAYER *pl, char *msg)
{
    char *p;
    int a, b, c;

    if (pl->state == 8 || !pl->obj)
        return;
    p = msg + strlen(msg) + 1;
    MSGTRACE(p);
    a = MSGREAD(p, int);
    MSGTRACE(p);
    b = MSGREAD(p, int);
    MSGTRACE(p);
    c = MSGREAD(p, int);
    MSGTRACE(p);
    ServerJoin(pl, msg, a, b, c);
}

// 0x499d20
void Unknown499d20(int a, int b, int c)
{
    ServerRoundData(a, b, c);
}

// 0x499d40: 1 if the player can do the action of the time t.
int ServerPlayerReady(SVRPLAYER *pl, int t)
{
    if (!pl)
        return 0;
    if (!t)
        return 0;
    if (!pl->unknownade08) {
        if (!pl->unknownaddf4)
            return 0;
        if (GetTickCount() - pl->unknownaddf4 < 500)
            return 0;
    } else {
        if (!pl->unknownade00)
            return 0;
        if (t <= pl->unknownade00)
            return 0;
    }
    return 1;
}

extern "C" {
int CharAttrCheck(char id, int crc);                         // 0x419130
void ServerLogLine(char *text);                              // 0x499080
int BuildRoundData(int a, char *buf, int size, int b, int *len); // 0x485a40
int ReadBytes(void *dst, char *src, int n);                  // 0x422ca0
void ReloadWeapon(OBJECT *obj, int n);                       // 0x4c9e10
}

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc
extern int g_Multiplayer;                                    // 0x9f2188
extern char g_LogText[];                                     // 0x9ea80c
extern CPtrArray g_ServerLinks2;                             // 0x9eab08
extern CLock g_ServerLock;                                   // 0x9eaad0
extern CLock g_ServerLock2;                                  // 0x9ea7b8
extern "C" char g_Session[0xb0];                                 // 0x9fb150
extern int g_9f217c;                                         // 0x9f217c
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_9f21b4;                                         // 0x9f21b4
extern int g_9f21b8;                                         // 0x9f21b8
extern int g_9f219c;                                         // 0x9f219c
extern int g_9f21a8;                                         // 0x9f21a8
extern int g_9f21ac;                                         // 0x9f21ac
extern int g_9f21bc;                                         // 0x9f21bc
extern int g_9f21d0;                                         // 0x9f21d0
extern int g_9f21d4;                                         // 0x9f21d4
extern int g_9f21d8;                                         // 0x9f21d8
extern int g_SvrAirCfg[7];                                   // 0x9f22b0 (gameloop.cpp)
extern int g_NumObjects;                                     // 0x683f10

// The score of the game (0xa033c8).
class CSCORE {
public:
    void Make(void);                            // 0x4c2250 (score.cpp)
    int Build(char *buf, int size, int *len);   // 0x4c2550
};

extern SVRTEAM g_Teams[70];                                  // 0x9e06b8 (srvgame.cpp)
extern int g_GameType;                                       // 0x9f21a4
extern int g_CheckTurn;                                      // 0x9ed62c (units.cpp)
extern "C" int RandomB(void);                                // 0x55e780 (fixmath.cpp)
extern "C" WEAPONDEF *WeaponDef(int i);                      // 0x4cab90 (weapon.cpp)
extern "C" CSCORE g_Score;                                       // 0xa033c8
extern int g_IsHost;                                         // 0x9f2190
extern int g_9dae04;                                         // 0x9dae04

// An artillery strike that a player called (0x10 bytes).
STRIKE g_Strikes[16];                                        // 0x9ddcc8
int g_TargetX;                                               // 0x9dddc8
int g_TargetZ;                                               // 0x9dddcc
int g_TargetTime;                                            // 0x9dddd0
int g_StrikesLeft;                                           // 0x9dddd4

extern int g_Seed;                                           // 0xe934f8 (fixmath.cpp)
extern SVRSTATUS g_ServerStatus;                             // 0x9e4748 (serverlog.cpp)
extern int g_9f2194;                                         // 0x9f2194
extern "C" char g_NoText[];                                  // 0x71e014, an empty text
extern "C" int ext_Call(int a, int b, int c);                // 0x56f1f0 (nlib.h)
extern int g_9ed5ec;                                         // 0x9ed5ec, the bar of the shots of the others
extern "C" WEAPONDEF *FindWeaponDef(DFINT id);                 // 0x4cabe0

// 0x499db0: a shot of the player pl (msg: its number, the object, the
// flags, the weapon, the seed, the place, the angles, the target, the
// round and the differences of the start from the soldier) to
// ServerFiredRound; then the check of the rate of the shots ("Speedhack
// fire": the shots in the time against a limit that goes from 150% to
// 103%).
// near: written from the decompilation.
void ServerFireMsg(SVRPLAYER *pl, char *msg)
{
    SHOTINFO shot;
    OBJECT *obj;
    OBJECT *target;
    WEAPONDEF *def;
    int seq;
    int flags;
    int weapon;
    int x, y, z, yaw, pitch;
    int ti;
    unsigned int round;
    unsigned int c4c;
    char c54;
    unsigned int dx, dy, dz, dyaw, droll;
    int r;
    int extra;
    unsigned int t;
    int n;
    int pct;
    int limit;
    float k;
    char line[0x200];
    char tmp[0x200];

    if (!pl->obj || g_ServerStatus.state != 3)
        return;
    seq = *(int *)msg;
    weapon = *(short *)(msg + 7);
    flags = *(unsigned char *)(msg + 6);
    g_Seed = *(int *)(msg + 9);
    x = *(int *)(msg + 0xd);
    y = *(int *)(msg + 0x11);
    yaw = *(int *)(msg + 0x19);
    z = *(int *)(msg + 0x15);
    pitch = *(int *)(msg + 0x1d) << 16;
    round = *(unsigned short *)(msg + 0x23);
    ti = *(short *)(msg + 0x21);
    c4c = *(unsigned char *)(msg + 0x25);
    g_9ed5ec = *(unsigned char *)(msg + 0x26);
    c54 = msg[0x27];
    dx = *(unsigned short *)(msg + 0x28);
    dy = *(unsigned short *)(msg + 0x2a);
    dz = *(unsigned short *)(msg + 0x2c);
    dyaw = *(unsigned short *)(msg + 0x2e);
    droll = *(unsigned short *)(msg + 0x30);
    if (*(short *)(msg + 4) < 0)
        obj = 0;
    else
        obj = &g_Objects[*(short *)(msg + 4)];
    if (pl->obj != obj || !pl || !seq)
        return;
    if (!pl->unknownade08) {
        if (!pl->unknownaddf4 || GetTickCount() - pl->unknownaddf4 < 500)
            return;
    } else if (!pl->unknownade00 || seq <= pl->unknownade00)
        return;
    pl->unknownade0a = 0;
    if (ti < 0)
        target = 0;
    else
        target = &g_Objects[ti];
    memset(&shot, 0, sizeof(shot));
    shot.pl = pl;
    shot.flags04 = 1;
    shot.obj = obj;
    shot.flags = flags;
    shot.weapon = weapon;
    shot.place.pos.x = x;
    shot.place.pos.y = y;
    shot.place.pos.z = z;
    shot.place.angle.x = yaw << 16;
    shot.place.angle.y = pitch;
    shot.place.angle.z = 0;
    shot.place2 = obj->place;
    shot.place2.pos.x += dx;
    shot.place2.pos.y += dy;
    shot.place2.angle.x += dyaw;
    shot.place2.pos.z += dz;
    shot.place2.angle.z += droll;
    shot.unknown44 = (DFINT)target;
    shot.round = round;
    shot.unknown4c = c4c;
    shot.bar = g_9ed5ec;
    shot.c = c54;
    shot.target = 0;
    r = ServerFiredRound(&shot);
    if (r < 0 || !pl->unknownade08)
        return;
    extra = 0;
    if (!(flags & 1) && (def = WeaponDef(weapon)) != 0)
        extra = OBJ_FIELD(def, int, 0x334);
    t = (GetTickCount() * 62 - pl->unknownaddf0 * 62) / 1000;
    n = seq - pl->unknownaddf8;
    if (t > 0x10f4) {
        pct = n * 100 / (int)t;
        limit = 103;
    } else if (t > 0x26c) {
        pct = n * 100 / (int)t;
        k = (int)(t - 0x26c) * 0.00026881721f;
        limit = (int)((1.0 - k) * 150.0 + k * 103.0f);
    } else {
        pct = 0;
        limit = 150;
    }
    pl->unknownade00 = extra + seq;
    if (limit < pct && g_Multiplayer && g_IsHost && !g_9f2194 && !pl->bot && !pl->unknownade0b && !pl->unknownad9fc) {
        sprintf(tmp, "Speedhack fire %ld%%/%ld%%", pct, limit);
        PuntLog(pl, "SHF", g_NoText);
        sprintf(line, "Speedhack...fire.  Player:%s Percent:%ld%% > %ld%% serverDelta:%ld ClientDelta:%ld",
                pl->name, pct, limit, t, n);
        ServerLogLine(line);
        ServerCheat(pl->id, 0x1d, pct, limit);
        ServerKick(pl->id);
        if (pl->used && !pl->bot && !pl->unknownade09)
            ext_Call(pl->netconn, 0x1d, 0);
    }
}

// Retail calls ServerPlayerText in ServerChatMsg.
#pragma auto_inline(off)
// 0x49a2f0: the text of a player after its ':' to out, and to out2 with
// the name of the player before it.
void ServerPlayerText(SVRPLAYER *pl, char *text, char *out, int n, char *out2, int n2)
{
    char *p;

    for (p = text; *p != ':' && *p; p++)
        ;
    if (*p == ':')
        p++;
    else
        p = text;
    if (out && n > 1) {
        *out = 0;
        StrCat(out, p, n);
    }
    if (out2 && n2 > 1) {
        *out2 = 0;
        StrCat(out2, pl->name, n2);
        StrCat(out2, ": ", n2);
        StrCat(out2, p, n2);
    }
}
#pragma auto_inline(on)

// A text of the kind 2 (the text t) to the players that send selects
// (message 0xf): through PutText.
#define CHATTO(sel, t) \
    for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++) \
        if (sel) { \
            g_SendFlags = SEND_PLAYER; \
            g_SendPlayer = q; \
            p = g_ServerMsg.data; \
            *p++ = 2; \
            PutText(p, g_ServerMsg.data + sizeof(g_ServerMsg.data), t); \
            g_ServerMsg.len = p - g_ServerMsg.data; \
            ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len); \
        }

// A text of the kind k (the text t) to the players that send selects
// (message 0xf): through a text buffer.
#define CHATBUF(sel, k, t) \
    for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++) \
        if (sel) { \
            g_SendFlags = SEND_PLAYER; \
            b.start = g_ServerMsg.data; \
            b.size = sizeof(g_ServerMsg.data); \
            b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data); \
            b.cur = g_ServerMsg.data + 1; \
            g_SendPlayer = q; \
            *g_ServerMsg.data = k; \
            TextBufAdd(&b, t); \
            g_ServerMsg.len = b.cur - b.start; \
            ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len); \
        }

#define INGAME(q) ((q)->used && ((q)->state == 8 || (q)->state == 9))

// 0x49a370: a text of the player pl (msg: the kind, then the text; at
// most one in each second): 2 to its side, 4 to the side 2, 5 to the
// side 1, 7 (an observer) the text without the name, else to all; the
// players that mask pl do not get it; the bots get it too.
// near (1627 bytes, retail 1676): retail has the send to the bots (the
// test of g_9f2194, SEND_BOT, PutText, ServerSend) two times, at the end
// of the branch of the kind 2 with its own return, and at the end of the
// branch of the kind 4; VC6 here merges the two (a `jmp` from the first
// loop into the second copy). Tried: the statements in each branch, a
// `return` after each, two `if`s in place of the else, a dead MSGTRACE
// before the first return. After that: retail loads `data + 1` into ecx
// before the store of the kind 2 (ours after it), and the order of the
// stores of g_SendPlayer and of the kind in the loops.
// Done in wave 4: retail calls ServerPlayerText (it is not inline); the
// kind is read with MSGREAD from a copy of msg, as an int; these give
// retail's registers (pl in edi, q in esi, i in ebx).
void ServerChatMsg(SVRPLAYER *pl, char *msg)
{
    SVRPLAYER *q;
    TEXTBUF b;
    unsigned int t;
    int kind;
    int i;
    char *p;
    char *m;
    char text[0x400];
    char named[0x400];

    if (pl->state != 8 && pl->state != 9 && !pl->bot)
        return;
    t = GetTickCount();
    if (t - pl->unknownaf308 < 1000)
        return;
    pl->unknownaf308 = t;
    m = msg;
    kind = MSGREAD(m, unsigned char);
    MSGTRACE(m);
    ServerPlayerText(pl, m, text, sizeof(text), named, sizeof(named));
    if (kind == 2) {
        CHATTO(INGAME(q) && !(q->masks[pl->id] & 1) && (q->obj->side == pl->obj->side || q->unknownade09), named);
        if (g_9f2194)
            return;
        g_SendFlags = SEND_BOT;
        p = g_ServerMsg.data;
        *p++ = 2;
        PutText(p, g_ServerMsg.data + sizeof(g_ServerMsg.data), named);
        g_ServerMsg.len = p - g_ServerMsg.data;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
        return;
    }
    if (kind == 4) {
        CHATTO(INGAME(q) && q->obj->side == 2, named);
        if (g_9f2194)
            return;
        g_SendFlags = SEND_BOT;
        p = g_ServerMsg.data;
        *p++ = 2;
        PutText(p, g_ServerMsg.data + sizeof(g_ServerMsg.data), named);
        g_ServerMsg.len = p - g_ServerMsg.data;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
        return;
    } else {
        if (kind == 5) {
            CHATTO(INGAME(q) && q->obj->side == 1, named);
            if (g_9f2194)
                return;
            g_SendFlags = SEND_BOT;
            b.start = g_ServerMsg.data;
            b.size = sizeof(g_ServerMsg.data);
            b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
            b.cur = g_ServerMsg.data + 1;
            *g_ServerMsg.data = 2;
            TextBufAdd(&b, named);
        } else if (kind == 7) {
            if (!pl->unknownade09)
                return;
            CHATBUF(INGAME(q) && !(q->masks[pl->id] & 1), 7, text);
            if (g_9f2194)
                return;
            g_SendFlags = SEND_BOT;
            b.start = g_ServerMsg.data;
            b.size = sizeof(g_ServerMsg.data);
            b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
            b.cur = g_ServerMsg.data + 1;
            *g_ServerMsg.data = 7;
            TextBufAdd(&b, text);
        } else {
            CHATBUF(INGAME(q) && !(q->masks[pl->id] & 1), kind, named);
            if (g_9f2194)
                return;
            g_SendFlags = SEND_BOT;
            b.start = g_ServerMsg.data;
            b.size = sizeof(g_ServerMsg.data);
            b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
            b.cur = g_ServerMsg.data + 1;
            *g_ServerMsg.data = kind;
            TextBufAdd(&b, named);
        }
        g_ServerMsg.len = b.cur - b.start;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// Retail calls TextBufAdd in ServerCommand.
#pragma auto_inline(off)
// 0x49aa00: adds the text s to the buffer b; returns where it is.
char *TextBufAdd(TEXTBUF *b, char *s)
{
    char *p = b->cur;
    int n = b->end - b->cur;

    if (n > 0) {
        if (s)
            StrCopy(b->cur, s, n);
        else
            *b->cur = 0;
        b->cur += strlen(b->cur) + 1;
    }
    return p;
}
#pragma auto_inline(on)

// 0x49aa60: the respawn record of a player starts again at its place.
// The store of 1 to spawnnext comes before the copies: VC6 puts it with
// the next store of 1, but it keeps ecx for the constant from here.
void ServerSpawnReset(SVRPLAYER *pl, int *msg)
{
    int n = *msg;

    pl->unknownada30 = 0;
    memset(pl->spawnrec, 0, sizeof(pl->spawnrec));
    pl->spawnnext = 1;
    pl->spawnrec[0].x = pl->spawn.x;
    pl->spawnrec[0].y = pl->spawn.y;
    pl->spawnrec[0].z = pl->spawn.z;
    pl->unknownaf28c = 0;
    pl->obj->pos.x = pl->spawn.x;
    pl->obj->pos.y = pl->spawn.y;
    pl->obj->pos.z = pl->spawn.z;
    pl->unknownaf29c = 0;
    pl->unknownaf298 = 0;
    pl->unknownaf2a0 = 0;
    pl->unknownaf290 = g_7c72cc;
    pl->unknownaf294 = 1;
    pl->unknownaf2a4 = 0;
    pl->unknownaf2a5 = 0;
    if (n) {
        pl->spawnrec[0].n = n - 1;
        pl->unknownaf2a8 = n - 1;
    } else {
        pl->spawnrec[0].n = 0;
        pl->unknownaf2a8 = 0;
    }
}

// 0x49ab40: a player asks to respawn (at the vehicle id, or 0).
void ServerRespawnRequest(SVRPLAYER *pl, unsigned short *msg)
{
    OBJECT *me = pl->obj;
    int id = *msg;
    OBJECT *obj;

    if (!me) {
        sprintf(g_LogText, "server_ProcessClientRequestRespawn (): Restart, dcb == NULL, ID: %i!", pl->netid);
        ServerLogLine(g_LogText);
        return;
    }
    if (id > 0) {
        if (pl->unknownada44 || pl->unknown74 || id > 0xa5f)
            return;
        obj = &g_Objects[id];
        if (!obj->def || !(obj->def->flags & 0x40000) || obj->side != me->side || !obj)
            return;
    }
    if (me->flags & 4) {
        if (!pl->unknown70)
            ServerRespawn(pl, id);
    } else if (!g_Multiplayer)
        ServerRespawn(pl, id);
}

// 0x49ac00: a player asks for the object id (message 0x13).
void ServerObjectRequest(SVRPLAYER *pl, short *msg)
{
    int id = *msg;
    OBJECT *obj;

    if (id < 0 || id > 0x5b0 || !pl->obj)
        return;
    obj = &g_Objects[id];
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildObject(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl, obj);
    ServerSend(0x13, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49ac70: a player calls an artillery strike at its place; the answer
// (message 0x1f) is 1 if a strike was free.
// near (173 of 172 bytes): retail sets a zero register (xor edx,edx) for
// the compares with 0 and the store of the 0 answer, and does the
// decrement of g_StrikesLeft in esi. Tried: a local zero (int and char)
// for the answer and the compares, one shared answer with break, a store
// of 0 before the loop, a local for the answer with its 0 in an else
// branch (char and int; VC6 folds the constant), the search as an inline
// function that returns 1 or 0. None sets the zero register.
void ServerArtyRequest(SVRPLAYER *pl)
{
    char *p;
    int i;

    if (g_StrikesLeft > 0)
        for (i = 0; i < 16; i++)
            if (g_Strikes[i].time <= 0) {
                g_Strikes[i].time = 0x500;
                g_Strikes[i].obj = pl->obj;
                g_Strikes[i].x = pl->obj->pos.x;
                g_Strikes[i].z = pl->obj->pos.y;
                g_StrikesLeft--;
                p = g_ServerMsg.data;
                *p++ = 1;
                SendToPlayer(pl, 0x1f, p);
                return;
            }
    p = g_ServerMsg.data;
    *p++ = 0;
    SendToPlayer(pl, 0x1f, p);
}

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
int FindObjDef(int id);                                      // 0x466cc0
OBJECT *SpawnObject(OBJECT *tmpl);                           // 0x43c930 (savegame.cpp)
void FindObjectPlane(OBJECT *obj);                           // 0x475460
void ResetObjects(void);                                     // 0x4742a0 (bms.cpp)
void ThrownMove(OBJECT *obj, int event, int arg);         // 0x4730e0
void PowerupInit(OBJECT *obj);                               // 0x48b350 (powerup.cpp)
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner);    // 0x4c8b80 (weapon.cpp)
}
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern int g_9f21c8;                                         // 0x9f21c8 (not defined yet)

// 0x49ad20: a player throws an object (msg: the kind of its definition,
// the place, the yaw and the pitch, the flags 1 and 2); the players in
// the game that are not bots get its state (message 0x1e).
// near: the order of the message reads and their stores (the scheduler;
// the order of the stores of o.pos gives the stack slots of x and y;
// MSGREADU does not change the order).
void ServerThrowRequest(SVRPLAYER *pl, char *msg)
{
    int type;
    int x, y, z;
    int yaw, pitch;
    int flags;
    int ysin, ycos, psin, pcos;
    OBJDEF *def;
    OBJECT *obj;
    OBJECT o;

    type = MSGREAD(msg, short);
    x = MSGREAD(msg, int);
    y = MSGREAD(msg, int);
    z = MSGREAD(msg, int);
    yaw = MSGREAD(msg, char) << 24;
    pitch = MSGREAD(msg, char) << 24;
    flags = MSGREAD(msg, unsigned char);
    MSGTRACE(msg);
    memset(&o, 0, sizeof(o));
    o.pos.x = x;
    o.pos.y = y;
    o.pos.z = z;
    o.yaw = yaw;
    o.pitch = 0;
    o.side = pl->obj->side;
    o.unknown134 = (DFINT)pl->obj;
    o.func224 = ThrownMove;
    SinCos2(yaw, &ysin, &ycos);
    SinCos2(pitch, &psin, &pcos);
    o.vel.x = FixedMul22(FixedMul22(0x2000, pcos), ycos);
    o.vel.y = FixedMul22(FixedMul22(0x2000, pcos), ysin);
    o.vel.z = FixedMul22(0x2000, psin);
    OBJ_FIELD(&o, char, 0x125) = 0x10;
    o.used = FindObjDef(type);
    def = (OBJDEF *)((char *)g_ObjDefs + o.used * 0x7b8);
    o.def = def;
    o.model = OBJ_FIELD(def, MODEL *, 0xbc);
    o.unknown2c = OBJ_FIELD(def, int, 0xc0);
    OBJ_FIELD(&o, int, 0x30) = OBJ_FIELD(def, int, 0xc4);
    OBJ_FIELD(&o, int, 0x154) = OBJ_FIELD(def, int, 0x170);
    o.health = OBJ_FIELD(def, short, 0x15c);
    OBJ_FIELD(&o, short, 0xe4) = OBJ_FIELD(def, short, 0x15e);
    if (flags & 1)
        o.flags |= 0x10;
    if (flags & 2) {
        o.vel.x >>= 3;
        o.vel.y >>= 3;
    }
    o.func22c = OBJ_FIELD(def, OBJFN, 0x10c);
    o.delay = 0x80;
    obj = SpawnObject(&o);
    FindObjectPlane(obj);
    if (!obj)
        return;
    ResetObjects();
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    g_ServerMsg.len = BuildObjectState(g_ServerMsg.data, sizeof(g_ServerMsg.data), obj, OBJINDEX(pl->obj), 0, 0, 0, 0, 0, 0, 0);
    ServerSend(0x1e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49af80: a player fires an object of a weapon (msg: the kind of its
// definition, the weapon, six values of the object, the index of the
// owner, two values for message 0x35, the place, the yaw, the pitch, the
// flags 1 and 2, and a value at +0x114). A shot of the host's own
// weapon empties the weapon slot. The objects of the owner that are
// waiting (+0x114) are told; the players in the game get the state of
// the new object (message 0x1e), the player gets message 0x35.
// near: the order of the message reads and their stores.
void ServerFireObject(SVRPLAYER *pl, char *msg)
{
    int type, weapon;
    int s4, s6, s8, s10, s12, s14;
    int ownerIndex;
    int msg1, msg2;
    int x, y, z;
    int yaw, pitch;
    int flags;
    int v114;
    OBJECT *owner;
    WEAPONDEF *wd;
    WEAPON *w;
    OBJECT *obj, *p;
    int i;
    int ysin, ycos, psin, pcos;
    OBJDEF *def;
    OBJECT o;

    if (!g_IsHost || g_9f21c8)
        return;
    type = MSGREAD(msg, short);
    weapon = MSGREAD(msg, short);
    s4 = MSGREAD(msg, short);
    s6 = MSGREAD(msg, short);
    s8 = MSGREAD(msg, short);
    s10 = MSGREAD(msg, short);
    s12 = MSGREAD(msg, short);
    s14 = MSGREAD(msg, short);
    ownerIndex = MSGREAD(msg, int);
    msg1 = MSGREAD(msg, int);
    msg2 = MSGREAD(msg, int);
    x = MSGREAD(msg, int);
    y = MSGREAD(msg, int);
    z = MSGREAD(msg, int);
    yaw = MSGREAD(msg, char) << 24;
    pitch = MSGREAD(msg, char) << 24;
    flags = MSGREAD(msg, unsigned char);
    v114 = MSGREAD(msg, int);
    MSGTRACE(msg);
    owner = &g_Objects[ownerIndex];
    if (g_Multiplayer && pl->obj == owner && owner != g_PlayerState.player) {
        wd = WeaponDef(weapon);
        if (!wd)
            return;
        w = &pl->weapons[wd->slot][wd->index];
        if (!w->def)
            return;
        pl->obj->weapondef = 0;
        SetWeapon(w, 0, pl->obj);
    }
    memset(&o, 0, sizeof(o));
    def = (OBJDEF *)((char *)g_ObjDefs + FindObjDef(type) * 0x7b8);
    o.def = def;
    PowerupInit(&o);
    o.pos.x = x;
    o.pos.y = y;
    o.pos.z = z;
    o.yaw = yaw;
    o.pitch = 0;
    o.side = 0;
    o.unknown134 = (DFINT)owner;
    SinCos2(yaw, &ysin, &ycos);
    SinCos2(pitch, &psin, &pcos);
    o.vel.x = FixedMul22(FixedMul22(0x2000, pcos), ycos);
    o.vel.y = FixedMul22(FixedMul22(0x2000, pcos), ysin);
    o.vel.z = FixedMul22(0x2000, psin);
    OBJ_FIELD(&o, char, 0x125) = 0x10;
    o.model = OBJ_FIELD(def, MODEL *, 0xbc);
    o.unknown2c = OBJ_FIELD(def, int, 0xc0);
    OBJ_FIELD(&o, int, 0x30) = OBJ_FIELD(def, int, 0xc4);
    OBJ_FIELD(&o, int, 0x154) = OBJ_FIELD(def, int, 0x170);
    o.health = OBJ_FIELD(def, short, 0x15c);
    OBJ_FIELD(&o, short, 0xe4) = OBJ_FIELD(def, short, 0x15e);
    OBJ_FIELD(&o, short, 0xe8) = s6;
    OBJ_FIELD(&o, short, 0xea) = s4;
    OBJ_FIELD(&o, short, 0xee) = s8;
    OBJ_FIELD(&o, short, 0xec) = s10;
    OBJ_FIELD(&o, short, 0xf2) = s12;
    OBJ_FIELD(&o, short, 0xf0) = s14;
    if ((short)s4 < 0)
        OBJ_FIELD(&o, short, 0xea) = 0;
    if ((short)s8 < 0)
        OBJ_FIELD(&o, short, 0xee) = 0;
    if ((short)s12 < 0)
        OBJ_FIELD(&o, short, 0xf2) = 0;
    if ((short)s6 < 0)
        OBJ_FIELD(&o, short, 0xe8) = 0;
    if ((short)s10 < 0)
        OBJ_FIELD(&o, short, 0xec) = 0;
    if ((short)s14 < 0)
        OBJ_FIELD(&o, short, 0xf0) = 0;
    OBJ_FIELD(&o, short, 0xf4) = weapon;
    OBJ_FIELD(&o, int, 0x114) = v114;
    if (flags & 1)
        o.flags |= 0x10;
    if (flags & 2) {
        o.vel.x >>= 3;
        o.vel.y >>= 3;
    }
    o.func22c = (OBJFN)0x402300;
    o.delay = 0x1f00;
    if (pl->obj != owner || !(pl->obj->flags & 4))
        return;
    for (i = 1200, p = g_ObjectsB; i; i--, p++) {
        if (p->used && p->unknown134 == (int)pl->obj && OBJ_FIELD(p, short, 0xf4) &&
            OBJ_FIELD(p, int, 0x114))
            OBJ_FIELD(p, int, 0x114) = 1;
    }
    obj = SpawnObject(&o);
    FindObjectPlane(obj);
    if (obj) {
        g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
#ifdef DFSRC_MODERN
        // the values of the object that the server made: s8 and s10 in
        // their places (retail gives s12 and s14 two times: RETAIL_BUGS.md)
        g_ServerMsg.len = BuildObjectState(g_ServerMsg.data, sizeof(g_ServerMsg.data), obj,
                                           ownerIndex, s4 < 0 ? 0 : s4, s6 < 0 ? 0 : s6,
                                           s8 < 0 ? 0 : s8, s10 < 0 ? 0 : s10,
                                           s12 < 0 ? 0 : s12, s14 < 0 ? 0 : s14, weapon);
#else
        g_ServerMsg.len = BuildObjectState(g_ServerMsg.data, sizeof(g_ServerMsg.data), obj,
                                           ownerIndex, s4 < 0 ? 0 : s4, s6 < 0 ? 0 : s6,
                                           s12 < 0 ? 0 : s12, s14 < 0 ? 0 : s14,
                                           s12 < 0 ? 0 : s12, s14 < 0 ? 0 : s14, weapon);
#endif
        ServerSend(0x1e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
    if (msg1 != -1) {
        ((int *)g_ServerMsg.data)[0] = msg1;
        ((int *)g_ServerMsg.data)[1] = msg2;
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        g_ServerMsg.len = 8;
        ServerSend(0x35, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x49b450: the animation of the soldier of a player (message 0x39 to
// the players in the states 8, 9).
// near (107 of 103 bytes): retail loads the animation into %ax and then
// extends it (movswl %ax,%ecx), keeps pl in edx and loads g_Objects
// before the subtraction; ours uses movswl from memory. Tried: an int
// anim, a short temp in a block, MSGREAD with MSGTRACE, an inline reader,
// volatile short and unsigned short reads, a dead use (MSGTRACE) of the
// value of an int anim or of a short temp. A dead use of the ADDRESS of a
// short temp (`a = *(short *)msg; MSGTRACE(&a); anim = a;`) gives retail's
// load and movswl, but also a store of the temp (109 bytes).
void ServerPlayerAnim(SVRPLAYER *pl, char *msg)
{
    short *p;
    short anim;

    if (!g_IsHost || !pl->obj)
        return;
    anim = *(short *)msg;
    g_SendFlags = SEND_STATE89;
    p = (short *)g_ServerMsg.data;
    *p++ = OBJINDEX(pl->obj);
    *p++ = anim;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0x39, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49b4c0: the check of the class of the soldier of a player.
void ServerCharCheck(SVRPLAYER *pl)
{
    CharAttrCheck(pl->charid, pl->charcrc);
    pl->unknownad9f8 = 0;
}

// 0x49b4f0: the class of the soldier of a player.
void ServerSetChar(SVRPLAYER *pl, char *msg)
{
    char *p = msg;
    int id;
    OBJECT *obj;

    if (!g_IsHost)
        return;
    id = MSGREAD(p, int);
    MSGTRACE(p);
    obj = pl->obj;
    if ((obj->flags & 0x1000000) || g_9dae04) {
        pl->charid = id;
        OBJ_FIELD(obj, int, 0x244) = id;
    }
}

extern "C" {
WEAPON *GiveWeapon(WEAPON *slots, OBJECT *owner, char *from);  // 0x4c90e0 (weapon.cpp)
void FireCharges(OBJECT *owner);                             // 0x4d1eb0 (projectile.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0
}

// Tells the players in the game that the object obj goes (message 0xd)
// and frees it (its charges go off first).
inline void ServerTakeObject(OBJECT *obj)
{
    short *p;

    if (!obj)
        return;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = (short *)g_ServerMsg.data;
    *p++ = OBJINDEX(obj);
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0xd, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    if (obj->flags & 1)
        FireCharges(obj);
    FreeObject(obj);
}

// 0x49b530: a player picks up the object msg[0]. The local player and a
// client of the server take it at once; another player takes it only if
// it has a value at +0xf4 and the player gets its weapon.
void ServerPickupRequest(SVRPLAYER *pl, int *msg)
{
    OBJECT *obj;

    if (!g_IsHost)
        return;
    obj = &g_Objects[*msg];
    if (!g_Multiplayer)
        ServerTakeObject(obj);
    if (g_IsHost && pl->obj == g_PlayerState.player) {
        ServerTakeObject(obj);
        return;
    }
    if (!OBJ_FIELD(obj, short, 0xf4))
        return;
    if (!GiveWeapon(&pl->weapons[0][0], pl->obj, (char *)obj))
        return;
    ServerTakeObject(obj);
}

// 0x49b6b0: the target of the artillery.
void ServerSetTarget(SVRPLAYER *pl, char *msg)
{
    char *p = msg;
    int x, z;

    x = MSGREAD(p, short);
    z = MSGREAD(p, short);
    MSGTRACE(p);
    g_TargetX = x << 16;
    g_TargetZ = z << 16;
    g_TargetTime = 0x40;
}

// 0x49b6e0: an emote of a player (message 0x29, once).
// near: retail stores the zero of the memset before the load of *msg; ours
// loads first (memset, a short store, an initialiser, MSGREAD, a volatile
// store, a pointer to m, a structure, m in an inner block: no change).
void ServerPlayerEmote(SVRPLAYER *pl, char *msg)
{
    char m[2];
    OBJECT *obj = pl->obj;

    if (!obj || (obj->flags & 4) || pl->unknown80)
        return;
    memset(m, 0, sizeof(m));
    m[0] = *msg;
    m[1] = (char)OBJINDEX(obj);
    g_SendFlags = SEND_STATE89;
    ServerSend(0x29, 0, 0, m, 2);
    pl->unknown80 = 2;
}

// Sends the message of the server of length len to the player pl only.
inline void SendLenToPlayer(SVRPLAYER *pl, int type)
{
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(type, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

extern DOOR g_Doors[];                                       // 0x87a7d8

// 0x49be50: a player opens or closes the door n (from 1) of the object id
// (message 0x34 to the players in the game: the object, the state of the
// door and n). A closed or closing door only opens (state 1); an opening or
// open door changes only for n == 3.
// The state of the door is read into an int local that has a dead use
// (MSGTRACE): VC6 then loads it as a dword and stores %ax, as retail does.
void ServerDoorRequest(SVRPLAYER *pl, char *msg)
{
    int id = MSGREAD(msg, short);
    int state = MSGREAD(msg, short);
    int n = MSGREAD(msg, unsigned char);
    MSGTRACE(msg);
    OBJECT *obj = &g_Objects[id];
    int i;
    DOOR *d;
    char *p;

    if (!obj || !obj->def)
        return;
    i = obj->firstdoor + n - 1;
    if (i <= -1 || n > obj->def->numdoors || !n)
        return;
    d = &g_Doors[i];
    switch (d->state) {
    case 1:
    case 2:
        if (n == 3)
            d->state = state;
        break;
    case 0:
    case 3:
        if (state == 1)
            d->state = state;
        break;
    }
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = g_ServerMsg.data;
    {
        int st = d->state;

        MSGTRACE((void *)st);
        ((short *)p)[1] = st;
    }
    *(short *)p = id;
    p[4] = n;
    p += 5;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x34, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49bf30: the answer of a player to a ping (its number and the time of
// the client). After two answers, the times of the client and of the
// server are compared: a client whose clock goes more than 3% faster
// starts the measure again only when it is not too fast.
void ServerPingAnswer(SVRPLAYER *pl, char *msg)
{
    char *p = msg;
    int id, t;
    unsigned int now;

    id = MSGREAD(p, int);
    t = MSGREAD(p, int);
    MSGTRACE(p);
    pl->unknownada74 = 0;
    if (!pl->pingsent || pl->pingid != id)
        return;
    if (!pl->unknownada64)
        pl->unknownada64 = t;
    if (!pl->unknownada68) {
        pl->unknownada68 = t;
        return;
    }
    pl->unknownada6c = t;
    now = GetTickCount();
    pl->unknownada60 = now;
    if ((unsigned)(pl->unknownada6c - pl->unknownada68) > (unsigned)(int)((now - pl->pingsent) * 1.03f))
        return;
    if ((unsigned)(pl->unknownada6c - pl->unknownada64) > (unsigned)(int)((now - pl->pingfirst) * 1.03f))
        return;
    pl->unknownada68 = 0;
    pl->unknownada6c = 0;
    pl->pingsent = 0;
    pl->unknownada60 = 0;
}

// 0x49c020: a player asks for the information of the player msg[0]
// (message 0x43).
void ServerPlayerInfoRequest(SVRPLAYER *pl, char *msg)
{
    char *p = msg;
    char c = MSGREAD(p, char);
    unsigned char a = MSGREAD(p, unsigned char);
    MSGTRACE(p);
    int i = c;
    SVRPLAYER *other;

    if (i < 0 || i >= g_Server->count)
        return;
    other = &g_Server->players[i];
    if (!other)
        return;
    g_ServerMsg.len = BuildPlayerInfo(g_ServerMsg.data, sizeof(g_ServerMsg.data), other, a);
    SendLenToPlayer(pl, 0x43);
}

// 0x49c0a0: the state of the game to the player pl (message 0x49).
void ServerSendState(SVRPLAYER *pl)
{
    g_ServerMsg.len = BuildState(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl, 1);
    SendLenToPlayer(pl, 0x49);
}

// 0x49c0f0
void ServerCommand2(SVRPLAYER *pl, char *msg)
{
    ServerCommand(pl, msg);
}

// 0x49c110: a message about the weapon of an object (message 0x46 to the
// players in the states 8, 9); the replay reloads it.
void ServerWeaponMsg(SVRPLAYER *pl, char *msg, int len)
{
    struct {
        unsigned short obj;
        unsigned char weapon;
    } m;
    OBJECT *obj;

    ReadBytes(&m, msg, 3);
    obj = &g_Objects[m.obj];
    if (!obj || !obj->def)
        return;
    g_SendFlags = SEND_STATE89;
    ServerSend(0x46, 1, -1, &m, len);
    if (g_IsHost && g_PlayerState.player != pl->obj)
        ReloadWeapon(obj, m.weapon);
}

// 0x49c1a0: a player asks for a sound (message 0x4b to the players in
// the states 8, 9 and to pl).
void ServerSoundRequest(SVRPLAYER *pl, char *msg)
{
    int a = MSGREAD(msg, int);
    int b = MSGREAD(msg, int);
    int c = MSGREAD(msg, short);

    g_ServerMsg.len = BuildObjectRange(g_ServerMsg.data, sizeof(g_ServerMsg.data), a, b, c);
    if (g_ServerMsg.len > 0) {
        g_SendFlags = SEND_PLAYER | SEND_STATE89;
        g_SendPlayer = pl;
        ServerSend(0x4b, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x49c200: a player asks for the object of the link id (message 0x4e).
void ServerLinkRequest(SVRPLAYER *pl, unsigned short *msg)
{
    int id = *msg;
    OBJECT *obj;
    char *p;

    if (g_ServerLinks2.Get(id, (void **)&obj) < 0 || !obj)
        return;
    p = g_ServerMsg.data;
    *(unsigned short *)p = id;
    p += 2;
    *(unsigned short *)p = OBJINDEX(obj);
    p += 2;
    *p++ = obj->side;
    g_ServerMsg.len = p - g_ServerMsg.data;
    if (g_ServerMsg.len > 0) {
        g_SendFlags = SEND_PLAYER | SEND_STATE89;
        g_SendPlayer = pl;
        ServerSend(0x4e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x49c290: a player asks for a block of the data of the server (message
// 0x53).
void ServerBlockRequest(SVRPLAYER *pl, unsigned short *msg)
{
    g_ServerMsg.len = BuildBlock(g_ServerMsg.data, sizeof(g_ServerMsg.data), *msg);
    if (g_ServerMsg.len > 0)
        SendLenToPlayer(pl, 0x53);
}

extern int g_MinPing;                                        // 0x9f220c
extern int g_MinPingOn;                                      // 0x9f2210
extern int g_MaxPing;                                        // 0x9f2214
extern int g_MaxPingOn;                                      // 0x9f2218

// Sends the one-byte message 0x2a (why) to the player pl: it goes.
inline void SendKick(SVRPLAYER *pl, char why)
{
    char *p;

    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    p = g_ServerMsg.data;
    *p++ = why;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x2a, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49c2e0: the answer of a client to a ping of the server (msg: the time
// of the ping and a flag). With the flag set it is a ping of the client:
// the server sends the time back (message 0x54). Else the server keeps the
// time of the ping and, in a multiplayer game, kicks a human player after
// more than 20 pings in a row under g_MinPing (4) or over g_MaxPing (5).
// A retail bug: the index of the pings goes to 10, thus the ping 10 is
// written over the index.
void ServerPingTime(SVRPLAYER *pl, char *msg)
{
    int t = MSGREADU(msg, int);
    char client = MSGREADU(msg, char);

    if (client) {
        char *p = g_ServerMsg.data;
        *(int *)p = t;
        p += 4;
        *p++ = 0;
        g_ServerMsg.len = p - g_ServerMsg.data;
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        ServerSend(0x54, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
        return;
    }
    MSGTRACE(msg);
    pl->ping = GetTickCount() - t;
    if (pl->bot)
        pl->ping = 0;
#ifdef DFSRC_MODERN
    if (++pl->pingindex >= 10)  // pings has 10 entries (RETAIL_BUGS.md)
#else
    if (++pl->pingindex > 10)
#endif
        pl->pingindex = 0;
    pl->pings[pl->pingindex] = pl->ping;
    if (!g_Multiplayer || pl->bot || pl->unknownaddd4)
        return;
    if (g_MinPingOn) {
        if (pl->ping < (unsigned int)g_MinPing) {
            if (++pl->lowpings > 20)
                SendKick(pl, 4);
        } else
            pl->lowpings = 0;
    }
    if (g_MaxPingOn) {
        if (pl->ping > (unsigned int)g_MaxPing) {
            if (++pl->highpings > 20)
                SendKick(pl, 5);
        } else
            pl->highpings = 0;
    }
}

// 0x49c470: the score of the game to the player pl (message 0x55).
void ServerScoreRequest(SVRPLAYER *pl)
{
    int len;
    int n;

    g_Score.Make();
    if (g_Score.Build(g_ServerMsg.data, sizeof(g_ServerMsg.data), &len) < 0)
        n = 0;
    else
        n = len;
    g_ServerMsg.len = n;
    if (n > 0)
        SendLenToPlayer(pl, 0x55);
}

// 0x49c4e0: the numbers of the free objects to the player pl (message
// 0x5a).
// near (118 of 109 bytes): retail loads g_Objects and g_NumObjects again in
// each iteration (as after a store through an unknown pointer); ours keeps
// them in registers. Tried: an inline builder with buf and size
// parameters, a short pointer for the store, the store through an unsigned
// address, volatile reads of the two globals (116 bytes, but `cmp mem` in
// the test and the other roles of base and index).
void ServerFreeObjects(SVRPLAYER *pl)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    int i;

    for (i = 0; i < g_NumObjects; i++)
        if (!g_Objects[i].used)
            PutShort(p, end, i);
    g_ServerMsg.len = p - g_ServerMsg.data;
    SendLenToPlayer(pl, 0x5a);
}

// 0x49c560: a player asks for the data of the server from msg[1] (if its
// key msg[0] is the current one; message 0x5d).
void ServerDataRequest(SVRPLAYER *pl, char *msg)
{
    int key, from;
    char *p = msg;

    key = MSGREAD(p, int);
    from = MSGREAD(p, int);
    MSGTRACE(p);
    if (key != g_9ed5d8)
        from = 0;
    g_ServerMsg.len = BuildData(g_ServerMsg.data, sizeof(g_ServerMsg.data), from);
    if (g_ServerMsg.len > 0)
        SendLenToPlayer(pl, 0x5d);
}

// 0x49c5c0
void ServerPlayerTime(SVRPLAYER *pl, int *msg)
{
    int t = *msg;

    if (pl->unknownade08 && t >= pl->unknownaddf8 && t >= pl->unknownade04)
        pl->unknownade04 = t;
}

// 0x49c5f0: the text of a player (at most 0x33 characters).
// near (78 of 76 bytes): retail keeps end in edi and calculates end - msg
// in each iteration; ours makes a counter of end - msg (dec %edi). Tried:
// MSGTRACE(end) before, in and after the loop, MSGTRACE(msg) in the loop,
// MSGREAD and an unsigned address for the read, (int) casts in the test.
void ServerPlayerTextMsg(SVRPLAYER *pl, char *msg, int len)
{
    char *end = msg + len;

    pl->textlen = 0;
    while (end - msg > 0) {
        msg++;
        if (pl->textlen < 0x33) {
            pl->text[pl->textlen] = msg[-1];
            pl->textlen++;
        }
    }
}

// 0x49c640
void ServerPlayerTime2(SVRPLAYER *pl, int *msg)
{
    int end = *msg + 15;
    int t = pl->unknownade00;

    if (t && *msg >= t && end > t) {
        pl->unknownade0a = 1;
        pl->unknownade00 = end;
    }
}

// 0x49c680: a player asks for the session from msg[1] (if its key msg[0]
// is the current one; message 0x61).
void ServerSessionRequest(SVRPLAYER *pl, char *msg)
{
    int key, from;
    char *p = msg;

    key = MSGREAD(p, int);
    from = MSGREAD(p, int);
    MSGTRACE(p);
    if (key != g_9ed5dc)
        from = 0;
    g_ServerMsg.len = BuildSession(g_ServerMsg.data, sizeof(g_ServerMsg.data), from);
    if (g_ServerMsg.len > 0)
        SendLenToPlayer(pl, 0x61);
}

extern int g_9ed5e8;                                         // 0x9ed5e8
extern int g_9f218c;                                         // 0x9f218c, 1: the server
extern "C" int NetRateOfGame(int type, int *kind);           // 0x431950 (netmsg.cpp)


// 0x49c6e0: the answer of a player to the time msg[0] of the server, with
// a value msg[2] and len bytes: the network statistics of the player, its
// send rate, its place (message 0x1a) and its rate (message 0x65); then
// the player goes to the state 3.
// near (448 of 445 bytes): retail keeps the increments of the pointer
// (add 4, the read of v at +4, then add 8); ours drops the add 8 and reads
// v before the add 4. The local m (not msg) gives the rest of retail's
// code. Tried: MSGTRACE before and after GetTickCount, MSGREADU for some
// or all reads, m += 4 and ((int *)m)[1] for the skipped int, a trace
// after the first read, `v = ((int *)m)[1]; m += 8;` with a trace before
// or after it (442 bytes: all increments go).
void ServerPlayerStats(SVRPLAYER *pl, char *msg, int len)
{
    char *m = msg;
    int t = MSGREAD(m, int);
    MSGREAD(m, int);
    int v = MSGREAD(m, int);
    int id = g_9ed5e8;
    int dt;
    NETSTATS *st;
    short *p;

    dt = GetTickCount() - t;
    MSGTRACE(m);
    st = &pl->stats;
    st->Add(dt, 0, id, v);
    st->countc += len;
    if (++st->count == 0)
        st->min = dt;
    else {
        if (dt < st->min)
            st->min = dt;
        if (dt <= st->max)
            goto update;
    }
    st->max = dt;
update:
    st->Update();
    SetSendRate(pl);
    SetSendRate(pl);
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildPlayerPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 1, pl);
    ServerSend(0x1a, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    p = (short *)g_ServerMsg.data;
    *p++ = pl->frames;
    *p++ = pl->movetime;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0x65, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    SetPlayerState(pl, 3);
}

extern struct MEDTEXT { int unknown00; char text[1]; } *g_a02220;  // 0xa02220

// 0x49c8a0: the player pl calls a medic: the medics of its team get the
// object of pl and its count (message 0x51), the soldiers of its team and
// pl get the text STRSRV_MEDREQ with the name of pl (message 0xf, kind 2),
// and the players in the game get the text at g_a02220 at the place of pl.
void ServerMedicRequest(SVRPLAYER *pl)
{
    char *fmt;
    char *p;
    char *end;
    int *pos;
    int id, n;
    char buf[0x80];

    fmt = MenuText("Server", "STRSRV_MEDREQ");
    if (!fmt || pl->unknown78 <= 0)
        return;
    sprintf(buf, fmt, pl->name);
    if (pl->unknown7c && !pl->unknown68c9) {
        g_SendFlags = SEND_CLASS | SEND_TEAM | SEND_STATE89;
        g_SendTeam = pl->team;
        p = g_ServerMsg.data;
        id = OBJINDEX(pl->obj);
        n = pl->unknown78;
        *(short *)p = id;
        p += 2;
        *p++ = n;
        g_ServerMsg.len = p - g_ServerMsg.data;
        ServerSend(0x51, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
    p = g_ServerMsg.data + 1;
    g_ServerMsg.data[0] = 2;
    end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    PutText(p, end, buf);
    g_ServerMsg.len = p - g_ServerMsg.data;
    g_SendFlags = SEND_CLASS | SEND_TEAM | SEND_STATE89 | SEND_NOTPLAYER;
    g_SendPlayer = pl;
    g_SendTeam = pl->team;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
    pl->unknown68c9 = 1;
    pos = (int *)&pl->obj->pos;
    if (g_a02220 && g_IsHost) {
        g_SendFlags = SEND_STATE89;
        g_ServerMsg.len = BuildTextVector(g_ServerMsg.data, sizeof(g_ServerMsg.data), 1, g_a02220->text, pos);
        ServerSend(0x31, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x49d4c0: an empty message 0x59 to the player pl.
void ServerSendEmpty59(SVRPLAYER *pl)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    if (p < end) {
    }
    SendToPlayer(pl, 0x59, p);
}

extern "C" {
void Nothing(void);                                          // 0x5382e0 (folded empty function)
extern "C++" void *g_9ed61c;                                       // 0x9ed61c, the message handlers (srvgame.cpp)
extern "C++" int g_9ed620;                                         // 0x9ed620, their count
}
extern int g_9f2194;                                         // 0x9f2194, the counts of the client are kept
// The counts of the client: a field of g_Net (0x71f4d4, clientmsg.cpp).
#include "blk_client.h"
#include "blk_colors.h"
#define g_7c6500 (*(NETCOUNTS *)((char *)&g_Net + 0xa702c))  // 0x7c6500

extern "C" {
WEAPONDEF *FindWeaponByName(char *name);                     // 0x4cad00 (weapon.cpp)
int FindWeaponIndex(char *name);                             // 0x4cacb0 (weapon.cpp)
int AmmoCount(int cls, OBJECT *obj);                         // 0x4cd480 (weapon.cpp)
int GetSlotAmmo(int slot, OBJECT *obj);                      // 0x4cd3b0 (weapon.cpp)
void SelectWeaponId(int a);                                  // 0x489570
void SelectWeapon(WEAPON *w);                                // 0x487270
}
extern char g_9f2f11[0x258];                                 // 0x9f2f11 (not defined yet)
extern unsigned char g_9f2150;                               // 0x9f2150 (gameloop.cpp), the character

// 0x49ca60: the weapons of the player pl: the first weapon of the kinds
// 1, 2 and 0, and up to three weapons of the kind 3 with their rounds.
// The player of the host selects its weapon; the other players get them
// (message 0x57).
// near: our compiler joins the pointer of the second loop of PutChar to
// the first (retail keeps it); registers.
void ServerSendLoadout(SVRPLAYER *pl)
{
    int primary, secondary, third;
    char *name;
    int n;
    int ids[3];
    int ammo[3];
    WEAPONDEF *def;
    int id;
    int k;
    int i;
    WEAPON *w;
    int r;
    char *p, *end;

    primary = 0;
    secondary = 0;
    third = 0;
    k = 0;
    if (pl->bot) {
        memcpy(g_9f2f11, pl->unknownadb70, sizeof(g_9f2f11));
        *(int *)&g_9f2150 = pl->charid;
    }
    memset(ids, 0, sizeof(ids));
    for (n = 60, name = &pl->wpnames[0][1]; n; n--, name += 0x28) {
        if (!name[-1])
            continue;
        def = FindWeaponByName(name);
        if (!def)
            continue;
        id = FindWeaponIndex(name);
        if (!OBJ_FIELD(def, int, 0x28c))
            continue;
        switch (OBJ_FIELD(def, int, 0x288)) {
        case 1:
            if (!primary)
                primary = id;
            break;
        case 2:
            if (!secondary)
                secondary = id;
            break;
        case 0:
            if (!third)
                third = id;
            break;
        case 3:
            if (k >= 3)
                break;
            ids[k] = id;
            ammo[k] = AmmoCount(def->ammoclass, pl->obj);
            r = 0;
            if (def->ammoslot)
                r = GetSlotAmmo(def->ammoslot, pl->obj);
            else
                for (i = 0, w = pl->weapons[0]; i < 250; i++, w++)
                    if (w->def == def) {
                        r = w->rounds;
                        break;
                    }
            ammo[k] += r;
            k++;
            break;
        }
    }
    if (g_PlayerState.player && g_PlayerState.player == pl->obj) {
        def = WeaponDef(primary);
        if (def)
            g_PlayerState.unknown14c = def->slot * 25 + def->index;
        SelectWeaponId(g_PlayerState.unknown14c);
        SelectWeapon(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc));
        return;
    }
    p = g_ServerMsg.data;
    end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    PutChar(p, end, pl->charid);
    PutChar(p, end, primary);
    PutChar(p, end, secondary);
    PutChar(p, end, third);
    for (i = 0; i < 3; i++)
        PutChar(p, end, ids[i]);
    for (i = 0; i < 3; i++)
        PutChar(p, end, ammo[i]);
    g_ServerMsg.len = p - g_ServerMsg.data;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    ServerSend(0x57, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

extern "C" {
int GetCammo(char id, char attr);                            // 0x418f20 (chardefs.cpp)
void SetModelFns(void *model);                               // 0x414840 (animmap.c)
void SetNames(char *list, char *names);                      // 0x4da470 (menus.cpp)
void SlotsAmmo(WEAPON *slots, int *ammo, int mode);          // 0x4c94b0 (weapon.cpp)
int WeaponRounds(WEAPONDEF *def, int mode);                  // 0x4c9550 (weapon.cpp)
int SetWeaponAmmo(WEAPON *w, OBJECT *obj, int n);            // 0x4cd390 (weapon.cpp)
void ReloadWeapons(int *unused, WEAPON *slots, OBJECT *obj); // 0x4cd120 (weapon.cpp)
void SetSlotAmmo(int slot, OBJECT *obj, int n);              // 0x4cd420 (weapon.cpp)
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030 (weapon.cpp)
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list);  // 0x4c9160 (weapon.cpp)
}
extern int g_SideState[60];                                  // 0x9f316c (gameloop.cpp)

// near: registers (retail keeps 0 in esi, ours in edi) and the order of
// some blocks.
// 0x49ccb0: a player sets its loadout (msg: the class, six weapons and
// the rounds of the last three). The weapons that the class or the sides
// do not allow are removed. Then the weapons of the player are made again
// from the list, and the player gets its loadout (ServerSendLoadout).
void ServerLoadoutRequest(SVRPLAYER *pl, char *msg)
{
    int spectator;
    int rounds;
    int id;
    int len;
    int i;
    int n;
    int k;
    int count;
    int mask;
    int left;
    char *name;
    char *q;
    WEAPON *w;
    WEAPONDEF *def;
    OBJECT *obj;
    OBJDEF *od;
    char cls;
    char w1, w2, w3, w4, w5, w6;
    char a1, a2, a3;

    spectator = 0;
    rounds = 0;
    id = 0;
    len = 0;
    if (pl->state == 8) {
        if (!(pl->flags & 2) && !(pl->obj->flags & 0x1000000) && !g_9dae04) {
            ServerSendLoadout(pl);
            return;
        }
    } else if (!pl->obj)
        spectator = 1;
    pl->flags &= ~2;
    cls = MSGREAD(msg, char);
    w1 = MSGREAD(msg, char);
    w2 = MSGREAD(msg, char);
    w3 = MSGREAD(msg, char);
    w4 = MSGREAD(msg, char);
    w5 = MSGREAD(msg, char);
    w6 = MSGREAD(msg, char);
    a1 = MSGREAD(msg, char);
    a2 = MSGREAD(msg, char);
    a3 = MSGREAD(msg, char);
    MSGTRACE(msg);
    if (cls) {
        if (cls < 5 || cls > 12)
            goto done;
        pl->charid = cls;
        if (pl->obj)
            OBJ_FIELD(pl->obj, int, 0x244) = cls;
        obj = pl->obj;
        if (obj) {
            obj->used = FindObjDef(GetCammo(OBJ_FIELD(obj, unsigned char, 0x244), 10));
            od = (OBJDEF *)((char *)g_ObjDefs + obj->used * 0x7b8);
            obj->def = od;
            obj->model = OBJ_FIELD(od, MODEL *, 0xbc);
            obj->unknown2c = OBJ_FIELD(od, int, 0xc0);
            OBJ_FIELD(obj, int, 0x30) = OBJ_FIELD(od, int, 0xc4);
            SetModelFns(OBJ_FIELD(od, void *, 0xbc));
            SetModelFns(OBJ_FIELD(od, void *, 0xc8));
        }
    }
    if (pl->charid < 5 || pl->charid > 12) {
        pl->charid = 5;
        if (pl->obj)
            OBJ_FIELD(pl->obj, int, 0x244) = 5;
    }
    if (g_Multiplayer) {
        switch (pl->charid) {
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
        def = WeaponDef(w1);
        if (def && !(def->unknown2c & mask))
            w1 = 0;
        def = WeaponDef(w2);
        if (def && !(def->unknown2c & mask))
            w2 = 0;
        def = WeaponDef(w3);
        if (def && !(def->unknown2c & mask))
            w3 = 0;
        def = WeaponDef(w4);
        if (def && !(def->unknown2c & mask))
            w4 = 0;
        def = WeaponDef(w5);
        if (def && !(def->unknown2c & mask))
            w5 = 0;
        def = WeaponDef(w6);
        if (def && !(def->unknown2c & mask))
            w6 = 0;
        k = g_SideState[w1];
        if (!k || (k == 2 && !(pl->obj->flags & 0x1000000)))
            w1 = 0;
        k = g_SideState[w2];
        if (!k || (k == 2 && !(pl->obj->flags & 0x1000000)))
            w2 = 0;
        k = g_SideState[w3];
        if (!k || (k == 2 && !(pl->obj->flags & 0x1000000)))
            w3 = 0;
        k = g_SideState[w4];
        if (!k || (k == 2 && !(pl->obj->flags & 0x1000000)))
            w4 = 0;
        k = g_SideState[w5];
        if (!k || (k == 2 && !(pl->obj->flags & 0x1000000)))
            w5 = 0;
        k = g_SideState[w6];
        if (!k || (k == 2 && !(pl->obj->flags & 0x1000000)))
            w6 = 0;
    }
    memset(pl->wpnames, 0, sizeof(pl->wpnames));
    // Retail clears 0x258 bytes from +0xadb70 (server.h gives this field
    // 0x20 bytes: the fields after it are a part of the same block).
    memset(pl->unknownadb70, 0, 0x258);
    strcpy(&pl->wpnames[0][1], "WPN_KNIFE");
    pl->wpnames[0][0] = 1;
    n = 1;
    if (pl->charid == 6 || pl->charid == 10) {
        strcpy(&pl->wpnames[1][1], "WPN_MEDPACK");
        pl->wpnames[1][0] = 1;
        n = 2;
    }
    for (i = 0; i < 6; i++) {
        switch (i) {
        case 0:
            id = w1;
            break;
        case 1:
            id = w2;
            break;
        case 2:
            id = w3;
            break;
        case 3:
            id = w4;
            break;
        case 4:
            id = w5;
            break;
        case 5:
            id = w6;
            break;
        }
        if (id > 0 && (def = WeaponDef(id)) != 0) {
            strncpy(&pl->wpnames[n][1], def->name, 0x20);
            pl->wpnames[n][0] = 1;
            n++;
            if (OBJ_FIELD(def, int, 0x290)) {
                count = OBJ_FIELD(def, int, 0x290) + 1;
                for (k = 1; k < count; k++) {
                    def = WeaponDef(id + k);
                    if (def) {
                        strncpy(&pl->wpnames[n][1], def->name, 0x20);
                        pl->wpnames[n][0] = 1;
                        n++;
                    }
                }
            }
        }
    }
    for (left = n, name = &pl->wpnames[0][1]; left > 0; left--, name += 0x28) {
        if (!name[-1])
            continue;
        k = strlen(name) + 1;
        memcpy(&pl->unknownadb70[len], name, k);
        len += k;
    }
    SetNames(pl->wpnames[0], pl->unknownadb70);
    if (spectator)
        goto done;
    ClearWeapons(pl->weapons[0], pl->obj);
    LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
    SlotsAmmo(pl->weapons[0], pl->ammo, pl->charid);
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            id = w4;
            rounds = a1;
            break;
        case 1:
            id = w5;
            rounds = a2;
            break;
        case 2:
            id = w6;
            rounds = a3;
            break;
        }
        if (id > 0 && (def = WeaponDef(id)) != 0) {
            k = WeaponRounds(def, pl->charid);
            if (rounds > k)
                rounds = k;
            for (w = pl->weapons[0], k = 250; k; k--, w++)
                if (w->def == def)
                    SetWeaponAmmo(w, pl->obj, rounds);
        }
    }
    ReloadWeapons(pl->slotammo, pl->weapons[0], pl->obj);
    memset(pl->wpnames, 0, sizeof(pl->wpnames));
    for (q = pl->wpnames[0], w = pl->weapons[0], k = 250; k; k--, w++)
        if (w->def) {
            strncpy(q + 1, w->def->name, 0x20);
            q[0] = 1;
            q += 0x28;
        }
    ClearWeapons(pl->weapons[0], pl->obj);
    LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
    memset(pl->wpnames, 0, sizeof(pl->wpnames));
    for (q = pl->wpnames[0], w = pl->weapons[0], k = 250; k; k--, w++)
        if (w->def) {
            strncpy(q + 1, w->def->name, 0x20);
            q[0] = 1;
            q += 0x28;
        }
    for (name = &pl->wpnames[0][1], k = 60; k; k--, name += 0x28) {
        if (!name[-1])
            continue;
        def = WeaponDef(FindWeaponIndex(name));
        if (!def)
            continue;
        SetWeapon(&pl->weapons[def->slot][def->index], def, pl->obj);
        SetSlotAmmo(def->ammoslot, pl->obj, 0);
    }
    if (!pl->unknownada44) {
        SlotsAmmo(pl->weapons[0], pl->ammo, pl->charid);
        memset(pl->slotammo, 0, sizeof(pl->slotammo));
    }
    ReloadWeapons(pl->slotammo, pl->weapons[0], pl->obj);
    if (g_PlayerState.player == pl->obj && OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc))
        OBJ_FIELD(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc), int, 0x30) = 0;
done:
    ServerSendLoadout(pl);
}

// Sets the mark +0x24 of a list of kept packets.
inline void MarkFiles(CFileList *f)
{
    f->unknown24 = 1;
}

// 0x49d500: the filter of the packets from the player pl (as the client's
// ClientRecv 0x422a80). A packet starts with its sequence number and the
// number that the player acknowledges; sequence 0 lists the numbers that
// the player has lost. A packet that comes too early is kept in the files
// of the player. 1: the packet is handled.
// The end of the packet is a field (+8) of a local structure with a dead
// use of its address (as BuildObjectRange 0x49f560): retail reads it from
// its slot in each pass of the loop.
// near: registers and the order of loads (13 blocks). Retail stores
// net.time before it loads ack (a volatile store gives the order, but ack
// in edx, not eax); it loads g_9ed61c and g_9ed620 at other places in the
// two calls of NetDispatch.
int ServerPacket(SVRPLAYER *pl, char *msg, int len, unsigned int flags)
{
    char *p;
    struct {
        int unknown00;
        int unknown04;
        char *end;
        int unknown0c;
    } w;
    unsigned int seq;
    int ack;
    int lost;
    int found;
    unsigned int v;

    if (!msg || len < 8)
        return 0;
    w.end = msg + len;
    p = msg;
    seq = MSGREADU(p, unsigned int);
    ack = MSGREADU(p, int);
    MSGTRACE(&w);
    if (!seq && !(flags & 2)) {
        pl->acks++;
        found = 0;
        while (w.end - p > 0) {
            v = MSGREADU(p, unsigned int);
            if (!v)
                v = pl->net.unknown1c + 1;
            if (v == pl->net.unknown1c + 1)
                found = 1;
            ServerResendPacket(pl, v);
        }
        if (found)
            pl->net.unknown1c++;
        return 0;
    }
    lost = flags & 2;
    if (!lost && (flags & 0x10)) {
        if (seq <= (unsigned int)pl->net.unknown20)
            return 0;
        if (seq > (unsigned int)pl->net.unknown20 + 1) {
            if (!FindFile((CFileList *)pl->files, seq))
                AddFile((CFileList *)pl->files, seq, msg, len);
            MarkFiles((CFileList *)pl->files);
            if ((unsigned int)pl->net.unknown24 < seq) {
                NetDispatch(&pl->net, (MSGHANDLER **)g_9ed61c, g_9ed620, (MSGFUNC)Nothing, (DFINT)pl, p,
                            w.end - p, flags | 0x100);
                pl->net.unknown24 = seq;
            }
            return 0;
        }
    }
    pl->net.time = GetTickCount() + 10000;
    pl->net.Ack(ack);
    pl->net.unknown20 = seq;
    if (!lost) {
        CountReceived((NETCOUNTS *)pl->net.unknowna702c, len);
        if (g_9f2194)
            CountReceived(&g_7c6500, len);
    }
    pl->idle = 0;
    if ((unsigned int)pl->net.unknown24 >= seq)
        flags |= 0x200;
    else
        pl->net.unknown24 = seq;
    NetDispatch(&pl->net, (MSGHANDLER **)g_9ed61c, g_9ed620, (MSGFUNC)Nothing, (DFINT)pl, p, w.end - p, flags);
    ServerCheckSpeed(pl);
    return 1;
}

// 0x49d870: the message of an id and three flags.
int BuildPlayerFlags(char *buf, int size, short id, char a, char b, char c)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, id);
    PutChar(p, end, a);
    PutChar(p, end, b);
    PutChar(p, end, c);
    return p - buf;
}

// 0x49db60: the message of a place, a value and the name of rec.
int BuildNamed(char *buf, int size, int *v, short s, char *rec)
{
    char *p = buf;
    char *end = buf + size;

    PutInt(p, end, v[0]);
    PutInt(p, end, v[1]);
    PutInt(p, end, v[2]);
    PutShort(p, end, s);
    PutText(p, end, rec + 4);
    return p - buf;
}

// Copies n bytes of src to p if they fit before end; moves p past them.
inline void PutData(char *&p, char *end, char *src, int n)
{
    if (end - p >= n) {
        memcpy(p, src, n);
        p += n;
    }
}

extern int g_NumObjects2;                                    // 0x683f14
extern OBJECT *g_Objects2;                                   // 0x715908

// 0x49df60: the message of the next (at most 8) objects of the second
// list for the player pl, from its index +0x68f4: the first index and the
// count, then for each object its kind (0: none), its place, its yaw and
// pitch (16 bits), its flags with the state of its doors (bit n: the door
// n is opening or open), its side and four other bytes.
// near: retail keeps the count in a stack slot (-4) and in edi, the index
// of the loop in the slot of size, and loads buf again at the end; ours
// keeps buf in edi and the index in a local slot (a frame of 0x1c, retail
// 0x18). The end is in the local structure of 0x10 bytes (retail's slot
// -0x10), as in BuildObjectRange 0x49f560; a dead use of its address and a
// local for pl->unknown68f4 do not change the registers.
int BuildObjectStates(char *buf, int size, SVRPLAYER *pl)
{
    int n;
    int i;
    int j;
    int nd;
    unsigned int flags;
    char *p;
    struct {
        int unknown00;
        int unknown04;
        char *end;
        int unknown0c;
    } w;
    OBJECT *obj;
    DOOR *d;

    n = g_NumObjects2 - pl->unknown68f4;
    if (n > 8)
        n = 8;
    p = buf;
    w.end = buf + size;
    PutShort(p, w.end, pl->unknown68f4);
    PutShort(p, w.end, n);
    for (i = 0; i < n; i++) {
        obj = &g_Objects2[pl->unknown68f4 + i];
        if (obj->used && obj->def) {
            PutShort(p, w.end, obj->def->kind);
            PutInt(p, w.end, obj->pos.x);
            PutInt(p, w.end, obj->pos.y);
            PutInt(p, w.end, obj->pos.z);
            PutShort(p, w.end, (unsigned int)obj->yaw >> 16);
            PutShort(p, w.end, (unsigned int)obj->pitch >> 16);
            flags = OBJ_FIELD(obj, unsigned int, 0x104);
            if (obj->def->flags & 0x80) {
                nd = obj->def->numdoors;
                d = &g_Doors[obj->firstdoor];
                for (j = 1; j <= nd; j++, d++) {
                    if (d->state == 2 || d->state == 1)
                        flags |= 1 << j;
                    else
                        flags &= ~(1 << j);
                }
            }
            PutInt(p, w.end, flags);
            PutChar(p, w.end, obj->side);
            PutChar(p, w.end, obj->flags);
            PutChar(p, w.end, OBJ_FIELD(obj, char, 0xe6));
            PutChar(p, w.end, OBJ_FIELD(obj, char, 0x285));
            PutChar(p, w.end, OBJ_FIELD(obj, char, 0x284));
        } else
            PutShort(p, w.end, 0);
    }
    pl->unknown68f4 += n;
    return p - buf;
}

// 0x49e130: a coded block (BuildRoundData) as the message.
// near: retail loads len into ecx (the count of the copy) and copies it to
// eax; ours the reverse (PutData written out, len <= end - p, a copy of
// len and an unsigned count do not change it).
int BuildCoded(char *buf, int size, int a, int b)
{
    char *p = buf;
    char *end = buf + size;
    char tmp[0x400];
    int len;

    MSGTRACE(end);
    if (BuildRoundData(a, tmp, sizeof(tmp), b, &len) >= 0)
        PutData(p, end, tmp, len);
    return p - buf;
}

// 0x49e260: the message of a text, a place and a value. Retail does not
// inline it into ServerPlayerTextPlace 0x49bca0.
#pragma auto_inline(off)
int BuildTextPlace(char *buf, int size, char *text, int x, int y, int z, int s)
{
    char *end = buf + size;
    char *p = buf;

    PutText(p, end, text);
    PutInt(p, end, x);
    PutInt(p, end, y);
    PutInt(p, end, z);
    PutShort(p, end, s);
    return p - buf;
}
#pragma auto_inline(on)

// 0x49e2e0: the message of an object, a value and the place of the
// object.
int BuildObjectPlace(char *buf, int size, OBJECT *obj, short s)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutShort(p, end, s);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutInt(p, end, obj->angle.x);
    PutInt(p, end, obj->angle.y);
    PutInt(p, end, obj->angle.z);
    return p - buf;
}

// 0x49f920: the message of an object and four flags.
int BuildObjFlags(char *buf, int size, OBJECT *obj, char a, char b, char c, char d)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutChar(p, end, a);
    PutChar(p, end, b);
    PutChar(p, end, c);
    PutChar(p, end, d);
    return p - buf;
}

// 0x49fa60: the id and the score of each player in the game.
int BuildScores(char *buf, int size)
{
    char *end = buf + size;
    char *p = buf;
    SVRPLAYER *pl = g_Server->players;
    int i;

    for (i = 0; i < g_Server->count; i++, pl++)
        if (pl->used && pl->state == 8) {
            PutChar(p, end, (char)pl->id);
            PutShort(p, end, pl->score);
        }
    return p - buf;
}

// 0x49fad0: the data of the server (g_ServerLock2) from from, at most
// 200 bytes.
int BuildData(char *buf, int size, int from)
{
    char *p;
    char *end;
    int n;
    int start;

    start = from;
    if (from < 0)
        start = 0;
    else if (from > g_ServerLock2.Length())
        start = g_ServerLock2.Length();
    n = g_ServerLock2.Length() - start;
    if (n > 200)
        n = 200;
    p = buf;
    end = buf + size;
    PutInt(p, end, g_9ed5d8);
    if ((p += sizeof(int)) >= end)
        g_ServerLock2.Length();
    else
        ((int *)p)[-1] = g_ServerLock2.Length();
    PutInt(p, end, start);
    if (n > 0)
        PutData(p, end, g_ServerLock2.Data() + start, n);
    return p - buf;
}

// 0x49fbb0: the description of the session from from, at most 200 bytes.
int BuildSession(char *buf, int size, int from)
{
    char *p;
    char *end;
    int n;
    int start;

    start = from;
    if (from < 0)
        start = 0;
    else if ((unsigned int)from > sizeof(g_Session))
        start = sizeof(g_Session);
    n = sizeof(g_Session) - start;
    if (n > 200)
        n = 200;
    p = buf;
    end = buf + size;
    MSGTRACE(end);
    PutInt(p, end, g_9ed5dc);
    PutInt(p, end, sizeof(g_Session));
    PutInt(p, end, start);
    if (n > 0)
        PutData(p, end, (char *)&g_Session + start, n);
    return p - buf;
}

// 0x49fc50: the time, two values and random bytes to the length n.
// A value that is a call is computed also when it does not fit (retail
// calls GetTickCount and rand in both branches of the bound test).
int BuildRandom(char *buf, int size, DFINT unused, int a, int n, int b)
{
    char *p = buf;
    char *end = buf + size;
    int i;

    if ((p += sizeof(int)) >= end)
        GetTickCount();
    else
        ((int *)p)[-1] = GetTickCount();
    PutInt(p, end, a);
    PutInt(p, end, b);
    i = p - buf;
    if (i < n) {
        i = n - i;
        do {
            if (++p >= end)
                rand();
            else
                p[-1] = rand() >> 3;
        } while (--i);
    }
    return p - buf;
}

// 0x49e1a0: the message of a record (0x29 bytes).
int BuildRecord(char *buf, int size, char *rec)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, OBJ_FIELD(rec, char, 0x26));
    PutChar(p, end, OBJ_FIELD(rec, char, 0x1c));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x20));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x08));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x0c));
    PutInt(p, end, OBJ_FIELD(rec, int, 0x10));
    PutShort(p, end, OBJ_FIELD(rec, int, 0x14) >> 16);
    PutShort(p, end, OBJ_FIELD(rec, int, 0x18) >> 16);
    PutShort(p, end, OBJ_FIELD(rec, short, 0x04));
    PutShort(p, end, OBJ_FIELD(rec, short, 0x24));
    PutChar(p, end, OBJ_FIELD(rec, char, 0x27));
    PutChar(p, end, OBJ_FIELD(rec, char, 0x28));
    return p - buf;
}

#pragma auto_inline(off)
// The statistics of a player (PLAYERSTATS at +0xada8c).
#define PLSTATS(pl) ((PLAYERSTATS *)&(pl)->unknownada8c)

// Writes the low word of the int v at p if it fits before end; moves p
// past it.
inline void PutShortInt(char *&p, char *end, int v)
{
    p += sizeof(short);
    if (p < end)
        ((short *)p)[-1] = v;
}

// 0x49e980: the statistics of the end of the game for the player pl: the
// team that won, the two scores, the side, the place of pl in the list,
// its names, its score and 28 values of its statistics, a rate (16.16).
// The values of the statistics are written through PutShortInt (retail
// loads each as a dword and stores its low word).
int BuildGameStats(char *buf, int size, SVRPLAYER *pl)
{
    OBJECT *obj = pl->obj;
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, g_GameStats.winner);
    PutShort(p, end, g_GameStats.bluescore);
    PutShort(p, end, g_GameStats.redscore);
    if (obj)
        PutChar(p, end, obj->side);
    else
        PutChar(p, end, pl->team);
    {
        int idx = -1;
        int i;

        for (i = 0; i < g_GameStats.numplayers; i++)
            if (g_GameStats.players[i].id == pl->id)
                idx = i;
        PutChar(p, end, idx);
    }
    PutText(p, end, pl->name);
    PutText(p, end, pl->unknownad9cc);
    if (obj)
        PutChar(p, end, obj->side);
    else
        PutChar(p, end, pl->team);
    if ((p += 2) >= end)
        PLSTATS(pl)->Get(g_GameType, pl->points);
    else
        ((short *)p)[-1] = PLSTATS(pl)->Get(g_GameType, pl->points);
    PutShortInt(p, end, PLSTATS(pl)->stat[0]);
    PutShortInt(p, end, PLSTATS(pl)->stat[1]);
    PutShortInt(p, end, PLSTATS(pl)->stat[2]);
    PutShortInt(p, end, PLSTATS(pl)->stat[3]);
    PutShortInt(p, end, PLSTATS(pl)->stat[4]);
    PutShortInt(p, end, PLSTATS(pl)->stat[5]);
    PutShortInt(p, end, PLSTATS(pl)->stat[6]);
    PutShortInt(p, end, PLSTATS(pl)->stat[7]);
    PutShortInt(p, end, PLSTATS(pl)->stat[8]);
    PutShortInt(p, end, PLSTATS(pl)->stat[9]);
    PutShortInt(p, end, PLSTATS(pl)->stat[10]);
    PutShortInt(p, end, PLSTATS(pl)->stat[11]);
    PutShortInt(p, end, PLSTATS(pl)->stat[12]);
    PutShortInt(p, end, PLSTATS(pl)->stat[13]);
    PutShortInt(p, end, PLSTATS(pl)->stat[14]);
    PutShortInt(p, end, PLSTATS(pl)->stat[15]);
    PutShortInt(p, end, PLSTATS(pl)->stat[17]);
    PutShortInt(p, end, PLSTATS(pl)->stat[18]);
    PutShortInt(p, end, PLSTATS(pl)->stat[19]);
    PutShortInt(p, end, PLSTATS(pl)->stat[20]);
    PutShortInt(p, end, PLSTATS(pl)->stat[21]);
    PutShortInt(p, end, PLSTATS(pl)->stat[22]);
    PutShortInt(p, end, PLSTATS(pl)->stat[23]);
    PutShortInt(p, end, PLSTATS(pl)->stat[24]);
    PutShortInt(p, end, PLSTATS(pl)->stat[25]);
    PutShortInt(p, end, PLSTATS(pl)->stat[26]);
    PutShortInt(p, end, PLSTATS(pl)->stat[27]);
    PutShortInt(p, end, PLSTATS(pl)->stat[28]);
    {
        int rate;

        if (PLSTATS(pl)->stat[2])
            rate = FixedDiv(PLSTATS(pl)->stat[10], PLSTATS(pl)->stat[2]);
        else
            rate = -1;
        PutShortInt(p, end, rate);
    }
    return p - buf;
}

// 0x49ed10: the message of three flags and a place (16.16, as shorts).
// Retail does not inline it into ServerMuteRequest 0x49b750.
int BuildFlagsPlace(char *buf, int size, char a, char b, char c, int x, int z)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, a);
    PutChar(p, end, b);
    PutChar(p, end, c);
    PutShort(p, end, x >> 16);
    PutShort(p, end, z >> 16);
    return p - buf;
}
#pragma auto_inline(on)

// 0x49ed70: the message of n and, if n > 0, four values of the player pl,
// its id and the number of the players.
int BuildPlayerPlace(char *buf, int size, int n, SVRPLAYER *pl)
{
    char *p = buf;
    char *end = buf + size;
    char count;

    PutInt(p, end, n);
    if (n > 0) {
        PutInt(p, end, pl->unknownada7c[0]);
        PutInt(p, end, pl->unknownada7c[1]);
        PutInt(p, end, pl->unknownada7c[2]);
        PutInt(p, end, pl->unknownada7c[3]);
        PutChar(p, end, g_9f217c);
        PutChar(p, end, (char)pl->id);
        count = g_MaxPlayers;
        if (count > g_Server->count)
            count = g_Server->count;
        PutChar(p, end, count);
    }
    return p - buf;
}

// 0x49ee10: the message of two flags, an object (-1: none) and a place
// (v, its z moved by dz) with an angle.
int BuildHitMsg(char *buf, int size, char a, unsigned char b, OBJECT *obj, int *v, int dz)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, a);
    PutChar(p, end, b);
    if (obj)
        PutShort(p, end, OBJINDEX(obj));
    else
        PutShort(p, end, -1);
    if (v) {
        PutInt(p, end, v[0]);
        PutInt(p, end, v[1]);
        PutInt(p, end, v[2] + dz);
        PutShort(p, end, (unsigned int)v[3] >> 16);
    } else {
        PutInt(p, end, 0);
        PutInt(p, end, 0);
        PutInt(p, end, dz);
        PutShort(p, end, 0);
    }
    return p - buf;
}

// 0x49eef0: the message of an object, a flag, its place and the objects
// that it is attached to (their numbers + 1, 0: none).
int BuildObjectLinks(char *buf, int size, int a, OBJECT *obj)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutChar(p, end, a);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    if (obj->unknown134)
        PutShort(p, end, OBJINDEX(obj->unknown134) + 1);
    else
        PutShort(p, end, 0);
    if (obj->carrier)
        PutShort(p, end, OBJINDEX(obj->carrier) + 1);
    else
        PutShort(p, end, 0);
    return p - buf;
}

// Retail calls BuildTextVector (ServerMedicRequest): the larger source
// of retail is not known.
#pragma auto_inline(off)
// 0x49f100: the message of a kind, a text and (kind 1) a place.
int BuildTextVector(char *buf, int size, int kind, char *text, int *v)
{
    char *p = buf;
    char *end = buf + size;

    PutChar(p, end, kind);
    PutText(p, end, text);
    if (kind == 1) {
        PutShort(p, end, v[0] >> 16);
        PutShort(p, end, v[1] >> 16);
        PutShort(p, end, v[2] >> 16);
    }
    return p - buf;
}
#pragma auto_inline(on)

// 0x49efd0: the settings of the game.
int BuildSettings(char *buf, int size)
{
    char *p = buf;
    char *end = buf + size;

    PutInt(p, end, g_9f21b4);
    PutInt(p, end, g_9f21b8);
    PutInt(p, end, g_9f219c);
    PutInt(p, end, g_GameType);
    PutInt(p, end, g_9f21a8);
    PutInt(p, end, g_9f21ac);
    PutInt(p, end, g_9f21bc);
    PutInt(p, end, g_9f21d0);
    PutInt(p, end, g_9f21d4);
    PutInt(p, end, g_9f21d8);
    PutChar(p, end, g_SvrAirCfg[0]);
    PutChar(p, end, g_SvrAirCfg[1]);
    PutChar(p, end, g_SvrAirCfg[2]);
    PutChar(p, end, g_SvrAirCfg[3]);
    PutChar(p, end, g_SvrAirCfg[4]);
    PutChar(p, end, g_SvrAirCfg[5]);
    PutChar(p, end, g_SvrAirCfg[6]);
    PutChar(p, end, g_9f217c);
    return p - buf;
}

// 0x49f560: the numbers of the objects (at most 33) from i whose value
// +0x294 is in lo..hi and that are destroyed; the first short is the
// number after the last one.
// Retail has a frame of 0x10 bytes and uses only the slot at -8 (the end
// of the buffer, which it loads again in each pass although ebx is free):
// the end is a field of a local structure of 0x10 bytes (its other fields
// are not known).
int BuildObjectRange(char *buf, int size, unsigned int lo, unsigned int hi, int i)
{
    char *p;
    struct {
        int unknown00;
        int unknown04;
        char *end;
        int unknown0c;
    } w;
    OBJECT *obj;
    unsigned int v;
    int n;
    int cur = i;

    if (i < 0)
        return 0;
    if (i > 0xa5f)
        return 0;
    p = buf;
    w.end = buf + size;
    p += 2;
    n = 0;
    while (cur <= 0xa5f) {
        obj = &g_Objects[cur];
        v = OBJ_FIELD(obj, unsigned int, 0x294);
        if (v < lo || v > hi || !obj->used || !obj->def || (obj->flags & 1)
            || (!(obj->flags & 0xc) && obj->health > 0)) {
            cur++;
            continue;
        }
        PutShort(p, w.end, cur);
        n++;
        cur++;
        if (n > 0x20)
            break;
    }
    *(short *)buf = cur;
    return p - buf;
}

// 0x49bca0: a text of a player with a place, to its team (id -1) or to
// the player id of its team (message 0x30 to the players in the states 8,
// 9 that do not mute it).
// near: retail keeps text in edx and y in ebx (registers), and reads x, y
// and z each with its own add. Tried: MSGREADU, MSGTRACE after each read,
// no MSGTRACE after the id or the text, other names for text.
void ServerPlayerTextPlace(SVRPLAYER *pl, char *msg)
{
    SVRPLAYER *to;
    char *text;
    short id;
    int x, y, z;
    char *p = msg;

    id = MSGREAD(p, short);
    MSGTRACE(p);
    text = p;
    p += strlen(p) + 1;
    MSGTRACE(p);
    x = MSGREAD(p, int);
    y = MSGREAD(p, int);
    z = MSGREAD(p, int);
    
    if (id == -1) {
        g_SendFlags = SEND_STATE89 | SEND_TEAM | SEND_NOTMASK;
        g_SendTeam = pl->team;
    } else {
        to = PlayerAt(id);
        if (!to || !to->used)
            return;
        g_SendFlags = SEND_PLAYER | SEND_STATE89 | SEND_TEAM | SEND_NOTMASK;
        g_SendTeam = pl->team;
        g_SendPlayer = to;
    }
    g_SendMaskIndex = pl->id;
    g_SendMask = 2;
    g_ServerMsg.len = BuildTextPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), text, x, y, z, pl->id);
    ServerSend(0x30, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    MSGTRACE(p);
}

extern "C" char g_NoText[];                                  // 0x71e014

extern "C" {
int WeaponCount(void);                                       // 0x4ca980 (weapon.cpp)
unsigned int WeaponDefCrc(int i);                            // 0x4ca990 (weapon.cpp)
int ext_Call(int a, int b, int c);                           // 0x56f1f0 (nlib.h)
}

// 0x49b850: the answer of a player to the CRC check of the weapon
// definition msg[0] (-1: the count of the definitions), coded with the key
// of the check. A wrong answer of a human player goes to the punt log
// ("GCRC"), counts as a cheat (0x15) and kicks the player.
// near: registers (retail tests the time buffer of PuntLog in ecx, ours
// in eax; an early return or a nested if does not change it).
void ServerCrcCheck(SVRPLAYER *pl, char *msg)
{
    int i = MSGREAD(msg, char);
    int crc = MSGREAD(msg, int);
    unsigned int want;
    int id;

    if (i == -1)
        want = WeaponCount();
    else
        want = WeaponDefCrc(i);
    want ^= pl->checkkey;
    if (want != crc && !pl->bot && !pl->unknownade0b && !pl->unknownad9fc) {
        PuntLog(pl, "GCRC", g_NoText);
        id = pl->id;
        ServerCheat(id, 0x15, crc, want);
        ServerKick(id);
        if (pl && pl->used && !pl->bot && !pl->unknownade09)
            ext_Call(pl->netconn, 0x15, 0);
    }
}

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern int g_NumAmmoDefs;                                    // 0x683eec
extern "C" unsigned int Crc32(char *p, int n);               // 0x4c6010 (tokfile.cpp)

// 0x49ba00: the answer of a player to the CRC check of the ammunition
// definition msg[0], coded with the key of the weapons. The CRC is of the
// definition without its three pointers. A wrong answer of a human player
// goes to the punt log ("ACRC").
// A retail bug: the text of the failure is made but not written.
void ServerAmmoCrcCheck(SVRPLAYER *pl, char *msg)
{
    char *p = msg;
    int i;
    unsigned int crc;
    DFINT a, b, c;
    unsigned int want;
    char text[0x200];

    i = MSGREAD(p, char);
    crc = MSGREAD(p, unsigned int);
    MSGTRACE(p);
    if (i < 0 || i >= g_NumAmmoDefs)
        return;
    a = g_AmmoDefs[i].unknown50;
    b = g_AmmoDefs[i].unknown5c;
    c = (DFINT)g_AmmoDefs[i].effects;
    g_AmmoDefs[i].unknown50 = 0;
    g_AmmoDefs[i].unknown5c = 0;
    g_AmmoDefs[i].effects = 0;
    want = Crc32((char *)&g_AmmoDefs[i], sizeof(AMMODEF));
    g_AmmoDefs[i].unknown50 = a;
    g_AmmoDefs[i].unknown5c = b;
    g_AmmoDefs[i].effects = (AMMOEFFECT *)c;
    want ^= pl->weaponkey;
    if (want == crc || pl->bot || pl->unknownade0b || pl->unknownad9fc)
        return;
    sprintf(text, "AmmoCRC crc failed i=%ld, c=$%8.8lx ret=$%8.8lx ck=$%8.8lx", i, want, crc, pl->weaponkey);
    PuntLog(pl, "ACRC", g_NoText);
}

// 0x49bbf0: the name of a player to its team (message 0x2e to the players
// of the team in the states 8, 9).
void ServerPlayerName(SVRPLAYER *pl, char *name)
{
    char *nick = pl->nick;
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    if (nick)
        StrCopy(nick, name, 0x20);
    g_SendFlags = SEND_TEAM | SEND_STATE89;
    g_SendTeam = pl->team;
    PutShort(p, end, OBJINDEX(pl->obj));
    PutText(p, end, nick);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x2e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49b750: a player mutes (bit 1) or unmutes another player (bit 2:
// the voice); the answer is message 0x19.
void ServerMuteRequest(SVRPLAYER *pl, char *msg)
{
    char *p = msg;
    int i = MSGREAD(p, char);
    int b = MSGREAD(p, unsigned char);
    SVRPLAYER *other;
    int id;
    int kind;
    unsigned char m;

    MSGTRACE(p);
    if (i < 0 || i >= g_Server->count)
        return;
    other = &g_Server->players[i];
    if (!other || !other->used)
        return;
    id = other->obj - g_Objects;
    if (other->bot) {
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x1f, id, 0, 0, 0);
        ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    } else {
        m = pl->masks[i] ^= b;
        switch (b) {
        case 1:
            kind = (m & 1) ? 0x1b : 0x1c;
            break;
        case 2:
            kind = (m & 2) ? 0x1d : 0x1e;
            break;
        default:
            return;
        }
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), kind, id, 0, 0, 0);
        ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// The reader of a message: its data, its length, its end and the place of
// the next read (as ROUNDDATA, novaworld.cpp).
struct MSGREADER {
    char *data;
    int len;
    char *end;
    char *cur;
};

// The ban list (novaworld.cpp's list of names with values, NAMELIST of
// world.h; serverstat.cpp defines g_BanList as a BANLIST).
struct BANLIST;

extern "C" {
int SplitArgs(char *text, char *buf, char **argv);           // 0x431b70 (netmsg.cpp)
int SameWord(char *a, char *b);                              // 0x431c10 (netmsg.cpp)
int BuildCharText(char *buf, int size, char c, char *s);     // 0x4230d0 (clientmsg.cpp)
void *NameValueAdd(BANLIST *list, char *name, char *value);  // 0x4861c0 (novaworld.cpp)
void NameValueRemove(void **pnode);                          // 0x4862e0 (novaworld.cpp)
void *NameValueFind(BANLIST *list, char *name);              // 0x486340 (novaworld.cpp)
}
extern "C" void UnitDisband(UNIT *unit);                     // 0x4b29d0 (units.cpp)
extern UNITLIST *g_Units;                                    // 0x9ed6b4
extern BANLIST *g_BanList;                                   // 0x9ed5d4 (serverstat.cpp)

// A text of the kind 3 to the player pl (message 0xf), through the text
// buffer b of the caller.
#define TEXTTOPLAYER(pl, text) \
    if (g_IsHost && (text) && strlen(text)) { \
        g_SendFlags = SEND_PLAYER; \
        g_SendPlayer = pl; \
        ReaderInit((MSGREADER *)&b, g_ServerMsg.data, sizeof(g_ServerMsg.data)); \
        if (++b.cur < b.end) \
            b.cur[-1] = 3; \
        TextBufAdd(&b, text); \
        g_ServerMsg.len = b.cur - b.start; \
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len); \
    }

// The answer to a command: a text of the kind 3 to the player pl, or a
// report of the host when pl is 0.
#define COMMANDREPLY(pl, text) \
    if (g_IsHost && (text) && strlen(text)) { \
        if (pl) { \
            g_SendFlags = SEND_PLAYER; \
            g_SendPlayer = pl; \
            ReaderInit((MSGREADER *)&b, g_ServerMsg.data, sizeof(g_ServerMsg.data)); \
            if (++b.cur < b.end) \
                b.cur[-1] = 3; \
            TextBufAdd(&b, text); \
            g_ServerMsg.len = b.cur - b.start; \
            ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len); \
        } else \
            Report(text, g_ReportColor, 0x3a2); \
    }

// A text of the kind kind to the player pl (message 0xf).
static inline void CharTextTo(SVRPLAYER *pl, char kind, char *text)
{
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildCharText(g_ServerMsg.data, sizeof(g_ServerMsg.data), kind, text);
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
}

// A text of the kind 3 to the player pl, if there is a text.
static inline void BanReply(SVRPLAYER *pl, char *text)
{
    if (g_IsHost && text && strlen(text))
        CharTextTo(pl, 3, text);
}

// The unit of the player pl, or 0.
#define PLAYERUNIT(pl) ((pl)->unknownadde0 ? *(UNIT **)(pl)->unknownadde0 : 0)

// near: VC6 joins more of the tails of the answers than retail (282 bytes
// less), and the order of some blocks.
// 0x4a0670: a command of the console of the player pl (0: the host): WHOIS
// [n]; the commands of the units (UNITHELP, SHOWUNIT, SHOWUNITS,
// CREATEUNIT, JOINUNIT, LEAVEUNIT, GRANTUNITENTRY, DISBANUNIT, UNITCHAT);
// BAN n and UNBAN n (the ban list of the PCIDs); PUNT ALL or PUNT n (the
// host only). It returns 0 when the text is not a command of the server.
int ServerCommand(SVRPLAYER *pl, char *text)
{
    TEXTBUF b;
    char *argv[64];
    char bantext[0x200];
    char msg[0x400];
    char unittext[0x400];
    char text2[0x400];
    char helptext[0x400];
    char args[0x800];
    int argc;
    int n;
    SVRPLAYER *q;
    UNIT *unit;
    UNITNODE *node;
    void *ban;
    char *p;
    int i;

    if (!text)
        return 0;
    argc = SplitArgs(text, args, argv);
    if (argc < 1)
        return 0;
    if (SameWord(argv[0], "WHOIS")) {
        if (argc == 2) {
            n = atol(argv[1]);
            if (n < 0 || n > g_Server->count) {
                sprintf(msg, "Player number %ld out of range.", n);
                COMMANDREPLY(pl, msg);
                return 1;
            }
            q = PlayerAt(n);
            if (!q) {
                sprintf(msg, "Player number %ld doesn't exist.", n);
                COMMANDREPLY(pl, msg);
                return 1;
            }
        } else {
            q = pl;
            if (!q)
                return 1;
        }
        if (!q->used) {
            sprintf(msg, "Player number %ld not used.", q->id);
            COMMANDREPLY(pl, msg);
            return 1;
        }
        sprintf(msg, "Player #%ld = \"%s\"", q->id, q->name);
        if (q->pcid[0]) {
            sprintf(text2, ", pcid=\"%s\"", q->pcid);
            strcat(msg, text2);
        }
        strcat(msg, ".");
        COMMANDREPLY(pl, msg);
        return 1;
    }
    if (pl && g_Units) {
        if (SameWord(argv[0], "UNITHELP")) {
            sprintf(helptext, "Unit commands:");
            CharTextTo(pl, 8, helptext);
            sprintf(helptext, "  UNITHELP, SHOWUNIT, SHOWUNITS, CREATEUNIT <name>, JOINUNIT, JOINUNIT <unit #>");
            SendTextToPlayer(pl, helptext);
            sprintf(helptext, "  LEAVEUNIT, GRANTEUNITENTRY, GRANTUNITENTRY <player #>");
            SendTextToPlayer(pl, helptext);
            sprintf(helptext, "  DISBANUNIT, UNITCHAT <chat msg>");
            SendTextToPlayer(pl, helptext);
            return 1;
        }
        if (SameWord(argv[0], "SHOWUNIT")) {
            if (!pl->unknownadde0) {
                sprintf(text2, "You do not belong to a unit.");
                SendTextToPlayer(pl, text2);
                return 1;
            }
            unit = PLAYERUNIT(pl);
            sprintf(unittext, "Unit (#%ld): \"%s\" (%ld member(s))", unit->id, unit->name, unit->count);
            CharTextTo(pl, 8, unittext);
            for (node = unit->head; node; node = node->next) {
                sprintf(unittext, "  (%ld) %s", ((SVRPLAYER *)node->obj)->id, ((SVRPLAYER *)node->obj)->name);
                SendTextToPlayer(pl, unittext);
            }
            return 1;
        }
        if (SameWord(argv[0], "SHOWUNITS")) {
            ListUnits(pl);
            return 1;
        }
        if (SameWord(argv[0], "CREATEUNIT")) {
            if (argc == 1) {
                sprintf(helptext, "Usage:  CREATEUNIT <name>");
                CharTextTo(pl, 8, helptext);
                return 1;
            }
            UnitCreate(pl, argv[1]);
            return 1;
        }
        if (SameWord(argv[0], "JOINUNIT")) {
            if (argc == 1) {
                if (pl->unknownadde8) {
                    UnitJoin(pl, (UNIT *)pl->unknownadde8);
                    return 1;
                }
                sprintf(helptext, "Nobody has requested you to join their unit yet.");
                CharTextTo(pl, 8, helptext);
                return 1;
            }
            n = atol(argv[1]);
            unit = 0;
            if (g_Units)
                for (unit = g_Units->head; unit; unit = unit->next)
                    if (unit->id == n)
                        break;
            if (!unit) {
                sprintf(helptext, "Unit #%ld doesn't exist.", n);
                SendTextToPlayer(pl, helptext);
                return 1;
            }
            pl->unknownadde4 = (DFINT)unit;
            if (unit == (UNIT *)pl->unknownadde8) {
                UnitJoin(pl, unit);
                return 1;
            }
            sprintf(helptext, "Player #%ld \"%s\" wishes to join your unit.", pl->id, pl->name);
            SendTextToKey((DFINT)unit, helptext);
            pl->unknownaddec = 0x3c;
            return 1;
        }
        if (SameWord(argv[0], "LEAVEUNIT")) {
            node = (UNITNODE *)pl->unknownadde0;
            if (!node) {
                sprintf(text2, "You do not belong to a unit.");
                SendTextToPlayer(pl, text2);
                return 1;
            }
            unit = node->unit;
            sprintf(msg, "Player #%ld \"%s\" has left unit #%ld \"%s\".", pl->id, pl->name, unit->id, unit->name);
            g_SendFlags = SEND_STATE89 | SEND_TEAM;
            g_SendTeam = unit->kind;
            g_ServerMsg.len = BuildCharText(g_ServerMsg.data, sizeof(g_ServerMsg.data), 8, msg);
            ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
            UnitRemove(&node);
            pl->unknownadde0 = 0;
            if (!unit->count)
                UnitDisband(unit);
            return 1;
        }
        if (SameWord(argv[0], "GRANTUNITENTRY")) {
            if (argc == 1) {
                if (!pl->unknownadde0) {
                    sprintf(text2, "You do not belong to a unit.");
                    SendTextToPlayer(pl, text2);
                    return 1;
                }
                unit = PLAYERUNIT(pl);
                for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++)
                    if (q->used && (UNIT *)q->unknownadde4 == unit && PLAYERUNIT(q) != unit)
                        UnitJoin(q, unit);
                return 1;
            }
            UnitInvite(pl, atol(argv[1]));
            return 1;
        }
        if (SameWord(argv[0], "DISBANUNIT")) {
            if (!pl->unknownadde0) {
                sprintf(text2, "You do not belong to a unit.");
                SendTextToPlayer(pl, text2);
                return 1;
            }
            UnitDisband(PLAYERUNIT(pl));
            return 1;
        }
        if (SameWord(argv[0], "UNITCHAT")) {
            if (!g_Units)
                return 1;
            if (!pl->unknownadde0) {
                sprintf(msg, "You do not belong to a unit.");
                COMMANDREPLY(pl, msg);
                return 1;
            }
            for (p = text; *p != ' ' && *p; p++)
                ;
            while (*p == ' ')
                p++;
            sprintf(text2, "%s: %s", pl->name, p);
            if (pl->unknownadde0)
                SendTextToKey(*pl->unknownadde0, text2);
            return 1;
        }
    }
    if (argc > 1) {
        if (SameWord(argv[0], "BAN")) {
            if (pl && !pl->bot)
                return 1;
            if (!g_BanList)
                return 1;
            n = atol(argv[1]);
            if (n < 0 || n > g_Server->count) {
                sprintf(bantext, "Player number %ld out of range.", n);
                TEXTTOPLAYER(pl, bantext);
                return 1;
            }
            q = PlayerAt(n);
            if (!q) {
                sprintf(bantext, "Player #%ld doesn't exist.", n);
                TEXTTOPLAYER(pl, bantext);
                return 1;
            }
            if (!q->used)
                sprintf(bantext, "Player #%ld not used.", n);
            else if (q->bot)
                sprintf(bantext, "Cannot BAN the host player.");
            else if (!q->pcid[0])
                sprintf(bantext, "Player #%ld \"%s\" doesn't have a PCID.", n, q->name);
            else {
                if (!NameValueAdd(g_BanList, q->pcid, q->name))
                    return 1;
                ((NAMELIST *)g_BanList)->Save("banlist.txt");
                sprintf(bantext, "Banned Player #%ld \"%s\".", n, q->name);
            }
            BanReply(pl, bantext);
            return 1;
        }
        if (SameWord(argv[0], "UNBAN")) {
            if (pl && !pl->bot)
                return 1;
            if (!g_BanList)
                return 1;
            n = atol(argv[1]);
            if (n < 0 || n > g_Server->count) {
                sprintf(bantext, "Player #%ld out of range.", n);
                BanReply(pl, bantext);
                return 1;
            }
            q = PlayerAt(n);
            if (!q)
                sprintf(bantext, "Player #%ld doesn't exist.", n);
            else if (!q->used)
                sprintf(bantext, "Player #%ld not used.", n);
            else if (q->bot)
                sprintf(bantext, "Cannot UNBAN the host player.");
            else if (!q->pcid[0])
                sprintf(bantext, "Player #%ld \"%s\" doesn't have a PCID.", n, q->name);
            else {
                ban = NameValueFind(g_BanList, q->pcid);
                if (!ban) {
                    sprintf(bantext, "Player #%ld \"%s\" with PCID of \"%s\" doesn't appear in your banned list.", n, q->name, q->pcid);
                    ServerTextTo(pl, 3, bantext);
                    return 1;
                }
                NameValueRemove(&ban);
                ((NAMELIST *)g_BanList)->Save("banlist.txt");
                sprintf(bantext, "Unbanned Player #%ld \"%s\".", n, q->name);
            }
            BanReply(pl, bantext);
            return 1;
        }
    }
    if ((!pl || pl->bot) && argc == 2 && SameWord(argv[0], "PUNT")) {
        if (SameWord(argv[1], "ALL")) {
            if (g_Server)
                for (i = g_Server->count, q = g_Server->players; i > 0; i--, q++)
                    if (!q->bot && q->used) {
                        q->unknownad9bd = 1;
                        q->unknownad9c0 = 0;
                        q->unknownad9bc = 1;
                    }
            return 1;
        }
        n = atol(argv[1]);
        if (g_Server && n >= 0 && n <= g_Server->count) {
            q = ServerGetPlayer(n);
            if (q && q->used && !q->bot) {
                q->unknownad9bd = 1;
                q->unknownad9c0 = 0;
                q->unknownad9bc = 1;
            }
        }
        return 1;
    }
    return 0;
}

// Retail calls ReaderInit (ServerCommand).
#pragma auto_inline(off)
// 0x4a1900: the reader r of the message data (len bytes).
void ReaderInit(MSGREADER *r, char *data, int len)
{
    r->data = data;
    r->len = len;
    r->end = data + len;
    r->cur = data;
}
#pragma auto_inline(on)

// 0x4a1920: a ping to the player pl (message 0x40: its number); a ping
// that has no answer yet is sent again with the same number.
// near: retail pushes esi and edi before the test of g_IsHost (ours after
// it: shrink-wrapping); an early return, a goto to the end and an
// initialiser of p do not change it.
void ServerPing(SVRPLAYER *pl)
{
    int *p;

    if (g_IsHost) {
        if (!pl->pingfirst)
            pl->pingfirst = GetTickCount();
        if (!pl->pingsent) {
            pl->pingid++;
            pl->pingsent = GetTickCount();
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = (int *)g_ServerMsg.data;
            *p++ = pl->pingid;
        } else {
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            p = (int *)g_ServerMsg.data;
            *p++ = pl->pingid;
        }
        g_ServerMsg.len = (char *)p - g_ServerMsg.data;
        ServerSend(0x40, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4a19c0: a text of the kind kind to the player pl (message 0xf).
void ServerTextTo(SVRPLAYER *pl, int kind, char *text)
{
    char *p;
    char *end;

    if (g_IsHost && text && strlen(text)) {
        g_SendPlayer = pl;
        g_SendFlags = SEND_PLAYER;
        p = g_ServerMsg.data + 1;
        g_ServerMsg.data[0] = kind;
        end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
        PutText(p, end, text);
        g_ServerMsg.len = p - g_ServerMsg.data;
        ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
    }
}



extern int g_9f22a4;                                         // 0x9f22a4 (not defined yet), the kills of the own team before a kick (-1: none)
extern "C" {
void DropObject(OBJECT *obj);                                // 0x43d420
void ReturnFlag(OBJECT *obj);                                // 0x43e3d0
}

// 0x4a1a50: the checks of the players in each second: a player that holds
// a flag for 600 frames drops it (the flag goes back) and dies; a human
// player that killed too many of its team ("#FK>x") or that has more than
// 9 of the statistic 0 ("#S>9") goes to the punt log, counts as a cheat
// (6) and is kicked.
void ServerCheckPlayers(void)
{
    int i;
    SVRPLAYER *pl;
    OBJECT *obj;
    OBJECT *h;

    if (!g_Multiplayer)
        return;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (!pl->used || !pl->obj || pl->state != 8)
            continue;
        if (g_GameType == 7 || g_GameType == 8 || g_GameType == 9) {
            obj = pl->obj;
            if (obj && obj->holder && obj->holder->def
                && (obj->holder->def->kind == 0xffd || obj->holder->def->kind == 0xffb
                    || obj->holder->def->kind == 0xfff))
                pl->flagtime++;
            else
                pl->flagtime = 0;
            if (pl->flagtime >= 600) {
                pl->flagtime = 0;
                h = obj->holder;
                DropObject(obj);
                ReturnFlag(h);
                pl->obj->health = -1;
            }
        }
        if (pl->bot || pl->unknownade0b)
            continue;
        if (g_9f22a4 >= 0 && PLSTATS(pl)->stat[1] > g_9f22a4) {
            if (pl->unknownad9fc)
                continue;
            PuntLog(pl, "#FK>x", g_NoText);
        } else {
            if (PLSTATS(pl)->stat[0] <= 9 || pl->unknownad9fc)
                continue;
            PuntLog(pl, "#S>9", g_NoText);
        }
        ServerCheat(i, 6, 0, 0);
        ServerKick(i);
    }
}

// 0x4a1d90: bans the player i: its address and its name go to the list of
// the banned players (when the list is full, the first one goes out), the
// player gets the message 0x2a (1) and banned.txt is written again.
void ServerBan(int i)
{
    SVRPLAYER *pl;
    int addr;
    int port;
    char buf[0x40];

    if (!g_IsHost)
        return;
    if (g_9f218c != 1 && g_9f218c != 2 && g_9f218c != 4)
        return;
    if (i < 0 || i >= g_Server->count)
        return;
    pl = &g_Server->players[i];
    if (!pl || !pl->used)
        return;
    addr = 0;
    port = 0;
    g_NetAPI.GetPlayerAddrPort(pl->netid, &addr, (unsigned short *)&port);
    if (g_Addr.count == 0x200) {
        for (i = 0; i < 0x1ff; i++)
            g_Addr.addrs[i] = g_Addr.addrs[i + 1];
        g_Addr.addrs[0x1ff] = addr;
        strcpy(g_Addr.names[0x1ff], pl->name);
    } else {
        g_Addr.addrs[g_Addr.count] = addr;
        strcpy(g_Addr.names[g_Addr.count], pl->name);
        g_Addr.count++;
    }
    SendKick(pl, 1);
    sprintf(buf, "%s %s", MenuText("Server", "STRSRV18"), pl->name);
    Report(buf, g_ReportColor, 0x3a2);
    g_Addr.unknown04 = 1;
}

// 0x4a1f30: an explosion of the type type at place (message 0x1d to the
// players in the states 8, 9 that are not bots).
void ExplodeAt(DFINT type, PLACE *place, int size)
{
    if (g_IsHost) {
        g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
        g_ServerMsg.len = BuildHitMsg(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0, size,
                                      (OBJECT *)type, (int *)place, 0);
        ServerSend(0x1d, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        FireArty((OBJECT *)type, (ARTYPOS *)place, size);
    }
}

// 0x4a1f90: in turn, each human player in the game gets the random key of
// the check (message 0x2c: 0xff and the key), or a random key of his
// weapon.
// The 0xff is written after the key, as in retail (it is stored last).
// The key is read into an int local that has a dead use (MSGTRACE): VC6
// then loads it as a dword and stores %ax, as retail does.
// near (260 of 261 bytes): in the test at the end of the loop retail loads
// g_Server into eax and the count into ecx; ours ecx and eax. Tried: the
// order of the steps, `g_Server->count > i`, the local in a block.
void ServerCheckKeys(void)
{
    SVRPLAYER *pl;
    int i;
    char *p;
    char *end;
    int key;

    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && !pl->bot && pl->state == 8 && pl->obj && !(pl->obj->flags & 4)) {
            if (g_CheckTurn) {
                if (!pl->checkkey)
                    pl->checkkey = RandomB();
                g_SendFlags = SEND_PLAYER;
                g_SendPlayer = pl;
                p = g_ServerMsg.data + 1;
                end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
                key = pl->checkkey;
                MSGTRACE((void *)key);
                PutShort(p, end, key);
                g_ServerMsg.data[0] = (char)0xff;
                g_ServerMsg.len = p - g_ServerMsg.data;
                ServerSend(0x2c, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
            } else if (WeaponDef(pl->obj->weapondef) && !pl->weaponkey)
                pl->weaponkey = RandomB();
        }
    g_CheckTurn ^= 1;
}

extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern int g_9dae08;                                         // 0x9dae08 (srvgame.cpp)
extern "C" int Distance(int a, int b, int c);                // 0x55e6a0 (fixmath.cpp)

// 0x4a20a0: the checks of the moves of the soldier of a player in the
// game: a fall that is too long (FALL: the soldier dies), a speed over
// 0xc000 for more than 13 frames (FAST: the soldier dies) and a jump
// (JUMP: the player is kicked). Retail bug: the jump check compares an
// int with 0x7fffffff and is never true (see docs/RETAIL_BUGS.md).
// The test of g_9dae08 is unsigned (`ja`).
void ServerCheckMoves(SVRPLAYER *pl)
{
    OBJECT *obj;
    int now, k;
    int dx, dy, dt, speed;
    int id;

    if (!pl->used)
        return;
    obj = pl->obj;
    if (!obj || (obj->flags & 4) || g_9f3710 || g_9dae04 || !g_Multiplayer)
        return;
    now = g_7c72cc;
    if ((unsigned)now < 0xf0 || pl->state != 8)
        return;
    if (pl->seq >= 0xba && pl->z0 + 0xfae1 >= pl->z1) {
        PuntLog(pl, "FALL", g_NoText);
        ServerCheat(pl->id, 0x16, pl->z0, pl->z1);
        if (pl && pl->used && !pl->bot && !pl->unknownade09)
            ext_Call(pl->netconn, 0x16, 0);
        if (pl->obj->health > 0) {
            pl->obj->health = 0;
            pl->obj->explosion = 0;
        }
        return;
    }
    k = (OBJ_FIELD(obj, int, 0x100) >> 19) & 3;
    if (k && (OBJ_FIELD(obj, int, 0x100) & 0x20))
        k = 1;
    if ((unsigned)g_9dae08 <= 0 && k && !pl->unknownada30 && !OBJ_FIELD(obj, int, 0xf8) && !obj->carrier) {
        dx = abs(obj->pos.x - pl->spawn.x);
        dy = abs(obj->pos.y - pl->spawn.y);
        dt = now - pl->spawntime;
        if (dt < 1)
            dt = 1;
        speed = Distance(dx, dy, 0) >> 16;
        speed = FixedDiv(speed, dt);
        if (speed > 0xc000) {
            if (++pl->fastcount > 13) {
                PuntLog(pl, "FAST", g_NoText);
                if (pl->obj->health > 0) {
                    pl->obj->health = 0;
                    pl->obj->explosion = 0;
                }
                ServerCheat(pl->id, 0x13, speed, dt);
                if (pl && pl->used && !pl->bot && !pl->unknownade09)
                    ext_Call(pl->netconn, 0x13, 0);
                return;
            }
        } else {
            pl->fastcount = 0;
        }
    }
    *(PLACE *)&pl->spawn = obj->place;
    pl->spawntime = g_7c72cc;
    if (pl->unknownada30 != 2)
        pl->unknownada30 = 0;
    if (OBJ_FIELD(pl->obj, int, 0x74) <= 0x7fffffff)
        return;
    if (pl->obj->health > 0) {
        pl->obj->health = 0;
        pl->obj->explosion = 0;
    }
    pl->jumped = 1;
    if (pl->bot || pl->unknownade0b || pl->unknownad9fc)
        return;
    PuntLog(pl, "JUMP", g_NoText);
    id = pl->id;
    ServerCheat(id, 0x12, 0, 0);
    ServerKick(id);
    if (pl && pl->used && !pl->bot && !pl->unknownade09)
        ext_Call(pl->netconn, 0x12, 0);
}

extern "C" int ScoreValue(int unused, int i);               // 0x4c2200 (score.cpp)
extern "C" void ScoreEvent(int a, OBJECT *obj, int kind, OBJECT *other, int b); // 0x4c14a0
extern int g_NumPathObjects;                                 // 0x70ddd8 (items.cpp)
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)

// 0x4a26b0: in each frame of a network game: the flags that each player
// in the game is near (the bits of unknown68d0: 1, 2, 4, 8, 0x10 for the
// kinds 0xfff, 0xffb, 0xffd, 0x1001, 0x1000) and the zones (the path
// objects of the kind 0x1776: the bit of their side). A player in a zone
// of its own gets a point in each frame and a score event after limit
// frames; outside it loses them again.
void ServerCheckZones(void)
{
    int teams;
    int limit;
    int i;
    SVRPLAYER *pl;
    OBJECT *o;
    int j;
    SVRPLAYER *p;
    SVRPLAYER *holder;
    int n;
    int x, y;
    int dx, dy;
    int kind;
    int own;
    int zone;

    if (g_9f3710 || !g_Multiplayer)
        return;
    teams = 0;
    if (g_GameType != 0 && g_GameType != 4 && g_GameType != 9)
        teams = 1;
    limit = ScoreValue(g_GameType, 8);
    if (limit < 1)
        limit = 1;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (!pl->used)
            continue;
        pl->unknown68d0 = 0;
        if (pl->state != 8 || !pl->obj)
            continue;
        for (j = 0, o = g_ObjectsB; j < g_NumObjectsB; j++, o++) {
            if (!o->def)
                continue;
            kind = o->def->kind;
            if (kind != 0xfff && kind != 0xffb && kind != 0xffd && kind != 0x1001 && kind != 0x1000)
                continue;
            holder = 0;
            for (p = g_Server->players, n = g_Server->count; n > 0; n--, p++)
                if (p->used && p->state == 8 && p->obj && p->obj->holder == o)
                    holder = p;
            if (holder) {
                x = holder->obj->pos.x;
                y = holder->obj->pos.y;
            } else {
                x = o->pos.x;
                y = o->pos.y;
            }
            dx = abs(x - pl->obj->pos.x);
            dy = abs(y - pl->obj->pos.y);
            if (dx > 0x140000 || dy > 0x140000)
                continue;
            if (ISqrt(FixedMul(dx, dx) + FixedMul(dy, dy)) << 8 > 0x140000)
                continue;
            if (pl->obj->flags & 4)
                continue;
            kind = o->def->kind;
            if (kind == 0xfff)
                pl->unknown68d0 |= 1;
            else if (kind == 0xffb)
                pl->unknown68d0 |= 2;
            else if (kind == 0xffd)
                pl->unknown68d0 |= 4;
            else if (kind == 0x1001)
                pl->unknown68d0 |= 8;
            else if (kind == 0x1000)
                pl->unknown68d0 |= 0x10;
        }
        own = 0;
        zone = 0;
        for (j = 0; j < g_NumPathObjects; j++) {
            if (!g_PathObjects[j].def || g_PathObjects[j].def->kind != 0x1776)
                continue;
            dx = abs(g_PathObjects[j].pos.x - pl->obj->pos.x);
            dy = abs(g_PathObjects[j].pos.y - pl->obj->pos.y);
            zone = 1;
            if (dx > g_PathObjects[j].radius || dy > g_PathObjects[j].radius)
                continue;
            if (ISqrt(FixedMul(dx, dx) + FixedMul(dy, dy)) << 8 > g_PathObjects[j].radius)
                continue;
            if (teams) {
                if (!(pl->obj->flags & 4))
                    pl->unknown68d0 |= 1 << g_PathObjects[j].side;
                if (!g_PathObjects[j].side)
                    own = 1;
            } else {
                own = 1;
                if (!(pl->obj->flags & 4))
                    pl->unknown68d0 |= 1;
            }
        }
        if (!zone)
            continue;
        if (own && !(pl->obj->flags & 4)) {
            pl->points++;
            if (++pl->unknownadb24 >= limit) {
                pl->unknownadb24 = 0;
                ScoreEvent(g_GameType, pl->obj, 0xd, 0, 0);
            }
            if (++pl->unknownadb28 >= 10)
                pl->unknownadb28 = 0;
        } else {
            if (pl->points > 0)
                pl->points--;
            if (pl->unknownadb24 > 0)
                pl->unknownadb24--;
            if (pl->unknownadb28 > 0)
                pl->unknownadb28--;
        }
    }
}

// 0x4a2ae0: the points of each team: the sum of the points of its players
// in the game (not in the games of the types 0, 4, 9).
void UpdateTeamPoints(void)
{
    int i;
    SVRTEAM *t;
    SVRPLAYER *pl;

    if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9)
        return;
    CountTeams();
    for (i = 0, t = g_Teams; i < 70; i++, t++) {
        t->points = 0;
        if (t->count > 0)
            t->unknowne4++;
        else
            t->unknowne4 = 0;
    }
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->state == 8) {
            t = &g_Teams[pl->obj->side];
            t->points += pl->points;
        }
}

extern int g_ReplayTime;                                     // 0x9f3740 (clientmsg.cpp), frames
extern int g_9ddca4;                                         // 0x9ddca4 (srvgame.cpp)
extern int g_9ddca8;                                         // 0x9ddca8
extern int g_9ddcac;                                         // 0x9ddcac
extern int g_9ddcb0;                                         // 0x9ddcb0

// The values of the team t (SVRTEAM.values: [11] the score, [16] the
// flags, [18] the objectives).
#define TEAMSCORE(t) g_Teams[t].values[11]
#define TEAMFLAGS(t) g_Teams[t].values[16]
#define TEAMGOALS(t) g_Teams[t].values[18]

// 0x4a2ba0: the end of the game, by its type: the score limit
// (g_9f21ac), the time in the zone (g_9f21b8 minutes), the flags, the
// objectives; at the end of the time the best team wins (0: no winner).
// Retail bug: in the type 3 the team 4 with the most time gives the win
// to the team 1.
// near: registers only (retail loads g_9f21b8 before g_Server after the
// call in the loop of the type 4, and other registers in the compares of
// the types 1 and 3; not tried yet).
void ServerCheckGameOver(void)
{
    SVRPLAYER *pl;
    int i;
    int t;
    int a, b, c, d;

    if (g_9f3710)
        return;
    if (!g_Multiplayer) {
        if (g_PlayerState.player->flags & 4) {
            ServerGameOver(2);
            return;
        }
        return;
    }
    switch (g_GameType) {
    case 0:
        if (g_9f21ac) {
            for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
                if (pl->used && pl->unknownada94 >= g_9f21ac)
                    break;
            if (i < g_Server->count)
                ServerGameOver(0);
        }
        if (!g_ReplayTime) {
            ServerGameOver(0);
            return;
        }
        return;
    case 1:
        if (!g_9f21ac)
            return;
        for (t = 0; t < 5; t++)
            if (TEAMSCORE(t) >= g_9f21ac) {
                ServerGameOver(t);
                return;
            }
        if (g_ReplayTime)
            return;
        a = TEAMSCORE(1);
        b = TEAMSCORE(2);
        c = TEAMSCORE(3);
        d = TEAMSCORE(4);
        if (a < b && b > c && b > d) {
            ServerGameOver(2);
            return;
        }
        if (a > b && c < a && a > d) {
            ServerGameOver(1);
            return;
        }
        if (c > a && c > b && c > d) {
            ServerGameOver(3);
            return;
        }
        if (d > a && d > b && d > c) {
            ServerGameOver(4);
            return;
        }
        break;
    case 4:
        for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
            if (pl->used && pl->state == 8 && pl->points >= g_9f21b8 * 60)
                ServerGameOver(0);
        if (!g_ReplayTime) {
            ServerGameOver(0);
            return;
        }
        return;
    case 3:
        t = g_9f21b8 * 60;
        if (g_Teams[1].unknowne4 >= t) {
            ServerGameOver(1);
            return;
        }
        if (g_Teams[2].unknowne4 >= t) {
            ServerGameOver(2);
            return;
        }
        if (g_Teams[3].unknowne4 >= t) {
            ServerGameOver(3);
            return;
        }
        if (g_Teams[4].unknowne4 >= t) {
            ServerGameOver(4);
            return;
        }
        if (g_ReplayTime)
            return;
        a = g_Teams[1].unknowne4;
        b = g_Teams[2].unknowne4;
        c = g_Teams[3].unknowne4;
        d = g_Teams[4].unknowne4;
        if (a < b && b > c && b > d) {
            ServerGameOver(2);
            return;
        }
        if (a > b && c < a && a > d) {
            ServerGameOver(1);
            return;
        }
        if (c > a && c > b && c > d) {
            ServerGameOver(3);
            return;
        }
        if (d > a && d > b && d > c) {
#ifdef DFSRC_MODERN
            ServerGameOver(4);  // the team 4 wins (RETAIL_BUGS.md)
#else
            ServerGameOver(1);
#endif
            return;
        }
        break;
    case 7: {
        int fa, fb, fc, fd;

        fa = TEAMFLAGS(1);
        fb = g_9ddca8;
        if (fa >= fb && fb) {
            ServerGameOver(1);
            return;
        }
        fc = TEAMFLAGS(2);
        fd = g_9ddca4;
        if (fc >= fd && fd) {
            ServerGameOver(2);
            return;
        }
        if (g_ReplayTime)
            return;
        if (!fd) {
            ServerGameOver(2);
            return;
        }
        if (!fb) {
            ServerGameOver(1);
            return;
        }
        if (fa < fc) {
            ServerGameOver(2);
            return;
        }
        if (fa > fc) {
            ServerGameOver(1);
            return;
        }
        break;
    }
    case 5:
    case 6:
        c = g_9ddcac;
        if (TEAMGOALS(1) >= c && c) {
            ServerGameOver(1);
            return;
        }
        a = g_9ddcb0;
        if (TEAMGOALS(2) >= a && a) {
            ServerGameOver(2);
            return;
        }
        if (g_ReplayTime)
            return;
        if (!a) {
            ServerGameOver(2);
            return;
        }
        if (!c) {
            ServerGameOver(1);
            return;
        }
        break;
    case 8:
        if (TEAMFLAGS(1) >= g_9f21ac)
            ServerGameOver(1);
        else if (TEAMFLAGS(2) >= g_9f21ac)
            ServerGameOver(2);
        else if (TEAMFLAGS(3) >= g_9f21ac)
            ServerGameOver(3);
        else if (TEAMFLAGS(4) >= g_9f21ac)
            ServerGameOver(4);
        if (g_ReplayTime)
            return;
        a = TEAMFLAGS(1);
        b = TEAMFLAGS(2);
        c = TEAMFLAGS(3);
        d = TEAMFLAGS(4);
        if (b < a && a > c && a > d) {
            ServerGameOver(1);
            return;
        }
        if (b > a && b > c && b > d) {
            ServerGameOver(2);
            return;
        }
        if (c > a && c > b && c > d) {
            ServerGameOver(3);
            return;
        }
        if (d > a && d > b && d > c) {
            ServerGameOver(4);
            return;
        }
        break;
    case 9:
        if (!g_9f21ac)
            return;
        for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
            if (pl->used && pl->unknownadaa8 >= g_9f21ac)
                break;
        if (i >= g_Server->count)
            return;
        break;
    default:
        return;
    }
    ServerGameOver(0);
}

// 0x4a30d0: the addresses and the names of the players to banned.txt.
// Retail bug: the file is not closed.
void WriteBanned(void)
{
    int ip;
    FILE *f;
    int i;
    char buf[0x40];

    if (g_Addr.count && g_Addr.unknown04) {
        f = fopen("banned.txt", "w");
        if (f)
            for (i = 0; i < g_Addr.count; i++) {
                ip = g_Addr.addrs[i];
                sprintf(buf, "%i.%i.%i.%i", ip & 0xff, (ip >> 8) & 0xff, (ip >> 16) & 0xff, (ip >> 24) & 0xff);
                fprintf(f, "%20s   \"%s\"\n", buf, g_Addr.names[i]);
            }
#ifdef DFSRC_MODERN
        if (f)
            fclose(f);      // RETAIL_BUGS.md
#endif
    }
}

extern "C" int HasCharAttr(char id, int bit);               // 0x418ec0 (chardefs.cpp)

// A player that is in the game and not a dead bot that leaves.
static inline int PlayerActive(SVRPLAYER *pl)
{
    if (!pl->used)
        return 0;
    if ((pl->state == 8 || pl->state == 9) && pl->unknownad9bc && pl->unknownad9bd)
        return 0;
    return 1;
}

// 0x49fcd0: sends the message (type, data, len) to each player that the
// filters g_SendFlags (SEND_*) let through; -1 if a send failed.
int ServerSend(int type, int flags, int retries, void *data, int len)
{
    int n;
    SVRPLAYER *pl;
    int err;

    err = 0;
    for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++) {
        if (!pl->used || pl->net.full)
            continue;
        if ((pl->state == 8 || pl->state == 9) && pl->unknownad9bc && pl->unknownad9bd)
            continue;
        if ((g_SendFlags & SEND_PLAYER) && g_SendPlayer != pl)
            continue;
        if ((g_SendFlags & SEND_NOTPLAYER) && g_SendPlayer == pl)
            continue;
        if ((g_SendFlags & SEND_STATE89) && pl->state != 8 && pl->state != 9)
            continue;
        if ((g_SendFlags & SEND_NOTBOT) && pl->bot)
            continue;
        if ((g_SendFlags & SEND_TEAM) && pl->team != g_SendTeam)
            continue;
        if ((g_SendFlags & SEND_NOTMASK) && (pl->masks[g_SendMaskIndex] & (unsigned char)g_SendMask))
            continue;
        if ((g_SendFlags & SEND_BOT) && !pl->bot)
            continue;
        if (g_SendFlags & SEND_CLASS) {
            if (!pl->obj)
                continue;
            if (!HasCharAttr(OBJ_FIELD(pl->obj, unsigned char, 0x244), 8))
                continue;
        }
        if ((g_SendFlags & SEND_KEY) && (!pl->unknownadde0 || *pl->unknownadde0 != g_SendKey))
            continue;
        if (!PlayerActive(pl) || pl->unknownade0b)
            continue;
        if (pl->net.Send(type, flags, retries, data, len) < 0)
            err = 1;
    }
    if (err)
        return -1;
    return 0;
}

// 0x49feb0: the rates of the counts in each second since start.
void NETSTATS::Update(void)
{
    elapsed = GetTickCount() - start;
    if (count > 0 && elapsed != 0) {
        rate8 = count8 * 1000 / elapsed;
        ratec = countc * 1000 / elapsed;
        rate10 = count10 * 1000 / elapsed;
        rate = count * 1000 / elapsed;
        mid = (min + max) / 2;
    } else {
        rate8 = 0;
        ratec = 0;
        rate10 = 0;
        rate = 0;
        mid = 0;
    }
}

// Retail calls NETSTATS::Add (ServerPlayerStats): the larger source of
// retail is not known.
#pragma auto_inline(off)
// 0x49ff50: adds a record if there is space.
void NETSTATS::Add(int time, int a, int b, int c)
{
    NETREC *r;

    if (nrecs < maxrecs && recs) {
        r = &recs[nrecs++];
        r->time = time;
        r->a = a;
        r->b = b;
        r->c = c;
    }
}
#pragma auto_inline(on)

extern "C" {
void PlacePlayer(SVRPLAYER *pl, int target);                 // 0x4abc50 (psp.cpp)
int GetAttrMask(void);                                       // 0x418e20 (chardefs.cpp)
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030 (weapon.cpp)
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list);  // 0x4c9160 (weapon.cpp)
void ClearPair(int *a, int *b);                              // 0x5434e0 (tiles.cpp)
char *ExpandText(char *text, char *a, char *b, char *c);     // 0x469890
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
void ServerSendObjects(SVRPLAYER *pl);                       // 0x4aec00 (serverstat.cpp)
}
extern char g_9f2f0d;                                        // 0x9f2f0d (gameloop.cpp)
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
struct CLIENTCLOCK;
extern "C++" CLIENTCLOCK g_Clock;                            // 0x7c72b8 (neticon.cpp)
#define g_7c72cc (*(int *)((char *)&g_Clock + 0x14))         // 0x7c72cc

// A text of the kind kind to the player pl (message 0xf).
static inline void SendKindText(SVRPLAYER *pl, char kind, char *text)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    PutChar(p, end, kind);
    PutText(p, end, text);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0xf, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x49ff90: the player pl joins the game (state 8): its options, its
// weapons, its state; the CRCs of its maps (hmcrc, cmcrc) are checked
// (a wrong CRC goes to the punt log, counts as a cheat and kicks the
// player); the players in the game get its id (message 0x4a).
// near: registers and stack slots (retail keeps the count of the weapon
// loop and the times of PuntLog in the home slots of dead parameters).
void ServerJoin(SVRPLAYER *pl, char *name, int hmcrc, int cmcrc, int v)
{
    int myhm, mycm;
    char *p;
    int id;
    char text[0x400];
    char num[0x100];

    if (pl->state == 8 || !pl->obj)
        return;
    pl->unknownaf308 = GetTickCount() - 1000;
    pl->flags = 1;
    if (g_9dae04)
        pl->flags = 3;
    SetPlayerState(pl, 8);
    pl->unknownada78 = 0;
    if (g_Multiplayer)
        PlacePlayer(pl, 0);
    if (!pl->unknownade09 || !pl->unknownaee24)
        pl->obj->flags &= ~2;
    ServerSendOptions(pl->id);
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    p = g_ServerMsg.data;
    *(short *)p = GetAttrMask();
    p += 2;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x3f, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    strcpy(pl->nick, "None");
    if (g_Multiplayer)
        ServerSendObjects(pl);
    if (g_9f2f0d != 1) {
        int n;
        WEAPON *w;
        char *wn;

        ClearWeapons(pl->weapons[0], pl->obj);
        LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
        memset(pl->wpnames, 0, sizeof(pl->wpnames));
        wn = pl->wpnames[0];
        for (n = 250, w = pl->weapons[0]; n; n--, w++)
            if (w->def) {
                strncpy(wn + 1, (char *)w->def + 0x1e3, 0x20);
                *wn = 1;
                wn += 0x28;
            }
        GivePlayerWeapons(pl);
        ServerReloadPlayer(pl);
    }
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    g_ServerMsg.len = BuildPlayerState(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl);
    ServerSend(0xa, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    if (pl->unknownade0b)
        OBJ_FIELD(pl->obj, int, 0xf8) = 0;
    else
        OBJ_FIELD(pl->obj, int, 0xf8) = 0x26c;
    pl->unknownada54 = 0;
    ClearPair(&myhm, &mycm);
    if (!pl->bot && !pl->unknownade0b) {
        if (hmcrc != myhm) {
            PuntLog(pl, "HMCRC", g_NoText);
            if (!pl->unknownad9fc) {
                id = pl->id;
                ServerCheat(id, 9, hmcrc, myhm);
                ServerKick(id);
                if (pl && pl->used && !pl->bot && !pl->unknownade09)
                    ext_Call(pl->netconn, 9, 0);
            }
        }
        if (cmcrc != mycm) {
            PuntLog(pl, "CMCRC", g_NoText);
            if (!pl->unknownad9fc) {
                id = pl->id;
                ServerCheat(id, 10, cmcrc, mycm);
                ServerKick(id);
                if (pl && pl->used && !pl->bot && !pl->unknownade09)
                    ext_Call(pl->netconn, 10, 0);
            }
        }
    }
    pl->unknownade0c = v;
    p = g_ServerMsg.data;
    *p++ = pl->id;
    g_ServerMsg.len = p - g_ServerMsg.data;
    g_SendFlags = SEND_STATE89;
    ServerSend(0x4a, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ServerSyncStart(pl, 1);
    if (pl->unknownaee32)
        pl->unknownaee32 = 0;
    memset(pl->spawnrec, 0, sizeof(pl->spawnrec));
    pl->unknownaf28c = 0;
    pl->spawnnext = 1;
    pl->spawnrec[0].x = pl->obj->pos.x;
    pl->spawnrec[0].y = pl->obj->pos.y;
    pl->spawnrec[0].z = pl->obj->pos.z;
    pl->unknownaf29c = 0;
    pl->unknownaf298 = 0;
    pl->unknownaf2a0 = 0;
    pl->unknownaf290 = g_7c72cc;
    pl->unknownaf294 = 1;
    pl->unknownaf2a4 = 0;
    pl->unknownaf2a5 = 0;
    pl->spawnrec[0].n = 0;
    pl->unknownaf2a8 = 0;
    if (g_9f3710) {
        ServerSyncStart(pl, 0);
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        g_ServerMsg.len = BuildGameStats(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl);
        ServerSend(0x18, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        SetPlayerState(pl, 9);
    }
    if (pl->unknown98) {
        sprintf(num, "%i", pl->unknownada7c[3]);
        strcpy(text, ExpandText(MenuText("Client", "STRCLI02"), num, 0, 0));
        if (g_IsHost && text && strlen(text))
            SendKindText(pl, 3, text);
        pl->unknown98 = 0;
    }
}

extern "C" {
WEAPON *AddWeapon(WEAPON *slots, WEAPONDEF *def, OBJECT *owner);    // 0x4c8ff0 (weapon.cpp)
void ClearWeapons(WEAPON *slots, OBJECT *owner);                    // 0x4c9030 (weapon.cpp)
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list);  // 0x4c9160 (weapon.cpp)
}

// 0x49bd90: the six weapons that a player chose (message: six chars);
// only for a soldier with the flag 0x1000000 or when 0x9dae04 is set.
void ServerSetWeapons(SVRPLAYER *pl, char *msg)
{
    int a, b, c, d, e, f;
    int *id;
    int i;
    WEAPONDEF *def;
    char *p;

    if (!(pl->obj->flags & 0x1000000) && !g_9dae04)
        return;
    p = msg;
    a = MSGREAD(p, char);
    b = MSGREAD(p, char);
    c = MSGREAD(p, char);
    d = MSGREAD(p, char);
    e = MSGREAD(p, char);
    f = MSGREAD(p, char);
    
    int ids[6] = { b, a, c, d, e, f };
    for (i = 6, id = ids; i; i--, id++)
        if (*id <= 0 && (def = WeaponDef(*id)) != 0)
            AddWeapon(&pl->weapons[0][0], def, pl->obj);
    ClearWeapons(&pl->weapons[0][0], pl->obj);
    LoadWeaponSlots(&pl->weapons[0][0], pl->obj, (WPNSLOT *)pl->wpnames);
    MSGTRACE(p);
}

// 0x49f990: a block of the data of the server (g_ServerLock) from from,
// at most 200 bytes.
int BuildBlock(char *buf, int size, int from)
{
    char *p;
    char *end;
    int n;

    if (from < 0)
        return 0;
    if (from > g_ServerLock.Length())
        return 0;
    n = g_ServerLock.Length() - from;
    if (n > 200)
        n = 200;
    p = buf;
    end = buf + size;
    if ((p += sizeof(short)) >= end)
        g_ServerLock.Length();
    else
        ((short *)p)[-1] = g_ServerLock.Length();
    PutShort(p, end, from);
    if (n > 0)
        PutData(p, end, g_ServerLock.Data() + from, n);
    return p - buf;
}

// 0x49e380: the state of the game (message 0x11): the flags, the items
// (at most 64) and the items2.
int BuildUpdate(char *buf, int size, UPDATEMSG *u)
{
    char *p;
    char *end;
    int n;
    int *e;

    n = u->count;
    if (n > 64)
        n = 64;
    p = buf;
    end = buf + size;
    PutChar(p, end, u->flags);
    PutChar(p, end, n);
    for (e = &u->items[0].a; n > 0; n--, e += 4) {
        PutChar(p, end, e[0]);
        PutShort(p, end, e[1]);
        PutShort(p, end, e[2]);
        PutShort(p, end, e[3]);
    }
    PutChar(p, end, u->count2);
    for (e = &u->items2[0].x, n = u->count2 + 1; n > 0; n--, e += 4) {
        PutShort(p, end, e[0]);
        PutShort(p, end, e[1]);
        PutChar(p, end, e[2]);
        PutChar(p, end, e[3]);
    }
    return p - buf;
}


// 0x49de00: the message of an object (its number, its kind, an empty
// text, its flags, its place, its angles and its side) and of the values
// a..h.
int BuildObjectState(char *buf, int size, OBJECT *obj, short a, short b, char c, short d, char e, short f, char g, short h)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    PutShort(p, end, obj->def->kind);
    PutText(p, end, g_NoText);
    PutInt(p, end, obj->flags);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutShort(p, end, (unsigned int)obj->yaw >> 16);
    PutShort(p, end, (unsigned int)obj->pitch >> 16);
    PutChar(p, end, obj->side);
    PutShort(p, end, a);
    PutShort(p, end, b);
    PutChar(p, end, c);
    PutShort(p, end, d);
    PutChar(p, end, e);
    PutShort(p, end, f);
    PutChar(p, end, g);
    PutShort(p, end, h);
    return p - buf;
}

extern PATH g_Paths[];                                       // 0x70fff0
extern OBJECT *g_PathObjects;                                // 0x71590c

// 0x49d6f0: the state of the player pl: the time, the place and the
// angles of its soldier, its ammunition and, for a soldier of the side 1,
// the first path with the flag 2 (its nodes and their values).
int BuildPlayerState(char *buf, int size, SVRPLAYER *pl)
{
    OBJECT *obj = pl->obj;
    char *p = buf;
    char *end = buf + size;
    int i;
    int j;

    PutInt(p, end, GetTickCount());
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutShort(p, end, (unsigned int)obj->yaw >> 16);
    PutShort(p, end, (unsigned int)obj->pitch >> 16);
    PutShort(p, end, (unsigned int)obj->roll >> 16);
    for (i = 0; i < 30; i++)
        PutInt(p, end, pl->ammo[i]);
    if (obj->side == 1)
        for (i = 0; i < 128; i++)
            if (g_Paths[i].flags & 2) {
                int n;

                obj->info->path = i;
                n = g_Paths[i].count;
                if (n > 128)
                    n = 128;
                PutShort(p, end, n);
                for (j = 0; j < n; j++) {
                    PutShort(p, end, g_Paths[i].nodes[j]);
                    PutShort(p, end, g_PathObjects[g_Paths[i].nodes[j]].unknown164);
                }
                return p - buf;
            }
    PutShort(p, end, 0);
    return p - buf;
}

#define INFOCHAR(obj, off) OBJ_FIELD((obj)->info, char, off)

// 0x49d8c0: the message of an object: its number, its category (0: the
// end), its kind, its name, its flags, its place and yaw and other bytes
// (those of its info only when it is not the soldier of a player) and the
// number + 1 of the object that it is attached to (0: none).
// near: retail keeps 0 in edx for all the compares with 0 and for the last
// PutShort of 0, and makes it again after the mul and the call. The search
// of the player written here, with `pl = 0` in the else branches, gives
// retail's code up to the store of pl; after it ours has `test` and
// immediates. Tried without result: the search as an inline function, `pl
// = 0` at the declaration, a local for the last value with its 0 in an else
// branch.
int BuildObjectInfo(char *buf, int size, DFINT unused, OBJECT *obj)
{
    SVRPLAYER *pl;
    SVRPLAYER *o;
    int n;
    char *p;
    char *end;

    if (obj && g_Server) {
        for (n = g_Server->count, o = g_Server->players; n > 0; n--, o++)
            if (o->used && o->obj == obj) {
                pl = o;
                goto done;
            }
        pl = 0;
    } else
        pl = 0;
done:
    p = buf;
    end = buf + size;
    PutShort(p, end, OBJINDEX(obj));
    if (!obj->def->category) {
        PutChar(p, end, 0);
        return p - buf;
    }
    PutChar(p, end, obj->def->category);
    PutShort(p, end, obj->def->kind);
    PutInt(p, end, OBJ_FIELD(obj, int, 0x48));
    PutText(p, end, (char *)obj + 0xc8);
    PutShort(p, end, obj->flags);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutInt(p, end, obj->yaw);
    PutChar(p, end, obj->side);
    PutChar(p, end, OBJ_FIELD(obj, char, 0x16c));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x244));
    PutChar(p, end, INFOCHAR(obj, 0x80));
    if (!pl && obj->info) {
        PutChar(p, end, INFOCHAR(obj, 0x10e));
        PutChar(p, end, INFOCHAR(obj, 0x10a));
        PutChar(p, end, INFOCHAR(obj, 0x10b));
        PutChar(p, end, INFOCHAR(obj, 0x10c));
        PutChar(p, end, INFOCHAR(obj, 0x10d));
        PutChar(p, end, INFOCHAR(obj, 0x10f));
    } else {
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
    }
    PutChar(p, end, 0);
    PutChar(p, end, OBJ_FIELD(obj, char, 0x124));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x285));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x284));
    if (obj->attached)
        PutShort(p, end, OBJINDEX(obj->attached) + 1);
    else
        PutShort(p, end, 0);
    return p - buf;
}

// 0x49dbe0: the message of the object obj under the number id: its kind,
// its name (an empty text unless its definition has the flag 0x100000),
// its flags, its place, its hit mask, its angles, its side, the numbers
// + 1 of the objects at +0x134 and +0x13c, the state of a 0x1012 object
// and the aim of its info (0 unless the flag 0x100000).
int BuildObjectFull(char *buf, int size, short id, OBJECT *obj)
{
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, id);
    PutShort(p, end, obj->def->kind);
    if (obj->def->flags & 0x100000)
        PutText(p, end, (char *)obj + 0xc8);
    else
        PutText(p, end, g_NoText);
    PutInt(p, end, obj->flags);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutInt(p, end, obj->hitmask);
    PutShort(p, end, (unsigned int)obj->yaw >> 16);
    PutShort(p, end, (unsigned int)obj->pitch >> 16);
    PutChar(p, end, obj->side);
    if (obj->unknown134)
        PutShort(p, end, OBJINDEX(obj->unknown134) + 1);
    else
        PutShort(p, end, 0);
    if (obj->carrier)
        PutShort(p, end, OBJINDEX(obj->carrier) + 1);
    else
        PutShort(p, end, 0);
    if (obj->def->kind == 0x1012)
        PutChar(p, end, OBJ_FIELD(obj, char, 0x18c));
    else
        PutChar(p, end, 0);
    PutChar(p, end, OBJ_FIELD(obj, char, 0xe6));
    if ((obj->def->flags & 0x100000) && obj->info) {
        PutInt(p, end, obj->info->home.x);
        PutInt(p, end, obj->info->home.y);
    } else {
        PutInt(p, end, 0);
        PutInt(p, end, 0);
    }
    PutChar(p, end, OBJ_FIELD(obj, char, 0x285));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x284));
    return p - buf;
}

extern int g_ReplayTime;                                     // 0x9f3740 (clientmsg.cpp)

// The player of the soldier obj, or 0 (a count down). The early return
// gives the zero register of BuildObject.
static inline SVRPLAYER *SoldierPlayer(OBJECT *obj)
{
    SVRPLAYER *pl;
    int n;

    if (!obj || !g_Server)
        return 0;
    for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
        if (pl->used && pl->obj == obj)
            return pl;
    return 0;
}

// 0x49e460: the description of the object obj for the player pl: its
// number, its kind, its side and flags, a name, its links, its place, two
// bytes, the counts of its information (only for an object of the side of
// pl that is not a player) and three bytes.
int BuildObject(char *buf, int size, SVRPLAYER *pl, OBJECT *obj)
{
    SVRPLAYER *other = SoldierPlayer(obj);
    char *p = buf;
    char *end = buf + size;

    PutShort(p, end, OBJINDEX(obj));
    if (obj->def)
        PutShort(p, end, OBJ_FIELD(obj->def, short, 0x30));
    else
        PutShort(p, end, 0);
    if (obj->def)
        PutChar(p, end, OBJ_FIELD(obj->def, char, 0x38));
    else
        PutChar(p, end, 0);
    PutChar(p, end, obj->side);
    PutShort(p, end, obj->flags);
    PutInt(p, end, OBJ_FIELD(obj, int, 0x48));
    if (obj->def && (OBJ_FIELD(obj->def, unsigned int, 0x34) & 0x100000))
        PutText(p, end, (char *)obj + 0xc8);
    else
        PutText(p, end, g_NoText);
    if (obj->unknown134)
        PutShort(p, end, OBJINDEX(obj->unknown134) + 1);
    else
        PutShort(p, end, 0);
    if (obj->carrier)
        PutShort(p, end, OBJINDEX(obj->carrier) + 1);
    else
        PutShort(p, end, 0);
    if (obj->attach)
        PutShort(p, end, OBJINDEX(obj->attach) + 1);
    else
        PutShort(p, end, 0);
    PutInt(p, end, obj->pos.x);
    PutInt(p, end, obj->pos.y);
    PutInt(p, end, obj->pos.z);
    PutShort(p, end, (unsigned int)obj->yaw >> 16);
    PutShort(p, end, (unsigned int)obj->pitch >> 16);
    PutChar(p, end, OBJ_FIELD(obj, char, 0x16c));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x244));
    if (pl->obj->side == obj->side && !other && obj->info) {
        PutChar(p, end, OBJ_FIELD(obj->info, char, 0x10e));
        PutChar(p, end, OBJ_FIELD(obj->info, char, 0x10a));
        PutChar(p, end, OBJ_FIELD(obj->info, char, 0x10b));
        PutChar(p, end, OBJ_FIELD(obj->info, char, 0x10c));
        PutChar(p, end, OBJ_FIELD(obj->info, char, 0x10d));
        PutChar(p, end, OBJ_FIELD(obj->info, char, 0x10f));
    } else {
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
        PutChar(p, end, 0);
    }
    PutChar(p, end, 0);
    PutChar(p, end, OBJ_FIELD(obj, char, 0x124));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x285));
    PutChar(p, end, OBJ_FIELD(obj, char, 0x284));
    return p - buf;
}

// 0x49e7a0: the status of the player pl: the counts of the server, the
// flags of its soldier, the numbers + 1 of its holder and of what it is
// attached to, its team, its values, its health and the time of the game
// in seconds (-1: none).
int BuildPlayerStatus(char *buf, int size, SVRPLAYER *pl)
{
    OBJECT *obj = pl->obj;
    unsigned char flags = (unsigned char)obj->flags;
    unsigned char c;
    char *p;
    char *end;

    if (pl->unknownade09 && pl->unknownaee24 && !pl->unknownaee28)
        flags &= ~2;
    if (g_9dae04)
        flags &= ~4;
    p = buf;
    end = buf + size;
    PutInt(p, end, g_ServerCounts.a);
    PutInt(p, end, g_ServerCounts.b);
    PutInt(p, end, g_ServerCounts.c);
    PutChar(p, end, flags);
    if (obj->holder)
        PutShort(p, end, OBJINDEX(obj->holder) + 1);
    else
        PutShort(p, end, 0);
    if (obj->attached)
        PutShort(p, end, OBJINDEX(obj->attached) + 1);
    else
        PutShort(p, end, 0);
    if (g_9dae04)
        PutChar(p, end, g_9dae04);
    else if (obj->flags & 4)
        PutChar(p, end, pl->unknown70);
    else
        PutChar(p, end, 0);
    c = pl->unknown78 & 0x7f;
    if (pl->unknown68c9)
        c |= 0x80;
    if (obj->flags & 4)
        PutChar(p, end, c);
    else
        PutChar(p, end, 0);
    PutChar(p, end, pl->unknown74);
    PutChar(p, end, pl->unknownb4 >> 6);
    PutShort(p, end, obj->health);
    PutShort(p, end, OBJ_FIELD(obj, short, 0xe4));
    if (!g_9dae04 && g_ReplayTime > 0)
        PutShort(p, end, g_ReplayTime / 62);
    else
        PutShort(p, end, -1);
    return p - buf;
}


// Writes the number of the object obj (-1: none) at q.
static inline void PutObjNumber(char *q, OBJECT *obj)
{
    if (obj)
        *(short *)q = OBJINDEX(obj);
    else
        *(short *)q = -1;
}

// 0x49f400: the players in the game (when pl is used and a is set): for
// each player of the team of pl (of all the teams when its byte
// +0xade09 is set) its id and the number of its soldier. The bots only
// when 0x9f2194 is set.
// near: the stack slots (retail: a frame of 0xb0 bytes, count above end
// and one more scalar slot) and the branch order of on (retail puts on = 0
// first; the inverted test, ?: and on = a with a later test of 0 do not
// give it).
int BuildState(char *buf, int size, SVRPLAYER *pl, int a)
{
    int count;
    char *p = buf;
    char *end = buf + size;
    int on;

    if (pl && pl->used)
        on = a;
    else
        on = 0;
    {
        int team = pl->team;
        int all = (unsigned char)pl->unknownade09;
        int n;
        int k;
        char *q;
        char tmp[0xa4];
        SVRPLAYER *other;

        if (!on)
            PutChar(p, end, on);
        else {
            count = g_Server->count;
            other = g_Server->players;
            k = 0;
            q = tmp;
            for (n = count; n > 0; n--, other++) {
                if (!other->used || !other->obj)
                    continue;
                if (other->bot && !g_9f2194)
                    continue;
                if (other->unknownade09 && other->unknownaee24)
                    continue;
                if (team != other->team && !all)
                    continue;
                if (k >= count)
                    continue;
                *q++ = (char)other->id;
                PutObjNumber(q, other->obj);
                q += 2;
                k++;
            }
            PutChar(p, end, k);
            for (q = tmp, n = k; n > 0; n--) {
                PutChar(p, end, *q);
                q++;
                PutShort(p, end, *(short *)q);
                q += 2;
            }
        }
    }
    return p - buf;
}

extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
extern int g_9f2204;                                         // 0x9f2204 (not defined yet)

// 0x49f1a0: the information of the player pl that the flags ask for: its
// id, the flags, its object, its name (1), a text (2), its PUBPCID (0x10),
// its team (4), its medic state (8), a byte of the host (0x20). A free
// player has the flag 0x80 and nothing more.
int BuildPlayerInfo(char *buf, int size, SVRPLAYER *pl, int flags)
{
    char *p = buf;
    char *end = buf + size;
    OBJECT *obj = pl->obj;
    char c;

    if (!pl->used || !obj)
        flags = 0x80;
    else
        flags &= ~0x80;
    PutChar(p, end, pl->id);
    PutChar(p, end, flags);
    if (!(flags & 0x80)) {
        PutChar(p, end, OBJINDEX(obj));
        if (flags & 1) {
            if (!pl->used)
                PutText(p, end, g_NoText);
            else
                PutText(p, end, pl->name);
        }
        if (flags & 2) {
            if (!pl->used)
                PutText(p, end, g_NoText);
            else
                PutText(p, end, g_NoText);
        }
        if (flags & 0x10) {
            if (!pl->used)
                PutText(p, end, g_NoText);
            else
                PutText(p, end, pl->pcid);
        }
        if (flags & 4) {
            if (!pl->used)
                PutChar(p, end, 0);
            else
                PutChar(p, end, pl->team);
        }
        if (flags & 8) {
            if (!pl->used)
                PutChar(p, end, 0);
            else {
                c = pl->unknown78 & 0x7f;
                if (pl->unknown68c9)
                    c |= 0x80;
                if (obj->flags & 4) {
                    if (pl->unknown7c && !pl->unknown68c9)
                        PutChar(p, end, 0);
                    else
                        PutChar(p, end, c);
                } else
                    PutChar(p, end, 0);
            }
        }
        if (flags & 0x20) {
            if (!pl->used)
                c = 0;
            else if (!g_Multiplayer)
                c = 0;
            else if (g_9f218c != 1)
                c = 0;
            else if (g_9f2204 != -1)
                c = 0;
            else
                c = pl->unknownaee84;
            PutChar(p, end, c);
        }
    }
    return p - buf;
}

// The team of the player pl; 0 if the player has no soldier or the game
// has no teams.
inline SVRTEAM *PlayerTeam(SVRPLAYER *pl)
{
    if (!pl->obj || !g_GameType || g_GameType == 4 || g_GameType == 9)
        return 0;
    return &g_Teams[pl->obj->side];
}

// The writes of the message as macros, for a function that also has a
// pointer local (BuildPlayerInfo2). PutInt, PutChar and PutText take p by
// reference: p is then a local whose address is used, and when the function
// assigns an address to a pointer local, VC6 keeps p in memory (a store
// after each step and a load after each write). With the macros p stays in
// a register.
#define PUTINT(v) { p += sizeof(int); if (p < end) ((int *)p)[-1] = (v); }
#define PUTCHAR(v) { if (++p < end) p[-1] = (v); }
#define PUTTEXT(s) \
    { \
        char *s_ = (s); \
        int n_ = end - p; \
        if (n_ > 0) { \
            if (s_) \
                StrCopy(p, s_, n_); \
            else \
                *p = 0; \
            p += strlen(p) + 1; \
        } \
    }

// 0x49f630: the information of the player pl (when a is set): its id, its
// names, its statistics and those of its team (when the game has teams).
int BuildPlayerInfo2(char *buf, int size, SVRPLAYER *pl, int a)
{
    char *p = buf;
    char *end = buf + size;
    SVRTEAM *t;

    if (a) {
        PUTCHAR(pl->id);
        PUTTEXT(pl->name);
        PUTTEXT(pl->unknownad9cc);
        PUTINT(pl->unknownadaf4);
        PUTINT(pl->unknownadaf8);
        PUTINT(pl->unknownada8c);
        PUTINT(pl->unknownada90);
        PUTINT(pl->unknownada94);
        PUTINT(pl->unknownada98);
        PUTINT(pl->points);
        PUTINT(pl->unknownadaa8);
        PUTINT(pl->unknownadaac);
        PUTINT(pl->unknownadab0);
        PUTINT(pl->unknownadab4);
        PUTINT(pl->unknownadab8);
        PUTINT(pl->unknownadabc);
        PUTINT(pl->unknownadac0);
        PUTINT(pl->unknownadac4);
        t = PlayerTeam(pl);
        if (!t) {
            PUTCHAR(0);
        } else {
            PUTCHAR(1);
            PUTCHAR(pl->obj->side);
            PUTINT(t->values[35]);
            PUTINT(t->values[36]);
            PUTINT(t->values[9]);
            PUTINT(t->values[10]);
            PUTINT(t->values[11]);
            PUTINT(t->values[12]);
            PUTINT(t->unknowne4);
            PUTINT(t->values[16]);
            PUTINT(t->values[17]);
            PUTINT(t->values[18]);
            PUTINT(t->values[19]);
            PUTINT(t->values[20]);
            PUTINT(t->values[21]);
            PUTINT(t->values[22]);
            PUTINT(t->values[23]);
            PUTINT(t->count);
            PUTINT(t->unknowne4);
        }
    }
    return p - buf;
}

// 0x4a3180: the game starts again: the players in the game go back to the
// state 3 (those in the states 4..9 get the message 0x21), their soldiers,
// counts and statistics are cleared; a free player is cleared whole. The
// teams with players keep their names.
// near: retail has a direct jump table for the state, ours a byte-indexed
// one (as SetPlayerState 0x4b1690), and other registers.
void ServerRestart(void)
{
    SVRPLAYER *pl;
    SVRTEAM *t;
    int i;

    MakeGameStats(0, 0);
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (pl->used) {
        switch (pl->state) {
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            g_SendFlags = SEND_PLAYER;
            g_SendPlayer = pl;
            g_ServerMsg.len = 0;
            ServerSend(0x21, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            SetPlayerState(pl, 3);
            break;
        case -1:
        case 1:
        case 2:
        case 3:
            break;
        case 0:
            SetPlayerState(pl, 3);
            break;
        default:
            SetPlayerState(pl, 3);
            break;
        }
        pl->obj = 0;
        pl->unknown70 = 0;
        pl->unknown74 = 0;
        pl->unknown78 = 0;
        pl->unknown68c9 = 0;
        pl->unknown80 = 0;
        pl->unknown68cc = 0;
        pl->unknown68d0 = 0;
        pl->unknownb4 = 0;
        pl->unknownada44 = 0;
        ((PLAYERSTATS *)&pl->unknownada8c)->Clear();
        pl->points = 0;
        pl->unknownadb24 = 0;
        pl->unknownadb28 = 0;
        pl->unknown68ee = 0;
        pl->unknown68f0 = 0;
        pl->unknown68f2 = 0;
        pl->unknown68f4 = 0;
        } else {
            memset(pl, 0, sizeof(*pl));
            pl->id = i;
        }
    }
    for (t = g_Teams; t < &g_Teams[70]; t++) {
        if (t->values[8]) {
            ((PLAYERSTATS *)&t->values[9])->Clear();
            t->points = 0;
            t->count = 0;
            t->unknowne4 = 0;
        } else
            memset(t, 0, sizeof(*t));
    }
}
