// serverstat.cpp -- the state of the server for the browser and the
// reports: the game server key ("GameServerBaffleKey"), the players in
// each team, the punt log (punt.log), the cheats that the server finds.
// Reconstructed for dfsrc from dfbhd.exe (0x4ad230..0x4afa70). The name
// of the file is ours.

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
// message; ours loads eax (registers).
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
            ((SORTLIST *)g_9ed5fc)->Add(o->priority, (int)o, (int)o->obj, 0);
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
// the data (as ServerSendObjects).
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
            ((SORTLIST *)g_9ed5fc)->Add(d, i, (int)o, 0);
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
            ((SORTLIST *)g_9ed5fc)->Add(d, i, (int)o, 1);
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
                ((SORTLIST *)g_9ed5fc)->Add(EventPriority(r, pl), (int)r, 0, 0);
        } else
            __asm nop;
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

// The application side of the network library (netlib.h; its NETSTATS
// is another type than server.h's).
class NetAPI {
public:
    int GetPlayerAddrPort(int id, int *addr, unsigned short *port); // 0x5bb220
};

extern "C" NetAPI g_NetAPI;                                      // 0xecdb98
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
