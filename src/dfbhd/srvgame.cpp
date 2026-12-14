// srvgame.cpp -- the game of the server: the effects and the sounds that
// it sends, the accessors of the player of the host, the end of the
// server, the ban list, the players that it adds and removes, the rounds
// that the clients fire.
// Reconstructed for dfsrc from dfbhd.exe (0x4a3320..0x4ab870). The name
// of the file is ours.

// <stdlib.h> must be before <windows.h>: VC6 calls first the function that
// is declared last, and ServerFrame calls GetTickCount() before rand() in
// one sum.
#include "dfint.h"
#include <stdlib.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "game.h"
#include "server.h"
#include "weapon.h"
#include "player.h"
#include "playertail.h"
#include "netqueue.h"
#include <math.h>
#include "dfsrc_net.h"

// The ban list (novaworld.cpp's list of names with values, NAMELIST of
// world.h; serverstat.cpp defines g_BanList as a BANLIST).
struct BANLIST;
struct NAMELIST {
    int Save(char *file);                       // 0x4868e0 (serverini.cpp)
};

extern "C" {
EFFECT *SpawnEffect(OBJECT *owner, void *params, VECTOR *pos, int effect); // 0x55c0e0
void FindObjectPlane(OBJECT *obj);                           // 0x475460
void PlaySound3(DFINT sound, VECTOR *pos, OBJECT *src);       // 0x4be5d0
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
void PlayerKilled(OBJECT *obj, OBJECT *killer, float how);   // 0x4a5b10
void PlayRadio(DFINT sound, VECTOR *pos);                      // 0x4be4d0 (dbf.cpp)
void ShowScoreText(char *text, int unused);                  // 0x51c630 (scores.cpp: one argument)
void SetStatsTitle(char *title, int mode);                   // 0x51c660
void SetStatsName(char *name);                               // 0x51c6a0

void ServerRemoveObject(OBJECT *obj);                        // 0x4a6120
void *GiveWeapon(void *slots, OBJECT *owner, OBJECT *from);  // 0x4c90e0
void FreeObject(OBJECT *obj);                                // 0x4418b0
void FireCharges(OBJECT *owner);                             // 0x4d1eb0 (projectile.cpp)
void SlotsAmmo(void *slots, int *ammo, int mode);            // 0x4c94b0
void ReloadWeapons(int *ammo, void *slots, OBJECT *obj);     // 0x4cd120
void ServerGameOver(int winner);                             // 0x4a3540
void FireSmoke(OBJECT *obj, int *pos, int kind);             // 0x43dd70
void SetNames(char *dst, char *name);                   // 0x4da470
int Distance(int a, int b, int c);                           // 0x55e6a0
void DropObject(OBJECT *obj);                                // 0x43d420
void ReturnFlag(OBJECT *obj);                             // 0x43e3d0
void ServerReceive(void);                                    // 0x4aa9e0
int HostRecv(int *slot, void *buf, int size, int *len, int *source); // 0x431e10 (netmsg.cpp)
void sys_Pump(void);                                         // 0x568fc0 (nlib.h)
unsigned int NwCrc(char *p, int n);                          // 0x485f60 (novaworld.cpp)
void NwDecode(char *data, int n, char *key);                 // 0x485fa0 (novaworld.cpp)
int HexLetters(unsigned char *text, unsigned char *out, int size); // 0x486150 (novaworld.cpp)
void *NameValueFind(BANLIST *list, char *name);              // 0x486340 (novaworld.cpp)
int FindKeyValue(char *buf, int len, char *key, char *out, int size); // 0x4a6d50
}

extern int g_Multiplayer;                                    // 0x9f2188
extern CLINKS g_ServerLinks;                                 // 0x9e4728
extern CPtrArray g_ServerLinks2;                             // 0x9eab08
extern CLock g_ServerLock;                                   // 0x9eaad0
extern BANLIST *g_BanList;                                   // 0x9ed5d4
extern void *g_9ed5fc;                                       // 0x9ed5fc

extern int g_IsHost;                                         // 0x9f2190
extern int g_9f218c;                                         // 0x9f218c, 1: the server
extern int g_9f21f8;                                         // 0x9f21f8, the PUBPCID check is on
extern "C" int g_NetFromId;                                      // 0x65dcb8 (netapi.cpp)
extern "C" void *g_NetJoinUserData;                              // 0x65dcdc (netapi.cpp)
extern int g_GameType;                                       // 0x9f21a4
extern int g_9e0624[8];                                      // 0x9e0624
extern OBJECT *g_ObjectsB;                                   // 0x715904
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects;                                     // 0x683f10
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_SideList ((unsigned char *)&g_MapHeader + 0xbc)    // 0x715754, the sides of the mission (0 or 0xff ends it)
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_OptionNoFlags, g_OptionNoRecoil, g_OptionNoXhair, g_OptionNoScope;          // 0x9f2154..: options of the game
#include "blk_colors.h"
#include "blk_client.h"
extern "C" int g_NetPlayerId;                                // 0x65dcb0 (netapi.cpp)
extern int g_StrikesLeft;                                    // 0x9dddd4
extern char g_9f21e8;                                        // 0x9f21e8
extern WEAPONDEF g_WeaponDefs[NUMWEAPONDEFS];                // 0xa05360 (weapon.cpp)
extern int g_Seed;                                           // 0xe934f8 (fixmath.cpp)
extern int g_9ed5e8;                                         // 0x9ed5e8 (serverstat.cpp)

// A round that a player fires (0x30 bytes): the server makes a SHOTREQ
// (client.h) of it and keeps an event record.
struct SHOTARGS {
    PLACE *place;                               // +0x00
    OBJECT *obj;                                // +0x04, the owner
    int flags;                                  // +0x08, 2: the weapon gives +0x18
    int weapon;                                 // +0x0c, the id of the weapon
    int id;                                     // +0x10
    int bar;                                    // +0x14
    char c;                                     // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    DFINT unknown2c;                              // +0x2c
};
// The shot that rounds.cpp fires (0x2c bytes: client.h's SHOTREQ).
struct SVRSHOT {
    PLACE *pl;                                  // +0x00
    OBJECT *obj;                                // +0x04
    int id;                                     // +0x08
    WEAPONDEF *def;                             // +0x0c
    int bar;                                    // +0x10
    char c;                                     // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int d;                                      // +0x28
};
extern "C" {
OBJECT *GetRounds(void);                                 // 0x48e210 (rounds.cpp)
int FireShot(SVRSHOT *req);                             // 0x48e2c0 (rounds.cpp)
}

// The .bss 0x9dade8..0x9ddcc4 (after that of script.cpp, before that of
// server.cpp). This file reads all of these globals; the other readers
// are psp.cpp, server.cpp, serverstat.cpp, units.cpp, scan.cpp and
// score.cpp. The addresses of the master server 0x9dda50..0x9ddb10 are
// in client.cpp.
int g_9dade8;                                                // 0x9dade8
int g_9dadec;                                                // 0x9dadec
int g_9dadf0;                                                // 0x9dadf0
int g_9dadf4;                                                // 0x9dadf4
int g_9dadf8;                                                // 0x9dadf8
int g_9dadfc;                                                // 0x9dadfc
int g_9dae00;                                                // 0x9dae00
int g_9dae04;                                                // 0x9dae04
int g_9dae08;                                                // 0x9dae08
int g_9dae18;                                                // 0x9dae18
int g_9dae1c;                                                // 0x9dae1c
EVENTREC g_EventRecs[256];                                   // 0x9dae20 (serverstat.cpp)
int g_NumEventRecs;                                          // 0x9dda20
int g_EventRecNext;                                          // 0x9dda24, the next record of the ring
int g_Difficulty;                                            // 0x9dda2c (scan.cpp)
int g_9dda28;                                                // 0x9dda28, 300 at the start
int g_9dda30;                                                // 0x9dda30 (psp.cpp: Set9dda30)
int g_9dda34;                                                // 0x9dda34 (psp.cpp: Toggle9dda34)
int g_9dda38;                                                // 0x9dda38 (psp.cpp: Toggle9dda38)
unsigned long g_9dda40;                                      // 0x9dda40, the port that is open
unsigned int g_9dda44;                                       // 0x9dda44, a random key (1000..9999)
unsigned int g_9dda48;                                       // 0x9dda48, a random key (100000..999999), the echo key
unsigned long g_9dda4c;                                      // 0x9dda4c, the start of the game (GetTickCount)
int g_9ddca4;                                                // 0x9ddca4, the objects of the kind 0xffb
int g_9ddca8;                                                // 0x9ddca8, the objects of the kind 0xffd
int g_9ddcac;                                                // 0x9ddcac, of the side 2 with the flag 0x8000
int g_9ddcb0;                                                // 0x9ddcb0, of the side 1 with the flag 0x8000
int g_9ddcb4;                                                // 0x9ddcb4
int g_9ddcb8;                                                // 0x9ddcb8
int g_9ddcbc;                                                // 0x9ddcbc, the games that the team 3 won
int g_9ddcc0;                                                // 0x9ddcc0, the games that the team 4 won
int g_9ddcc4;                                                // 0x9ddcc4
extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard

SVRTEAM g_Teams[70];                                         // 0x9e06b8
// The statistics of the game (0x84 bytes: StartStats clears them; the
// addresses come from PlayerKilled and CountScore).
// One set of the counts of the statistics (0x30 bytes; two in GAMESTATS).
struct STATSET {
    int ai;                                     // +0x00
    int aipoints;                               // +0x04
    int soldiers;                               // +0x08
    int soldierpoints;                          // +0x0c
    int vehicles;                               // +0x10
    int vehiclepoints;                          // +0x14
    int aircraft;                               // +0x18
    int aircraftpoints;                         // +0x1c
    int side1;                                  // +0x20
    int side1points;                            // +0x24
    int side0;                                  // +0x28
    int side0points;                            // +0x2c
};
struct GAMESTATS {
    int ai;                                     // 0x9eaa30
    int sides;                                  // 0x9eaa34
    int enemies;                                // 0x9eaa38
    int vehicles;                               // 0x9eaa3c
    int soldiers;                               // 0x9eaa40
    int aircraft;                               // 0x9eaa44
    STATSET player;                             // 0x9eaa48, what the player killed (ObjectKilled; PlayerKilled counts the AI)
    STATSET killed;                             // 0x9eaa78 (PlayerKilled, CountScore)
    int unknown78[3];                           // 0x9eaaa8
};

GAMESTATS g_Stats;                                           // 0x9eaa30
int g_9eaab4;                                                // 0x9eaab4, the place of the dot of the server screen
#define g_StatAI g_Stats.ai
#define g_StatSides g_Stats.sides
#define g_StatEnemies g_Stats.enemies
#define g_StatVehicles g_Stats.vehicles
#define g_StatSoldiers g_Stats.soldiers
#define g_StatAircraft g_Stats.aircraft
#define g_StatScores g_Stats.killed.ai          // CountScore adds to the counts of the AI
#define g_StatPoints g_Stats.killed.aipoints

OBJECT g_EffectObj;                                          // 0x9ed338
int g_9ed618;                                                // 0x9ed618
void *g_9ed61c;                                              // 0x9ed61c, an index (BuildIndex)
int g_9ed620;                                                // 0x9ed620, its count


typedef int (*FIREFN)(ACTION *action, WEAPON *w, OBJECT *obj);

extern "C" {
VECTOR *AimTarget(OBJECT *obj, int dist, int dyaw, int dpitch); // 0x4808d0 (bms.cpp)
OBJECT *RayHit(OBJECT *from, VECTOR *a, VECTOR *b, int flags); // 0x4c3700 (scan.cpp)
int HasCharAttr(char id, int bit);                           // 0x418ec0 (chardefs.cpp)
WEAPON *VehicleWeapon(OBJECT *obj);                          // 0x4d47b0
int CanFire(WEAPON *w, OBJECT *obj);                         // 0x4ca6a0 (weapon.cpp)
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90 (weapon.cpp)
}
extern "C++" struct AMMODEF *g_AmmoDefs;                     // 0x683ee8 (ammodef.cpp)
extern int g_683ef0;                                         // 0x683ef0
extern int g_9ed5ec;                                         // 0x9ed5ec, the bar of the shots of the others
extern unsigned short g_RoundId;                             // 0x9d7a7c (glass.cpp)
extern char g_LogText[0x204];                                // 0x9ea80c (serverstat.cpp)

// A shot is too far from the soldier: two lines of the log.
#define TOOFAR(pl, d, obj) { \
    sprintf(g_LogText, "RoundFired: Rejected - Too far, Player:%s", (pl)->name); \
    ServerLogLine(g_LogText); \
    sprintf(g_LogText, "          : Dist:%8.8x DcbIdx: %d", d, OBJINDEX(obj)); \
    ServerLogLine(g_LogText); \
    return -0x11; \
}

// 0x4a9bc0: a round that a client fired (server_ClientFiredRound): the
// checks of the weapon, of the owner, of the ammunition and of the place
// of the shot; then the shot is recorded (RecordShot). Returns 0, or a
// negative error.
// near: written from the decompilation; the order of the blocks.
int ServerFiredRound(SHOTINFO *shot)
{
    SVRPLAYER *pl;
    OBJECT *obj;
    OBJECT *c;
    OBJECT *hit;
    WEAPONDEF *def;
    WEAPON *w;
    WEAPONDEF *wd;
    int direct;
    int ammo;
    DFINT target;
    int dx, dy, dz;
    int d, d2;
    DFINT stat;
    unsigned int low;
    unsigned int ax, ay, az;
    int t;
    SHOTARGS a;
    PLACE place;

    pl = shot->pl;
    target = (DFINT)shot->target;
    obj = shot->obj;
    stat = 0;
    if (!obj)
        c = 0;
    else {
        c = obj->carrier;
        if ((obj->flags & 0x2000) && (obj->flags & 1) && OBJ_FIELD(obj, int, 0x74) > 0)
            return -2;
    }
    if (!(shot->flags & 1)) {
        direct = 0;
        def = WeaponDef(shot->weapon);
        if (!def) {
            sprintf(g_LogText, "Tried to fire NULL wpn, %i", shot->weapon);
            ServerLogLine(g_LogText);
            return -3;
        }
        ammo = def->item;
    } else {
        ammo = shot->weapon;
        direct = 1;
    }
    dx = 0;
    dy = 0;
    dz = 0;
    if (obj) {
        dx = obj->aim.x - obj->pos.x;
        dy = obj->aim.y - obj->pos.y;
        dz = obj->aim.z - obj->pos.z;
    }
    if (c) {
        dx += c->aim.x - c->pos.x;
        dy += c->aim.y - c->pos.y;
        dz += c->aim.z - c->pos.z;
    }
    if ((shot->flags04 & 1) && obj && c && ((c->pos.x - c->aim.x) & ~0xf || (c->pos.y - c->aim.y) & ~0xf
                                            || (c->pos.z - c->aim.z) & ~0xf)) {
        unsigned int f = *(unsigned int *)((char *)g_AmmoDefs + ammo * 0xcc);

        if (f & 0x1000)
            shot->place = shot->place2;
        else if (!(f & 0x80) && !(f & 0x600000)) {
            place = *(PLACE *)AimTarget(obj, 0x3e80000, 0, 0);
            hit = RayHit(obj, (VECTOR *)&shot->place2, (VECTOR *)&place, 1);
            if (!hit || hit != obj->carrier)
                target = (DFINT)obj->carrier;
            else
                shot->place = shot->place2;
        }
    }
    if (g_IsHost) {
        if ((shot->flags04 & 1) && pl && pl->obj == obj) {
            OBJ_FIELD(pl->obj, short, 0xf4) = shot->unknown4c;
            if (!direct)
                OBJ_FIELD(pl->obj, int, 0x178) = shot->weapon;
        }
        if (g_IsHost && obj != g_PlayerState.player)
            shot->bar = g_9ed5ec;
    }
    low = shot->bar & 0x3f;
    shot->bar >>= 7;
    memset(&a, 0, sizeof(a));
    if (direct) {
        if (!pl)
            g_RoundId = shot->round & 0x1ff | 0x6600;
        else
            g_RoundId = (unsigned short)(pl->id << 9) | shot->round & 0x1ff;
        a.place = &shot->place;
        a.obj = obj;
        a.flags = shot->flags;
        a.weapon = shot->weapon;
        a.id = ammo;
        a.bar = shot->bar;
        a.c = shot->c;
        a.unknown1c = 0;
        a.unknown20 = dx;
        a.unknown24 = dy;
        a.unknown28 = dz;
        a.unknown2c = target;
        return RecordShot(&a) ? 0 : -4;
    }
    if (!pl) {
        if (g_IsHost && !g_Multiplayer) {
            g_RoundId = shot->round;
            a.place = &shot->place;
            a.obj = obj;
            a.flags = shot->flags;
            a.weapon = shot->weapon;
            a.id = ammo;
            a.bar = shot->bar;
            a.c = shot->c;
            a.unknown1c = 0;
            a.unknown20 = dx;
            a.unknown24 = dy;
            a.unknown28 = dz;
            a.unknown2c = target;
            if (RecordShot(&a))
                return -5;
        }
        return -7;
    }
    if (!pl->obj) {
        sprintf(g_LogText, "NULL dcb in AddRound, server state %i", g_9dda30);
        ServerLogLine(g_LogText);
        return -8;
    }
    if (pl->obj != obj) {
        sprintf(g_LogText, "player %s bad addround owner NPdcb: %i, addrounddcb: %i", pl->name,
                OBJINDEX(pl->obj), OBJINDEX(obj));
        ServerLogLine(g_LogText);
        return -9;
    }
    if ((def->flags & 0x80) && !pl->obj->attach)
        return (pl->obj->flags & 4) ? -0x12 : -0xc;
    if (ammo != -1 && ammo == g_683ef0 && !HasCharAttr(OBJ_FIELD(pl->obj, char, 0x244), 8))
        return -0xe;
    t = def->slot * 25 + def->index;
    if (!pl->obj->attach)
        d = CanFire(&pl->weapons[0][t], obj);
    else
        d = CanFire(VehicleWeapon(pl->obj->attached), obj);
    if (!d) {
        sprintf(g_LogText, "server_ClientFiredRound: Player:%s Type:%d Ammo left:%d (NO AMMO!)", pl->name, ammo, 0);
        ServerLogLine(g_LogText);
        return -0xf;
    }
    if (shot->flags04 & 1) {
        if (!g_IsHost || pl->obj != g_PlayerState.player) {
            if (!pl->obj->attach)
                w = &pl->weapons[0][t];
            else
                w = VehicleWeapon(pl->obj->attached);
            OBJ_FIELD(pl->obj, WEAPON *, 0xdc) = w;
            t = g_Frame;
            wd = w->def;
            w->delay = 0;
            g_RoundId = shot->round;
            w->unknown59 = 0x40;
            *((char *)w + 0x58) = 1;
            *(PLACE *)((char *)w + 0x40) = shot->place;
            w->mode = 2;
            w->unknown5b = shot->c;
            *(OBJECT **)((char *)w + 0x5c) = (OBJECT *)target;
            (*(FIREFN *)wd->actions[2])(wd->actions[2], w, pl->obj);
            t += w->delay;
            *(OBJECT **)((char *)w + 0x5c) = 0;
            *((char *)w + 0x58) = 0;
            if (w->next == 5) {
                w->delay += t;
                return -0x10;
            }
            w->delay = 0;
            w->unknown59 = 0x40;
            w->mode = 3;
            (*(FIREFN *)wd->actions[3])(wd->actions[3], w, pl->obj);
            w->mode = 0;
            w->delay += t;
        }
        return 0;
    }
    ax = obj->pos.x - shot->place.pos.x;
    az = obj->pos.z - shot->place.pos.z;
    ay = obj->pos.y - shot->place.pos.y;
    if (!(def->flags & 0x200) && (obj->flags & 1) && (!(c = obj->carrier) || (c->pos.x == c->aim.x
        && c->pos.y == c->aim.y && c->pos.z == c->aim.z && c->roll == OBJ_FIELD(c, int, 0x68)
        && c->yaw == OBJ_FIELD(c, int, 0x60) && c->pitch == OBJ_FIELD(c, int, 0x64)))) {
        d2 = abs((int)az);
        d = Distance(abs((int)ax), abs((int)ay), d2);
        if (!obj->attach) {
            d = Distance(abs((int)ax), abs((int)ay), 0);
            if (d > 0x20000)
                TOOFAR(pl, d, obj);
            if (d2 > 0x20000)
                TOOFAR(pl, d2, obj);
        } else {
            if (d > 0x30000)
                TOOFAR(pl, d, obj);
            if (d2 > 0x30000)
                TOOFAR(pl, d2, obj);
        }
    }
    ScoreEvent(g_GameType, obj, 4, 0, 0);
    if ((shot->flags & 2) && (wd = WeaponDef(shot->weapon)) != 0)
        stat = wd->id;
    if (g_Multiplayer && g_IsHost && pl->obj && OBJ_FIELD(pl->obj, int, 0xf8) && OBJ_FIELD(pl->obj, short, 0xf4) != 9)
        OBJ_FIELD(pl->obj, int, 0xf8) = 0;
    g_RoundId = shot->round;
    memset(&a, 0, sizeof(a));
    a.place = &shot->place;
    a.obj = obj;
    a.flags = shot->flags;
    a.weapon = shot->weapon;
    a.id = ammo;
    a.bar = shot->bar << 7 | low;
    a.c = shot->c;
    a.unknown1c = stat;
    a.unknown20 = dx;
    a.unknown24 = dy;
    a.unknown28 = dz;
    a.unknown2c = target;
    return RecordShot(&a) ? 0 : -6;
}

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
void ServerEffect(VECTOR *pos, int effect, DFINT soundset)
{
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    g_ServerMsg.len = BuildNamed(g_ServerMsg.data, sizeof(g_ServerMsg.data), (int *)pos, effect, (char *)soundset);
    ServerSend(0x23, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
    SpawnEffect(0, 0, pos, effect);
    memset(&g_EffectObj, 0, sizeof(g_EffectObj));
    g_EffectObj.pos.x = pos->x;
    g_EffectObj.pos.y = pos->y;
    g_EffectObj.pos.z = pos->z;
    FindObjectPlane(&g_EffectObj);
    PlaySound3(soundset, pos, &g_EffectObj);
}

// 0x4a3f00: obj picks up the item (message 0x19 to the players in the
// states 8, 9; in the game kind 7 the item is finished).
void ServerPickup(OBJECT *obj, OBJECT *item)
{
    if (!g_IsHost)
        return;
    FindPlayerIn(obj);
    ScoreEvent(g_GameType, obj, 1, item, 0);
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x13, OBJINDEX(obj), 0,
                                      item->pos.x, item->pos.y);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    if (g_GameType == 7) {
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
// The sequence number is changed through a pointer to the connection:
// thus VC6 loads the bytes +0xad9bc and +0xad9bd again after that store.
// near (454 of 454 bytes): one pair of instructions in the loop: retail
// loads e->len (movswl 0x14(%esi),%eax) before the sequence number of the
// connection (mov 0x6980(%edi),%edx), ours after it. Tried (wave 5): the
// store of e->seq in a comma expression in each argument of PutQueued, a
// local for e->len, a pointer to e->len, a volatile read of the number,
// pl->net in place of net, pkt.seq as the source (much worse).
void ServerSendQueued(SVRPLAYER *pl)
{
    SVRPACKET pkt;
    char *q;
    QUEUED *e;
    QUEUED *next;
    char m[0x40];
    int *w;
    int n;
    CNetClient *net;

    if (!pl->used || pl->net.full)
        return;
    if (!(pl->unknownad9bd && pl->unknownad9bc) && !pl->net.changed && !pl->net.unknown19)
        return;
    net = &pl->net;
    pkt.seq = ++net->unknown1c;
    pkt.ack = net->unknown20;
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
                    e->seq = net->unknown1c;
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
#ifdef DFSRC_MODERN
            fputs(g_LogLines[i], f);    // retail: the line is the format (RETAIL_BUGS.md)
#else
            fprintf(f, g_LogLines[i]);
#endif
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
// One result and one return: VC6 then merges the case 18 into the case 28
// (with a return in each case it merges it the other way).
int StatValue(int stat, int *v, int n)
{
    int r;

    switch (stat) {
    case 1:
        r = v[0];
        break;
    case 2:
        r = v[1];
        break;
    case 3:
        r = v[2];
        break;
    case 4:
        r = v[3];
        break;
    case 5:
        r = v[4] * n;
        break;
    case 6:
        r = v[7];
        break;
    case 7:
        r = v[8];
        break;
    case 8:
        r = v[9];
        break;
    case 9:
        r = v[10];
        break;
    case 10:
        r = v[11];
        break;
    case 11:
        r = v[12];
        break;
    case 12:
        r = v[13];
        break;
    case 13:
        r = v[14];
        break;
    case 14:
        r = v[15];
        break;
    case 15:
        r = v[16];
        break;
    case 16:
        r = v[17];
        break;
    case 17:
        r = v[18];
        break;
    case 18:
        r = v[20];
        break;
    case 19:
        r = v[26];
        break;
    case 20:
        r = v[27];
        break;
    case 21:
        if (v[2])
            r = v[10] / v[2];
        else
            r = -1;
        break;
    case 22:
        r = v[21];
        break;
    case 23:
        r = v[22];
        break;
    case 24:
        r = v[23];
        break;
    case 25:
        r = v[24];
        break;
    case 26:
        r = v[25];
        break;
    case 27:
        r = v[19];
        break;
    case 28:
        r = v[20];
        break;
    case 29:
        r = v[21];
        break;
    case 30:
        r = v[28];
        break;
    default:
        r = 0;
        break;
    }
    return r;
}

#include "stats.h"
#include "trace.h"
extern GAMESCORE g_GameStats;                                // 0x9f72e0 (gameloop.cpp)
extern int g_9f21c0;                                         // 0x9f21c0 (links.cpp)
extern int g_9f2194;                                         // 0x9f2194

extern "C" {
SORTLIST *NewSortList(int max);                              // 0x4bd200 (sortlist.cpp)
void GetScoreFields(void);                                   // 0x4c2190 (score.cpp)
int ScoreValue(int unused, int i);                           // 0x4c2200 (score.cpp)
}

// 0x4a3960: the statistics of the end of the game (g_GameStats; over 0:
// cleared only): the players in the game (state 8; the bots only with
// g_9f2194), the best 64 first, with the values of the columns of the
// game type, and the teams; then the same as a message in g_ServerLock.
// near: registers.
void MakeGameStats(int over, int winner)
{
    int i, j;
    int n;
    SVRPLAYER *pl;
    SORTENTRY *e;
    STATSPLAYER *sp;
    PLAYERSTATS *ps;
    int factor;
    int *tv;
    SVRTEAM *t;

    memset(&g_GameStats, 0, sizeof(g_GameStats));
    g_ServerLock.Truncate(0);
    if (!over)
        return;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < 64)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(64);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    g_GameStats.winner = winner;
    g_GameStats.bluescore = ((PLAYERSTATS *)&g_Teams[1].values[9])->Get(g_GameType, g_Teams[1].unknowne4);
    g_GameStats.redscore = ((PLAYERSTATS *)&g_Teams[2].values[9])->Get(g_GameType, g_Teams[2].unknowne4);
    GetScoreFields();
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (((SORTLIST *)g_9ed5fc)->count >= 64 || !pl || !pl->used || pl->state != 8 ||
            !pl->obj || (pl->bot && !g_9f2194))
            continue;
        ((PLAYERSTATS *)&pl->unknownada8c)->Get(g_GameType, pl->points);
        pl->unknownadb34 = pl->unknownadaf4;
        ((SORTLIST *)g_9ed5fc)->Add(pl->unknownadaf4, (DFINT)pl, 0, 0);
    }
    ((SORTLIST *)g_9ed5fc)->SortDown();
    factor = ScoreValue(g_GameType, 8);
    g_GameStats.numplayers = 0;
    for (i = 0, e = ((SORTLIST *)g_9ed5fc)->entries; i < ((SORTLIST *)g_9ed5fc)->count; i++, e++) {
        pl = (SVRPLAYER *)e->a;
        sp = &g_GameStats.players[g_GameStats.numplayers];
        sp->id = pl->id;
        StrCopy(sp->name, pl->name, 0x10);
        StrCopy(sp->name + 0x10, pl->unknownad9cc, 0x10);
        sp->side = pl->obj->side;
        sp->unknown25 = OBJ_FIELD(pl->obj, char, 0x244);
        ps = (PLAYERSTATS *)&pl->unknownada8c;
        sp->unknown28 = ps->Get(g_GameType, pl->points);
        sp->unknown2c = pl->unknownadaf4;
        sp->unknown30 = pl->unknownadaf8;
        sp->unknown34 = pl->unknownada98;
        sp->unknown38 = pl->unknownada94;
        sp->unknown3c = pl->unknownadaac;
        if (pl->unknownada94)
            sp->unknown40 = FixedDiv(pl->unknownadab4, pl->unknownada94);
        else
            sp->unknown40 = -1;
        for (j = 0; j < g_GameStats.numcols; j++)
            sp->values[j] = StatValue(g_GameStats.cols[j].kind, (int *)ps, factor);
        g_GameStats.numplayers++;
    }
    n = 0;
    if (g_GameType != 0 && g_GameType != 4 && g_GameType != 9) {
        n = 3;
        if (g_9f21c0 == 4 && (g_GameType == 1 || g_GameType == 3 || g_GameType == 8))
            n = 5;
    }
    g_GameStats.numteams = n;
    for (i = 0, t = g_Teams, tv = g_GameStats.teams[0]; i < g_GameStats.numteams; i++, t++, tv += 24) {
        for (j = 0; j < g_GameStats.numcols; j++) {
            if (g_GameStats.cols[j].kind == 5)
                tv[j] = t->unknowne4;
            else
                tv[j] = StatValue(g_GameStats.cols[j].kind, &t->values[9], factor);
        }
    }
    g_ServerLock.WriteChar((char)g_GameStats.winner);
    g_ServerLock.WriteShort((short)g_GameStats.bluescore);
    g_ServerLock.WriteShort((short)g_GameStats.redscore);
    g_ServerLock.WriteChar((char)g_GameStats.numcols);
    for (j = 0; j < g_GameStats.numcols; j++) {
        g_ServerLock.WriteChar((char)g_GameStats.cols[j].kind);
        g_ServerLock.WriteChar(g_GameStats.cols[j].flags);
    }
    g_ServerLock.WriteChar((char)g_GameStats.numplayers);
    for (i = 0, sp = g_GameStats.players; i < g_GameStats.numplayers; i++, sp++) {
        g_ServerLock.WriteChar((char)sp->id);
        g_ServerLock.WriteText(sp->name);
        g_ServerLock.WriteText(sp->name + 0x10);
        g_ServerLock.WriteChar(sp->side);
        g_ServerLock.WriteChar(sp->unknown25);
        g_ServerLock.WriteShort((short)sp->unknown28);
        g_ServerLock.WriteShort((short)sp->unknown2c);
        g_ServerLock.WriteShort((short)sp->unknown30);
        g_ServerLock.WriteShort((short)sp->unknown38);
        g_ServerLock.WriteShort((short)sp->unknown34);
        g_ServerLock.WriteShort((short)sp->unknown3c);
        g_ServerLock.WriteShort((short)sp->unknown40);
        for (j = 0; j < g_GameStats.numcols; j++)
            g_ServerLock.WriteShort((short)sp->values[j]);
    }
    g_ServerLock.WriteChar((char)g_GameStats.numteams);
    for (i = 0; i < g_GameStats.numteams; i++)
        for (j = 0; j < g_GameStats.numcols; j++)
            g_ServerLock.WriteShort((short)g_GameStats.teams[i][j]);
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

extern "C" {
char *MenuTextDefault(char *section, char *key, char *def);  // 0x4b4e10 (gameloop.cpp)
void DrawViewText(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align); // 0x52dd90
void DrawViewTextFlags(VIEWPORT *view, int x, int y, int a, char *text, GAMEFONT *font, int color, int align, int flags); // 0x52dec0
int TakeA03390(void);                                        // 0x4bf3c0 (dbf.cpp)
void DrawTextLog(VIEWPORT *view, int x, int unused, int y);  // 0x51c580 (scores.cpp)
void DrawPlayerList(void);                                   // 0x4afa70 (units.cpp)
void DrawEndGame(void);                                      // 0x51acd0 (scores.cpp)
int Asking(void);                                            // 0x462820 (overlay.cpp)
void DrawAskBox(VIEWPORT *view, int x, int y);               // 0x51b1b0 (scores.cpp)
void DrawQuitBox(VIEWPORT *view);                            // 0x51b120 (scores.cpp)
void DrawNetCounts(void);                                    // 0x432350 (netmsg.cpp)
void Unknown4b5c20(void);                                    // 0x4b5c20 (gameloop.cpp)
void DrawServerScreen(void);
}
// GLib2 (glib.h, C++ linkage).
int Ghw_TestDevice();                                        // 0x5a9410
int Ghw_BeginScene();                                        // 0x5a9690
int Ghw_EndScene();                                          // 0x5a96e0
void Ghw_SetClearColor(GColor c);                            // 0x5a9d10
void Ghw_SetClearZ(float z);                                 // 0x5a9d40
void Ghw_Clear(RECT *r, int flags);                          // 0x5a9dd0
void DrawChatBox(VIEWPORT *view);                            // 0x51c3b0 (scores.cpp)
extern VIEWPORT g_Viewport;                                  // 0x9f72c0 (gameloop.cpp)
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8 (neticon.cpp)
#define g_Time7c72c8 (*(unsigned int *)((char *)&g_Clock + 0x10)) // 0x7c72c8
extern char g_SessionName[];                                 // 0x9f2008 (links.cpp)
extern int g_MaxPlayers;                                     // 0x9f2198 (links.cpp)
extern int g_ReportOn;                                       // 0x9e064c (psp.cpp)
extern int g_ReplayTime;                                     // 0x9f3740 (gameloop.cpp)
extern int g_Unknown9f3724;                                  // 0x9f3724 (gameloop.cpp)
extern int g_Unknown9f36c4;                                  // 0x9f36c4 (gameloop.cpp)
extern int g_Unknown9f36a4;                                  // 0x9f36a4 (gameloop.cpp)
extern int g_unk65dcc0;                                      // 0x65dcc0 (netapi.cpp), the messages sent
extern "C" int g_NetReceived;                                    // 0x65dcc4 (netapi.cpp)
extern int g_9e0650;                                         // 0x9e0650 (units.cpp)
extern int g_9ed638;                                         // 0x9ed638 (not defined yet), the clock of the last draw
extern unsigned int g_9ed63c;                                // 0x9ed63c (not defined yet), GetTickCount of the last draw
class NetAPI;
extern "C" NetAPI g_NetAPI;
#define g_ecdbe4 (*(int *)((char *)&g_NetAPI + 0x4c)) // g_NetAPI+0x4c; 0xecdbe4
#define g_ServerFont (&g_GameFonts[1])                       // 0x95b9bc
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)

// near: retail keeps the 0 of the clear colour in ebx and moves an offset
// of the player through the loop; the multiplication by 100.
// 0x4a8410: the screen of the dedicated server, four times in each second:
// the players in columns of 17 (the class, the name, the idle time and the
// ping, or the network values), the session, the counts of the teams for
// the game types 1, 7 and 3, the port, the time of the game, the counts
// of the network, the text log and the boxes.
void DrawServerScreen(void)
{
    char locked[0x200];
    char empty[0x40];
    char more[0x40];
    int bad;
    char line[0x78];
    SVRPLAYER *q;
    int y;
    int cols;
    char mode[0x10];
    int x;
    int i;
    int color;
    int def;
    unsigned int now;
    int n;

    def = 0;
    if (Ghw_TestDevice())
        return;
    now = GetTickCount();
    if (!g_9ed63c)
        g_9ed63c = GetTickCount() - 1000;
    if (now - g_9ed63c < 250)
        return;
    g_9ed63c = now;
    if (Ghw_BeginScene())
        return;
    Ghw_SetClearColor(def);
    Ghw_SetClearZ(0);
    Ghw_Clear(0, 3);
    strcpy(empty, MenuText("Server", "STRSRV01"));
    def = g_ReportColor;
    g_9ed638 = g_Time7c72c8;
    bad = g_Color9f367c;
    color = def;
    switch (g_GameType) {
    case 2:
        sprintf(mode, "COOP");
        break;
    case 0:
        sprintf(mode, "DM");
        break;
    case 1:
        sprintf(mode, "TDM");
        break;
    case 4:
        sprintf(mode, "KOTH");
        break;
    case 3:
        sprintf(mode, "TKOTH");
        break;
    case 7:
        sprintf(mode, "CTF");
        break;
    case 5:
        sprintf(mode, "S&D");
        break;
    case 6:
        sprintf(mode, "A&D");
        break;
    case 8:
        sprintf(mode, "FBALL");
        break;
    case 9:
        sprintf(mode, "FMAT");
        break;
    default:
        sprintf(mode, "UNK");
        break;
    }
    n = g_Server->count / 17;
    if (n * 17 < g_Server->count)
        n++;
    if (n > 0) {
        i = 1;
        x = 10;
        cols = n;
        do {
            y = 0x30;
            do {
                if (i >= g_MaxPlayers)
                    sprintf(line, g_NoText);
                else if (!(q = PlayerAt(i))) {
                    color = def;
                    sprintf(line, "#%02ld %s", i, empty);
                } else if (!q->used) {
                    color = def;
                    sprintf(line, "#%02ld %s", i, empty);
                } else {
                    switch (q->team) {
                    case 0:
                        color = 0xff00ff00;
                        break;
                    case 1:
                        color = 0xff00afff;
                        break;
                    case 2:
                        color = 0xffff0000;
                        break;
                    case 3:
                        color = 0xffffff00;
                        break;
                    case 4:
                        color = 0xffff027f;
                        break;
                    default:
                        color = def;
                        break;
                    }
                    if (OBJ_FIELD(q, int, 0xa8) || q->jumped)
                        color = bad;
                    if (q->state != 8)
                        color = g_Unknown9f3680;
                    if (g_9dda38) {
                        if (q->idle < 2)
                            sprintf(line, "#%02ld %5i %3i", i, OBJ_FIELD(q, int, 0xad998), OBJ_FIELD(q, int, 0xad99c));
                        else
                            sprintf(line, "#%02ld %5i %3i (%i)", i, OBJ_FIELD(q, int, 0xad998), OBJ_FIELD(q, int, 0xad99c), q->idle);
                    } else {
                        sprintf(line, "#%02ld %s:%s", i, ClassText(q->charid), q->name);
                        if (!q->unknownade0b && !q->bot && q->idle >= 2) {
                            sprintf(more, " (%ld)", q->idle);
                            strcat(line, more);
                        }
                    }
                    if (!q->bot && !q->unknownade0b && q->ping) {
                        sprintf(more, " [%ld%s]", q->ping, MenuTextDefault("Server", "MS", "!ms"));
                        strcat(line, more);
                    }
                }
                DrawViewTextFlags(&g_Viewport, x, y, 0, line, g_ServerFont, color, 0, 0x100);
                i++;
                y += 0x1c;
            } while (y < 0x20c);
            x += 0xf0;
        } while (--cols);
    }
    if (g_9f218c == 1) {
        locked[0] = 0;
        if (g_ReportOn)
            strcat(locked, " (LOCKED!)");
        sprintf(line, "%s %s [%s] (%i)%s", MenuText("Server", "STRSRV02"), g_SessionName, mode, g_9dda44, locked);
        DrawViewText(&g_Viewport, 0x200, 10, 0, line, g_ServerFont, def, 2);
    } else {
        sprintf(line, "%s %s [%s]", MenuText("Server", "STRSRV03"), g_SessionName, mode);
        DrawViewText(&g_Viewport, 0x200, 10, 0, line, g_ServerFont, def, 2);
    }
    if (g_GameType == 1) {
        sprintf(line, MenuText("Server", "STRSRV04"));
        DrawViewText(&g_Viewport, 800, 100, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcb8, MenuText("Server", "STRSRV05"));
        DrawViewText(&g_Viewport, 800, 0x82, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcb4, MenuText("Server", "STRSRV06"));
        DrawViewText(&g_Viewport, 800, 0xa0, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcc4 - g_9ddcb4 - g_9ddcb8, MenuText("Server", "STRSRV07"));
        DrawViewText(&g_Viewport, 800, 0xbe, 0, line, g_ServerFont, def, 0);
        sprintf(line, MenuText("Server", "STRSRV08"));
        DrawViewText(&g_Viewport, 800, 0xe6, 0, line, g_ServerFont, def, 0);
        n = g_Teams[2].values[35];
        sprintf(line, "  %2i %s", n, MenuText("Server", "STRSRV05"));
        DrawViewText(&g_Viewport, 800, 0x104, 0, line, g_ServerFont, def, 0);
        n = g_Teams[1].values[35];
        sprintf(line, "  %2i %s", n, MenuText("Server", "STRSRV06"));
        DrawViewText(&g_Viewport, 800, 0x122, 0, line, g_ServerFont, def, 0);
    } else if (g_GameType == 7) {
        sprintf(line, MenuText("Server", "STRSRV04"));
        DrawViewText(&g_Viewport, 800, 100, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcb8, MenuText("Server", "STRSRV05"));
        DrawViewText(&g_Viewport, 800, 0x82, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcb4, MenuText("Server", "STRSRV06"));
        DrawViewText(&g_Viewport, 800, 0xa0, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcc4 - g_9ddcb4 - g_9ddcb8, MenuText("Server", "STRSRV07"));
        DrawViewText(&g_Viewport, 800, 0xbe, 0, line, g_ServerFont, def, 0);
        sprintf(line, MenuText("Server", "STRSRV08"));
        DrawViewText(&g_Viewport, 800, 0xe6, 0, line, g_ServerFont, def, 0);
        n = g_Teams[2].values[16];
        sprintf(line, "  %2i %s", n, MenuText("Server", "STRSRV05"));
        DrawViewText(&g_Viewport, 800, 0x104, 0, line, g_ServerFont, def, 0);
        n = g_Teams[1].values[16];
        sprintf(line, "  %2i %s", n, MenuText("Server", "STRSRV06"));
        DrawViewText(&g_Viewport, 800, 0x122, 0, line, g_ServerFont, def, 0);
    } else if (g_GameType == 3) {
        sprintf(line, MenuText("Server", "STRSRV04"));
        DrawViewText(&g_Viewport, 800, 100, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcb8, MenuText("Server", "STRSRV05"));
        DrawViewText(&g_Viewport, 800, 0x82, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcb4, MenuText("Server", "STRSRV06"));
        DrawViewText(&g_Viewport, 800, 0xa0, 0, line, g_ServerFont, def, 0);
        sprintf(line, "  %2i %s", g_9ddcc4 - g_9ddcb4 - g_9ddcb8, MenuText("Server", "STRSRV07"));
        DrawViewText(&g_Viewport, 800, 0xbe, 0, line, g_ServerFont, def, 0);
        sprintf(line, MenuText("Server", "STRSRV08"));
        DrawViewText(&g_Viewport, 800, 0xe6, 0, line, g_ServerFont, def, 0);
        n = g_Teams[2].unknowne4;
        sprintf(line, "  %2i:%02i %s", n / 60, n % 60, MenuText("Server", "STRSRV05"));
        DrawViewText(&g_Viewport, 800, 0x104, 0, line, g_ServerFont, def, 0);
        n = g_Teams[1].unknowne4;
        sprintf(line, "  %2i:%02i %s", n / 60, n % 60, MenuText("Server", "STRSRV06"));
        DrawViewText(&g_Viewport, 800, 0x122, 0, line, g_ServerFont, def, 0);
    }
    if (g_9f218c == 1) {
        sprintf(line, "%s 0x%04x", MenuText("Server", "STRSRV09"), g_9dda40);
        DrawViewText(&g_Viewport, 10, 10, 0, line, g_ServerFont, def, 0);
    }
    if (g_ReplayTime >= 0) {
        n = g_ReplayTime / 62;
        sprintf(line, "%i:%02i:%02i", n / 60 / 60, n / 60 % 60, n % 60);
        DrawViewText(&g_Viewport, 1000, 10, 0, line, g_ServerFont, def, 1);
    }
    if (g_Unknown9f3724 > 60)
        sprintf(line, "%s 63+", MenuText("Server", "STRSRV10"));
    else
        sprintf(line, "%s %i", MenuText("Server", "STRSRV10"), g_Unknown9f3724);
    DrawViewText(&g_Viewport, 0x10, 0x2c0, 0, line, g_ServerFont, def, 0);
    n = TakeA03390();
    if (n > 1000)
        n = 1000;
    sprintf(line, "%s %i%%", MenuText("Server", "STRSRV17"), n * 100 / 1000);
    DrawViewText(&g_Viewport, 200, 0x2c0, 0, line, g_ServerFont, def, 0);
    sprintf(line, "%s %i:%02i ", MenuText("Server", "STRSRV24"), (unsigned)g_9dae04 / 60, (unsigned)g_9dae04 % 60);
    DrawViewText(&g_Viewport, 0x140, 0x2c0, 0, line, g_ServerFont, def, 0);
    sprintf(line, "%s %i", MenuText("Server", "STRSRV11"), g_ecdbe4);
    DrawViewText(&g_Viewport, 0x200, 0x2c0, 0, line, g_ServerFont, def, 0);
    n = 0;
    for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++)
        if (q->used && !q->bot)
            n++;
    sprintf(line, "%s %i", MenuText("Server", "STRSRV25"), n);
    DrawViewText(&g_Viewport, 700, 0x2c0, 0, line, g_ServerFont, def, 0);
    sprintf(line, "%s %i", MenuText("Server", "STRSRV12"), g_unk65dcc0);
    DrawViewText(&g_Viewport, 0x10, 0x2e0, 0, line, g_ServerFont, def, 0);
    sprintf(line, "%s %i", MenuText("Server", "STRSRV13"), g_NetReceived);
    DrawViewText(&g_Viewport, 200, 0x2e0, 0, line, g_ServerFont, def, 0);
    DrawViewText(&g_Viewport, g_9eaab4 < 16 ? g_9eaab4 * 5 + 700 : (0xac - g_9eaab4) * 5, 0x2e0, 0, ".", g_ServerFont, def, 0);
    g_9eaab4 = (g_9eaab4 + 1) & 0x1f;
    DrawTextLog(&g_Viewport, 10, 0x200, 600);
    if (g_9e0650)
        DrawPlayerList();
    if (g_9f3710 && g_GameType != 2)
        DrawEndGame();
    if (g_Unknown9f36c4)
        DrawChatBox(&g_Viewport);
    if (Asking())
        DrawAskBox(&g_Viewport, 0x32, 0x1e0);
    if (g_Unknown9f36a4)
        DrawQuitBox(&g_Viewport);
    DrawNetCounts();
    Ghw_EndScene();
    Unknown4b5c20();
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
            ((NAMELIST *)g_BanList)->Save("banlist.txt");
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
    if (g_OptionNoFlags)
        SendOption(pl, 0);
    if (g_OptionNoRecoil)
        SendOption(pl, 5);
    if (g_OptionNoXhair)
        SendOption(pl, 6);
    if (g_OptionNoScope)
        SendOption(pl, 7);
}

// The application side of the network library (netlib.h, which this file
// cannot include: its NETSTATS is another structure than game.h's).
struct NETOPEN;
typedef void (*NETNOTIFY)(void);
class NetAPI {
public:
    char unknown00[0x20];
    NETNOTIFY onjoin;                           // +0x20, a player joined
    NETNOTIFY onremove;                         // +0x24, a player was removed
    NETNOTIFY u28;                              // +0x28
    NETNOTIFY onsys52;                          // +0x2c, the message 0x1052
    char unknown30[0x6c - 0x30];
    int echoon;                                 // +0x6c, NETECHOSTATE's on
    int echokey;                                // +0x70, NETECHOSTATE's key
    int masteron;                               // +0x74, NETMASTER's on

    int Open(int driver);                       // 0x5bada0
    int OpenTcp(NETOPEN *o);                    // 0x5baf40
    int OpenModem(void *p);                     // 0x5baf60
    int OpenSerial(void *p);                    // 0x5baf80
    int OpenIpx(void);                          // 0x5bafa0
    void Disconnect(void);                      // 0x5bafc0
    int SetPorts(short server, unsigned short local); // 0x5bb1a0
    int SetPortMode(int mode);                  // 0x5bb1c0
    int GetPort(unsigned long *port);           // 0x5bb1e0
    int SetCompress(int on);                    // 0x5bb200
    int Service(void);                          // 0x5bb290
    char *GetPlayerName(int id);                // 0x5bb180
};
extern "C" NetAPI g_NetAPI;                                      // 0xecdb98

extern unsigned long g_9dda40;                               // 0x9dda40, the port that is open
extern "C" {
void MakeGameTag(void);                                      // 0x4ab870 (snapshot.cpp)
int NetOpenDriver(int kind, void *modem, void *serial, NETOPEN *tcp);
}

// 0x4a5350: opens the connection of the kind: 1, 2, 4 the sockets (TCP;
// 1 also makes the tag of the game), 3 IPX, 5 a modem, 6 a serial line
// (through DirectPlay). 1 if it opened.
int NetOpenDriver(int kind, void *modem, void *serial, NETOPEN *tcp)
{
    int port = 0x4447;

    if (g_ServerGamePort)
        port = g_ServerGamePort;
    g_NetAPI.Disconnect();
    switch (kind) {
    case 1:
        g_NetAPI.Open(2);
        g_NetAPI.masteron = 0;
        g_NetAPI.SetPortMode(1);
        g_NetAPI.SetCompress(1);
        g_NetAPI.SetPorts(port, port);
        if (g_NetAPI.OpenTcp(tcp))
            return 0;
        g_NetAPI.GetPort(&g_9dda40);
        MakeGameTag();
        return 1;
    case 3:
        g_NetAPI.Open(1);
        if (g_NetAPI.OpenIpx())
            return 0;
        break;
    case 2:
        g_NetAPI.Open(2);
        g_NetAPI.masteron = 0;
        g_NetAPI.SetPortMode(1);
        g_NetAPI.SetCompress(1);
        g_NetAPI.SetPorts(port, port);
        if (g_NetAPI.OpenTcp(tcp))
            return 0;
        g_NetAPI.GetPort(&g_9dda40);
        return 1;
    case 4:
        g_NetAPI.Open(2);
        g_NetAPI.masteron = 0;
        g_NetAPI.SetPortMode(1);
        g_NetAPI.SetCompress(1);
        g_NetAPI.SetPorts(port, port);
        if (g_NetAPI.OpenTcp(tcp))
            return 0;
        g_NetAPI.GetPort(&g_9dda40);
        return 1;
    case 5:
        g_NetAPI.Open(1);
        if (g_NetAPI.OpenModem(modem))
            return 0;
        break;
    case 6:
        g_NetAPI.Open(1);
        if (g_NetAPI.OpenSerial(serial))
            return 0;
        break;
    default:
        return 0;
    }
    return 1;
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
    if (!g_IsHost || g_Multiplayer)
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

extern DFINT g_Snd_VX_BERZERKER;                               // 0xa02230 (dbf.cpp)
extern DFINT g_Snd_VX_BERZERKER_NEUT;                          // 0xa02234
extern DFINT g_Snd_VX_WARN_TEAM;                               // 0xa02238
extern DFINT g_Snd_VX_WARN_NEUT;                               // 0xa0223c

// 0x4a5b10: the player killed the object other: the counts and the
// points of the statistics (how: the factor of the points; 1: the
// object's flags 0x8000 and 0x10000 give 2 and 3). The player that
// kills too many soldiers of its own sides gets a warning, then loses
// the game.
void PlayerKilled(OBJECT *obj, OBJECT *other, float how)
{
    OBJDEF *def;
    int points;

    if (how == 1.0f) {
        if (other->flags & 0x8000)
            how = 2.0f;
        else if (other->flags & 0x10000)
            how = 3.0f;
    }
    def = other->def;
    points = (int)(OBJ_FIELD(def, short, 0x164) * how);
    if (g_9f217c == -1)
        points = points * 3 >> 2;
    else if (g_9f217c == 1)
        points = points * 3 >> 1;
    if (OBJ_FIELD(other, char, 0x286)) {
        g_Stats.player.ai++;
        g_Stats.player.aipoints += points;
    } else if (other->side == 0) {
        if (OBJ_FIELD(def, int, 0x38) == 3) {
            g_Stats.killed.side0++;
            g_Stats.killed.side0points -= points;
            if (g_Stats.killed.side0 == 1) {
                if (g_PlayerState.player->info->flags & 0x200)
                    goto done;
                PlayRadio(g_Snd_VX_WARN_NEUT, &g_PlayerState.player->pos);
            }
            if (g_Stats.killed.side0 >= 10 && !(g_PlayerState.player->info->flags & 0x200)) {
                PlayRadio(g_Snd_VX_BERZERKER_NEUT, &g_PlayerState.player->pos);
                g_PlayerState.player->info->flags |= 0x200;
            }
        }
    } else if (other->side == 1) {
        if (OBJ_FIELD(def, int, 0x38) == 3) {
            g_Stats.killed.side1++;
            g_Stats.killed.side1points -= points;
            if (g_Stats.killed.side1 == 1) {
                if (g_PlayerState.player->info->flags & 0x200)
                    goto done;
                PlayRadio(g_Snd_VX_WARN_TEAM, &g_PlayerState.player->pos);
            }
            if (g_Stats.killed.side1 >= 2 && !(g_PlayerState.player->info->flags & 0x200)) {
                PlayRadio(g_Snd_VX_BERZERKER, &g_PlayerState.player->pos);
                g_PlayerState.player->info->flags |= 0x200;
            }
        }
    } else {
        switch (OBJ_FIELD(def, unsigned char, 0x166)) {
        case 3:
        case 4:
            g_Stats.killed.vehicles++;
            g_Stats.killed.vehiclepoints += points;
            if (g_Stats.killed.vehicles > g_Stats.vehicles) {
                points = g_Stats.killed.vehicles - g_Stats.vehicles;
                g_Stats.vehicles += points;
                g_Stats.enemies += points;
            }
            break;
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
        case 8:
        case 10:
            g_Stats.killed.soldiers++;
            g_Stats.killed.soldierpoints += points;
            if (g_Stats.killed.soldiers > g_Stats.soldiers) {
                points = g_Stats.killed.soldiers - g_Stats.soldiers;
                g_Stats.soldiers += points;
                g_Stats.enemies += points;
            }
            break;
        case 9:
            g_Stats.killed.aircraft++;
            g_Stats.killed.aircraftpoints += points;
            if (g_Stats.killed.aircraft > g_Stats.aircraft) {
                points = g_Stats.killed.aircraft - g_Stats.aircraft;
                g_Stats.aircraft += points;
                g_Stats.enemies += points;
            }
            break;
        default:
            g_Stats.killed.soldiers++;
            g_Stats.killed.soldierpoints += points;
            if (g_Stats.killed.soldiers > g_Stats.soldiers) {
                points = g_Stats.killed.soldiers - g_Stats.soldiers;
                g_Stats.soldiers += points;
                g_Stats.enemies += points;
            }
            break;
        }
    }
done:
    if (g_PlayerState.player->info->flags & 0x200) {
        ShowScoreText(MenuText("Misc", "STRMISC_BERZERK"), 0);
        SetStatsName(MenuText("Misc", "STRMISC_BERZERK"));
        SetStatsTitle(MenuText("Misc", "STRMISC_BERZERK"), 0);
        ServerGameOver(2);
    }
}

// 0x4a5e60: the player killed the object other: the counts and the
// points of the statistics (the own sides take points away).
void ObjectKilled(OBJECT *obj, OBJECT *other, float how)
{
    if (OBJ_FIELD(other, char, 0x286)) {
        g_Stats.player.ai++;
        g_Stats.player.aipoints += OBJ_FIELD(other->def, short, 0x164);
        return;
    }
    if (other->side == 0) {
        g_Stats.player.side0++;
        g_Stats.player.side0points -= OBJ_FIELD(other->def, short, 0x164);
        return;
    }
    if (other->side == 1) {
        g_Stats.player.side1++;
        g_Stats.player.side1points -= OBJ_FIELD(other->def, short, 0x164);
        return;
    }
    switch (OBJ_FIELD(other->def, unsigned char, 0x166)) {
    case 3:
    case 4:
        g_Stats.player.vehicles++;
        g_Stats.player.vehiclepoints += OBJ_FIELD(other->def, short, 0x164);
        return;
    case 1:
    case 2:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
        g_Stats.player.soldiers++;
        g_Stats.player.soldierpoints += OBJ_FIELD(other->def, short, 0x164);
        return;
    case 9:
        g_Stats.player.aircraft++;
        g_Stats.player.aircraftpoints += OBJ_FIELD(other->def, short, 0x164);
        return;
    default:
        g_Stats.player.soldiers++;
        g_Stats.player.soldierpoints += OBJ_FIELD(other->def, short, 0x164);
        return;
    }
}

// 0x4aa570: fires the round of a: the shot and its event record (the
// ring g_EventRecs).
int RecordShot(SHOTARGS *a)
{
    PLACE *place = a->place;
    OBJECT *obj = a->obj;
    int flags = a->flags;
    int weapon = a->weapon;
    int id = a->id;
    int bar = a->bar;
    char c = a->c;
    DFINT v = a->unknown1c;
    OBJECT *rounds = GetRounds();
    int seed = g_Seed;
    WEAPONDEF *def;
    EVENTREC *rec;
    OBJECT *round;
    PLACE pos;
    SVRSHOT req;

    if (flags & 2) {
        def = WeaponDef(weapon);
        if (def)
            v = def->id;
    } else
        def = 0;
    rec = &g_EventRecs[g_EventRecNext];
    pos = *place;
    memset(&req, 0, sizeof(req));
    req.pl = place;
    req.obj = obj;
    req.id = id;
    req.def = def;
    req.bar = bar;
    req.c = c;
    req.unknown18 = v;
    req.unknown1c = a->unknown20;
    req.unknown20 = a->unknown24;
    req.unknown24 = a->unknown28;
    req.d = a->unknown2c;
    round = &rounds[FireShot(&req)];
    if (!obj)
        rec->obj = 0;
    else
        rec->obj = (unsigned)((char *)obj - (char *)g_Objects) / sizeof(OBJECT) + 1;
    rec->time = g_9ed5e8;
    rec->seed = seed;
    rec->pos.x = pos.pos.x;
    rec->pos.y = pos.pos.y;
    rec->pos.z = pos.pos.z;
    rec->yaw = pos.angle.x;
    rec->pitch = pos.angle.y;
    rec->flags = flags;
    rec->weapon = weapon;
    rec->round = OBJ_FIELD(round, short, 0x48);
    rec->bar = bar;
    rec->c = c;
    if (g_NumEventRecs < 256)
        g_NumEventRecs++;
    if (++g_EventRecNext >= 256)
        g_EventRecNext = 0;
    return 1;
}

// 0x4a5f90: the object obj killed other.
void Killed(OBJECT *obj, OBJECT *other, float how)
{
    if (!obj || !other || !g_IsHost || !other->def || !OBJ_FIELD(other->def, short, 0x164))
        return;
    ScoreEvent(g_GameType, obj, 9, other, 0);
    if (g_Multiplayer)
        return;
    if (obj == g_PlayerState.player)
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
    ScoreEvent(g_GameType, (OBJECT *)obj->explosion, 0xb, obj, 0);
}

// 1 if the object obj is the object of a player.
static inline int IsPlayerObj(OBJECT *obj)
{
    SVRPLAYER *pl;
    int i;

    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++)
        if (pl->used && pl->obj == obj)
            return 1;
    return 0;
}

// 0x4a60a0: a player killed a player (nothing is done with them).
void PlayerKilledPlayer(int unused, OBJECT *killer, OBJECT *victim)
{
    if (!g_Multiplayer || !g_IsHost || !victim)
        return;
    if (!IsPlayerObj(killer))
        return;
    if (!IsPlayerObj(victim))
        return;
}

extern "C" {
void LeaveControl(OBJECT *obj, OBJECT *attached, int mode); // 0x430ee0
int NumMarks(void);                                          // 0x441bf0
int RandomB(void);                                           // 0x55e780 (fixmath.cpp)
}
extern int g_9f21bc;                                         // 0x9f21bc (links.cpp), the frames before a bot respawns
extern int g_9f21d8;                                         // 0x9f21d8
extern int g_Frame;                                          // 0x9f374c

// 0x4a6120: the soldier obj of a player died (message 0xe to the players
// in the states 8, 9): the time of the respawn of the player, the score,
// the place of the death (message 0x4f) and the text of the death to all
// (message 0x19: the kind by the killer and how it died), the medic
// requests of its team (message 0x51); then what it holds drops.
// near: the order of the blocks of the texts of the death.
void ServerRemoveObject(OBJECT *obj)
{
    int conn;
    unsigned int kn;
    int how;
    OBJECT *att;
    OBJECT *killer;
    SVRPLAYER *pl;
    SVRPLAYER *kp;
    SVRPLAYER *q;
    unsigned int oi;
    unsigned int ki;
    int msg;
    int n;
    int *p;
    char *c;

    conn = 0;
    how = 0;
    if (!g_IsHost)
        return;
    att = obj->attached;
    kn = 0;
    if (att && att->def) {
        if (att->def->flags & 0x20)
            LeaveControl(obj, att, 2);
        else if (att->def->flags & 0x40)
            LeaveControl(obj, att, 1);
    }
    pl = FindPlayerIn(obj);
    if (pl) {
        g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
        c = g_ServerMsg.data;
        *(short *)c = OBJINDEX(obj);
        c += 2;
        *(short *)c = obj->anim;
        c += 2;
        g_ServerMsg.len = c - g_ServerMsg.data;
        ServerSend(0xe, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        if (GetTickCount() - pl->unknownaddf0 > 10000)
            pl->unknown70 = 3;
        else {
            pl->unknown70 = g_9f21bc;
            if (pl->unknown70 < 3)
                pl->unknown70 = 3;
        }
        if (!NumMarks())
            pl->unknown74 = 0;
        else {
            if (pl->unknown74 < 10)
                pl->unknown74 = 10;
            if (pl->unknown74 < pl->unknown70)
                pl->unknown74 = pl->unknown70;
        }
        ServerSyncStart(pl, 0);
        ScoreEvent(g_GameType, obj, 10, 0, 0);
        if (g_9f2194 && obj == g_PlayerState.player)
            g_PlayerState.deathtime = g_Frame;
        if ((g_GameType == 2 || g_GameType == 1 || g_GameType == 3 || g_GameType == 7 || g_GameType == 5
             || g_GameType == 6 || g_GameType == 8) && !(obj->flags & 0x18000) && obj != (OBJECT *)obj->explosion)
            pl->unknown78 = 0x78;
        ki = OBJINDEX(obj->explosion);
        oi = OBJINDEX(obj);
        ScoreEvent(g_GameType, (OBJECT *)obj->explosion, 0xb, obj, 0);
        kp = FindPlayerIn((OBJECT *)obj->explosion);
        if (kp && kp->unknownade09 && (kp->unknownaee24 || kp->unknownaee28))
            obj->explosion = 0;
        g_SendFlags = SEND_PLAYER;
        if (!obj->explosion) {
            p = (int *)g_ServerMsg.data;
            *p++ = obj->pos.x;
            *p++ = obj->pos.y;
            *p++ = obj->pos.z;
            g_ServerMsg.len = (char *)p - g_ServerMsg.data;
            ServerSend(0x4f, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            if (pl->unknownb4 > 0xb40) {
                msg = 0x1a;
                how = 0x20;
            } else if (obj->flags & 0x2000000) {
                msg = 0x30;
                obj->flags &= ~0x2000000;
                how = 0x20;
            } else
                msg = 0x16;
            if (!g_Multiplayer || g_9f21d8) {
                kn = 0;
                goto send;
            }
        } else {
            killer = (OBJECT *)obj->explosion;
            g_SendPlayer = pl;
            p = (int *)g_ServerMsg.data;
            *p++ = killer->pos.x;
            *p++ = killer->pos.y;
            *p++ = killer->pos.z;
            g_ServerMsg.len = (char *)p - g_ServerMsg.data;
            ServerSend(0x4f, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            killer = (OBJECT *)obj->explosion;
            if (!(killer->flags & 1)) {
                if (!g_Multiplayer || g_9f21d8) {
                    kn = 0;
                    msg = 0x16;
                    goto send;
                }
            } else {
                kp = FindPlayerIn(killer);
                if (kp) {
                    if (pl->obj == kp->obj) {
                        msg = (RandomB() * 3 >> 16) + 1;
                        conn = pl->netconn;
                        how = 0x10;
                        ki = oi;
                    } else {
                        kn = oi;
                        if (kp->obj->side == pl->obj->side) {
                            msg = (RandomB() * 3 >> 16) + 7;
                            conn = kp->netconn;
                            how = 4;
                        } else {
                            conn = kp->netconn;
                            if (obj->holder && obj->holder->def && (obj->holder->def->kind == 0xffd
                                || obj->holder->def->kind == 0xffb || obj->holder->def->kind == 0xfff)) {
                                msg = 0x18;
                                how = 8;
                            } else if (obj->flags & 0x10000000) {
                                n = ((rand() >> 8) & 0xffff) / 0x5555;
                                if (n < 0)
                                    n = 0;
                                else if (n > 2)
                                    n = 2;
                                msg = n + 0x20;
                                obj->flags &= ~0x10000000;
                            } else if (obj->flags & 0x8000) {
                                msg = (RandomB() * 3 >> 16) + 10;
                                obj->flags &= ~0x8000;
                                how = 1;
                            } else if (obj->flags & 0x10000) {
                                msg = (RandomB() * 3 >> 16) + 0xd;
                                obj->flags &= ~0x10000;
                                how = 2;
                            } else
                                msg = (RandomB() * 3 >> 16) + 4;
                        }
                    }
                    if (!g_Multiplayer || g_9f21d8) {
                        oi = ki;
                        goto send;
                    }
                }
            }
        }
        goto sent;
send:
        g_SendFlags = SEND_STATE89;
        g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), msg, oi, kn, 0, 0);
        ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
sent:
        pl->unknownada40 = how;
        if (conn && conn != pl->netconn && g_Server)
            for (n = g_Server->count, q = g_Server->players; n > 0; n--, q++)
                if (q->used && q->netconn == conn)
                    break;
        if (pl->unknown78 && pl->obj) {
            g_SendFlags = SEND_TEAM | SEND_STATE89 | SEND_CLASS;
            g_SendTeam = pl->obj->side;
            if (!pl->unknown7c) {
                c = g_ServerMsg.data;
                *(short *)c = OBJINDEX(pl->obj);
                c += 2;
                *c++ = pl->unknown78;
                g_ServerMsg.len = c - g_ServerMsg.data;
                ServerSend(0x51, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            } else {
                c = g_ServerMsg.data;
                *(short *)c = OBJINDEX(pl->obj);
                c += 2;
                *c++ = 0;
                g_ServerMsg.len = c - g_ServerMsg.data;
                ServerSend(0x51, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                g_SendFlags = SEND_PLAYER;
                g_SendPlayer = pl;
                c = g_ServerMsg.data;
                *(short *)c = OBJINDEX(pl->obj);
                c += 2;
                *c++ = pl->unknown78;
                g_ServerMsg.len = c - g_ServerMsg.data;
                ServerSend(0x51, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            }
        }
    }
    if (obj->holder)
        DropObject(obj);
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

    if (!g_IsHost)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x14,
                                      (char)OBJINDEX(obj), 0, flag->pos.x, flag->pos.y);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    if (obj == g_PlayerState.player)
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

    if (!(!(!((0 == ((!(!((!g_IsHost))))))))))
        return;
    {
    GiveWeapon(FindPlayerIn(obj)->weapons, obj, from);
    b = OBJINDEX(from);
    a = OBJINDEX(obj);
    DEBUGTRACE(obj);
    g_SendFlags = SEND_NOTBOT;
    g_SendFlags |= SEND_STATE89;
    p = (int *)g_ServerMsg.data;
    *p++ = a;
    *p++ = b;
    g_ServerMsg.len = (char *)p - g_ServerMsg.data;
    ServerSend(0x32, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4a6cb0: a text and a value to all (message 0x24 to the players in the
// states 8, 9 that are not bots).
void ServerText(char *text, short v)
{
    char *p;
    char *end;

    if (!g_IsHost)
        return;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    p = g_ServerMsg.data;
    end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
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

extern "C" SVRPLAYER *ServerJoinPlayer(JOINREQ *req);        // 0x4a7040

// 0x4a7b90: the callback of a join in a network game: the data of the
// player to ServerJoinPlayer.
void ServerJoinCB(void)
{
    JOINREQ req;
    char *u;
    char *p;
    int len;

    memset(&req, 0, sizeof(req));
    if (!g_IsHost)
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

    if (!g_IsHost)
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
    if (!rec || !g_IsHost)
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

    if (!g_IsHost || id < 0 || id >= g_Server->count)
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
    Report(text, g_ReportColor, 0x3a2);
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
        FireCharges(obj);
    FreeObject(obj);
}

// The weapons of a player are filled again. Retail has this code in
// ServerRespawnAll (0x4a4e30), which is before ServerReloadPlayer in the
// image: thus the original had it in an inline function.
static inline void ReloadPlayerWeapons(SVRPLAYER *pl)
{
    if (!pl->unknownada44) {
        SlotsAmmo(pl->weapons, pl->ammo, pl->charid);
        memset(pl->slotammo, 0, sizeof(pl->slotammo));
    }
    ReloadWeapons(pl->slotammo, pl->weapons, pl->obj);
    if (g_PlayerState.player == pl->obj && OBJ_FIELD(g_PlayerState.player, int, 0xdc))
        OBJ_FIELD(OBJ_FIELD(g_PlayerState.player, int, 0xdc), int, 0x30) = 0;
}

// 0x4a9540: the weapons of a player are filled again. Retail calls this
// function from ServerRespawn (0x4a95f0) and does not inline it there:
// the pragma gives that.
#pragma auto_inline(off)
void ServerReloadPlayer(SVRPLAYER *pl)
{
    ReloadPlayerWeapons(pl);
}
#pragma auto_inline(on)

// 0x4a95c0
void ServerResetGame(void)
{
    ServerGameOver(0);
    g_9ddcb4 = 0;
    g_9ddcb8 = 0;
    g_9ddcc4 = 0;
}

extern "C" {
void HealObject(OBJECT *obj);                                // 0x441b30 (dlgitems.cpp)
void PlacePlayer(SVRPLAYER *pl, int target);                 // 0x4abc50 (psp.cpp)
void ResetCamera(void);                                      // 0x467880 (main.cpp)
void SaveWeapons(WEAPON *slots, struct WEAPONSAVE *save);    // 0x4c90a0 (weapon.cpp)
void LoadWeapons(WEAPON *slots, struct WEAPONSAVE *save);    // 0x4c9060 (weapon.cpp)
int WeaponDefIndex(WEAPONDEF *def);                          // 0x4cad90 (weapon.cpp)
void SelectWeaponId(int a);                                  // 0x489570 (player.cpp)
void SelectWeapon(WEAPON *w);                                // 0x487270 (player.cpp)
void NearestBase(void);                                      // 0x489200 (player.cpp)
void SetObjectState(OBJECT *obj, int state);                 // 0x43e2f0
int CharAttrsOn(void);                                       // 0x418f10 (chardefs.cpp)
void ResetHud(void);                                         // 0x500f90 (dcb.cpp)
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030 (weapon.cpp)
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list); // 0x4c9160 (weapon.cpp)
}
extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern int g_9f2194;                                         // 0x9f2194
extern int g_Unknown9f36c0;                                  // 0x9f36c0
// g_96c774: a field of g_PlayerState (player.h)
extern int g_GameState;                                      // 0x9f3704
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_b635c0 (*(int *)((char *)&g_Sky + 0x2a0)) // 0xb635c0, g_Sky.unknown2a0, the shake of the view
#define g_b635c4 (*(int *)((char *)&g_Sky + 0x2a4)) // 0xb635c4, g_Sky.unknown2a4
typedef void (*OBJFN1)(OBJECT *obj);
static inline void ListWeaponNames(WEAPON *slots, char *names);
static inline void GiveWeaponsOf(SVRPLAYER *pl);

// Fields of g_PlayerState (player.h) that it does not name.
#define PLAYERFIELD(off) (*(int *)((char *)&g_PlayerState + (off)))

// 0x4a95f0: a player starts again (at the object target, see
// PlacePlayer): its soldier is healed, gets its definition's functions
// and its weapons again (the player of the host also its own weapon
// state), and the players in the game get its place (message 0x10).
// The weapons that the host kept (the soldier's +0x248) are only
// selected again, and then the hud and the saved weapons are set.
// near: two instructions. After the selection of the weapon, the path of
// the new weapons ends in retail with its own xor edi,edi before the jump
// to the common code (ours jumps to the xor of the other branch), and
// the path of the kept weapons has add esp,0xc before the ResetHud call
// and add esp,8 after LoadWeapons (ours has one add esp,0x14). Retail
// thus has a block limit between the selection and ResetHud. Tried: the
// selection one time with a local for +0x248 that is tested two times
// (the local stays in ebx), a constant flag, a flag set in the two
// branches, a goto, inline functions for the selection and for the hud:
// all but the first give this same code.
void ServerRespawn(SVRPLAYER *pl, int target)
{
    int i;
    SVRPLAYER *p;

    if (!g_Multiplayer) {
        g_GameState = 4;
        return;
    }
    if (g_9f3710)
        return;
    pl->flags = 1;
    if (g_9dae04)
        pl->flags = 3;
    pl->unknownada30 |= 2;
    OBJ_FIELD(pl->obj, short, 0xe4) = DEFSHORT(pl->obj->def, 0x15e);
    HealObject(pl->obj);
    PlacePlayer(pl, target);
    if (target > 0)
        pl->unknown74 = 30;
    pl->obj->flags &= ~0xc;
    pl->obj->partmask = 0;
    pl->obj->func224 = OBJ_FIELD(pl->obj->def, OBJFN, 0x12c);
    pl->obj->model = OBJ_FIELD(pl->obj->def, MODEL *, 0xbc);
    pl->obj->unknown2c = OBJ_FIELD(pl->obj->def, int, 0xc0);
    if (g_IsHost && g_9f2194) {
        OBJ_FIELD(pl->obj->def, OBJFN1, 0x11c)(pl->obj);
        if (g_PlayerState.player == pl->obj)
            ResetCamera();
    }
    if (g_PlayerState.player == pl->obj) {
        SaveWeapons(g_PlayerState.weapons, g_PlayerState.save);
        PLAYERFIELD(0x198) = 0;
        PLAYERFIELD(0x190) = 0;
        PLAYERFIELD(0x194) = 0;
        g_PlayerState.unknown220 = 0;
        g_PlayerState.unknown221 = 0;
        g_Unknown9f36c0 = 0;
        g_PlayerState.unknown150 = 0;
        g_PlayerState.flag40 = 0;
        g_PlayerState.flag20 = 0;
        g_PlayerState.unknown240 = 0;
        g_PlayerState.unknown19c = 0;
        g_b635c4 = 0;
        g_b635c0 = 0;
        if (!OBJ_FIELD(pl->obj, int, 0x248)) {
            SetNames(g_96c774, pl->unknownadb70);
            ClearWeapons(g_PlayerState.weapons, pl->obj);
            LoadWeaponSlots(g_PlayerState.weapons, pl->obj, (WPNSLOT *)g_96c774);
            SlotsAmmo(g_PlayerState.weapons, g_PlayerState.ammo,
                      OBJ_FIELD(g_PlayerState.player, int, 0x244));
            ReloadWeapons(g_PlayerState.slotammo, g_PlayerState.weapons, pl->obj);
            SetNames(pl->wpnames[0], pl->unknownadb70);
            ClearWeapons(pl->weapons[0], pl->obj);
            LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
            ListWeaponNames(pl->weapons[0], pl->wpnames[0]);
            GiveWeaponsOf(pl);
            ServerReloadPlayer(pl);
            SelectWeaponId(g_PlayerState.unknown14c);
            SelectWeapon(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc));
            g_PlayerState.player->weapondef =
                WeaponDefIndex(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc)->def);
        } else {
            SelectWeaponId(g_PlayerState.unknown14c);
            SelectWeapon(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc));
            g_PlayerState.player->weapondef =
                WeaponDefIndex(OBJ_FIELD(g_PlayerState.player, WEAPON *, 0xdc)->def);
            ResetHud();
            LoadWeapons(g_PlayerState.weapons, g_PlayerState.save);
        }
    } else if (!pl->unknownada44) {
        SetNames(pl->wpnames[0], pl->unknownadb70);
        ClearWeapons(pl->weapons[0], pl->obj);
        LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
        ListWeaponNames(pl->weapons[0], pl->wpnames[0]);
        GiveWeaponsOf(pl);
        ServerReloadPlayer(pl);
    }
    if (pl->unknownade0b)
        OBJ_FIELD(pl->obj, int, 0xf8) = 0;
    else if (pl->unknownada44)
        OBJ_FIELD(pl->obj, int, 0xf8) = 0x136;
    else
        OBJ_FIELD(pl->obj, int, 0xf8) = 0x26c;
    g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
    g_ServerMsg.len = BuildObjectPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl->obj, 1);
    ServerSend(0x10, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ServerSyncStart(pl, 1);
    SetObjectState(pl->obj, 1);
    for (i = 0, p = g_Server->players; i < g_Server->count; i++, p++) {
        if (p->used && p->obj == (OBJECT *)pl->obj->explosion) {
            if (p && g_GameType != 0 && g_GameType != 4 && g_GameType != 9)
                CharAttrsOn();
            break;
        }
    }
    pl->unknownada44 = 0;
    pl->unknown78 = 0;
    pl->unknown68c9 = 0;
    if (g_PlayerState.player == pl->obj) {
        OBJ_FIELD(pl->obj, int, 0x248) = 0;
        if (g_GameType == 7 || g_GameType == 8)
            NearestBase();
    }
}

// 0x4a9b70: the value n (at most 0x27) of the drop table of the weapon
// definition id (WEAPONDEF.drop, +0x294).
int GetPlayerStat(int id, unsigned char n)
{
    if (g_9f21e8)
        return 0;
    if (n > 0x27)
        n = 0x27;
    if (!id || !n)
        return 0;
    return g_WeaponDefs[id].drop[n];
}

// 0x4aa810: smoke at pos (message 0x1d to the players in the states 8, 9
// that are not bots).
void ServerSmoke(OBJECT *obj, int *pos)
{
    if (!g_IsHost)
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

    if (!g_IsHost)
        return;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildFlagsPlace(g_ServerMsg.data, sizeof(g_ServerMsg.data), 0x15, OBJINDEX(obj), 0, x, z);
    ServerSend(0x19, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    ScoreEvent(g_GameType, obj, 2, other, 0);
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
    if (!g_IsHost)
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

extern "C" {
void ServerDrown(void);                                      // 0x4ac980 (psp.cpp)
void UpdateTriggers(void);                                   // 0x444f80 (triggers.cpp)
void AgeTimedMarks(void);                                    // 0x43d170 (savegame.cpp)
void ClearMarks1(void);                                      // 0x43d190 (savegame.cpp)
void CountAliveGroups(void);                                 // 0x416a10 (items.cpp)
void MarkCounts(NETCOUNTS *c);                               // 0x432400 (netmsg.cpp)
void ClearCounts(NETCOUNTS *c);                              // 0x432420 (netmsg.cpp)
void ReleaseQueued(QUEUED **pq);                             // 0x432440 (netmsg.cpp)
extern "C++" void UpdateServerMI(void);                                    // 0x4b40b0 (cheats.cpp)
void ServerFrame(void);
}
void ServerReport(int a);                                    // 0x4ad230 (serverstat.cpp)
extern SVRSTATUS g_ServerStatus;                             // 0x9e4748 (serverlog.cpp)
extern SVRKEYS g_ServerKeys;                                 // 0x9eaa10 (server.cpp)
extern int g_9ed5e0;                                         // 0x9ed5e0 (not defined yet)
extern int g_9ed5e4;                                         // 0x9ed5e4 (not defined yet), the frames to the next increment of g_9ed5e0
extern int g_9ed5e8;                                         // 0x9ed5e8 (serverstat.cpp), the frames of the server
extern int g_9f219c;                                         // 0x9f219c (links.cpp), the kind of the session
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0
extern int g_NumObjects;                                     // 0x683f10
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjectsB;                                    // 0x70dddc
extern OBJECT *g_ObjectsB;                                   // 0x715904
int g_9e0654;                                                // 0x9e0654, the frames to the next time message 0x54
int g_9e0658;                                                // 0x9e0658, the frames to the next scores (message 0x58)
int g_9e065c;                                                // 0x9e065c, the frames to the next state of the dead players

// The network counts and the queue of the client part of a player.
#define PLAYERCOUNTS(pl) ((NETCOUNTS *)((char *)(pl) + 0xad990))
#define PLAYERQUEUE(pl) OBJ_FIELD(pl, QUEUED *, 0x6970)

// The start of the network statistics of a player. ServerFrame needs this
// as an inline function with a NETSTATS parameter: the parameter gives the
// second pointer of its loop.
static inline void StartStats(NETSTATS *s)
{
    s->count8 = 0;
    s->countc = 0;
    s->count10 = 0;
    s->count = 0;
    s->min = 0;
    s->max = 0;
    s->rate8 = 0;
    s->ratec = 0;
    s->rate10 = 0;
    s->rate = 0;
    s->mid = 0;
    if (!s->recs) {
        s->recs = (NETREC *)malloc(0x2000);
        if (s->recs)
            s->maxrecs = 0x200;
        else
            s->maxrecs = 0;
    }
    s->nrecs = 0;
    s->start = GetTickCount();
}

// The statistics count a message of n bytes that the server sent. This
// also must be an inline function (see StartStats).
static inline void Sent(NETSTATS *s, int n)
{
    s->count8 += n;
    s->count10++;
}

// One step of a timer that stops at 0.
static inline void CountDown(int *t)
{
    if (*t > 0)
        (*t)--;
    else
        *t = 0;
}

// 0x4aabd0: the server in each frame: the flags of the objects, the bots,
// the messages of the players, the strikes, the triggers, the updates and
// the keys; in each second the network statistics of the players, the
// countdown of the start of a game, the zones, the checks of the players
// (a player that is dead for 0x168 frames is kicked), the scores, the
// times and the states of the dead players; the queues of the players.
void ServerFrame(void)
{
    SVRPLAYER *q;
    OBJECT *o;
    char *p;
    int i;
    int n;

    if (g_9ed5e4 > 0 && !--g_9ed5e4)
        g_9ed5e0++;
    if ((unsigned)g_9dadf0 > 0)
        g_9dadf0--;
    if (!g_9dadf0) {
        for (i = 0, o = g_Objects; i < g_NumObjects; i++, o++)
            o->flags &= ~0x08004000;
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++)
            o->flags &= ~0x08004000;
        g_9dadf0 = 0x2e8;
    }
    if ((unsigned)g_9dadf4 > 0)
        g_9dadf4--;
    if (!g_9dadf4) {
        UpdateBots();
        g_9dadf4 = 3;
    }
    if (g_Multiplayer && !g_IsHost)
        return;
    ServerUpdatePlayers();
    ServerReceive();
    CountStaticObjects();
    UpdateStrikes();
    ServerDrown();
    if (!g_9dae04 && ++g_9dade8 > 15) {
        if (!g_Unknown7c72c0)
            UpdateTriggers();
        g_9dade8 = 0;
    }
    if ((unsigned)++g_9dadec > 0x136) {
        ServerSendUpdate();
        ServerCheckKeys();
        g_9dadec = 0;
    }
    AgeTimedMarks();
    if ((unsigned)++g_9dadf8 > 0x1b2) {
        ClearMarks1();
        g_9dadf8 = 0;
    }
    if (--g_9dadfc <= 0) {
        g_9dadfc = 0x744;
        ServerReport(0);
        if ((unsigned)++g_ServerKeys.index >= 6)
            g_ServerKeys.index = 0;
        // As SVRKEYS::Add(SVRKEYS::NewKey()), but with no named local and no
        // parameter: a named value gets esi before the constant 3.
        g_ServerKeys.keys[g_ServerKeys.index] = ((GetTickCount() + rand()) & 0xffffff) + 0x1000000;
        if (g_ServerKeys.count < 6)
            g_ServerKeys.count++;
    }
    for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++)
        if (q->used && q->state == 8)
            q->unknown8c++;
    if (g_Multiplayer && g_9f3710 && !--g_9dae00) {
        if (g_9f219c) {
            g_GameState = 4;
            if (g_9dda34)
                g_GameState = 3;
        } else
            g_GameState = 3;
    }
    if (g_9dae1c > 0)
        g_9dae1c--;
    if (!g_9dae1c) {
        g_9dae1c = 0x3e;
        if (g_Multiplayer && !g_9ed5e4)
            for (q = g_Server->players, i = g_Server->count; i > 0; i--, q++) {
                if (!q->used || q->state != 2 || !OBJ_FIELD(q, int, 0xaee80))
                    continue;
                OBJ_FIELD(q, int, 0xaee80) = 0;
                q->unknownaee30 = 0;
                q->frames = 0;
                q->movetime = 0;
                OBJ_FIELD(q, short, 0xaee86) = 0;
                StartStats(&q->stats);
                OBJ_FIELD(q, int, 0xaee80) = 0;
                g_SendFlags = SEND_PLAYER;
                g_SendPlayer = q;
                g_ServerMsg.len = BuildRandom(g_ServerMsg.data, sizeof(g_ServerMsg.data), (DFINT)q, g_9ed5e0, 0x200, 0x100);
                ServerSend(0x66, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                Sent(&q->stats, 0x200);
            }
        CountAliveGroups();
        if (!g_Multiplayer) {
            g_9dae04 = 0;
            g_9dae08 = 0;
        } else {
            if (g_9dae04 && !--g_9dae04 && g_IsHost) {
                g_ServerStatus.SetState(3);
                if (g_Server)
                    for (i = g_Server->count, q = g_Server->players; i > 0; i--, q++)
                        if (q->used && q->status.state == 2)
                            q->status.SetState(3);
            }
            if (g_9dae08)
                g_9dae08--;
        }
        ServerCheckZones();
        UpdateTeamPoints();
        ServerCheckGameOver();
        ServerCheckPlayers();
        ServerNextDoor();
        for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++)
            if (q->used && q->unknownaddec > 0 && !--q->unknownaddec) {
                q->unknownadde4 = 0;
                q->unknownadde8 = 0;
            }
        if (g_IsHost && g_GameType == 2) {
            g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
            p = g_ServerMsg.data;
            *p++ = (char)g_StrikesLeft;
            g_ServerMsg.len = p - g_ServerMsg.data;
            ServerSend(0x20, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
        }
        g_ServerLinks.Update();
        n = 0;
        for (i = g_Server->count, q = g_Server->players; i > 0; i--, q++)
            if (q->used && q->state == 8 && (o = q->obj) != 0
                && (!(o->flags & 2) || (q->unknownade09 && q->unknownaee24)))
                n++;
        g_Difficulty = n;
        for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++) {
            if (!q->used)
                continue;
            MarkCounts(PLAYERCOUNTS(q));
            ClearCounts(PLAYERCOUNTS(q));
            q->idle++;
            CountDown(&q->unknown78);
            CountDown(&q->unknown70);
            CountDown(&q->unknown74);
            if (q->unknown80 > 0)
                q->unknown80--;
            else if (q->unknown80 < 0)
                q->unknown80 = 0;
            if (q->state == 8 && q->obj) {
                if (q->obj->flags & 4)
                    q->unknown68cc++;
                else
                    q->unknown68cc = 0;
            }
            if (g_Multiplayer && !q->bot && !q->unknownade0b && !q->unknownad9fc && q->unknown68cc > 0x168) {
                PuntLog(q, "DEAD", g_NoText);
                ServerCheat(i, 7, 0, 0);
                ServerKick(i);
            }
        }
        UpdateServerMI();
    }
    if (g_Multiplayer) {
        if (g_9dae18 > 0)
            g_9dae18--;
        if (!g_9dae18) {
            g_9dae18 = 0x136;
            for (i = 0, q = g_Server->players; i < g_Server->count; i++, q++)
                if (q->used && q->state == 8 && (q->unknownadb3c[0] & 1) && q->unknownadb20) {
                    g_ServerMsg.len = BuildPlayerInfo2(g_ServerMsg.data, sizeof(g_ServerMsg.data), q, 1);
                    g_SendFlags = SEND_PLAYER | SEND_STATE89;
                    g_SendPlayer = q;
                    ServerSend(0x4c, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                    q->unknownadb20 = 0;
                }
        }
        if (!g_9f3710) {
            if (g_9e0654 > 0)
                g_9e0654--;
            if (!g_9e0654) {
                g_9e0654 = 0x3e;
                p = g_ServerMsg.data;
                *(unsigned int *)p = GetTickCount();
                p += 4;
                *p++ = 1;
                g_ServerMsg.len = p - g_ServerMsg.data;
                g_SendFlags = SEND_STATE89;
                ServerSend(0x54, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            }
            if (g_9e0658 > 0)
                g_9e0658--;
            if (!g_9e0658) {
                g_9e0658 = 0x136;
                g_ServerMsg.len = BuildScores(g_ServerMsg.data, sizeof(g_ServerMsg.data));
                g_SendFlags = SEND_STATE89;
                ServerSend(0x58, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            }
        }
    }
    if (g_Multiplayer && (g_GameType == 2 || g_GameType == 1 || g_GameType == 3 || g_GameType == 7
                          || g_GameType == 5 || g_GameType == 6 || g_GameType == 8)) {
        if (g_9e065c > 0)
            g_9e065c--;
        if (!g_9e065c) {
            g_9e065c = 0x3e;
            for (q = g_Server->players, i = g_Server->count; i > 0; i--, q++)
                if (q->used && q->obj && q->obj->health <= 0 && (q->obj->flags & 4) && !(q->obj->flags & 0x18000)) {
                    g_ServerMsg.len = BuildPlayerInfo(g_ServerMsg.data, sizeof(g_ServerMsg.data), q, 8);
                    g_SendFlags = SEND_STATE89 | SEND_TEAM;
                    g_SendTeam = q->team;
                    ServerSend(0x43, 1, 0, g_ServerMsg.data, g_ServerMsg.len);
                }
        }
    }
    for (q = g_Server->players, i = 0; i < g_Server->count; i++, q++) {
        if (q->used) {
            if ((unsigned short)q->unknownaee30 > 0)
                q->unknownaee30--;
            if (!q->unknownaee30) {
                q->unknownaee30 = q->frames;
                ServerPlayerStep(q);
                ServerSendQueued(q);
                if (q->used && !OBJ_FIELD(q, char, 0x697c)) {
                    QUEUED *m;
                    QUEUED *next;

                    for (m = PLAYERQUEUE(q); m; m = next) {
                        next = m->next;
                        if (OBJ_FIELD(q, int, 0x6980) && m->Tick(q->frames))
                            ReleaseQueued(&m);
                    }
                }
            }
        } else if (q->unknown84 < 0x7fffffff)
            q->unknown84++;
    }
    g_9ed5e8++;
}

extern int g_SessionLost;                                    // 0x9f369c (gameloop.cpp)

// 0x4ab650: the session of the network is lost (the callback of the
// network library).
void NetSessionLost(void)
{
    g_SessionLost = 1;
}

// 0x4ab660: the report of the text STRSRV16 of the server.
void ReportNoStrikes(void)
{
    Report(MenuText("Server", "STRSRV16"), g_ReportColor, 0x3a2);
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
    host->netid = g_NetPlayerId;
    strcpy(host->name, name);
    host->unknowna0 = a;
    host->unknowna4 = b;
    host->team = team;
    host->charid = charid;
    host->unknownada30 |= 4;
    SetNames(host->wpnames[0], host->unknownadb70);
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

    if (!g_Multiplayer || !g_IsHost || delay < 0 || delay > 100)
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

// The distance of a and b on the ground (whole units).
static inline unsigned int FlatDistance(OBJECT *a, OBJECT *b)
{
    int dx = abs(a->pos.x - b->pos.x);

    return Distance(dx, abs(a->pos.y - b->pos.y), 0) >> 16;
}

// 0x4a7d20: the nearest soldier of a player of another side (in the
// game), or 0.
// near: retail keeps best in edi and me in a stack slot (it loads me again
// in each turn); ours the reverse. The local dx of FlatDistance gives
// retail order of the two differences. Tried: the differences in the
// function (no inline), VECTOR parameters, best set before me. Wave 5:
// retail loads g_Server first, then me, then the count, and has a down
// counter in a stack slot that is not the count (eax). A loop that counts
// up (`n < g_Server->count`: 218 bytes, it reads the count in each turn;
// `n < cnt` with five orders of the first statements: 205 or 206 bytes,
// me stays in a register).
OBJECT *NearestEnemy(SVRPLAYER *pl)
{
    unsigned int bestd;
    OBJECT *me;
    int n;
    SVRPLAYER *other;
    OBJECT *best;
    OBJECT *obj;
    unsigned int d;

    me = pl->obj;
    n = g_Server->count;
    other = g_Server->players;
    best = 0;
    bestd = 0x7fffffff;
    for (; n > 0; n--, other++) {
        if (!other->used || other == pl)
            continue;
        obj = other->obj;
        if (!obj || other->state != 8 || obj->side == me->side || (obj->flags & 4) || other->unknownade0b)
            continue;
        d = FlatDistance(obj, me);
        if (!best || d < bestd) {
            best = obj;
            bestd = d;
        }
    }
    return best;
}

extern int g_9f3710;                                         // 0x9f3710 (gameloop.cpp)
extern int g_9f21bc;                                         // 0x9f21bc (links.cpp), the frames before a bot respawns
extern int g_BotMode;                                        // 0x63df38 (serverlog.cpp)
#ifndef RAD2ANGLE
#define RAD2ANGLE 683565275.57643158                         // 0x611420, 2^31/pi
#endif

extern "C" void PlayerStatusReport(SVRPLAYER *pl);          // 0x4985a0 (serverlog.cpp)
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)

extern "C" {
void RadioSpeech(int on);                                    // 0x4434a0
void ClearDialogQueue(void);                                 // 0x442c70
void MuteSounds(void);                                    // 0x4bec30
extern "C++" void StartMissionEnd(void);                       // 0x4ef500 (cinema.cpp, C++ linkage)
extern "C++" void StartEpilogue(void);                                    // 0x4f2b20
void MusicEvent(int event);                                  // 0x560e00
SORTLIST *NewSortList(int max);                              // 0x4bd200 (sortlist.cpp)
}
extern int g_9f370c;                                         // 0x9f370c, the team that won (not defined yet)
extern int g_MissionsOver;                                   // 0x9f52bc
extern int g_Unknown9f36c0;                                  // 0x9f36c0
extern int g_9f2194;                                         // 0x9f2194
extern SVRSTATUS g_ServerStatus;                             // 0x9e4748 (serverlog.cpp)
struct GAMESCORE;
extern GAMESCORE g_GameStats;                                // 0x9f72e0 (gameloop.cpp)
#define g_GameStatsWinner (*(int *)&g_GameStats)             // 0x9f72e0, GAMESCORE.winner
struct GAMEOVER;
extern GAMEOVER g_GameOver;                                  // 0x71f1a8 (client.cpp)
#define g_GameOverTime (*(unsigned long *)((char *)&g_GameOver + 4)) // 0x71f1ac
extern "C" int FindObjDef(int id);                           // 0x466cc0
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern VECTOR *g_SpawnPlaces;                                // 0x9ed630 (not defined yet)
extern int g_NumSpawnPlaces;                                 // 0x9ed634 (not defined yet)

// 0x4a4670: the places where the players start (the path objects of the
// spawn kinds of the type of the game); on 0 they are only freed.
void ServerInitTeam(int on)
{
    int a1, b1, a2, b2, a3, b3, a4, b4, a5, b5, a6, b6;
    int count;
    OBJECT *o;
    VECTOR *v;
    int f;

    if (g_SpawnPlaces) {
        free(g_SpawnPlaces);
        g_SpawnPlaces = 0;
    }
    g_NumSpawnPlaces = 0;
    if (!on)
        return;
    a1 = FindObjDef(0x17ce);
    a2 = FindObjDef(0x17cf);
    a3 = FindObjDef(0x17d0);
    a4 = FindObjDef(0x17d1);
    a5 = FindObjDef(0x17d2);
    a6 = FindObjDef(0x17d3);
    b1 = FindObjDef(0x1771);
    b2 = FindObjDef(0x1772);
    b3 = FindObjDef(0x1773);
    b4 = FindObjDef(0x1774);
    b5 = FindObjDef(0x17ca);
    b6 = FindObjDef(0x17cb);
    count = 0;
    {
        int n;

        for (n = g_NumPathObjects, o = g_PathObjects; n > 0; n--, o++) {
            f = 0;
            switch (g_GameType) {
            case 2:
                if (o->used == a1)
                    f = 1;
                if (o->used == b1)
                    f = 1;
                break;
            case 0:
            case 4:
            case 9:
                if (o->used == a2)
                    f = 1;
                if (o->used == b2)
                    f = 1;
                break;
            case 1:
            case 3:
            case 5:
            case 6:
            case 7:
            case 8:
                if (o->used == a3)
                    f = 1;
                if (o->used == b3)
                    f = 1;
                if (o->used == a4)
                    f = 1;
                if (o->used == b4)
                    f = 1;
                if (o->used == a5)
                    f = 1;
                if (o->used == b5)
                    f = 1;
                if (o->used == a6)
                    f = 1;
                if (o->used == b6)
                    f = 1;
                break;
            }
            if (f)
                count++;
        }
    }
    g_SpawnPlaces = (VECTOR *)malloc(count * sizeof(VECTOR));
    if (!g_SpawnPlaces)
        return;
    v = g_SpawnPlaces;
    {
        int n;

        for (n = g_NumPathObjects, o = g_PathObjects; n > 0; n--, o++) {
            f = 0;
            switch (g_GameType) {
            case 2:
                if (o->used == a1)
                    f = 1;
                if (o->used == b1)
                    f = 1;
                break;
            case 0:
            case 4:
            case 9:
                if (o->used == a2)
                    f = 1;
                if (o->used == b2)
                    f = 1;
                break;
            case 1:
            case 3:
            case 5:
            case 6:
            case 7:
            case 8:
                if (o->used == a3)
                    f = 1;
                if (o->used == b3)
                    f = 1;
                if (o->used == a4)
                    f = 1;
                if (o->used == b4)
                    f = 1;
                if (o->used == a5)
                    f = 1;
                if (o->used == b5)
                    f = 1;
                if (o->used == a6)
                    f = 1;
                if (o->used == b6)
                    f = 1;
                break;
            }
            if (f) {
                v->x = o->pos.x;
                v->y = o->pos.y;
                v->z = o->pos.z;
                g_NumSpawnPlaces++;
                v++;
            }
        }
    }
}

extern "C" {
OBJECT *CreateSoldier(SVRPLAYER *pl, int ammo, int unused, int cls); // 0x43c560 (savegame.cpp)
void ClearWeapons(WEAPON *slots, OBJECT *owner);             // 0x4c9030 (weapon.cpp)
void LoadWeaponSlots(WEAPON *slots, OBJECT *owner, WPNSLOT *list); // 0x4c9160 (weapon.cpp)
int FindWeaponIndex(char *name);                             // 0x4cacb0 (weapon.cpp)
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner);    // 0x4c8b80 (weapon.cpp)
void SetSlotAmmo(int slot, OBJECT *obj, int n);              // 0x4cd420 (weapon.cpp)
}
extern char g_9f2f11[0x258];                                 // 0x9f2f11 (not defined yet)

// The names of the weapons of slots (250) into the list names (60
// entries of 0x28 bytes: a flag and a name).
// The local copy of names is necessary: without it VC6 keeps a second
// pointer (names + 1) in the loop.
static inline void ListWeaponNames(WEAPON *slots, char *names)
{
    int n;
    WEAPON *w;
    char *p;

    memset(names, 0, 60 * 0x28);
    p = names;
    for (n = 250, w = slots; n; n--, w++)
        if (w->def) {
            strncpy(p + 1, (char *)w->def + 0x1e3, 0x20);
            *p = 1;
            p += 0x28;
        }
}

// The player pl gets the weapons of its list of names (psp.cpp's
// GivePlayerWeapons 0x4ac1a0, inlined here).
static inline void GiveWeaponsOf(SVRPLAYER *pl)
{
    char *name;
    WEAPONDEF *def;
    int n;

    name = &pl->wpnames[0][1];
    for (n = 60; n; n--, name += 0x28) {
        if (!name[-1])
            continue;
        def = WeaponDef(FindWeaponIndex(name));
        if (!def)
            continue;
        SetWeapon(&pl->weapons[def->slot][def->index], def, pl->obj);
        SetSlotAmmo(def->ammoslot, pl->obj, 0);
    }
}

// 0x4a4e30: each player gets a new soldier with its weapons (a bot or a
// player of the host without a list of weapons takes g_9f2f11).
void ServerRespawnAll(void)
{
    int i;
    SVRPLAYER *pl;

    if (!g_IsHost)
        return;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (!pl->used)
            continue;
        pl->obj = CreateSoldier(pl, pl->unknowna0, pl->unknowna4, (unsigned char)pl->charid);
        OBJ_FIELD(pl->obj, int, 0x48) = pl->netid;
        pl->obj->side = pl->team;
        OBJ_FIELD(pl->obj, char, 0x124) = pl->id;
        StrCopy((char *)pl->obj + 0xc8, pl->name, 0x10);
        OBJ_FIELD(pl->obj->info, char, 0x10e) = 0;
        OBJ_FIELD(pl->obj->info, char, 0x10a) = 0;
        OBJ_FIELD(pl->obj->info, char, 0x10b) = 0;
        OBJ_FIELD(pl->obj->info, char, 0x10c) = 0;
        OBJ_FIELD(pl->obj->info, char, 0x10d) = 0;
        OBJ_FIELD(pl->obj->info, char, 0x10f) = 0;
        OBJ_FIELD(pl->obj, int, 0xf8) = 0x26c;
        if ((pl->bot || pl->unknownade0b) && !pl->unknownadb70[0])
            memcpy(pl->unknownadb70, g_9f2f11, sizeof(g_9f2f11));
        SetNames(pl->wpnames[0], pl->unknownadb70);
        ClearWeapons(pl->weapons[0], pl->obj);
        LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
        ListWeaponNames(pl->weapons[0], pl->wpnames[0]);
        GiveWeaponsOf(pl);
        ReloadPlayerWeapons(pl);
    }
}

// 0x4a3540: the game is over (winner: the team that won, 0: none): the
// players in the game get the statistics (message 0x18) and go to the
// state 9, the counts of the won games, the end of the mission.
void ServerGameOver(int winner)
{
    int i;
    SVRPLAYER *pl;
    int n;

    g_9dda30 = 0;
    if (g_9f3710)
        return;
    g_9f370c = winner;
    g_GameStatsWinner = winner;
    g_MissionsOver++;
    MakeGameStats(1, winner);
    if (g_IsHost)
        g_ServerStatus.SetState(4);
    if (g_Multiplayer)
        g_9dae00 = 0xae6;
    n = g_Server->count;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < n)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc)
        g_9ed5fc = NewSortList(n);
    else
        ((SORTLIST *)g_9ed5fc)->Clear();
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (!pl->used || pl->state != 8)
            continue;
        ServerSyncStart(pl, 0);
        if (g_GameType && g_GameType != 4 && g_GameType != 9 && pl->obj && g_9f370c
            && g_9f370c == pl->obj->side && g_9ed5fc)
            ((SORTLIST *)g_9ed5fc)->Add(pl->unknownadaf4, (DFINT)pl, 0, 0);
        g_SendFlags = SEND_PLAYER;
        g_SendPlayer = pl;
        g_ServerMsg.len = BuildGameStats(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl);
        ServerSend(0x18, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
        SetPlayerState(pl, 9);
    }
    if (g_9ed5fc)
        ((SORTLIST *)g_9ed5fc)->SortDown();
    if (g_GameType == 1 || g_GameType == 3 || g_GameType == 7) {
        g_9ddcc4++;
        if (g_9f370c == 1)
            g_9ddcb4++;
        else if (g_9f370c == 2)
            g_9ddcb8++;
        else if (g_9f370c == 3)
            g_9ddcbc++;
        else if (g_9f370c == 4)
            g_9ddcc0++;
    }
    g_9f3710 = 1;
    g_PlayerState.unknown220 = 0;
    g_PlayerState.unknown221 = 0;
    g_Unknown9f36c0 = 0;
    g_PlayerState.unknown150 = 0;
    if (g_IsHost && g_9f2194)
        g_GameOverTime = GetTickCount();
    if (g_Multiplayer && g_9f218c == 1)
        g_NetAPI.Service();
    if (g_Multiplayer)
        return;
    RadioSpeech(0);
    ClearDialogQueue();
    MuteSounds();
    if (g_9f370c == 1) {
        StartMissionEnd();
        MusicEvent(1);
    } else {
        StartEpilogue();
        MusicEvent(2);
    }
}

// 0x4a7900: the player pl leaves the server: the punt log ("REM"), its
// name and team to the players in the game (message 0x2f), its soldier is
// finished, the masks of the other players for it are cleared, the
// player is cleared whole and the players get its free record (message
// 0x43).
void ServerRemovePlayer(SVRPLAYER *pl)
{
    TEXTBUF b;
    int id;
    int n;
    SVRPLAYER *o;

    if (!pl || !g_IsHost || !pl->used)
        return;
    PuntLog(pl, "REM", g_NoText);
    pl->status.SetState(0);
    PlayerStatusReport(pl);
    g_SendFlags = SEND_STATE89;
    b.start = g_ServerMsg.data;
    b.size = sizeof(g_ServerMsg.data);
    b.end = g_ServerMsg.data + sizeof(g_ServerMsg.data);
    b.cur = g_ServerMsg.data + 1;
    *b.start = 2;
    TextBufAdd(&b, pl->name);
    PutChar(b.cur, b.end, pl->team);
    g_ServerMsg.len = b.cur - b.start;
    ServerSend(0x2f, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    FinishObject(pl->obj);
    for (n = g_Server->count, o = g_Server->players; n > 0; n--, o++)
        if (o->used)
            o->masks[pl->id] = 0;
    pl->stats.Free();
    id = pl->id;
    memset(pl, 0, sizeof(*pl));
    pl->id = id;
    pl->state = 0;
    SetPlayerState(pl, 0);
    g_ServerMsg.len = BuildPlayerInfo(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl, 0x37);
    g_SendFlags = SEND_STATE89;
    ServerSend(0x43, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
}

// 0x4a7e00: the bots in the game in each frame: a bot that is dead
// respawns; by g_BotMode it turns (1), turns to its nearest enemy (2) or
// also fires at it (3).
// near: retail keeps 0 in ebx for all the compares and the pushes of 0;
// ours uses immediates. The differences dx, dy are locals of each block
// (retail has their slots in the opposite order in the two blocks).
// Tried for the zero register: a local with the value 0 for the argument
// of Distance or of ServerRespawn, a dead `e = 0` in the last else, the
// wait time set in an if and else.
void UpdateBots(void)
{
    int wait;
    int n;
    SVRPLAYER *pl;
    OBJECT *obj, *e;

    if ((unsigned)g_9dae04 > 0 || g_9f3710)
        return;
    wait = g_9f21bc;
    if (wait < 15)
        wait = 15;
    for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++) {
        if (!pl->used || !(obj = pl->obj) || pl->state != 8 || !pl->unknownade0b)
            continue;
        if (pl->unknownad9bd) {
            ServerRemovePlayer(pl);
            continue;
        }
        if (obj->flags & 4) {
            if (pl->unknownada44)
                ServerRespawn(pl, 0);
            else if (pl->unknown68cc > wait)
                ServerRespawn(pl, 0);
            continue;
        }
        if (g_BotMode == 1) {
            if (pl->id & 1) {
                obj->yaw += 0xfc002000;
                OBJ_FIELD(obj, int, 0x164) = 0x2c;
            } else {
                obj->yaw += 0x3ffe000;
                OBJ_FIELD(obj, int, 0x164) = 0x2c;
            }
        } else if (g_BotMode == 2) {
            e = NearestEnemy(pl);
            if (e) {
                int dx, dy;

                dx = e->pos.x - obj->pos.x;
                dy = e->pos.y - obj->pos.y;
                if ((Distance(dx, dy, 0) >> 16) < 500)
                    obj->yaw = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
            } else
                obj->yaw += 0xfa002000;
            OBJ_FIELD(obj, int, 0x164) = 1;
        } else if (g_BotMode == 3) {
            e = NearestEnemy(pl);
            if (e) {
                int dx, dy;

                dx = e->pos.x - obj->pos.x;
                dy = e->pos.y - obj->pos.y;
                if ((Distance(dx, dy, 0) >> 16) < 500)
                    obj->yaw = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
                OBJ_FIELD(obj, int, 0x164) = 0x24;
            } else {
                obj->yaw += 0xfa002000;
                OBJ_FIELD(obj, int, 0x164) = 1;
            }
        } else
            OBJ_FIELD(obj, int, 0x164) = 1;
        OBJ_FIELD(obj, int, 0x160) = 0;
    }
}

// 0x4aa710: killer destroyed obj in a game of the network (the score of
// the kill).
void ServerObjectKilled(OBJECT *killer, OBJECT *obj)
{
    if (!g_Multiplayer || !g_IsHost || !obj || !obj->def)
        return;
    Destroyed(obj, 0);
    if (!(obj->def->flags & 0x8000))
        return;
    ScoreEvent(g_GameType, killer, 3, obj, 0);
    if (g_GameType != 5 && g_GameType != 6)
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

// 0x4a8060: in a network game (not a replay), sends the waiting messages
// of each player and, for a player that is used, frees the messages whose
// retries are used up.
int ServerSendAll(void)
{
    SVRPLAYER *pl;
    QUEUED *e;
    QUEUED *next;
    int i;

    if (!g_IsHost || !g_Multiplayer)
        return 0;
    ServerReceive();
    pl = g_Server->players;
    for (i = 0; i < g_Server->count; i++, pl++) {
        ServerSendQueued(pl);
        if (pl->used && !pl->net.full) {
            e = pl->net.used.head;
            while (e) {
                next = e->next;
                if (pl->net.unknown1c && e->Tick(pl->frames))
                    ReleaseQueued(&e);
                e = next;
            }
        }
    }
    sys_Pump();
    return 0;
}

// 0x4aa9e0: the server takes the messages of the network: the files of
// each player are cleared, each message goes to ServerPacket, then the
// files that came in order; the players get the ids of the packets that
// came (at once when a file came, else each 10 seconds).
void ServerReceive(void)
{
    SVRPLAYER *pl;
    FILEENTRY *f;
    int source;
    int len;
    char buf[0x2000];
    unsigned int now;
    int n;

    for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++)
        if (pl->used)
            ((CFileList *)pl->files)->unknown24 = 0;
    while (HostRecv((int *)&pl, buf, sizeof(buf), &len, &source) >= 0)
        ServerPacket(pl, buf, len, source | 0x10);
    for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++) {
        if (!pl->used)
            continue;
#ifdef DFSRC_MODERN
        f = NextOrderedFile((CFileList *)pl->files, (unsigned int *)&pl->net.unknown20, pl->net.unknown24);
        while (f) {
            ServerPacket(pl, (char *)f->data, f->len, 0x24);
            FreeFile(&f);
            f = NextOrderedFile((CFileList *)pl->files, (unsigned int *)&pl->net.unknown20, pl->net.unknown24);
        }
#else
        f = FindFile((CFileList *)pl->files, pl->net.unknown20 + 1);
        while (f) {
            ServerPacket(pl, (char *)f->data, f->len, 0x24);
            FreeFile(&f);
            f = FindFile((CFileList *)pl->files, pl->net.unknown20 + 1);
        }
#endif
    }
    now = GetTickCount();
    for (n = g_Server->count, pl = g_Server->players; n > 0; n--, pl++) {
        if (!pl->used || pl->bot)
            continue;
        if (((CFileList *)pl->files)->unknown24) {
            f = ((CFileList *)pl->files)->files.head;
            if (f)
                ServerSendAcks(pl, 1);
        } else if (now > pl->net.time) {
            ServerSendAcks(pl, 2);
            pl->net.time = now + 10000;
        }
    }
}

// The texts a and b are the same, without case.
static inline int SameText(char *a, char *b)
{
    if (!a)
        return 0;
    while (*a) {
        if (!*b || toupper(*a) != toupper(*b))
            break;
        a++;
        b++;
    }
    return !*a && !*b;
}

// Copies src to dst (size bytes with the end), as StrCopy 0x446ed0.
static inline void CopyText(char *dst, char *src, int size)
{
    if (!dst || size < 1)
        return;
    if (src) {
        while (size > 1 && *src) {
            *dst++ = *src++;
            size--;
        }
    }
    *dst = 0;
}

// The value of the key key in the list buf (len bytes). 1: it is found.
static inline int FindKey(char *buf, int len, char *key, char **value)
{
    char *end;
    char *name;

    end = buf + len;
    while (buf < end) {
        name = buf;
        buf += strlen(buf) + 1;
        if (buf >= end)
            return 0;
        *value = buf;
        buf += strlen(buf) + 1;
        if (buf > end)
            return 0;
        if (SameText(name, key))
            return 1;
    }
    return 0;
}

// 0x4a6d50: the value of the key key in the list of names and values buf
// (len bytes: "name\0value\0..."); copies it to out (size bytes). 1: the
// key is found. Retail does not inline it (auto_inline off).
#pragma auto_inline(off)
int FindKeyValue(char *buf, int len, char *key, char *out, int size)
{
    char *value;

    if (!buf)
        return 0;
    if (!key)
        return 0;
    if (!FindKey(buf, len, key, &value))
        return 0;
    CopyText(out, value, size);
    return 1;
}
#pragma auto_inline(on)

// 0x4a6e50: the check of the PUBPCID of a player that joins a network
// game (buf, len: the names and values of its join). The id is coded with
// one of the keys of the session and ends with its CRC; a good id is kept
// in pl->pcid. pl->joincheck: 1 bad, 2 banned.
void CheckPcid(SVRPLAYER *pl, char *buf, int len)
{
    char data[0x200];
    char id[0x200];
    char dec[0x200];
    char key[0x200];
    int n;
    int i;
    unsigned int crc;

    pl->pcid[0] = 0;
    if (!g_IsHost || !g_Multiplayer || g_9f218c != 1 || !g_9f21f8)
        return;
    if (!buf) {
        pl->joincheck = 1;
        return;
    }
    if (!len) {
        pl->joincheck = 1;
        return;
    }
    if (!FindKeyValue(buf, len, "PUBPCID", id, sizeof(id))) {
        pl->joincheck = 1;
        return;
    }
    n = HexLetters((unsigned char *)id, (unsigned char *)dec, sizeof(dec));
    if (n < 0) {
        pl->joincheck = 1;
        return;
    }
    if (n < 5) {
        pl->joincheck = 1;
        return;
    }
    i = 0;
    do {
        sprintf(key, "%ld", g_ServerKeys.Get(i));
        memcpy(data, dec, n);
        NwDecode(data, n, key);
        crc = *(unsigned int *)&data[n - 4];
        if (NwCrc(data, n - 4) == crc) {
            data[n - 4] = 0;
            StrCopy(pl->pcid, data, sizeof(pl->pcid));
            if (g_BanList && NameValueFind(g_BanList, pl->pcid))
                pl->joincheck = 2;
            return;
        }
    } while (++i < (int)g_ServerKeys.count);
    pl->joincheck = 1;
}

extern "C" {
void SendTextToTeam(int team, char *text);                   // 0x4b1ee0 (units.cpp)
void UnitRemove(UNITNODE **pnode);                           // 0x4b1b40 (units.cpp)
void UnitDisband(UNIT *unit);                                // 0x4b29d0 (units.cpp)
int SetPlayerTeam(SVRPLAYER *pl, char *pass, int team, int bycount); // 0x4ac230 (psp.cpp)
int SameWord(char *a, char *b);                              // 0x431c10
}
extern char g_95d484[];                                      // 0x95d484 (main.cpp), the mod
struct OPTIONS;
extern OPTIONS g_Options;                                    // 0xa341b8 (menus.cpp)
#define g_a343d3 (*((char *)&g_Options + 0x21b))             // 0xa343d3
#define g_a343e4 (*((char *)&g_Options + 0x22c))             // 0xa343e4
#define g_a343f5 (*((char *)&g_Options + 0x23d))             // 0xa343f5
#define g_a34406 (*((char *)&g_Options + 0x24e))             // 0xa34406
#define g_a3447c (*(int *)((char *)&g_Options + 0x2c4))      // 0xa3447c

// The free player that was free the longest, or 0.
static inline SVRPLAYER *FreePlayer(void)
{
    SVRPLAYER *pl;
    SVRPLAYER *q;
    int best;
    int n;

    pl = 0;
    for (n = g_Server->count, q = g_Server->players; n > 0; n--, q++)
        if (!q->used) {
            if (!pl) {
                pl = q;
                best = q->unknown84;
            } else if (q->unknown84 > best) {
                pl = q;
                best = q->unknown84;
            }
        }
    return pl;
}

// The first bot, or 0.
static inline SVRPLAYER *FirstBot(void)
{
    SVRPLAYER *q;
    int n;

    for (n = g_Server->count, q = g_Server->players; n > 0; n--, q++)
        if (q->unknownade0b)
            return q;
    return 0;
}

// 0x4a7040: a player joins the server (req: from the network or a bot):
// it takes the free record that was free the longest (else the place of a
// bot), leaves its unit, gets its name, team, class and soldier, its
// weapons; the players get its name (message 0x2f) and its data (message
// 0x43); the punt log ("ADD").
// near: the order of the blocks and registers.
SVRPLAYER *ServerJoinPlayer(JOINREQ *req)
{
    SVRPLAYER *pl;
    SVRPLAYER *q;
    UNIT *unit;
    int force;
    int cls;
    int alt;
    int team;
    int kind;
    int id;
    int n;
    char *name;
    char *p;
    char tmp[0x200];
    char rob[0x20];

    force = 0;
    if (!req || !g_IsHost)
        return 0;
    if (g_a3447c == 1 && (force = g_a343f5 || g_a343e4 || g_a343d3, g_a34406))
        force = 1;
    if (req->unknown00)
        force = 1;
    cls = req->a & 0x7f;
    alt = (unsigned)(int)req->a >> 7 & 1;
    if (force)
        req->b = 0;
    team = req->b;
    kind = (unsigned short)req->c;
    if (!kind)
        kind = (g_Multiplayer ? 4 : 0) + 1;
    pl = FreePlayer();
    while (!pl) {
        q = FirstBot();
        if (!q) {
            ServerLogLine("server_PlayerAdd(): Unable to find empty slot!?");
            return 0;
        }
        ServerRemovePlayer(q);
        pl = FreePlayer();
    }
    id = pl->id;
    if (pl->unknownadde0) {
        UNITNODE *node = (UNITNODE *)pl->unknownadde0;

        unit = node->unit;
        sprintf(tmp, "Player #%ld \"%s\" has left unit #%ld \"%s\".", pl->id, pl->name, unit->id, unit->name);
        SendTextToTeam(unit->kind, tmp);
        UnitRemove(&node);
        pl->unknownadde0 = 0;
        if (!unit->count)
            UnitDisband(unit);
    }
    ((CFileList *)pl->files)->Free();
    pl->textlen = 0;
    pl->stats.Free();
    memset(pl, 0, sizeof(*pl));
    pl->used = 1;
    pl->id = id;
    pl->status.Reset();
    pl->state = 0;
    SetPlayerState(pl, 0);
    if (!req->unknown00)
        pl->unknownaee3c = 4;
    else
        pl->unknownaee3c = 8;
    SetSendRate(pl);
    pl->unknownaee30 = 0;
    pl->unknownaee34 = 0;
    pl->unknownaee84 = 0;
    pl->unknownaee32 = 1;
    pl->unknownaee38 = 0;
    pl->unknownadb30 = GetTickCount();
    pl->joincheck = 0;
    if (!req->unknown00)
        CheckPcid(pl, req->data, req->len);
    else
        CheckPcid(pl, 0, 0);
    pl->netconn = 0;
    pl->unknownad9bc = 0;
    pl->unknownad9b8 = 0;
    pl->unknownad9bd = 0;
    pl->unknownad9c0 = 0;
    SetNames(pl->wpnames[0], pl->unknownadb70);
    pl->net.Open(1);
    if (!req->unknown00) {
        name = g_NetAPI.GetPlayerName(req->from);
        if (!name)
            strcpy(pl->name, "NULL ptr");
        else
            StrCopy(pl->name, name, 0x10);
    } else {
        sprintf(rob, "Robot #%ld", pl->id);
        StrCopy(pl->name, rob, 0x10);
    }
    pl->netid = req->from;
    pl->used = 1;
    pl->bot = 0;
    pl->unknown68c6 = 0;
    SetPlayerState(pl, 1);
    pl->team = team;
    pl->unknowna4 = alt;
    pl->unknowna0 = cls;
    pl->unknownade0b = (char)req->unknown00;
    strcpy(pl->joinname, req->name);
    pl->unknownb0 = 0;
    if (!SetPlayerTeam(pl, req->name, team, req->unknown00))
        pl->unknownb0 = 1;
    if (!SameWord(req->text, g_95d484))
        pl->unknownb0 = 2;
    if (g_9dda30) {
        pl->obj = CreateSoldier(pl, cls, alt, kind);
        if (pl->obj) {
            OBJ_FIELD(pl->obj, int, 0x48) = req->from;
            strcpy((char *)pl->obj + 200, pl->name);
            OBJ_FIELD(pl->obj, char, 0x124) = id;
        }
    }
    pl->charid = kind;
    if (pl->obj)
        OBJ_FIELD(pl->obj, int, 0x244) = kind;
    if (pl->charid < 5 || pl->charid > 12) {
        pl->charid = 5;
        if (pl->obj)
            OBJ_FIELD(pl->obj, int, 0x244) = pl->charid;
    }
    if (pl->unknownade0b)
        memcpy(pl->unknownadb70, g_9f2f11, sizeof(g_9f2f11));
    ClearWeapons(pl->weapons[0], pl->obj);
    LoadWeaponSlots(pl->weapons[0], pl->obj, (WPNSLOT *)pl->wpnames);
    ListWeaponNames(pl->weapons[0], pl->wpnames[0]);
    g_SendFlags = SEND_STATE89;
    p = g_ServerMsg.data;
    *p++ = 1;
    PutText(p, g_ServerMsg.data + sizeof(g_ServerMsg.data), pl->name);
    PutChar(p, g_ServerMsg.data + sizeof(g_ServerMsg.data), pl->team);
    g_ServerMsg.len = p - g_ServerMsg.data;
    ServerSend(0x2f, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    g_ServerMsg.len = BuildPlayerInfo(g_ServerMsg.data, sizeof(g_ServerMsg.data), pl, 0x37);
    g_SendFlags = SEND_STATE89;
    ServerSend(0x43, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    pl->unknownada30 |= 1;
    pl->unknownaf2a8 = 0;
    memset(pl->spawnrec, 0, sizeof(pl->spawnrec));
    pl->spawnnext = 0;
    pl->unknownaf28c = 0;
    PuntLog(pl, "ADD", g_NoText);
    if (pl->unknownade0b)
        ServerJoin(pl, 0, 0, 0, 0);
    n = 0;
    if (g_Server)
        for (id = g_Server->count, q = g_Server->players; id > 0; id--, q++)
            if (q->used && (!q->bot ? !q->unknownade0b : g_9f2194))
                n++;
    if (g_ServerStatus.unknown48 < n)
        g_ServerStatus.unknown48 = n;
    return pl;
}


extern int g_9f21d0;                                         // 0x9f21d0, the time of the game (minutes)
extern int g_9dae08;                                         // 0x9dae08
extern int g_Unknown9dae0c;                                  // 0x9dae0c (gameloop.cpp)
extern int g_9dae10;                                         // 0x9dae10
extern int g_9ddca4;                                         // 0x9ddca4, the objects of the kind 0xffb
extern int g_9ddca8;                                         // 0x9ddca8, the objects of the kind 0xffd
extern int g_9ddcac;                                         // 0x9ddcac, of the side 2 with the flag 0x8000
extern int g_9ddcb0;                                         // 0x9ddcb0, of the side 1 with the flag 0x8000
#define g_71572c (*(int *)((char *)&g_MapHeader + 0x94))     // 0x71572c, the artillery strikes of the mission
extern "C" void ApplyServerOptions(void);                    // 0x4265b0 (client.cpp)
extern "C" void CountVehicles(void);                         // 0x4a5520

// 0x4a51f0: the statistics of a new game: the counts of the objects of
// some kinds and of the two sides, the time, the artillery strikes.
// The loops count up (`i < g_NumObjectsB`); VC6 makes a down counter in
// a second register of them.
void StartStats(void)
{
    int i;
    OBJECT *obj;

    memset(&g_Stats, 0, sizeof(g_Stats));
    g_9dade8 = 0;
    g_Unknown9dae0c = 0;
    g_9dae10 = 0;
    if (g_Multiplayer && g_IsHost) {
        g_9dae04 = g_9f21d0 * 60;
        g_9dae08 = g_9dae04 + 30;
    }
    g_9ddca4 = 0;
    g_9ddca8 = 0;
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++) {
        if (!obj->used || !obj->def)
            continue;
        if (obj->def->kind == 0xffb)
            g_9ddca4++;
        else if (obj->def->kind == 0xffd)
            g_9ddca8++;
    }
    g_9ddcb0 = 0;
    g_9ddcac = 0;
    for (i = 0, obj = g_Objects2; i < g_NumObjects2; i++, obj++) {
        if (!obj->used || !obj->def || !(obj->def->flags & 0x8000))
            continue;
        if (obj->side == 1)
            g_9ddcb0++;
        if (obj->side == 2)
            g_9ddcac++;
    }
    for (i = 0, obj = g_ObjectsB; i < g_NumObjectsB; i++, obj++) {
        if (!obj->used || !obj->def || !(obj->def->flags & 0x8000))
            continue;
        if (obj->side == 1)
            g_9ddcb0++;
        if (obj->side == 2)
            g_9ddcac++;
    }
    g_StrikesLeft = g_71572c;
    CountVehicles();
    ApplyServerOptions();
}

// The counts of the vehicles of the mission by their kind (0x1771..0x17d3).
int g_9e05e0;                                                // 0x9e05e0, kind 0x1771
int g_9e05e4;                                                // 0x9e05e4, kind 0x1773
int g_9e05e8;                                                // 0x9e05e8, kind 0x1774
int g_9e05ec;                                                // 0x9e05ec, kind 0x17ca
int g_9e05f0;                                                // 0x9e05f0, kind 0x17cb
int g_9e05f4;                                                // 0x9e05f4, kind 0x1772
int g_9e05f8;                                                // 0x9e05f8, kind 0x17ce
int g_9e05fc;                                                // 0x9e05fc, kind 0x17d0
int g_9e0600;                                                // 0x9e0600, kind 0x17d1
int g_9e0604;                                                // 0x9e0604, kind 0x17d2
int g_9e0608;                                                // 0x9e0608, kind 0x17d3
int g_9e060c;                                                // 0x9e060c, kind 0x17cf
// The cheats that the server finds (serverstat.cpp).
int g_9e0610;                                                // 0x9e0610, the bad CRCs of the maps
int g_9e0614;                                                // 0x9e0614, the bad weapons
int g_9e0618;                                                // 0x9e0618, the bad clip sizes
int g_9e061c;                                                // 0x9e061c, the killings
int g_9e0620;                                                // 0x9e0620, the dead too long
int g_9e0624[8];                                             // 0x9e0624
int g_9e0644;                                                // 0x9e0644
int g_9e0648;                                                // 0x9e0648

extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern "C" int GroundHeight(int x, int y);                   // 0x5409a0

// A vehicle at least 0x63 units above the ground flies (flag 0x20).
// The locals x and y set the bias of the loop pointer of CountVehicles
// (the address of pos.x) and the registers of the arguments.
static inline void SetFlying(OBJECT *obj)
{
    int x = obj->pos.x, y = obj->pos.y;
    if (obj->pos.z - GroundHeight(x, y) >= 0x630000)
        obj->flags |= 0x20;
}

// 0x4a5520: counts the vehicles of the mission by their kind; those that
// are high above the ground fly.
// Each use of SetFlying has the difference in edx or in ecx in turn, in
// the order of the cases in the source. The case 0x17c8 is thus between
// 0x17cb and 0x17ce; VC6 joins its code with the equal tail of the case
// 0x17d1.
void CountVehicles(void)
{
    OBJECT *obj;
    int i;

    g_9e05e4 = 0;
    g_9e05e8 = 0;
    g_9e05ec = 0;
    g_9e05f0 = 0;
    g_9e05e0 = 0;
    g_9e05f4 = 0;
    g_9e05fc = 0;
    g_9e0600 = 0;
    g_9e0604 = 0;
    g_9e0608 = 0;
    g_9e05f8 = 0;
    g_9e060c = 0;
    for (i = 0, obj = g_PathObjects; i < g_NumPathObjects; i++, obj++) {
        if (!obj->def)
            continue;
        switch (obj->def->kind) {
        case 0x1771:
            g_9e05e0++;
            SetFlying(obj);
            break;
        case 0x1772:
            g_9e05f4++;
            SetFlying(obj);
            break;
        case 0x1773:
            g_9e05e4++;
            SetFlying(obj);
            break;
        case 0x1774:
            g_9e05e8++;
            SetFlying(obj);
            break;
        case 0x17ca:
            g_9e05ec++;
            SetFlying(obj);
            break;
        case 0x17cb:
            g_9e05f0++;
            SetFlying(obj);
            break;
        case 0x17c8:
            SetFlying(obj);
            break;
        case 0x17ce:
            g_9e05f8++;
            SetFlying(obj);
            break;
        case 0x17cf:
            g_9e060c++;
            SetFlying(obj);
            break;
        case 0x17d0:
            g_9e05fc++;
            SetFlying(obj);
            break;
        case 0x17d1:
            g_9e0600++;
            SetFlying(obj);
            break;
        case 0x17d2:
            g_9e0604++;
            SetFlying(obj);
            break;
        case 0x17d3:
            g_9e0608++;
            SetFlying(obj);
            break;
        }
    }
}

extern "C" void SinCos2(int angle, int *sin, int *cos);      // 0x55e6e0 (fixmath.cpp)
extern "C" int EventPriority(EVENTREC *r, SVRPLAYER *pl);    // 0x4a33d0

// 0x4a33d0: the priority of the event r for the player pl: -1 for an
// event of its own soldier, else 0x400 less the distance of the soldier
// from the line of the event (0 when it is farther).
// The names of the four angle values set their slots (hc and ps get the
// slots of the parameters). The order of the other slots comes from the
// number of uses of each local (t has the most), then from the order of the
// declarations.
int EventPriority(EVENTREC *r, SVRPLAYER *pl)
{
    int hs, hc, ps, pc;
    int t;
    int dx;
    int dy;
    int dz;
    int u;
    int w;
    int x, y, z;
    int d;
    int px, py, pz;

    if (r->obj && &g_Objects[r->obj - 1] == pl->obj)
        return -1;
    SinCos2(r->yaw, &hs, &hc);
    SinCos2(r->pitch, &ps, &pc);
    dx = FixedMul22(pc, hc) >> 6;
    dy = FixedMul22(pc, hs) >> 6;
    dz = ps >> 6;
    x = r->pos.x;
    y = r->pos.y;
    z = r->pos.z;
    t = pl->obj->pos.x - x;
    u = pl->obj->pos.y - y;
    w = pl->obj->pos.z - z;
    t = FixedMul(t, dx) + FixedMul(u, dy) + FixedMul(w, dz);
    px = FixedMul(t, dx);
    py = FixedMul(t, dy);
    pz = FixedMul(t, dz);
    px = abs(pl->obj->pos.x - px - x);
    py = abs(pl->obj->pos.y - py - y);
    pz = abs(pl->obj->pos.z - pz - z);
    d = Distance(px, py, pz) / 0x10000;
    if (d >= 0x400)
        return 0;
    return 0x400 - d;
}


// A note that the server starts with (0x10 bytes; serverlog.cpp).
struct NOTE;
struct SVRNOTE {
    int unknown00;
    char note[0x0c];                            // a NOTE (client.h)
};
extern SVRNOTE g_ServerNotes[6];                             // 0x63dfd0 (serverlog.cpp)
struct SVRMSGFN;
extern SVRMSGFN g_ServerTable[];                             // 0x63e030 (serverlog.cpp)
extern NETQUEUE g_ReplayQueue;                               // 0x7ecbf0 (netmsg.cpp)
extern "C" {
void BeginSession(void);                                     // 0x432880 (netmsg.cpp)
void AddNote(NOTE *note);                                    // 0x4237e0 (clientmsg.cpp)
int ParseTextFile(char *file, int (*fn)(struct ADDRREC *rec)); // 0x4c63f0 (tokfile.cpp)
int ServerAddAddress(struct ADDRREC *rec);                   // 0x4a6980
}
struct PLAYER;
extern PLAYER *g_Pilot;                                      // 0xa34828 (menus.cpp)
extern unsigned char g_9f2150;                               // 0x9f2150 (links.cpp), here read as an int
extern int g_9f21b0;                                         // 0x9f21b0, the team of the host
extern int g_MaxPlayers;                                     // 0x9f2198
extern int g_Unknown9f3700;                                  // 0x9f3700
extern int g_SessionLost;                                    // 0x9f369c (gameloop.cpp)
extern int g_9f2194;                                         // 0x9f2194
extern "C" int g_NetLocalId;                                 // 0x65dcb4 (netapi.cpp)
extern int g_ReportOn;                                       // 0x9e064c (psp.cpp)
extern PUNT g_Punts[256];                                    // 0x9e4bb8 (serverstat.cpp)
#define g_OptMaxPlayers (*(int *)((char *)&g_Options + 0x2c8))  // 0xa34480
#define g_OptDedicated (*(int *)((char *)&g_Options + 0x2cc))   // 0xa34484

// 0x4a49b0: the start of the server: its lists, the players (the host is
// the player 0), the callbacks of the network library, the ban list, the
// random keys of the session.
// Retail makes the tests of the send rate of the host (SetSendRate) in
// each branch of the test of g_9f2194, and stores aee38 three times.
void ServerInit(void)
{
    SVRPLAYER *pl;
    SVRPLAYER *host;
    int n;
    int i;
    unsigned int t;

    g_ServerLock.Init(0x400, "ServerGameOverStats");
    g_ServerLinks.~CLINKS();
    g_ServerLinks.grow = 0x40;
    g_ServerLinks.grow2 = 8;
    g_ServerLinks2.Init(0x40);
    BeginSession();
    BuildIndex(&g_9ed61c, &g_9ed620, g_ServerTable);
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
    if (g_IsHost) {
        n = g_OptMaxPlayers;
        if (g_OptDedicated)
            n++;
        if (n < 1)
            n = 1;
        else if (n > 0x33)
            n = 0x33;
        g_MaxPlayers = n;
        g_Server = ServerNew(n);
        if (!g_Server)
#ifdef DFSRC_NOASM
            ;
#else
            __asm nop;
#endif
    }
    g_ReplayQueue.Reset();
    memset(g_Punts, 0, sizeof(g_Punts));
    host = 0;
    if (g_Server) {
        host = g_Server->players;
        if (g_9f2194) {
            host->unknownaee3c = 2;
            SetSendRate(host);
            host->unknownaee38 = 0;
        } else {
            host->unknownaee3c = 1;
            SetSendRate(host);
            host->unknownaee38 = 0;
        }
        host->unknownaee38 = 0;
        host->unknownaee34 = 0;
        host->unknownaee84 = 0;
        host->unknownaee32 = 1;
        host->unknownaee38 = 0;
        strcpy(host->name, MenuText("Server", "STRSRV19"));
        host->obj = 0;
        host->used = 1;
        host->bot = 1;
        host->unknownaddd4 = 0;
        host->unknownaddc8 = 0;
        host->unknown68c6 = 0;
        host->state = 0;
        SetPlayerState(host, 0);
        host->unknown68c8 = 3;
        if (g_9f2194) {
            host->unknown7c = OBJ_FIELD(g_Pilot, int, 0x3548);
            g_7c7244 = host->frames;
            g_7c7246 = host->movetime;
            g_7c7248 = 0;
#ifdef DFSRC_NOASM
            ;
#else
            __asm nop;
#endif
        }
    }
    g_9dda28 = 300;
    g_9dadfc = 0;
    g_9dae18 = 0;
    g_9dae1c = 0;
    g_9dda34 = 0;
    g_ReportOn = 0;
    g_9e0644 = 0;
    g_9e0648 = 0;
    g_NetLocalId = 0;
    if (host) {
        SetPlayerTeam(host, 0, g_9f21b0, 0);
        g_9f21b0 = host->team;
    }
    if (!*(int *)&g_9f2150)
        *(int *)&g_9f2150 = g_Multiplayer ? 5 : 1;
    if (host)
        host->charid = *(int *)&g_9f2150;
    g_NetAPI.onjoin = ServerJoinCB;
    g_NetAPI.onremove = PlayerRemovedCB;
    g_NetAPI.u28 = ReportNoStrikes;
    g_NetAPI.onsys52 = NetSessionLost;
    g_SessionLost = 0;
    for (i = 0; i < 6; i++)
        AddNote((NOTE *)g_ServerNotes[i].note);
    g_Addr.count = 0;
    g_Addr.unknown04 = 0;
    ParseTextFile("banned.txt", ServerAddAddress);
    if (g_Multiplayer && !g_9f2194)
        g_Unknown9f3700 = 1;
    else
        g_Unknown9f3700 = 0;
    t = GetTickCount();
    g_9dda44 = (t + rand()) % 9000 + 1000;
    t = GetTickCount();
    g_9dda48 = (t + rand()) % 900000 + 100000;
    g_ServerKeys.Reset();
    g_NetAPI.echokey = g_9dda48;
#ifdef DFSRC_MODERN
    // the echo (the NAT help of the master server) also for the other
    // session types when network.cfg gives a master server
    if (g_IsHost && g_Multiplayer && (g_9f218c == 1 || DfsrcNetMasterSet()))
#else
    if (g_IsHost && g_Multiplayer && g_9f218c == 1)
#endif
        g_NetAPI.echoon = 1;
    else
        g_NetAPI.echoon = 0;
    g_9dda4c = GetTickCount();
}
