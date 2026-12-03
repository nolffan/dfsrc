// psp.cpp -- the weapons of the players that the server keeps, the texts
// of the web reports of the server ("psp": the spaces and the special
// characters of a text become '+'), the switches of the reports, the
// doors.
// Reconstructed for dfsrc from dfbhd.exe (0x4aba70..0x4ad230). The name
// of the file is ours.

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
void ServerReport(int a);                                    // 0x4ad230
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
extern int g_Replay;                                         // 0x9f2190
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_71573c (*(int *)((char *)&g_MapHeader + 0xa4))     // 0x71573c, the used entries of g_ObjectsB
extern int g_DoorNext;                                       // 0x9ed648

// 0x4aba80: puts obj at the place of a path object of the kind kind: the
// one whose nearest other active object is the farthest; when no other
// object is active, one at random.
// near: retail keeps 0 in esi for the last argument of Distance and the
// store of any; ours pushes an immediate.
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
        ((SORTLIST *)g_9ed5fc)->Add(best, (int)p, i, 0);
    }
    if (count && any)
        for (e = ((SORTLIST *)g_9ed5fc)->entries, i = ((SORTLIST *)g_9ed5fc)->count; i > 0; i--, e++)
            e->key = (rand() >> 8) & 0xffff;
    ((SORTLIST *)g_9ed5fc)->SortDown();
    obj->place = ((OBJECT *)((SORTLIST *)g_9ed5fc)->entries->a)->place;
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
            if (g_9f2194 && g_ArtyText && g_Replay) {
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
            if (g_Replay) {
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
    if (g_a0213c && g_Replay) {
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
// tests the three values before it (block order).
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

    if (!g_Replay)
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
