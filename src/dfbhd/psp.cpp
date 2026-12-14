// psp.cpp -- the weapons of the players that the server keeps, the texts
// of the web reports of the server ("psp": the spaces and the special
// characters of a text become '+'), the switches of the reports, the
// doors.
// Reconstructed for dfsrc from dfbhd.exe (0x4aba70..0x4ad230). The name
// of the file is ours.

#include "dfint.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "server.h"
#include "sky.h"

extern "C" {
int FindWeaponIndex(char *name);                             // 0x4cacb0
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner);    // 0x4c8b80
void SetSlotAmmo(int slot, OBJECT *obj, int n);              // 0x4cd420
extern "C++" void ServerReport(int a);                                    // 0x4ad230
void FreeSortList(void **list);                              // 0x4bd260 (sortlist.cpp)
SORTLIST *NewSortList(int max);                              // 0x4bd200 (sortlist.cpp)
int Distance(int a, int b, int c);                           // 0x55e6a0
}
extern void *g_9ed5fc;                                       // 0x9ed5fc, a SORTLIST (serverstat.cpp)
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumPathObjects;                                 // 0x70ddd8
extern int g_NumObjects;                                     // 0x683f10
extern STRIKE g_Strikes[16];                                 // 0x9ddcc8 (server.cpp)
extern int g_TargetX;                                        // 0x9dddc8 (server.cpp)
extern int g_TargetZ;                                        // 0x9dddcc (server.cpp)
extern int g_TargetTime;                                     // 0x9dddd0 (server.cpp)
extern int g_9f2194;                                         // 0x9f2194
extern struct MEDTEXT { int unknown00; char text[1]; } *g_ArtyText;  // 0xa021f4
extern "C" void FireSmoke(OBJECT *obj, int *pos, int kind);  // 0x43dd70

extern int g_9dda30;                                         // 0x9dda30
extern int g_9dda34;                                         // 0x9dda34
extern int g_9dda38;                                         // 0x9dda38
int g_ReportOn;                                              // 0x9e064c
extern int g_IsHost;                                         // 0x9f2190
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_71573c (*(int *)((char *)&g_MapHeader + 0xa4))     // 0x71573c, the used entries of g_ObjectsB
extern int g_DoorNext;                                       // 0x9ed648

// 0x4aba80: puts obj at the place of a path object of the kind kind: the
// one whose nearest other active object is the farthest; when no other
// object is active, one at random.
// near: retail keeps 0 in esi for the last argument of Distance and the
// store of any; ours pushes an immediate. Retail also subtracts
// p->pos.x from memory, and its stack slot of any is the first (-8, ours
// -0x18). Tried: other names for any (none, flag, random, rnd, first),
// any declared first. Wave 3: retail makes the zero (`xor esi,esi`, the
// register of o) just before the push, and stores it to any after the
// call; a local `dz = 0;` for the argument and `any = dz;` is folded to
// the immediates.
void PlaceAtPathObject(OBJECT *obj, int kind)
{
    int n;
    int i, j;
    int count, any;
    int d, best;
    int dx, dy;
    OBJECT *p, *o;
    SORTENTRY *e;

    n = 0;
    for (i = 0; i < g_NumPathObjects; i++)
        if (g_PathObjects[i].used == kind)
            n++;
    if (!n)
        return;
    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < n)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(n);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    any = 1;
    count = 0;
    for (i = 0; i < g_NumPathObjects; i++) {
        p = &g_PathObjects[i];
        if (p->used != kind)
            continue;
        best = 0x7fffffff;
        for (j = 0; j < g_NumObjects; j++) {
            o = &g_Objects[j];
            if (!(o->flags & 1) || o == obj)
                continue;
            count++;
            dx = abs(o->pos.x - p->pos.x);
            dy = abs(o->pos.y - p->pos.y);
            d = Distance(dx, dy, 0) >> 16;
            if (best == 0x7fffffff || d < best) {
                best = d;
                any = 0;
            }
        }
        ((SORTLIST *)g_9ed5fc)->Add(best, (DFINT)p, i, 0);
    }
    if (count && any)
        for (e = ((SORTLIST *)g_9ed5fc)->entries, i = ((SORTLIST *)g_9ed5fc)->count; i > 0; i--, e++)
            e->key = (rand() >> 8) & 0xffff;
    ((SORTLIST *)g_9ed5fc)->SortDown();
    obj->place = ((OBJECT *)((SORTLIST *)g_9ed5fc)->entries->a)->place;
}

extern SVRTEAM g_Teams[70];                                  // 0x9e06b8 (srvgame.cpp)
extern int g_GameType;                                       // 0x9f21a4
extern int g_9e05e0, g_9e05e4, g_9e05e8, g_9e05ec, g_9e05f0; // the path objects of each kind (srvgame.cpp)
extern int g_9e05f4, g_9e05f8, g_9e05fc, g_9e0600, g_9e0604;
extern int g_9e0608, g_9e060c;
extern int g_7fab10;                                         // 0x7fab10
extern PLACE g_7eebf8;                                       // 0x7eebf8 (netmsg.cpp)
extern PLACE g_9eaab8;                                       // 0x9eaab8 (not defined yet)
int g_63e410 = 1;                                            // 0x63e410, 1 at the start
extern int g_9ed5f0;                                         // 0x9ed5f0 (not defined yet)
extern int g_9ed640;                                         // 0x9ed640 (not defined yet)
extern int g_9ed644;                                         // 0x9ed644 (not defined yet)
extern "C" {
int FindObjDef(int id);                                      // 0x466cc0
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void FindObjectPlane(OBJECT *obj);                           // 0x475460
void AnimMove(OBJECT *obj);                                  // 0x481090 (bms.cpp)
}
extern "C" void StopHeli(OBJECT *obj);                                  // 0x43b3c0 (helicopter.cpp)

// The index of the n-th start point: a count that goes up for each start.
#define NEXTSTART(n) ((n) ? g_9ed644 % (n) : 0)

// 0x4abc50: puts the soldier of a player at its start: at the "psp" user
// point of the object target (a carrier of the side of the player), or
// at a path object of the start kind of the game type and the side (the
// next one in turn; in a network game other than type 2 the one that is
// farthest from the others). The first start is kept: with g_9ed5f0 the
// next soldiers start beside it (5 units apart, in turns of five).
// near: the jump tables and the shared tails.
extern "C" void PlacePlayer(SVRPLAYER *pl, int target)
{
    OBJECT *obj;
    OBJECT *t;
    USERPOINT *up;
    int id;
    int kind;
    int n, count, i, k;
    OBJECT *p;
    MATRIX m;

    obj = pl->obj;
    id = pl->id;
    kind = 0;
    n = 0;
    if (!obj)
        return;
    if (target > 0 && target <= 0xa5f) {
        t = &g_Objects[target];
        if (t->def && (t->def->flags & 0x40000) && t->side == obj->side && t) {
            obj->place = t->place;
            up = FindUserPoint(t->model, "psp");
            if (up) {
                PlaceMatrix(&m, &t->place);
                TransformPoint(&m, &up->pos, &obj->pos);
            }
            goto placed;
        }
    }
    if (!g_Teams[pl->team].values[12]) {
        switch (g_GameType) {
        case 2:
            kind = FindObjDef(0x17ce);
            if (!g_9e05f8)
                break;
            n = id % g_9e05f8;
            goto found;
        case 0:
        case 4:
        case 9:
            kind = FindObjDef(0x17cf);
            count = g_9e060c;
            goto next;
        default:
            if (obj->side == 1) {
                kind = FindObjDef(0x17d0);
                count = g_9e05fc;
            } else if (obj->side == 2) {
                kind = FindObjDef(0x17d1);
                count = g_9e0600;
            } else if (obj->side == 3) {
                kind = FindObjDef(0x17d2);
                count = g_9e0604;
            } else if (obj->side == 4) {
                kind = FindObjDef(0x17d3);
                count = g_9e0608;
            } else
                break;
        next:
            if (!count)
                break;
            n = g_9ed644++ % count;
            goto found;
        }
    }
    switch (g_GameType) {
    case 2:
        kind = FindObjDef(0x1771);
        if (g_9e05e0)
            n = id % g_9e05e0;
        else
            n = 0;
        break;
    case 0:
    case 4:
    case 9:
        kind = FindObjDef(0x1772);
        n = NEXTSTART(g_9e05f4);
        g_9ed644++;
        break;
    default:
        if (obj->side == 1) {
            kind = FindObjDef(0x1773);
            n = NEXTSTART(g_9e05e4);
        } else if (obj->side == 2) {
            kind = FindObjDef(0x1774);
            n = NEXTSTART(g_9e05e8);
        } else if (obj->side == 3) {
            kind = FindObjDef(0x17ca);
            n = NEXTSTART(g_9e05ec);
        } else if (obj->side == 4) {
            kind = FindObjDef(0x17cb);
            n = NEXTSTART(g_9e05f0);
        }
        g_9ed644++;
        break;
    }
found:
    if (g_GameType != 2 && g_Multiplayer) {
        PlaceAtPathObject(obj, kind);
        AnimMove(obj);
    } else {
        for (i = 0, k = 0; i < g_NumPathObjects; i++) {
            if (g_PathObjects[i].used == kind) {
                if (k == n)
                    break;
                k++;
            }
        }
        if (i >= g_NumPathObjects)
            goto placed;
        p = &g_PathObjects[i];
        obj->place = p->place;
        if (p->flags & 0x20)
            obj->flags |= 0x20;
        if (p->side == 2 && !g_7fab10)
            obj->flags |= 0x40;
    }
placed:
    memset(&g_7eebf8, 0, sizeof(g_7eebf8));
    g_7eebf8.pos.x = obj->pos.x;
    g_7eebf8.pos.y = obj->pos.y;
    g_7eebf8.pos.z = obj->pos.z;
    if (g_63e410) {
        g_9eaab8 = obj->place;
        g_63e410 = 0;
        g_9ed640 = 0;
    }
    if (pl->unknownada44) {
        obj->pos = *(VECTOR *)((char *)obj + 0x24c);
        memset((char *)obj + 0x24c, 0, sizeof(PLACE));
    } else if (g_9ed5f0) {
        if (++g_9ed640 > 4)
            g_9ed640 = 0;
        obj->place = g_9eaab8;
        obj->pos.x += g_9ed640 * 5 << 16;
    }
    obj->carrier = 0;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    FindObjectPlane(obj);
    pl->seq = 0;
    *(short *)pl->unknown68f6 = 0;
    *(int *)((char *)pl + 0xada50) = *(int *)((char *)pl + 0xada4c) = obj->pos.z;
    StopHeli(obj);
}

// 0x4acb30: the artillery strikes in each frame: they move to the target
// while it is set; at the time 0x6b the players get a text at the place
// of the strike, at 0 the shells fall (smoke at the place).
void UpdateStrikes(void)
{
    int i;
    int dx, dz, ax, az, d;
    OBJECT *obj;
    PLACE p;

    for (i = 0; i < 16; i++) {
        if (g_Strikes[i].time <= 0)
            continue;
        g_Strikes[i].time--;
        if (g_TargetTime > 0) {
            dx = g_TargetX - g_Strikes[i].x;
            dz = g_TargetZ - g_Strikes[i].z;
            az = abs(dz);
            ax = abs(dx);
            if (ax > az)
                d = ax + (az >> 1);
            else
                d = az + (ax >> 1);
            if (d) {
                g_Strikes[i].x += FixedDiv(dx, d);
                g_Strikes[i].z += FixedDiv(dz, d);
            }
        }
        if (g_Strikes[i].time == 0x6b) {
            p.pos.x = g_Strikes[i].x;
            p.pos.y = g_Strikes[i].z;
            p.pos.z = GroundHeight(p.pos.x, p.pos.y) + 0x1999;
            if (p.pos.z < g_Sky.water)
                p.pos.z = g_Sky.water + 0x4000;
            if (g_9f2194 && g_ArtyText && g_IsHost) {
                g_SendFlags = SEND_STATE89;
                g_ServerMsg.len = BuildTextVector(g_ServerMsg.data, sizeof(g_ServerMsg.data), 1, g_ArtyText->text, (int *)&p);
                ServerSend(0x31, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
            }
        }
        if (g_Strikes[i].time == 0) {
            p.angle.x = 0;
            p.angle.y = 0;
            p.angle.z = 0;
            p.pos.x = g_Strikes[i].x;
            p.pos.y = g_Strikes[i].z;
            p.pos.z = GroundHeight(p.pos.x, p.pos.y) + 0x1999;
            if (p.pos.z < g_Sky.water)
                p.pos.z = g_Sky.water + 0x4000;
            obj = g_Strikes[i].obj;
            if (g_IsHost) {
                g_SendFlags = SEND_STATE89 | SEND_NOTBOT;
                g_ServerMsg.len = BuildHitMsg(g_ServerMsg.data, sizeof(g_ServerMsg.data), 2, 200, obj, (int *)&p, 0x3333);
                ServerSend(0x1d, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
                FireSmoke(obj, (int *)&p, 200);
            }
        }
    }
    g_TargetTime--;
}

// 0x4ac1a0: the player pl gets the weapons of its list of names.
void GivePlayerWeapons(SVRPLAYER *pl)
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

// 0x4ac220
void Set9dda30(int v)
{
    g_9dda30 = v;
}

extern int g_9f21b0;                                         // 0x9f21b0, the team of the host (srvgame.cpp)
extern "C++" char g_9f2028[0x74];                            // (its file)
#define g_TeamPass2 ((char *)((char *)&g_9f2028 + 0x11))     // 0x9f2039
#define g_TeamPass1 ((char *)((char *)&g_9f2028 + 0x22))     // 0x9f204a
#define g_TeamPass3 ((char *)((char *)&g_9f2028 + 0x33))     // 0x9f205b
#define g_TeamPass4 ((char *)((char *)&g_9f2028 + 0x44))     // 0x9f206c
extern int g_9f21c0;                                         // 0x9f21c0 (links.cpp)

// The player joins team t (its soldier gets the side t and the group g).
#define JOINTEAM(t, g) \
    { \
        pl->team = (t); \
        pl->group = (g); \
        if (!pl->obj) \
            return 1; \
        pl->obj->side = (t); \
        goto joined; \
    }

// 0x4ac230: the team of a player that joins: one of its own in the game
// types 0, 4 and 9; else the team whose password pass is, or the team
// asked for (with the attribute 4 of the game, when that team has no
// password), else the team with the fewest players that has no
// password. Two (or four) teams with passwords that pass does not open
// refuse the player (0).
// near: the shared tails of the joins.
int SetPlayerTeam(SVRPLAYER *pl, char *pass, int team, int bycount)
{
    int teams;
    int n, i, j;
    SVRPLAYER *p;
    int count[4];
    int order[4];

    teams = 2;
    if (g_9f21c0 == 4 && (g_GameType == 1 || g_GameType == 3 || g_GameType == 8))
        teams = 4;
    if (g_GameType == 2 || !g_Multiplayer) {
        pl->team = 1;
        pl->group = 1;
        if (pl->obj) {
            pl->obj->side = 1;
            pl->obj->group = (short)pl->group;
        }
        return 1;
    }
    if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9) {
        for (i = 0, p = g_Server->players; i < g_Server->count; i++, p++)
            if (p == pl)
                JOINTEAM(i + 5, 0);
    }
    if (bycount)
        goto fewest;
    if (!pass) {
        if (!g_9f21b0)
            pl->team = 1;
        else
            pl->team = g_9f21b0;
        pl->group = 1;
        if (!pl->obj)
            return 1;
        pl->obj->side = pl->team;
        goto joined;
    }
    n = 0;
    if (strlen(g_TeamPass1)) {
        n = 1;
        if (!strcmp(pass, g_TeamPass1))
            goto team1;
    }
    if (strlen(g_TeamPass2)) {
        n++;
        if (!strcmp(pass, g_TeamPass2))
            JOINTEAM(2, 1);
    }
    if (teams == 2) {
        if (n == 2)
            return 0;
        if (n == 1) {
            if (strlen(g_TeamPass1))
                JOINTEAM(2, 1);
            if (strlen(g_TeamPass2))
                goto team1;
        }
    } else if (teams == 4) {
        if (strlen(g_TeamPass3)) {
            n++;
            if (!strcmp(pass, g_TeamPass3))
                JOINTEAM(3, 3);
        }
        if (strlen(g_TeamPass4)) {
            n++;
            if (!strcmp(pass, g_TeamPass4))
                JOINTEAM(4, 4);
        }
        if (n == 4)
            return 0;
    }
    if (g_MpAttrib & 4) {
        if (team == 1) {
            if (!strlen(g_TeamPass1))
                goto team1;
        } else if (team == 2) {
            if (!strlen(g_TeamPass2))
                JOINTEAM(2, team);
        }
        if (teams == 4) {
            if (team == 3) {
                if (!strlen(g_TeamPass3))
                    JOINTEAM(3, team);
            } else if (team == 4) {
                if (!strlen(g_TeamPass4))
                    JOINTEAM(4, team);
            }
        }
    }
fewest:
    count[0] = 0;
    count[1] = 0;
    count[2] = 0;
    count[3] = 0;
    for (i = g_Server->count, p = g_Server->players; i > 0; i--, p++) {
        if (!p->used || p == pl)
            continue;
        if (p->team == 1)
            count[0]++;
        if (p->team == 2)
            count[1]++;
        if (p->team == 3)
            count[2]++;
        if (p->team == 4)
            count[3]++;
    }
    if (teams == 2) {
        if (count[0] <= count[1])
            goto team1;
        JOINTEAM(2, 2);
    }
    for (i = 0; i < 4; i++)
        order[i] = i;
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            if (count[i] > count[j]) {
                order[i] ^= order[j];
                order[j] ^= order[i];
                order[i] ^= order[j];
                count[i] ^= count[j];
                count[j] ^= count[i];
                count[i] ^= count[j];
            }
        }
    }
    count[0] = strlen(g_TeamPass1) != 0;
    count[1] = strlen(g_TeamPass2) != 0;
    count[2] = strlen(g_TeamPass3) != 0;
    count[3] = strlen(g_TeamPass4) != 0;
    for (i = 0; i < 4; i++) {
        if (!count[order[i]]) {
            pl->group = order[i] + 1;
            pl->team = order[i] + 1;
            if (!pl->obj)
                return 1;
            pl->obj->side = pl->team;
            pl->obj->group = (short)pl->group;
            return 1;
        }
    }
    return 0;
team1:
    JOINTEAM(1, 1);
joined:
    pl->obj->group = (short)pl->group;
    return 1;
}

// 0x4ac880: the text src for a web address (dst; "---" if it is empty).
void WebText(char *dst, char *src)
{
    int n;
    int i;

    if (!strlen(src)) {
        strcpy(dst, "---");
        return;
    }
    strcpy(dst, src);
    n = strlen(dst);
    for (i = 0; i < n; i++)
        if (dst[i] == ' ')
            dst[i] = '+';
    for (i = 0; i < n; i++)
        if (dst[i] == '?')
            dst[i] = '+';
    for (i = 0; i < n; i++)
        if (dst[i] == '@')
            dst[i] = '+';
    for (i = 0; i < n; i++)
        if (dst[i] == '=')
            dst[i] = '+';
}

// 0x4ac940
void Toggle9dda38(void)
{
    g_9dda38 ^= 1;
}

// 0x4ac950
int Toggle9dda34(void)
{
    return g_9dda34 ^= 1;
}

// 0x4ac960: the reports of the server on or off.
int ToggleReport(void)
{
    g_ReportOn ^= 1;
    ServerReport(0);
    return g_ReportOn;
}

extern int g_9dae04;                                         // 0x9dae04
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
extern int g_9f2194;                                         // 0x9f2194
extern char *g_a0213c;                                       // 0xa0213c, a text (+4)
extern void *g_a021e4;                                       // 0xa021e4, a sound
extern void *g_a021e8;                                       // 0xa021e8, a sound
extern "C" {
int BelowWater(int z);                                       // 0x43c020 (dlgitems.cpp)
extern "C++" int ChooseAnim(OBJECT *obj, int kind, int side, int flags);  // 0x43dc00 (dlgitems.cpp)
void ScriptSay(void *effect, OBJECT *obj);                  // 0x4944f0 (script.cpp)
void ServerDrown(void);
}

// The warning of a soldier that drowns at pos (message 0x31).
static inline void DrownWarning(VECTOR *pos)
{
    if (g_a0213c && g_IsHost) {
        g_SendFlags = SEND_STATE89;
        g_ServerMsg.len = BuildTextVector(g_ServerMsg.data, sizeof(g_ServerMsg.data), 1, g_a0213c + 4, (int *)pos);
        ServerSend(0x31, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
}

// 0x4ac980: the soldiers of the players under the water drown: after
// 0xb40 frames they die; the warnings (message 0x31) come at 0x900, 0x9c0
// and 0xa80. Out of the water a soldier that was under it for more than
// 0x3c frames gasps for air.
// near: retail tests 0x900 after the warning and jumps back to it; ours
// tests the three values before it (block order). Tried: a switch, the
// three values in other orders, two and three separate ifs (each with its
// own DrownWarning), a goto back to the warning from a third if. Wave 6:
// the first different pair is 0x4aca7b `jne 0x4acacb` (to `cmp $0x900;
// jne next; jmp 0x4aca7d` after the warning) against `je` to the warning
// and `cmp $0x900,%eax; jne` before it. Tried with no change: `else if
// (a80 || 9c0) warn; else if (900) warn;` (VC6 merges the two warnings
// early), the same with an inline warning that has a second, unused
// argument (1 and 2), an inline test with two `return 1`; an inline test
// `a80 || 9c0 ? 1 : n == 0x900` is worse (130 instructions).
void ServerDrown(void)
{
    SVRPLAYER *pl;
    OBJECT *obj;
    int i;

    if (!g_Sky.water || g_9dae04 || g_Unknown7c72bc)
        return;
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (!pl->used || pl->state != 8)
            continue;
        obj = pl->obj;
        if (!(obj->flags & 4) && OBJ_FIELD(obj->info, char, 0x10c) != '!' && OBJ_FIELD(obj->info, char, 0x10d) != '!') {
            if (BelowWater(obj->pos.z)) {
                if (++pl->unknownb4 > 0xb40) {
                    pl->obj->explosion = 0;
                    OBJ_FIELD(pl->obj, int, 0x168) = ChooseAnim(pl->obj, 0, 0, 5);
                    pl->obj->health = -1;
                    pl->obj->func22c(pl->obj, 0, 0);
                } else if (pl->unknownb4 == 0xa80 || pl->unknownb4 == 0x9c0 || pl->unknownb4 == 0x900)
                    DrownWarning(&pl->obj->pos);
                continue;
            }
            if (pl->unknownb4 > 0x3c && g_9f2194) {
                if (pl->unknownb4 > 0x480)
                    ScriptSay(g_a021e4, pl->obj);
                else
                    ScriptSay(g_a021e8, pl->obj);
            }
        }
        pl->unknownb4 = 0;
    }
}

// 0x4acd10: in a network game, the place of the next door of the static
// things to the players in the states 8, 9 (one door at each call).
void ServerNextDoor(void)
{
    OBJECT *obj;
    int n;
    int i;
    int kind;

    if (!g_IsHost)
        return;
    n = 0;
    for (i = 0, obj = g_ObjectsB; i < g_71573c; i++, obj++) {
        if (!obj->def)
            continue;
        kind = obj->def->kind;
        if (kind == 0xffb || kind == 0xffd || kind == 0xfff) {
            if (n == g_DoorNext) {
                SendDoor(obj);
                g_DoorNext++;
                break;
            }
            n++;
        }
    }
    if (i >= g_71573c)
        g_DoorNext = 0;
}

// 0x4ace00: the place of a door to the players in the states 8, 9
// (message 0x2b).
void ServerDoor(OBJECT *obj)
{
    SendDoor(obj);
}

extern int g_GameType;                                       // 0x9f21a4
extern int g_9f21c0;                                         // 0x9f21c0 (links.cpp)
extern SVRTEAM g_Teams[70];                                  // 0x9e06b8 (srvgame.cpp)
extern int g_9ddca4;                                         // 0x9ddca4 (srvgame.cpp)
extern int g_9ddca8;                                         // 0x9ddca8
extern int g_9ddcac;                                         // 0x9ddcac
extern int g_9ddcb0;                                         // 0x9ddcb0

// The statistics of the team t (PLAYERSTATS at +0x44).
#define TEAMSTATS(t) ((PLAYERSTATS *)&g_Teams[t].values[9])

// 0x4ace70: the scores of the players in the game (at most 64, the best
// first) and of the teams (message 0x11 to the players in the states 8,
// 9).
// near: registers (the loads of the arguments of the team scores).
// Retail also puts the arms n = 0 and n = 2 out of line (after the block
// of g_GameType == 3, with jumps back) and loads 2 into ebx before the
// test of g_9f21c0. Tried: "n = 2" before that test (8 blocks: worse).
void ServerSendUpdate(void)
{
    UPDATEMSG u;
    SVRPLAYER *pl;
    SORTENTRY *e;
    int n;
    int i;

    if (g_9ed5fc && ((SORTLIST *)g_9ed5fc)->max < 64)
        FreeSortList(&g_9ed5fc);
    if (!g_9ed5fc) {
        g_9ed5fc = NewSortList(64);
        if (!g_9ed5fc)
            return;
    } else
        ((SORTLIST *)g_9ed5fc)->Clear();
    CountTeams();
    memset(&u, 0, sizeof(u));
    for (i = 0, pl = g_Server->players; i < g_Server->count; i++, pl++) {
        if (((SORTLIST *)g_9ed5fc)->count >= 64)
            continue;
        if (pl && pl->used && pl->state == 8 && pl->obj && (!pl->bot || g_9f2194)) {
            ((PLAYERSTATS *)&pl->unknownada8c)->Get(g_GameType, pl->points);
            pl->unknownadb34 = pl->unknownadaf4;
            ((SORTLIST *)g_9ed5fc)->Add(pl->unknownadaf4, (DFINT)pl, 0, 0);
        }
    }
    ((SORTLIST *)g_9ed5fc)->SortDown();
    u.count = 0;
    for (i = 0, e = ((SORTLIST *)g_9ed5fc)->entries; i < ((SORTLIST *)g_9ed5fc)->count; i++, e++) {
        pl = (SVRPLAYER *)e->a;
        u.items[u.count].a = pl->id;
        u.items[u.count].b = OBJINDEX(pl->obj);
        u.items[u.count].c = (short)((PLAYERSTATS *)&pl->unknownada8c)->Get(g_GameType, pl->points);
        u.items[u.count].d = (short)pl->unknownadaf4;
        u.count++;
    }
    if (g_GameType == 0 || g_GameType == 4 || g_GameType == 9)
        n = 0;
    else if (g_9f21c0 == 4 && (g_GameType == 1 || g_GameType == 3 || g_GameType == 8)) {
        n = 4;
        u.items2[1].x = (short)TEAMSTATS(1)->Get(g_GameType, g_Teams[1].unknowne4);
        u.items2[2].x = (short)TEAMSTATS(2)->Get(g_GameType, g_Teams[2].unknowne4);
        u.items2[3].x = (short)TEAMSTATS(3)->Get(g_GameType, g_Teams[3].unknowne4);
        u.items2[4].x = (short)TEAMSTATS(4)->Get(g_GameType, g_Teams[4].unknowne4);
        u.items2[1].y = (short)g_Teams[1].values[35];
        u.items2[2].y = (short)g_Teams[2].values[35];
        u.items2[3].y = (short)g_Teams[3].values[35];
        u.items2[4].y = (short)g_Teams[4].values[35];
    } else {
        n = 2;
        u.items2[1].x = (short)TEAMSTATS(1)->Get(g_GameType, g_Teams[1].unknowne4);
        u.items2[2].x = (short)TEAMSTATS(2)->Get(g_GameType, g_Teams[2].unknowne4);
        u.items2[1].y = (short)g_Teams[1].values[35];
        u.items2[2].y = (short)g_Teams[2].values[35];
    }
    if (g_GameType == 3) {
        u.items2[1].a = (char)g_Teams[1].count;
        u.items2[2].a = (char)g_Teams[2].count;
        u.items2[3].a = (char)g_Teams[3].count;
        u.items2[4].a = (char)g_Teams[4].count;
    } else if (g_GameType == 7) {
        u.items2[1].b = (char)g_9ddca4;
        u.items2[2].b = (char)g_9ddca8;
    } else if (g_GameType == 5 || g_GameType == 6) {
        u.items2[1].b = g_9ddcb0;
        u.items2[2].b = g_9ddcac;
    }
    u.count2 = (char)n;
    if (n)
        u.flags |= 1;
    if (g_GameType == 4)
        u.flags |= 2;
    g_SendFlags = SEND_STATE89;
    g_ServerMsg.len = BuildUpdate(g_ServerMsg.data, sizeof(g_ServerMsg.data), &u);
    ServerSend(0x11, 0, 0, g_ServerMsg.data, g_ServerMsg.len);
}
