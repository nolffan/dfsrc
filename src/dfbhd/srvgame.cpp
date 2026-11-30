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
extern "C" int g_NetFromId;                                  // 0x65dcb8 (netapi.cpp)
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
