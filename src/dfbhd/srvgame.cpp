// srvgame.cpp -- the game of the server: the effects and the sounds that
// it sends, the accessors of the player of the host, the end of the
// server, the ban list, the players that it adds and removes, the rounds
// that the clients fire.
// Reconstructed for dfsrc from dfbhd.exe (0x4a3320..0x4ab870). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "server.h"

// The ban list (novaworld.cpp's list of names with values).
struct BANLIST {
    int Save(char *file);                       // 0x4868e0
};

extern "C" {
EFFECT *SpawnEffect(OBJECT *owner, void *params, VECTOR *pos, int effect); // 0x55c0e0
void Unknown475460(OBJECT *obj);                             // 0x475460
void PlaySound3(int sound, VECTOR *pos, OBJECT *src);       // 0x4be5d0
void FreeSortList(void **list);                              // 0x4bd260
void NameListFree(BANLIST **plist);                          // 0x486530
BANLIST *NameListLoad(char *file);                           // 0x4865a0
BANLIST *NameListNew2(void);                                 // 0x486500
int Unknown467290(int a);                                    // 0x467290
char *MenuText(char *section, char *key);                    // 0x4b4e50
void ServerLogLine(char *text);                              // 0x499080 (serverlog.cpp)
void InitStats(void);
void FlagTaken(OBJECT *obj, OBJECT *flag);
void NearestFlagBase(void);                                  // 0x4890f0 (player.cpp)
void ServerRemovePlayer(SVRPLAYER *pl);                      // 0x4a7900
void PlayerRemovedCB(void);
void ReportNoStrikes(void);
void Report(char *text, int a, int b);                  // 0x462eb0
void ScoreEvent(int a, OBJECT *obj, int kind, OBJECT *other, int b); // 0x4c14a0
void PlayerKilled(OBJECT *obj, OBJECT *killer, int how);     // 0x4a5b10
void ObjectKilled(OBJECT *obj, OBJECT *killer, int how);     // 0x4a5e60
void ServerRemoveObject(OBJECT *obj);                        // 0x4a6120
void *GiveWeapon(void *slots, OBJECT *owner, OBJECT *from);  // 0x4c90e0
void FreeObject(OBJECT *obj);                                // 0x4418b0
void Unknown4d1eb0(OBJECT *obj);                             // 0x4d1eb0
void SlotsAmmo(void *slots, int *ammo, int mode);            // 0x4c94b0
void ReloadWeapons(int *ammo, void *slots, OBJECT *obj);     // 0x4cd120
void ServerResetStrikes(int a);                              // 0x4a3540
void FireSmoke(OBJECT *obj, int *pos, int kind);             // 0x43dd70
void Unknown4da470(char *dst, char *name);                   // 0x4da470
int Distance(int a, int b, int c);                           // 0x55e6a0
void DropObject(OBJECT *obj);                                // 0x43d420
void ReturnFlag(OBJECT *obj);                             // 0x43e3d0
}

extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9dae04;                                         // 0x9dae04
extern CLINKS g_ServerLinks;                                 // 0x9e4728
extern CPtrArray g_ServerLinks2;                             // 0x9eab08
extern CLock g_ServerLock;                                   // 0x9eaad0
extern BANLIST *g_BanList;                                   // 0x9ed5d4
extern void *g_9ed5fc;                                       // 0x9ed5fc

extern int g_Replay;                                         // 0x9f2190
extern int g_NetFromId;                                      // 0x65dcb8 (netapi.cpp)
extern void *g_NetJoinUserData;                              // 0x65dcdc (netapi.cpp)
extern int g_9f21a4;                                         // 0x9f21a4
extern OBJECT *g_Player;                                     // 0x96c290
extern int g_9e0624[8];                                      // 0x9e0624
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects;                                     // 0x683f10
extern unsigned char g_SideList[8];                          // 0x715754, the sides of the mission (0 or 0xff ends it)
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_9f2154, g_9f2158, g_9f215c, g_9f2160;          // 0x9f2154..: options of the game
extern int g_9f3660;                                         // 0x9f3660, a color
extern int g_65dcb0;                                         // 0x65dcb0
extern int g_9dade8, g_9dadec, g_9dadf0, g_9dadf4, g_9dadf8, g_9dadfc; // 0x9dade8..
extern int g_StrikesLeft;                                    // 0x9dddd4
extern char g_9f21e8;                                        // 0x9f21e8
extern int g_PlayerStats[][0xce];                            // 0xa055f4
extern int g_9ddcb4;                                         // 0x9ddcb4
extern int g_9ddcb8;                                         // 0x9ddcb8
extern int g_9ddcc4;                                         // 0x9ddcc4
extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard

SVRTEAM g_Teams[70];                                         // 0x9e06b8
int g_StatAI;                                                // 0x9eaa30
int g_StatSides;                                             // 0x9eaa34
int g_StatEnemies;                                           // 0x9eaa38
int g_StatVehicles;                                          // 0x9eaa3c
int g_StatSoldiers;                                          // 0x9eaa40
int g_StatAircraft;                                          // 0x9eaa44
int g_StatScores;                                            // 0x9eaa78
int g_StatPoints;                                            // 0x9eaa7c

OBJECT g_EffectObj;                                          // 0x9ed338
int g_9ed618;                                                // 0x9ed618
void *g_9ed61c;                                              // 0x9ed61c, an index (BuildIndex)
int g_9ed620;                                                // 0x9ed620, its count

// The player of the object obj, or 0 (a count down).
static inline SVRPLAYER *FindPlayerIn(OBJECT *obj)
{
    SVRPLAYER *pl;
    int n;

    if (obj && g_Server)
        for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
            if (pl->used && pl->obj == obj)
                return pl;
    return 0;
}

// 0x4a3330: an effect and a sound set at pos (message 0x23 to all).
void ServerEffect(VECTOR *pos, int effect, int soundset)
{
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    g_ServerMsg.len = BuildNamed(g_ServerMsg.data, sizeof(g_ServerMsg.data), (int *)pos, effect, (char *)soundset);
    ServerSend(0x23, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    SpawnEffect(0, 0, pos, effect);
    memset(&g_EffectObj, 0, sizeof(g_EffectObj));
    g_EffectObj.pos.x = pos->x;
    g_EffectObj.pos.y = pos->y;
    g_EffectObj.pos.z = pos->z;
    Unknown475460(&g_EffectObj);
    PlaySound3(soundset, pos, &g_EffectObj);
}

// 0x4a3f00: obj picks up the item (message 0x19 to the players in the
// states 8, 9; in the game kind 7 the item is finished).
void ServerPickup(OBJECT *obj, OBJECT *item)
{
    if (!g_Replay)
        return;
    FindPlayerIn(obj);
    ScoreEvent(g_9f21a4, obj, 1, item, 0);
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x13, OBJINDEX(obj), 0,
                                      item->pos.x, item->pos.y);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    if (g_9f21a4 == 7) {
        FinishObject(item);
        return;
    }
    DropObject(obj);
    ReturnFlag(item);
}

extern "C" int HostSendTo(int to, void *data, int size);     // 0x431fb0 (netmsg.cpp)

// A packet of the server to a player (as clientovr.cpp's).
struct SVRPACKET {
    unsigned int seq;
    unsigned int ack;
    char data[0x2000 - 8];
};

extern void *g_StatsBlock;                                   // 0x7f2c38 (netmsg.cpp)
extern int g_KeepStats;                                      // 0x7f2c3c (netmsg.cpp)
extern "C" int PutQueued(char *buf, int flags, char type, int unused, void *data, int size); // 0x431cb0 (netmsg.cpp)

// 0x4a4030: sends the waiting messages of the player pl in one packet
// (as the client's SendQueued 0x4253c0); a player in the game (states
// 8, 9) with the bytes +0xad9bc and +0xad9bd gets a message 0x3a instead.
// near: registers (retail loads the bytes +0xad9bc again; the increment
// of the sequence number uses two registers), as SendQueued.
void ServerSendQueued(SVRPLAYER *pl)
{
    SVRPACKET pkt;
    char *q;
    QUEUED *e;
    QUEUED *next;
    char m[0x40];
    int *w;
    int n;

    if (!pl->used || pl->net.full)
        return;
    if (!(pl->unknownad9bd && pl->unknownad9bc) && !pl->net.changed && !pl->net.unknown19)
        return;
    pl->net.unknown1c = pkt.seq = pl->net.unknown1c + 1;
    pkt.ack = pl->net.unknown20;
    q = pkt.data;
    if ((pl->state == 8 || pl->state == 9) && pl->unknownad9bc && pl->unknownad9bd) {
        w = (int *)m;
        *w++ = pl->unknownad9c0;
        n = (char *)w - m;
        q += PutQueued(q, 0, 0x3a, 0, m, n);
        if (g_KeepStats)
            AddIdKey((IDTABLE *)g_StatsBlock, 0x3a, n);
    } else {
        e = pl->net.used.head;
        while (e) {
            next = e->next;
            if (!e->seq) {
                if ((char *)&pkt + sizeof(pkt) - q < e->len + 10)
                    next = 0;
                else {
                    e->seq = pl->net.unknown1c;
                    q += PutQueued(q, e->flags, e->type, e->sent, e->data, e->len);
                    if (g_KeepStats)
                        AddIdKey((IDTABLE *)g_StatsBlock, e->type, e->len);
                }
            }
            e = next;
        }
    }
    if (HostSendTo(pl->netid, &pkt, q - (char *)&pkt) >= 0)
        CountSent((NETCOUNTS *)pl->net.unknowna702c, q - (char *)&pkt);
    pl->net.unknown19 = 0;
    pl->net.changed = 0;
}

// 0x4a4200: sends the messages of the packet seq of the player pl again
// (as the client's ResendPacket 0x4254f0); a player in the game (states
// 8, 9) with the bytes +0xad9bc and +0xad9bd gets a message 0x3a instead.
void ServerResendPacket(SVRPLAYER *pl, unsigned int seq)
{
    SVRPACKET pkt;
    char *q;
    QUEUED *e;
    char m[0x40];
    int *w;
    int n;

    if (!seq || !pl->used || pl->net.full)
        return;
    pkt.ack = pl->net.unknown20;
    pkt.seq = seq;
    q = pkt.data;
    if ((pl->state == 8 || pl->state == 9) && pl->unknownad9bc && pl->unknownad9bd) {
        w = (int *)m;
        *w++ = pl->unknownad9c0;
        n = (char *)w - m;
        q += PutQueued(q, 0, 0x3a, 0, m, n);
        if (g_KeepStats)
            AddIdKey((IDTABLE *)g_StatsBlock, 0x3a, n);
    } else {
        for (e = pl->net.used.head; e; e = e->next)
            if (e->seq == seq) {
                q += PutQueued(q, e->flags, e->type, e->sent, e->data, e->len);
                if (g_KeepStats)
                    AddIdKey((IDTABLE *)g_StatsBlock, e->type, e->len);
            }
    }
    if (HostSendTo(pl->netid, &pkt, q - (char *)&pkt) >= 0)
        CountSent((NETCOUNTS *)pl->net.unknowna702c, q - (char *)&pkt);
    if (seq == (unsigned int)pl->net.unknown1c + 1 && !pl->net.changed)
        pl->net.unknown1c++;
}

// 0x4a4380: sends the ids of the packets that came from the player pl
// (all of them in the mode 2) as a packet without a number (as the
// client's SendAcks 0x425690).
void ServerSendAcks(SVRPLAYER *pl, int mode)
{
    SVRPACKET pkt;
    char *q;
    int n;
    int i;
    int all;
    int ids[32];

    if (pl->net.full)
        return;
    pkt.ack = pl->net.unknown20;
    pkt.seq = 0;
    all = 0;
    q = pkt.data;
    if (mode == 2)
        all = 1;
    n = ListMissing(ids, 32, &pl->net, (CFileList *)pl->files, all);
    for (i = 0; i < n; i++)
        PutInt(q, (char *)&pkt + sizeof(pkt), ids[i]);
    if (HostSendTo(pl->netid, &pkt, q - (char *)&pkt) >= 0)
        CountSent((NETCOUNTS *)pl->net.unknowna702c, q - (char *)&pkt);
    pl->acks++;
}

extern int g_LogCount;                                       // 0x9ed604 (serverlog.cpp)
extern int g_LogOn;                                          // 0x9ed608 (serverlog.cpp)
extern char g_LogLines[20][512];                             // 0x9eab18 (serverlog.cpp)
extern "C" int BuildIndex(void *ptable, int *pcount, void *list); // 0x431ac0 (netmsg.cpp)

// 0x4a4530: the end of the server: the team 0, the players and their
// connections, the index, the session; the lines of the server log go
// to _svrlog.txt. Retail bug: each line is given to fprintf as its
// format.
void ServerShutdown(void)
{
    SYSTEMTIME st;
    FILE *f;
    SVRPLAYER *pl;
    int n;
    int i;

    ServerInitTeam(0);
    if (g_Server) {
        for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
            if (pl->used) {
                pl->netconn = 0;
                pl->unknownad9b8 = 0;
            }
        if (g_Server) {
            free(g_Server);
            g_Server = 0;
        }
    }
    BuildIndex(&g_9ed61c, &g_9ed620, 0);
    EndSession();
    if (g_LogOn && (f = fopen("_svrlog.txt", "a")) != 0) {
        for (i = 0; i < g_LogCount; i++) {
            fprintf(f, g_LogLines[i]);
            GetLocalTime(&st);
            fprintf(f, " - %i/%i/%i, %i:%02i:%02i\n", st.wMonth, st.wDay, st.wYear, st.wHour,
                    st.wMinute, st.wSecond);
        }
        fclose(f);
        g_LogCount = 0;
        memset(g_LogLines, 0, sizeof(g_LogLines));
    }
}

// 0x4a37d0: the value of the statistic stat (1..30) of the record v (n:
// the factor of the statistic 5; 21 is a ratio, -1 when its divisor is 0).
// near: retail puts the one body of the cases 18 and 28 at the place of
// 28 (ours: of 18; with "case 18: case 28:" the registers of 19, 20 change).
int StatValue(int stat, int *v, int n)
{
    switch (stat) {
    case 1:
        return v[0];
    case 2:
        return v[1];
    case 3:
        return v[2];
    case 4:
        return v[3];
    case 5:
        return v[4] * n;
    case 6:
        return v[7];
    case 7:
        return v[8];
    case 8:
        return v[9];
    case 9:
        return v[10];
    case 10:
        return v[11];
    case 11:
        return v[12];
    case 12:
        return v[13];
    case 13:
        return v[14];
    case 14:
        return v[15];
    case 15:
        return v[16];
    case 16:
        return v[17];
    case 17:
        return v[18];
    case 18:
        return v[20];
    case 19:
        return v[26];
    case 20:
        return v[27];
    case 21:
        if (v[2])
            return v[10] / v[2];
        return -1;
    case 22:
        return v[21];
    case 23:
        return v[22];
    case 24:
        return v[23];
    case 25:
        return v[24];
    case 26:
        return v[25];
    case 27:
        return v[19];
    case 28:
        return v[20];
    case 29:
        return v[21];
    case 30:
        return v[28];
    default:
        return 0;
    }
}

char g_ClassText[0x20];                                      // 0x9ea7ec

// 0x4a82a0: the text of the class c of a soldier (section "ServerCTA";
// "?" when there is none).
char *ClassText(int c)
{
    char key[32];
    char *text;

    if (!c)
        strcpy(key, "?");
    else if (c == 1)
        strcpy(key, "Delta");
    else if (c == 2)
        strcpy(key, "Ranger");
    else if (c == 3)
        strcpy(key, "Tenth");
    else if (c == 4)
        strcpy(key, "SAS");
    else if (c == 5)
        strcpy(key, "Cqb");
    else if (c == 6)
        strcpy(key, "Medic");
    else if (c == 7)
        strcpy(key, "Sniper");
    else if (c == 8)
        strcpy(key, "Gunner");
    else if (c == 9)
        strcpy(key, "Cqb");
    else if (c == 10)
        strcpy(key, "Medic");
    else if (c == 11)
        strcpy(key, "Sniper");
    else if (c == 12)
        strcpy(key, "Gunner");
    else
        strcpy(key, "?");
    text = MenuText("ServerCTA", key);
    if (!text)
        strcpy(g_ClassText, "?");
    else
        strcpy(g_ClassText, text);
    return g_ClassText;
}

// 0x4a4440 (clientovr.cpp's ReplayState2; the function table has no row
// for it: its call is a jump)
int ReplayState2(void)
{
    if (!g_Multiplayer)
        return 0;
    return g_Server->players->unknown70;
}

// 0x4a4460
int HostUnknown74(void)
{
    if (!g_Multiplayer)
        return 0;
    return g_Server->players->unknown74;
}

// 0x4a4480
int HostUnknown78(void)
{
    if (!g_Multiplayer)
        return 0;
    return g_Server->players->unknown78;
}

// 0x4a44a0
int HostUnknownB4(void)
{
    return g_Server->players->unknownb4;
}

// 0x4a44b0: the health of the soldier of the host.
short HostHealth(void)
{
    OBJECT *obj;
    short v;

    v = 0;
    obj = g_Server->players->obj;
    if (obj)
        v = obj->health;
    return v;
}

// 0x4a44d0
short HostUnknownE4(void)
{
    OBJECT *obj;
    short v;

    v = 0;
    obj = g_Server->players->obj;
    if (obj)
        v = OBJ_FIELD(obj, short, 0xe4);
    return v;
}

// 0x4a44f0
int Get9dae04(void)
{
    return g_9dae04;
}

// 0x4a4500: frees the lists of the server.
void ServerFreeLists(void)
{
    FreeSortList(&g_9ed5fc);
    g_ServerLinks.Free();
    g_ServerLinks2.~CPtrArray();
    g_ServerLock.~CLock();
}

// 0x4a4940
void ServerInitTeams(void)
{
    ServerInitTeam(0);
    ServerInitTeam(1);
    g_9ed618 = Unknown467290(0);
}

// 0x4a4960: loads the ban list (a new one is saved if there is none).
void LoadBanList(void)
{
    NameListFree(&g_BanList);
    g_BanList = NameListLoad("banlist.txt");
    if (!g_BanList) {
        g_BanList = NameListNew2();
        if (g_BanList)
            g_BanList->Save("banlist.txt");
    }
}

// 0x4a49a0
void FreeBanList(void)
{
    NameListFree(&g_BanList);
}

// Sends the option o to the player pl (message 0x3e).
static inline void SendOption(SVRPLAYER *pl, char o)
{
    char *p;

    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    p = g_ServerMsg.data;
    *p++ = o;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x3e, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4a50d0: the options of the game to the player id.
void ServerSendOptions(int id)
{
    SVRPLAYER *pl;

    if (id < 0 || id >= g_Server->count)
        return;
    pl = &g_Server->players[id];
    if (!pl || !pl->used)
        return;
    if (g_9f2154)
        SendOption(pl, 0);
    if (g_9f2158)
        SendOption(pl, 5);
    if (g_9f215c)
        SendOption(pl, 6);
    if (g_9f2160)
        SendOption(pl, 7);
}

// 0x4a5860: the names of the teams ("Team Names" of the string table).
void LoadTeamNames(void)
{
    char key[32];
    int i;

    for (i = 0; i < 70; i++) {
        sprintf(key, "TEAM%03i", i);
        strcpy(g_Teams[i].name, MenuText("Team Names", key));
    }
}

// 0x4a58e0: the object obj is destroyed (message 0x22 to the players in
// the states 8, 9 that are not bots).
void Destroyed(OBJECT *obj, int how)
{
    short *p;

    OBJ_FIELD(obj, unsigned int, 0x294) = GetTickCount();
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = (short *)g_ServerMsg.data;
    *p++ = OBJINDEX(obj);
    *p++ = how;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0x22, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4a5940: counts a killed object in the statistics of the game.
void CountKill(OBJECT *obj)
{
    int kind;

    if (OBJ_FIELD(obj, char, 0x286)) {
        g_StatAI++;
        return;
    }
    if (obj->side == 0 || obj->side == 1)
        return;
    g_StatEnemies++;
    kind = OBJ_FIELD(obj->def, unsigned char, 0x166);
    switch (kind) {
    case 3:
    case 4:
        g_StatVehicles++;
        return;
    case 9:
        g_StatAircraft++;
        return;
    case 1:
    case 2:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
        g_StatSoldiers++;
        return;
    default:
        g_StatSoldiers++;
        break;
    }
}

// 0x4a59d0: the statistics of the game start again: the count of the sides
// of the mission and the objects that can be killed.
void InitStats(void)
{
    int i;

    for (i = 0; i < 8; i++)
        if (!g_SideList[i] || g_SideList[i] == 0xff)
            break;
    g_StatSides = i;
    g_StatAI = 0;
    g_StatEnemies = 0;
    g_StatVehicles = 0;
    g_StatSoldiers = 0;
    g_StatAircraft = 0;
    for (i = 0; i < g_NumObjects; i++)
        CountKill(&g_Objects[i]);
}

// 0x4a5ab0: the points of a score (the difficulty changes them).
void CountScore(int unused, int points)
{
    if (!g_Replay || g_Multiplayer)
        return;
    g_StatScores++;
    if (g_9f217c == -1) {
        g_StatPoints += points * 3 >> 2;
        return;
    }
    if (g_9f217c == 1)
        points = points * 3 >> 1;
    g_StatPoints += points;
}

// 0x4a5f90: the object obj killed other.
void Killed(OBJECT *obj, OBJECT *other, int how)
{
    if (!obj || !other || !g_Replay || !other->def || !OBJ_FIELD(other->def, short, 0x164))
        return;
    ScoreEvent(g_9f21a4, obj, 9, other, 0);
    if (g_Multiplayer)
        return;
    if (obj == g_Player)
        PlayerKilled(obj, other, how);
    else
        ObjectKilled(obj, other, how);
}

// 0x4a6010: the object obj is gone (message 0xe to the players in the
// states 8, 9 that are not bots).
void ObjectGone(OBJECT *obj)
{
    short *p;

    if (obj->flags & 1) {
        ServerRemoveObject(obj);
        return;
    }
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = (short *)g_ServerMsg.data;
    *p++ = OBJINDEX(obj);
    *p++ = obj->anim;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0xe, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ScoreEvent(g_9f21a4, (OBJECT *)obj->explosion, 0xb, obj, 0);
}

// The player of the object obj, or 0.
static inline SVRPLAYER *PlayerOf(OBJECT *obj)
{
    SVRPLAYER *pl;
    int i;

    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->obj == obj)
            return pl;
    return 0;
}

// 0x4a60a0: a player killed a player (nothing is done with them).
void PlayerKilledPlayer(int unused, OBJECT *killer, OBJECT *victim)
{
    SVRPLAYER *a;
    SVRPLAYER *b;

    if (!g_Multiplayer || !g_Replay || !victim)
        return;
    a = PlayerOf(killer);
    if (!a)
        return;
    b = PlayerOf(victim);
    if (!b)
        return;
}

// 0x4a6ab0: shows eight counters of the server.
void ShowServerCounts(void)
{
    char text[128];

    sprintf(text, "1:%i 2:%i 3:%i 4:%i 5:%i 6:%i 7:%i 8:%i", g_9e0624[0], g_9e0624[1], g_9e0624[2],
            g_9e0624[3], g_9e0624[4], g_9e0624[5], g_9e0624[6], g_9e0624[7]);
    Report(text, -1, 0x3a2);
}


// 0x4a6b20: obj takes the flag flag (message 0x19 to the players in the
// states 8, 9); a base, a flag or a bomb (the kinds 0xffb, 0xffd, 0xfff)
// also sends its links (message 0x2b).
void FlagTaken(OBJECT *obj, OBJECT *flag)
{
    int kind;

    if (!g_Replay)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x14,
                                      (char)OBJINDEX(obj), 0, flag->pos.x, flag->pos.y);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    if (obj == g_Player)
        NearestFlagBase();
    kind = flag->def->kind;
    if (kind == 0xffb || kind == 0xffd || kind == 0xfff) {
        g_SendFlags = SEND_STATE89;
        g_ServerMsg.len = BuildObjectLinks(g_ServerMsg.data, sizeof(g_ServerMsg.data), flag->flags & 0xff, flag);
        ServerSend(0x2b, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4a6c00: the object obj takes the weapon of from (message 0x32 to the
// players in the states 8, 9 that are not bots).
void TakeWeapon(OBJECT *obj, OBJECT *from)
{
    int *p;
    int a, b;

    if (!g_Replay)
        return;
    GiveWeapon(FindPlayerIn(obj)->weapons, obj, from);
    b = OBJINDEX(from);
    a = OBJINDEX(obj);
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = (int *)g_ServerMsg.data;
    *p++ = a;
    *p++ = b;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0x32, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4a6cb0: a text and a value to all (message 0x24 to the players in the
// states 8, 9 that are not bots).
void ServerText(char *text, short v)
{
    char *p = g_ServerMsg.data;
    char *end = g_ServerMsg.data + sizeof(g_ServerMsg.data);

    if (!g_Replay)
        return;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    PutText(p, end, text);
    PutShort(p, end, v);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x24, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// The data that a player sends with its join (g_NetJoinUserData).
struct JOINUSER {
    char name[0x11];                            // +0x00
    char a;                                     // +0x11
    char b;                                     // +0x12
    char unknown13[0x16 - 0x13];
    short c;                                    // +0x16
    char unknown18[0x20 - 0x18];
    char text[0x20];                            // +0x20
    unsigned short len;                         // +0x40
    char data[1];                               // +0x42
};

// A join of a player to the server (0x1044 bytes).
struct JOINREQ {
    int unknown00;                              // +0x00
    int from;                                   // +0x04, the network id
    char name[0x11];                            // +0x08
    char a;                                     // +0x19
    char b;                                     // +0x1a
    char unknown1b[0x1e - 0x1b];
    short c;                                    // +0x1e
    char text[0x20];                            // +0x20
    char data[0x1000];                          // +0x40
    int len;                                    // +0x1040
};

extern "C" void ServerJoinPlayer(JOINREQ *req);              // 0x4a7040

// 0x4a7b90: the callback of a join in a network game: the data of the
// player to ServerJoinPlayer.
void ServerJoinCB(void)
{
    JOINREQ req;
    char *u;
    char *p;
    int len;

    memset(&req, 0, sizeof(req));
    if (!g_Replay)
        return;
    u = (char *)g_NetJoinUserData;
    if (!u)
        return;
    p = u;
    req.from = g_NetFromId;
    req.unknown00 = 0;
    u += 0x40;
    StrCopy(req.name, p, sizeof(req.name));
    req.a = p[0x11];
    req.b = p[0x12];
    req.c = *(short *)(p + 0x16);
    req.len = 0;
    p += 0x20;
    StrCopy(req.text, p, sizeof(req.text));
    len = *(unsigned short *)u;
    if (len > 0 && len <= 0x1000) {
        req.len = len;
        memcpy(req.data, u + 2, len);
        req.data[0xfff] = 0;
    }
    ServerJoinPlayer(&req);
}

// 0x4a7c70: the network library removed the player of its last message
// (g_NetFromId): he is removed from the game.
void PlayerRemovedCB(void)
{
    SVRPLAYER *pl;
    int id;
    int i;

    if (!g_Replay)
        return;
    id = g_NetFromId;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->netid == id) {
            ServerRemovePlayer(pl);
            return;
        }
    ServerLogLine("PlayerRemovedCB(): Unable to find player!?");
}

// 0x4a7cd0: the players that wait to join join now.
void JoinWaiting(void)
{
    SVRPLAYER *pl = g_Server->players;
    int n;

    for (n = g_Server->count; n > 0; n--, pl++)
        if (pl->used && pl->unknownade0b)
            ServerJoin(pl, 0, 0, 0, 0);
}

// 0x4a8000: the text of rec and a place to the players in the states 8,
// 9 (message 0x31).
void ServerTextPlace(char *rec, int *v)
{
    if (!rec || !g_Replay)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildTextVector(g_ServerMsg.data, sizeof(g_ServerMsg.data), 1, rec + 4, v);
    ServerSend(0x31, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4a8120: the player id is kicked from the server (message 0x2a).
void ServerKick(int id)
{
    SVRPLAYER *pl;
    char text[64];
    char *p;

    if (!g_Replay || id < 0 || id >= g_Server->count)
        return;
    pl = &g_Server->players[id];
    if (!pl || !pl->used || pl->bot || pl->unknownade09)
        return;
    g_SendFlags = SEND_PLAYER;
    g_SendPlayer = pl;
    p = g_ServerMsg.data;
    *p++ = 1;
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x2a, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    sprintf(text, "%s %s", MenuText("Server", "STRSRV20"), pl->name);
    Report(text, g_9f3660, 0x3a2);
    if (!pl->bot && !pl->unknownade0b) {
        pl->unknownad9fc = 1;
        pl->unknownad9bd = 1;
        pl->unknownad9c0 = 0;
        pl->unknownad9bc = 1;
    }
}

// 0x4a8230: the object obj is finished (message 0xd to the players in the
// states 8, 9 that are not bots) and freed.
void FinishObject(OBJECT *obj)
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
        Unknown4d1eb0(obj);
    FreeObject(obj);
}

// 0x4a9540: the weapons of a player are filled again.
void ServerReloadPlayer(SVRPLAYER *pl)
{
    if (!pl->unknownada44) {
        SlotsAmmo(pl->weapons, pl->ammo, pl->charid);
        memset(pl->slotammo, 0, sizeof(pl->slotammo));
    }
    ReloadWeapons(pl->slotammo, pl->weapons, pl->obj);
    if (g_Player == pl->obj && OBJ_FIELD(g_Player, int, 0xdc))
        OBJ_FIELD(OBJ_FIELD(g_Player, int, 0xdc), int, 0x30) = 0;
}

// 0x4a95c0
void ServerResetGame(void)
{
    ServerResetStrikes(0);
    g_9ddcb4 = 0;
    g_9ddcb8 = 0;
    g_9ddcc4 = 0;
}

// 0x4a9b70: the statistic n (at most 0x27) of the player id.
int GetPlayerStat(int id, unsigned char n)
{
    if (g_9f21e8)
        return 0;
    if (n > 0x27)
        n = 0x27;
    if (!id || !n)
        return 0;
    return g_PlayerStats[id][n];
}

// 0x4aa810: smoke at pos (message 0x1d to the players in the states 8, 9
// that are not bots).
void ServerSmoke(OBJECT *obj, int *pos)
{
    if (!g_Replay)
        return;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    g_ServerMsg.len = BuildHitMsg(g_ServerMsg.data, sizeof(g_ServerMsg.data), 2, 200, obj, pos, 0x3333);
    ServerSend(0x1d, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    FireSmoke(obj, pos, 200);
}

// 0x4aa880: the object obj hit other (message 0x19 to the players in the
// states 8, 9; message 0x2b for the doors).
void ServerHit(OBJECT *obj, OBJECT *other, int x, int z)
{
    int kind;

    if (!g_Replay)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x15, OBJINDEX(obj), 0, x, z);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ScoreEvent(g_9f21a4, obj, 2, other, 0);
    FindPlayerIn(obj);
    kind = other->def->kind;
    if (kind == 0xffb || kind == 0xffd || kind == 0xfff) {
        g_SendFlags = SEND_STATE89;
        g_ServerMsg.len = BuildObjectLinks(g_ServerMsg.data, sizeof(g_ServerMsg.data), other->flags & 0xff, other);
        ServerSend(0x2b, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4aa990: (nothing is done with the player of obj.)
void ServerPlayerUnused(OBJECT *obj)
{
    if (!g_Replay)
        return;
    FindPlayerIn(obj);
}

// 0x4aaba0
void ClearServerCounts(void)
{
    g_9dadf0 = 0;
    g_9dadf4 = 0;
    g_9dade8 = 0;
    g_9dadf8 = 0;
    g_9dadec = 0;
    g_9dadfc = 0;
}

// 0x4ab660: the report of the text STRSRV16 of the server.
void ReportNoStrikes(void)
{
    Report(MenuText("Server", "STRSRV16"), g_9f3660, 0x3a2);
}

// 0x4ab690
void SetStrikesLeft(int unused, int n)
{
    g_StrikesLeft = n;
}

// 0x4ab6a0: the name, two values and the class of the player of the host.
void ServerSetHost(char *name, int a, int b, char charid)
{
    SVRPLAYER *host = g_Server->players;
    int team = 1;

    if (g_Multiplayer) {
        charid = host->charid;
        team = host->team;
    }
    host->netid = g_65dcb0;
    strcpy(host->name, name);
    host->unknowna0 = a;
    host->unknowna4 = b;
    host->team = team;
    host->charid = charid;
    host->unknownada30 |= 4;
    Unknown4da470(host->wpnames[0], host->unknownadb70);
}

extern int g_95b8c4;                                         // 0x95b8c4 (clientutil.cpp)
extern int g_9f21a0;                                         // 0x9f21a0

// 0x4ab750: the delay of the network game (0..100 frames) to the players
// in the states 8, 9 that are not bots (message 0x16), with a text.
void ServerSetDelay(int delay)
{
    char text[100];
    int *q;
    char *p;
    char *end;

    if (!g_Multiplayer || !g_Replay || delay < 0 || delay > 100)
        return;
    g_95b8c4 = delay;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    q = (int *)g_ServerMsg.data;
    *q++ = delay;
    g_ServerMsg.len = (char *)q - g_ServerMsg.data;
    ServerSend(0x16, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    sprintf(text, "Delay set to %ldms", g_9f21a0 * delay * 1000 / 62);
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = g_ServerMsg.data + 1;
    g_ServerMsg.data[0] = 0;
    end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    PutText(p, end, text);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0xf, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4a7d20: the nearest soldier of a player of another side (in the
// game), or 0.
OBJECT *NearestEnemy(SVRPLAYER *pl)
{
    OBJECT *me = pl->obj;
    int n = g_Server->count;
    SVRPLAYER *other = g_Server->players;
    OBJECT *best = 0;
    unsigned int bestd = 0x7fffffff;
    unsigned int d;
    OBJECT *obj;

    for (; n > 0; n--, other++) {
        if (!other->used || other == pl)
            continue;
        obj = other->obj;
        if (!obj || other->state != 8 || obj->side == me->side || (obj->flags & 4) || other->unknownade0b)
            continue;
        d = Distance(abs(obj->pos.x - me->pos.x), abs(obj->pos.y - me->pos.y), 0) >> 16;
        if (best && d >= bestd)
            continue;
        best = obj;
        bestd = d;
    }
    return best;
}

// 0x4aa710: killer destroyed obj in a game of the network (the score of
// the kill).
void ServerObjectKilled(OBJECT *killer, OBJECT *obj)
{
    if (!g_Multiplayer || !g_Replay || !obj || !obj->def)
        return;
    Destroyed(obj, 0);
    if (!(obj->def->flags & 0x8000))
        return;
    ScoreEvent(g_9f21a4, killer, 3, obj, 0);
    if (g_9f21a4 != 5 && g_9f21a4 != 6)
        return;
    FindPlayerIn(killer);
}

// 0x4a6860: the objects in the box (x0, y0, z0)..(x1, y1, z1) have no
// health.
void KillInBox(int x0, int y0, int z0, int x1, int y1, int z1)
{
    OBJECT *obj;
    int i;

    for (i = 0, obj = g_Objects; i < g_NumObjects; i++, obj++)
        if (obj->used && obj->pos.x >= x0 && obj->pos.x <= x1 && obj->pos.y >= y0 && obj->pos.y <= y1
            && obj->pos.z >= z0 && obj->pos.z <= z1 && !OBJ_FIELD(obj, int, 0xf8))
            obj->health = 0;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++)
        if (obj->used && obj->pos.x >= x0 && obj->pos.x <= x1 && obj->pos.y >= y0 && obj->pos.y <= y1
            && obj->pos.z >= z0 && obj->pos.z <= z1)
            obj->health = 0;
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++)
        if ((!obj->def || obj->def->category != 5) && obj->used && obj->pos.x >= x0 && obj->pos.x <= x1
            && obj->pos.y >= y0 && obj->pos.y <= y1 && obj->pos.z >= z0 && obj->pos.z <= z1)
            obj->health = 0;
}

// An address of a player of the network library.
struct ADDRREC {
    int kind;                                   // +0x00, 1: no name
    char *ip;                                   // +0x04, "a.b.c.d"
    char *name;                                 // +0x08
};

ADDRS g_Addr;                                                // 0x9dddd8

// The text after the next '.' of p (the '.' becomes the end of p).
static inline char *NextDot(char *p)
{
    while (*p) {
        if (*p == '.') {
            *p++ = 0;
            break;
        }
        p++;
    }
    return p;
}

// 0x4a6980: keeps the address and the name of a player.
int ServerAddAddress(ADDRREC *rec)
{
    int n = g_Addr.count;
    char *a, *b, *c, *d;
    int ia, ib, ic, id;

    if (!rec)
        return 0;
    a = rec->ip;
    b = NextDot(a);
    c = NextDot(b);
    d = NextDot(c);
    ia = atoi(a);
    ib = atoi(b);
    ic = atoi(c);
    id = atoi(d);
    g_Addr.addrs[n] = (((((id << 8) + ic) << 8) + ib) << 8) + ia;
    if (rec->kind == 1)
        strcpy(g_Addr.names[n], "?");
    else if (strlen(rec->name) >= 16)
        strcpy(g_Addr.names[n], "?");
    else
        strcpy(g_Addr.names[n], rec->name);
    g_Addr.count++;
    return 0;
}
