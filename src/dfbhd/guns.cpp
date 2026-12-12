// guns.cpp -- the AI of the armed vehicles (the guns: "20mm", "agun").
// Reconstructed for dfsrc from dfbhd.exe (0x450a00..0x4545a0).

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "ammodef.h"
#include "trigger.h"
#include "sky.h"
#include "player.h"
#include "trace.h"

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8 (ammodef.cpp)
extern int g_Frame;                                          // 0x9f374c
extern PATH g_Paths[];                                       // 0x70fff0

extern "C" {
int VehOrderCommand(OBJECT *obj, int *msg);                  // 0x44d6d0
int VehLinkCommand(OBJECT *obj, int *msg);                   // 0x44d9f0
void Unknown450630(OBJECT *obj);                             // 0x450630
void VehHunt(OBJECT *obj);                                   // 0x4539d0
OBJECT *FindVehicleTarget(OBJECT *obj);                      // 0x451b70
int RandomB(void);                                           // 0x55e780
OBJECT *FindPlaneTarget(OBJECT *obj);                        // 0x44de30
void PlaneFollowPath(OBJECT *obj, VEHAI *ai);                // 0x44dbf0 (attach.cpp)
int Unknown44d450(VEHPATH *path, OBJECT *obj);               // 0x44d450
void GunVehicleInit(OBJECT *obj);                            // 0x4545a0 (rockets.cpp)
void Unknown458090(OBJECT *obj, int a, int b);               // 0x458090
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0
}

// Puts the command 4 of the vehicle of ai into the queue.
inline void SendVehMsg4(VEHAI *ai)
{
    VEHMSG m;

    m.type = 4;
    m.vehicle = ai - g_VehAIs;
    m.unknown04 = 0;
    *(float *)&m.unknown08 = 0.0f;
    AddVehMsg(&m);
}

// 0x450a00: a vehicle is hit (the state 0x13): a vehicle above the ground with a
// gun that is not "20mm" falls; its group is hit and the vehicles near it are alerted.
void VehicleHit(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    AMMODEF *a = &g_AmmoDefs[OBJ_FIELD(obj->info, int, 0xd4)];
    int h;

    if (_stricmp(a->name, "20mm")
        && !(obj->flags & 8) && Unknown44d360(obj, 0) < obj->pos.z) {
        Unknown458090(obj, 1, 0);
        if (g_IsHost && g_Multiplayer)
            Destroyed(obj, 0);
    }
    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    ai->mode = 0x10;
    h = Unknown44d360(obj, 0);
    ai->unknown220 = 0x538;
    if (h > obj->pos.z)
        SendVehMsg4(ai);
}

// 0x450b40: a hit vehicle falls (the command 4 when it is on the ground).
void VehicleFall(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (!ai)
        return;
    if (Unknown44d360(obj, 0) >= obj->pos.z) {
        SendVehMsg4(ai);
        return;
    }
    ai->unknown220 += 0x538;
    ai->ground = -1;
    ai->unknown20c = obj->yaw + 0x7fffffff;
    ai->unknown210 = 0;
    ai->unknown214 = 0;
    ai->unknown21c = OBJ_FIELD(ai, int, 0xcc);
}

// 0x450c20
int VehicleCommand450c20(OBJECT *obj, int *msg)
{
    if (VEHAI_OF(obj)) {
        if (*msg != 4)
            return 0;
        VEHAI_OF(obj)->state = 15;
    }
    return 1;
}

// 0x450c50: a vehicle is destroyed (mode 0x80).
void VehicleDestroyed(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (!ai)
        return;
    if (!(obj->flags & 8)) {
        Unknown458090(obj, 0, 0);
        if (g_IsHost && g_Multiplayer)
            Destroyed(obj, 0);
    }
    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    obj->flags |= 0xc;
    if (!obj->deathtime)
        obj->deathtime = g_Frame;
    ForgetVehObject(obj);
    if (ai->target) {
        if (!(ai->def[0x64] & 8))
            OBJ_FIELD(ai->target, short, 0x282)--;
        SetVehicleTarget(obj, 0);
    }
    ai->mode = 0x80;
}

// 0x450d20
void VehicleMode40(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    ai->mode = 0x40;
    obj->info->unknown108 = 0;
    ai->unknownc0 = 0;
    ai->unknownbc = 0;
}

// 0x450d50: a dead vehicle sends the command 5.
void VehicleDead(OBJECT *obj)
{
    VEHMSG msg;

    if (VEHAI_OF(obj) && obj->health <= 0) {
        msg.type = 5;
        msg.vehicle = VEHAI_OF(obj) - g_VehAIs;
        msg.unknown04 = 0;
        *(float *)&msg.unknown08 = 0.0f;
        AddVehMsg(&msg);
    }
}

// 0x450dd0
int VehicleCommand450dd0(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        if (*msg != 5)
            return 0;
        ai->state = 15;
    }
    return 1;
}

extern "C" OBJECT *AttachScan(OBJECT *obj);                  // 0x44ca30 (attach.cpp)

// 0x450e20: a mode of a vehicle: it attacks its target, as VehAttack,
// and keeps away from the front of the target (it turns its speed back when
// both face each other).
// near: registers of the two differences of the positions (retail's frame
// is 4 bytes smaller), and the shape of the limits of the speed (retail
// tests the sign with `test` in each arm and shares one neg and store).
// Tried for the limits: two arms with their own "if (s < 0) v = -v;" (the
// tests become two, but VC6 keeps a neg and store in each arm), the
// ternary, "s >= 0" first, "0 - v", no local s.
int VehAttack2(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    char *p;
    OBJECT *t;
    int dx, dy;
    int angle;
    unsigned int d;
    unsigned int d2;
    int h;
    int dist;
    int s;
    int v;

    if (!ai)
        return 0;
    p = ai->def + 0x3c;
    t = ai->target;
    ai->unknown218 = 0;
    if (t) {
        angle = (int)(atan2((double)(t->pos.y - obj->pos.y), (double)(t->pos.x - obj->pos.x)) * 683565275.5764316);
        d = (unsigned int)(angle - obj->yaw) >> 24;
        if (d >= 0x80)
            d = 0x100 - d;
        dy = obj->pos.y - t->pos.y;
        dx = obj->pos.x - t->pos.x;
        d2 = (unsigned int)((int)(atan2((double)dy, (double)dx) * 683565275.5764316) - t->yaw) >> 24;
        if (d2 >= 0x80)
            d2 = 0x100 - d2;
        ai->unknown20c = angle;
        h = GroundAround(obj);
        ai->ground = *(int *)(p + 0x9c) + h + ai->unknownd0;
        dist = Distance(abs(dx), abs(dy), 0);
        if (ai->unknownc4) {
            ai->unknown20c = angle + 0x7fffff80;
            if (*(int *)(ai->def + 0x14) == 2)
                ai->ground = *(int *)(p + 0x9c) + ai->unknownd0;
            else
                ai->ground = *(int *)(p + 0x9c) + h + ai->unknownd0;
            if (ai->ground < *(int *)(p + 0xac) + h)
                ai->ground = *(int *)(p + 0xac) + h;
            ai->unknown210 = 0;
            ai->unknown214 = 0;
            ai->unknown21c = ai->unknownc8;
            ai->unknown220 = *(int *)(p + 0xa0);
            return 0;
        }
        if (dist > *(int *)(p + 0x10)) {
            if (ai->unknowna4 > 0x26c) {
                ai->state = ai->unknown18;
                SetVehicleTarget(obj, 0);
                return 0;
            }
        } else if (dist < *(int *)(p + 0x80)) {
            ai->ground = t->pos.z + ai->unknownd0;
            if (dist < *(int *)(ai->def + 0xb8)) {
                ai->unknown21c = ai->unknownc8;
                if (VEHAI_OF(t))
                    ai->unknown21c = VEHAI_OF(t)->unknown21c;
                else
                    ai->unknown21c = Distance(abs(t->motion[0]), abs(t->motion[1]), 0);
                if (d <= 0x40 && d2 <= 0x40)
                    ai->unknown21c = -ai->unknown21c;
                if (AttachScan(obj))
                    ai->unknowna4 = 0;
            } else {
                ai->unknown21c = ai->unknownc8 >> 2;
                dist -= *(int *)(p + 0x7c);
                if (dist < ai->mode * ai->unknown21c)
                    ai->unknown21c = dist / ai->mode;
                if (d <= 0x40 && AttachScan(obj))
                    ai->unknowna4 = 0;
            }
            ai->unknown218 = OBJ_FIELD(ai, int, 0xb8) << 14;
        } else {
            if (d <= 0x40 && AttachScan(obj))
                ai->unknowna4 = 0;
            ai->unknown21c = ai->unknownc8;
        }
        if (ai->ground < *(int *)(p + 0xac) + h)
            ai->ground = *(int *)(p + 0xac) + h;
        else if (ai->ground > h + 0x320000)
            ai->ground = ai->unknownd0 + h + 0x320000;
        s = ai->unknown21c;
        if (abs(s) < (v = *(int *)(p + 0xb0)) || abs(s) > (v = ai->unknownc8)) {
            if (s < 0)
                v = -v;
            ai->unknown21c = v;
        }
        ai->unknown200 = 0;
        ai->unknown204 = 0;
        ai->unknown210 = 0;
        ai->unknown214 = 0;
        ai->unknown220 = *(int *)(p + 0xa0);
        return 0;
    }
    if (ai->unknownc4) {
        h = Unknown44d360(obj, 0x50000);
        ai->unknown21c = 0;
        ai->unknown220 = (*(int *)(p + 0xa0) >> 1) * 3;
        ai->unknown214 = 0;
        ai->unknown210 = 0;
        ai->unknown200 = obj->pos.x;
        ai->ground = h + 0x50000;
        ai->unknown204 = obj->pos.y;
        ai->unknown20c = obj->yaw + 0x7fffff80;
        return 0;
    }
    if (ai->unknowna4 <= 0x7c)
        ai->unknown20c = obj->yaw + 0x3fffffc0;
    else if (ai->unknowna4 <= 0x136)
        ai->unknown20c = obj->yaw;
    else
        ai->unknown20c = obj->yaw - 0x3fffffc0;
    ai->unknown21c = ai->unknowncc;
    ai->unknown220 = *(int *)(p + 0x94);
    return 0;
}

// 0x451290: a mode of a vehicle: it attacks its target. It turns to the
// target (or keeps its course when the target is behind it, up to the
// middle 0xba); far away (def+0x4c) after 0x3a2 steps it goes back to its
// state; near (p+0x80) it takes the height of the target and, nearer
// (p+0x7c), its speed. Without a target it turns to the left, flies on and
// turns to the right.
// near: retail loads p+0x9c and ai+0xd0 into two registers after the
// call of GroundAround (the schedule of one sum).
int VehAttack(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    char *p;
    OBJECT *t;
    int dx, dy;
    int angle;
    unsigned int d;
    int behind;
    int h;
    int dist;

    behind = 0;
    if (!ai)
        return 0;
    p = ai->def;
    p += 0x3c;
    DEBUGTRACE(ai);
    t = ai->target;
    if (t) {
        dx = t->pos.x - obj->pos.x;
        dy = t->pos.y - obj->pos.y;
        angle = (int)(atan2((double)dy, (double)dx) * 683565275.5764316);
        d = (unsigned int)(angle - obj->yaw) >> 24;
        if (d >= 0x80)
            d = 0x100 - d;
        // !((!x) == 0) is !x, but only this form gives retail's code (the
        // permuter farm found it)
        if (!(((!(d < 0x40 || (behind = 1, ai->unknowna4 > 0xba))) == 0)))
        ai->unknown20c = obj->yaw;
        else
        ai->unknown20c = angle;
        h = GroundAround(obj);
        ai->ground = OBJ_FIELD(ai, int, 0xd0) + *(int *)(p + 0x9c);
        dist = Distance(abs(dx), abs(dy), 0);
        if (ai->unknownc4) {
            ai->unknown20c = angle + 0x7fffff80;
            ai->ground = ai->unknownd0 + *(int *)(p + 0x9c);
            if (ai->ground < *(int *)(p + 0xac) + h)
                ai->ground = *(int *)(p + 0xac) + h;
            ai->unknown210 = 0;
            ai->unknown214 = 0;
            ai->unknown21c = ai->unknownc8;
            ai->unknown220 = *(int *)(p + 0xa0);
        } else if (dist > *(int *)(ai->def + 0x4c)) {
            if (ai->unknowna4 > 0x3a2) {
                ai->state = ai->unknown18;
                SetVehicleTarget(obj, 0);
                return 0;
            }
        } else if (dist < *(int *)(p + 0x80)) {
            if (!behind && AttachScan(obj))
                ai->unknowna4 = 0;
            ai->ground = t->pos.z + ai->unknownd0;
            if (dist < *(int *)(p + 0x7c)) {
                ai->unknown21c = ai->unknownc8;
                ai->unknown20c = obj->yaw;
                if (!behind) {
                    if (VEHAI_OF(t))
                        ai->unknown21c = VEHAI_OF(t)->unknown21c;
                    else
                        ai->unknown21c = Distance(t->motion[0], t->motion[1], 0);
                }
            } else
                ai->unknown21c = ai->unknownc8;
        } else {
            if (!behind && AttachScan(obj))
                ai->unknowna4 = 0;
            ai->unknown21c = ai->unknownc8;
        }
        if (ai->ground < *(int *)(p + 0xac) + h)
            ai->ground = *(int *)(p + 0xac) + h;
        else if (ai->ground > h + 0x320000)
            ai->ground = ai->unknownd0 + h + 0x320000;
        if (ai->unknown21c < *(int *)(p + 0xb0))
            ai->unknown21c = *(int *)(p + 0xb0);
        else if (ai->unknown21c > ai->unknownc8)
            ai->unknown21c = ai->unknownc8;
        ai->unknown200 = 0;
        ai->unknown204 = 0;
        ai->unknown210 = 0;
        ai->unknown214 = 0;
        ai->unknown220 = *(int *)(p + 0xa0);
        return 0;
    }
    if (ai->unknowna4 <= 0x136)
        ai->unknown20c = obj->yaw + 0x18e38e20;
    else if (ai->unknowna4 <= 0x26c)
        ai->unknown20c = obj->yaw;
    else
        ai->unknown20c = obj->yaw - 0x18e38e20;
    ai->unknown220 = *(int *)(p + 0x94);
    ai->unknown21c = ai->unknowncc;
    return 0;
}

// 0x451810: a mode of a vehicle: it flies low (0x2e8 steps) and turns to
// its target.
int VehMode451810(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;
    OBJECT *t;
    int h;

    if (ai) {
        x = ai->extra;
        ai->unknown21c = 0;
        ai->unknown220 = (*(int *)(ai->def + 0xdc) >> 1) * 3;
        ai->unknown214 = 0;
        ai->unknown210 = 0;
        if (x->count < 0x2e8) {
            h = Unknown44d360(obj, 0x50000);
            ai->unknown200 = obj->pos.x;
            ai->unknown204 = obj->pos.y;
            ai->ground = h + 0x50000;
            if (!ai->unknownc4) {
                ai->unknown20c = obj->yaw + 0x7fffffff;
                ai->unknown218 = 0;
            } else {
                ai->unknown20c = obj->yaw;
                ai->unknown218 = ai->unknownb8 << 14;
            }
            t = ai->target;
            if (!t) {
                if (ai->def[0x64] & 2)
                    goto next;
                t = (OBJECT *)ai->unknowna0;
                if (!t)
                    t = FindPlaneTarget(obj);
                SetVehicleTarget(obj, t);
                if (!t)
                    goto next;
            }
            if (!(ai->def[0x64] & 2) && !ai->unknownc4) {
                ai->unknown20c = (int)(atan2((double)(t->pos.y - obj->pos.y),
                                             (double)(t->pos.x - obj->pos.x)) * 683565275.5764316);
                if (x->count > 0x174) {
                    ai->state = 8;
                    return 0;
                }
            }
next:
            x->count += ai->mode;
            return 1;
        }
        if (!(ai->def[0x64] & 2)) {
            ai->state = 8;
            return 0;
        }
        ai->state = ai->unknown18;
    }
    return 0;
}

// 0x4519a0: a mode of a vehicle: it flies on (0x1f0 steps), then goes
// back to its state.
int VehMode4519a0(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;

    if (!ai)
        return 0;
    x = ai->extra;
    ai->unknown21c = OBJ_FIELD(ai, int, 0xc8);
    ai->unknown220 = *(int *)(ai->def + 0xdc);
    ai->unknown214 = 0;
    ai->unknown210 = 0;
    ai->ground = *(int *)(ai->def + 0xd8) + OBJ_FIELD(ai, int, 0xd0);
    ai->unknown20c = obj->yaw;
    if (x->count > 0x1f0) {
        if (!(ai->def[0x64] & 2)) {
            ai->state = 8;
            return 0;
        }
        ai->state = ai->unknown18;
        return 0;
    }
    x->count += ai->mode;
    return 1;
}

// 0x451a40: a vehicle follows its path (slower near the end of a leg).
// The stop code is written two times, as in PlaneFollowPath.
void VehFollowPath(OBJECT *obj, VEHAI *ai)
{
    int speed;

    if (ai->laststate == 0x11)
        speed = ai->unknowncc;
    else
        speed = ai->unknownc8;
    if (Unknown44d450((VEHPATH *)&ai->unknown38, obj) == -1) {
        *(PLACE *)&ai->unknown200 = obj->place;
        ai->unknown21c = 0;
        return;
    }
    if (ai->unknown5c < ai->unknown60) {
        PathNodeReached(obj->group, ai->path, ai->node);
        PathNodeScript(obj->pathid, ai->path, ai->node);
        if (++ai->node >= g_Paths[ai->path].count) {
            if (!(g_Paths[ai->path].flags & 1))
                ai->node = 0;
            else {
                ai->node = g_Paths[ai->path].count - 1;
                ai->unknown38 = 0;
                *(PLACE *)&ai->unknown200 = obj->place;
                ai->unknown21c = 0;
                return;
            }
        }
    }
    if (ai->laststate == 0x12) {
        if (ai->unknown5c - ai->unknown60 < speed << 4)
            speed >>= 1;
    } else if (ai->unknown5c - ai->unknown60 < ai->mode * speed)
        speed >>= 1;
    ai->unknown200 = ai->nodeobj->pos.x;
    ai->unknown204 = ai->nodeobj->pos.y;
    ai->unknown21c = speed;
    ai->unknown20c = ai->unknown58;
    ai->unknown210 = 0;
    ai->unknown214 = 0;
}

extern "C++" int g_DebugFlags;                               // 0x9f3718, 0x800: the AI does not see the player
extern "C++" int g_9f3710;                                   // 0x9f3710 (gameloop.cpp)
extern "C" int ObjectsVisible(OBJECT *a, OBJECT *b);         // 0x468de0
#ifndef RAD2ANGLE
#define RAD2ANGLE 683565275.57643158                         // 0x611420, 2^31/pi
#endif

// near: only the stack slots of the locals (the instructions are
// retail's): retail has passes, n, second, air and def at -0x4..-0x14 and
// i at -0x28, ours a value of the score at -0x8 and i at -0x24. The
// pointer prio and the int test of the flags give retail's instructions
// (FindPlaneTarget in attach.cpp can take the same changes). The
// word at +0x282 goes into an unsigned int h with the test of its low
// short, as in FindPlaneTarget: then VC6 clears eax before `mov ax`, as
// retail (with an unsigned short h, no `xor eax,eax`). At the end of the
// first pass retail sets air before second.
// 0x451b70: the target of a ground vehicle: as FindPlaneTarget
// (attach.cpp, 0x44de30), without the target of its leader.
OBJECT *FindVehicleTarget(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    OBJECT *best;
    int bestscore;
    int passes;
    int second;
    int air;
    char *def;
    int *prio;
    int fov1, fov2;
    int k;
    int n;
    int i;
    OBJECT *o;
    VEHAI *oa;
    int dx, dy, dz;
    unsigned int d;
    int dist;
    int f;
    int s1, s2;
    int w3, w4;
    int score;
    unsigned int h;

    best = 0;
    bestscore = 0;
    passes = 0;
    second = 0;
    air = 0;
    if (!ai)
        return 0;
    def = ai->def;
    prio = (int *)(def + 0x28);
    if (!obj->side && !(OBJ_FIELD(obj->info, int, 0x34) & 0x200))
        return 0;
    if (g_9f3710)
        return 0;
    fov1 = (*(unsigned int *)(def + 0x48) | 0x1000000) >> 24;
    fov2 = (*(unsigned int *)(def + 0x40) | 0x1000000) >> 24;
    for (k = 0; k < 4; k++) {
        switch (prio[k]) {
        case 0:
            if (!*(int *)(def + 0x50))
                continue;
            n = g_NumObjectsB;
            o = g_ObjectsB;
            air = 1;
            second = 0;
            passes = 2;
            break;
        case 1:
            if (!*(int *)(def + 0x54))
                continue;
            n = g_NumObjectsB;
            o = g_ObjectsB;
            second = 0;
            air = 0;
            passes = 1;
            break;
        case 2:
            if (!*(int *)(def + 0x58))
                continue;
            n = g_NumObjects;
            o = g_Objects;
            second = 0;
            air = 0;
            passes = 1;
            break;
        case 3:
            if (!*(int *)(def + 0x5c))
                continue;
            n = g_NumObjects2;
            o = g_Objects2;
            second = 0;
            passes = 1;
            break;
        default:
            if (!passes)
                continue;
        }
        for (;;) {
            for (i = 0; i < n; i++, o++) {
                oa = VEHAI_OF(o);
                if (!o->used)
                    continue;
                if (!o->side && !(obj->info->flags & 0x200))
                    continue;
                if (o->side == obj->side && !(obj->info->flags & 0x200))
                    continue;
                if (o->flags & 4)
                    continue;
                if (o->health <= 0)
                    continue;
                if (o == obj)
                    continue;
                if (OBJ_FIELD(o, short, 0x282) > 0x10 && !(def[0x64] & 8))
                    continue;
                if (o->flags & 0x80000000)
                    continue;
                if (air) {
                    if (second) {
                        if (!(o->flags & 1))
                            continue;
                        if (o == g_PlayerState.player && (g_DebugFlags & 0x800))
                            continue;
                    } else if (oa && *(int *)(oa->def + 0x10) != 1)
                        continue;
                } else {
                    if (o->flags & 1)
                        continue;
                    if (oa && *(int *)(oa->def + 0x10) == 1)
                        continue;
                }
                dx = o->pos.x - obj->pos.x;
                dy = o->pos.y - obj->pos.y;
                dz = o->pos.z - obj->pos.z;
                d = (unsigned int)((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->yaw) >> 24;
                if (d >= 0x80)
                    d = 0x100 - d;
                dist = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
                f = fov1;
                if (d >= (unsigned int)((f | 2) >> 1) || dist > *(int *)(def + 0x4c) >> 16
                    || dist > OBJ_FIELD(o, unsigned short, 0x148)) {
                    f = fov2;
                    if (d >= (unsigned int)((f | 2) >> 1) || dist > *(int *)(def + 0x44) >> 16
                        || dist > OBJ_FIELD(o, unsigned short, 0x146))
                        continue;
                }
                s1 = (((d << 16) - d + f) << 16) / (unsigned int)f;
                if (dist <= 0x640000 && !dist)
                    s2 = 0x640000;
                else
                    s2 = 0x640000 / dist;
                w3 = (o->flags & 0x4000) ? 0x60000 : 0x10000;
                h = OBJ_FIELD(o, unsigned short, 0x282);
                if ((unsigned short)h) {
                    if ((short)h < 0x10)
                        w4 = 0x10000 - (1 << (16 - h));
                    else
                        w4 = 0;
                } else
                    w4 = 0x10000;
                s2 = FixedMul(s2, s1);
                s2 = FixedMul(s2, w3);
                score = FixedMul(s2, w4);
                if (ai->unknown98 && (OBJECT *)ai->unknown98 == o) {
                    if (ObjectsVisible(obj, o))
                        return o;
                    continue;
                }
                if (score > bestscore && ObjectsVisible(obj, o)) {
                    bestscore = score;
                    best = o;
                }
            }
            if (!--passes)
                break;
            n = g_NumObjects;
            o = g_Objects;
            air = 1;
            second = 1;
        }
    }
    return best;
}

// 0x451fe0: a helicopter is hit (mode 0x10): it turns half round; one
// that attacks (def+0x60 bit 1) or escorts (bit 4) changes its state; a
// dead one falls (the command 4 when it has stopped, else 3).
void HeliHit(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;
    int flags;

    if (!ai)
        return;
    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    flags = *(int *)(ai->def + 0x60);
    if (flags & 1) {
        if (ai->target)
            ai->state = 0x12;
        else
            ai->state = 0x11;
        g_VehStates[ai->state].enter(ai->obj);
        return;
    }
    if (flags & 4) {
        ai->state = 0x12;
        g_VehStates[0x12].enter(ai->obj);
        return;
    }
    if (obj->health <= 0) {
        if (Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0) < 0x421) {
            m.type = 4;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            *(float *)&m.unknown08 = 0.0f;
            AddVehMsg(&m);
        } else {
            m.type = 3;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            *(float *)&m.unknown08 = 0.0f;
            AddVehMsg(&m);
        }
        return;
    }
    ai->extra->table = (void *)1;
    ai->extra->unknown04 = 0x7fffffff;
    ai->extra->unknown08 = 1;
    ai->unknown20c = ai->extra->unknown04 + obj->yaw;
    ai->unknown210 = 0;
    ai->unknown214 = 0;
    ai->unknown21c = ai->unknownc8;
    ai->mode = 0x10;
}

// 0x4521c0: a helicopter turns until it faces its wanted direction
// (def+0xc8: the tolerance); a dead helicopter falls (the command 4 when
// it has stopped, else 3).
void HeliTurn(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    char *p;
    VEHEXTRA *x;
    VEHMSG m;

    if (!ai)
        return;
    p = ai->def + 0x3c;
    x = ai->extra;
    if (obj->health > 0) {
        if (p[0x24] & 0x10) {
            if (ai->flaretime > 0)
                FireFlares(obj);
            else
                ai->flaretime = 0;
        }
        if (ai->flaretime > 0)
            ai->flaretime -= ai->mode;
        else
            ai->flaretime = 0;
        if (x->unknown08) {
            unsigned int want = ai->unknown20c;
            unsigned int tol = *(int *)(p + 0x8c);

            if ((unsigned int)obj->yaw < tol + want && (unsigned int)obj->yaw > want - tol)
                x->unknown08 = 0;
            return;
        }
        if (!(ai->def[0x64] & 2))
            ai->state = 0x12;
        else
            ai->state = ai->unknown18;
        return;
    }
    if (Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0) < 0x421) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    } else {
        m.type = 3;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

// 0x452350: a vehicle is hit (mode 1): its group is hit and the vehicles
// near it are alerted.
void VehicleHit1(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        obj->info->unknown108 = 2;
        ai->unknownc0 = 2;
        ai->unknownbc = 2;
        SetGroupState2(obj->group);
        AlertVehicles(obj, 0x640000);
        ai->mode = 1;
    }
}

// 0x4515d0: a mode of a vehicle (the table 0x626518): it climbs (0xf8
// steps).
int VehMode4515d0(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;

    if (!ai)
        return 0;
    x = ai->extra;
    ai->unknown220 = (*(int *)(ai->def + 0xdc) >> 1) * 3;
    ai->unknown218 = 0;
    ai->unknown214 = 0;
    ai->unknown210 = 0;
    if (x->count < 0xf8) {
        ai->ground = GroundAround(obj) + 0x50000;
        x->count += ai->mode;
        return 1;
    }
    x->table = g_626530;
    ai->extra->count = 0;
    return 0;
}

// 0x451650: a mode of a vehicle: it climbs (0x174 steps) and turns to
// its target in the middle (0xba).
int VehMode451650(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;
    OBJECT *t;

    if (ai) {
        x = ai->extra;
        ai->unknown220 = (*(int *)(ai->def + 0xdc) >> 1) * 3;
        ai->unknown218 = 0;
        ai->unknown214 = 0;
        ai->unknown210 = 0;
        ai->unknown21c = OBJ_FIELD(ai, int, 0xc8);
        if (x->count < 0x174) {
            ai->ground = GroundAround(obj) + 0x50000;
            if (x->count >= 0xba) {
                t = ai->target;
                if (!t) {
                    if (ai->def[0x64] & 2)
                        goto next;
                    t = (OBJECT *)ai->unknowna0;
                    if (!t)
                        t = FindPlaneTarget(obj);
                    SetVehicleTarget(obj, t);
                    if (!t)
                        goto next;
                }
                ai->unknown20c = (int)(atan2((double)(t->pos.y - obj->pos.y),
                                             (double)(t->pos.x - obj->pos.x)) * 683565275.5764316);
            } else if (x->count + ai->mode >= 0xba) {
                if (ai->extra->unknown14)
                    ai->unknown20c += 0x3fffffc0;
                else
                    ai->unknown20c += 0xc0000040;
            }
next:
            x->count += ai->mode;
            return 1;
        }
        x->table = g_626530;
        ai->extra->count = 0;
    }
    return 0;
}

// 0x451790: the same for 0x1b2 steps.
int VehMode451790(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHEXTRA *x;

    if (!ai)
        return 0;
    x = ai->extra;
    ai->unknown220 = (*(int *)(ai->def + 0xdc) >> 1) * 3;
    ai->unknown218 = 0;
    ai->unknown214 = 0;
    ai->unknown210 = 0;
    if (x->count < 0x1b2) {
        ai->ground = GroundAround(obj) + 0x50000;
        x->count += ai->mode;
        return 1;
    }
    x->table = g_626530;
    ai->extra->count = 0;
    return 0;
}

// 0x4523a0
void ClearAI314(OBJECT *obj)
{
    if (VEHAI_OF(obj))
        VEHAI_OF(obj)->unknown314 = 0;
}

// The values of the AI in a plane definition (LoadPlaneDef, +0x3c).
struct PLANEWEAP {
    int ammo;                                   // +0x00, "primary_weap"
    int count;                                  // +0x04
    int rate;                                   // +0x08
    int fov;                                    // +0x0c
    int range;                                  // +0x10
    int flags;                                  // +0x14, 1: WEAPON_TURRET
    int facing;                                 // +0x18
    int pitch;                                  // +0x1c
};

struct PLANEAI {
    int rank;                                   // +0x00 (def +0x3c)
    int viewfov;                                // +0x04
    int viewdist;                               // +0x08
    int radarfov;                               // +0x0c
    int radardist;                              // +0x10
    int priority[4];                            // +0x14
    int evade;                                  // +0x24, EVADE_FLAGS
    int combat;                                 // +0x28, COMBAT_FLAGS
    int react;                                  // +0x2c
    int checksix;                               // +0x30
    int targeteval;                             // +0x34
    int tether;                                 // +0x38
    PLANEWEAP weap[2];                          // +0x3c, primary and secondary
};

extern int g_8176d8;                                         // 0x8176d8 (aiplane.cpp)
extern int g_8176dc;                                         // 0x8176dc
extern int g_8176e0;                                         // 0x8176e0
extern int g_8176e4;                                         // 0x8176e4
extern int g_8180e8;                                         // 0x8180e8
extern int g_8180ec;                                         // 0x8180ec
extern int g_8180f4;                                         // 0x8180f4
extern int g_8180fc;                                         // 0x8180fc
extern "C" int TerrainRay(void);                             // 0x543320 (tiles.cpp)

extern OBJECT *g_858d14;                                     // 0x858d14 (attach.cpp)
extern "C" int VehWeaponAim(OBJECT *obj, PLACE *out, unsigned int n, char **pts, char *wd, int idx, int alt); // 0x44cb30 (attach.cpp)
#ifndef RAD2ANGLE
#define RAD2ANGLE 683565275.57643158                         // 0x611420, 2^31/pi
#endif

#define AIFIELD(type, off) OBJ_FIELD(ai, type, off)
#define WANTAMMO OBJ_FIELD(obj, int, 0x178)

// The ammunition of the weapon w against t (another one against a
// target that flies: flags 1).
#define VEH_AMMO(w)                                                   \
    {                                                                   \
        int a = WANTAMMO = (w)->ammo;                                   \
        if ((t->flags & 1) && (a == g_8180e8 || a == g_8176dc || a == g_8180f4 || \
            a == g_8180ec || a == g_8176d8 || a == g_8180fc)) {         \
            a = TerrainRay();                                           \
            if (a == 0)                                                 \
                WANTAMMO = g_8176e0;                                    \
            else if (a == 2)                                            \
                WANTAMMO = g_8176e4;                                    \
        }                                                               \
    }

// The lead of the aim (ATEAM: it grows each shot; ATEAM_LOCK: fixed).
#define VEH_LEAD()                                                    \
    {                                                                   \
        if (pa->combat & 0x20)                                          \
            g_858d14 = (OBJECT *)AIFIELD(int, 0x2d4);                   \
        else                                                            \
            g_858d14 = (OBJECT *)((pa->combat & 0x40) ? 0xfffd0000 : 0); \
    }

// The offsets of the shot from the plane (kept for ATEAM_LOCK).
#define VEH_KEEP(off)                                                 \
    {                                                                   \
        if (pa->combat & 0x40) {                                        \
            AIFIELD(int, (off) + 0x0c) = pl.angle.x - obj->yaw;         \
            AIFIELD(int, (off) + 0x10) = pl.angle.y - obj->pitch;       \
            AIFIELD(int, (off) + 0x14) = pl.angle.z - obj->roll;        \
            AIFIELD(int, (off) + 0x00) = pl.pos.x - obj->pos.x;          \
            AIFIELD(int, (off) + 0x04) = pl.pos.y - obj->pos.y;          \
            AIFIELD(int, (off) + 0x08) = pl.pos.z - obj->pos.z;          \
        }                                                               \
    }

// A random error of the aim (less with a better skill).
#define VEH_SPREAD()                                                  \
    {                                                                   \
        r = (int)((float)(Random() % (6 - AIFIELD(int, 0xb0))) * 8947848.0f); \
        if (r % 2)                                                      \
            pl.angle.x += r;                                            \
        else                                                            \
            pl.angle.x -= r;                                            \
        r = (int)((float)(Random() % (6 - AIFIELD(int, 0xb0))) * 8947848.0f); \
        if (r % 2)                                                      \
            pl.angle.y += r;                                            \
        else                                                            \
            pl.angle.y -= r;                                            \
    }

// After a shot: the next lead.
#define VEH_NEXTLEAD()                                                \
    {                                                                   \
        if (pa->combat & 0x20) {                                        \
            AIFIELD(int, 0x2d4) += 0x2aa6;                              \
            if (AIFIELD(int, 0x2d4) > 0x30000) {                        \
                AIFIELD(int, 0x2d4) = 0xfffd0000;                       \
                ai->target = 0;                                         \
            }                                                           \
        } else if (pa->combat & 0x40)                                   \
            AIFIELD(int, 0x2d8) = 1;                                    \
    }

// A vehicle looks for a new target each 0xf8 steps.
inline OBJECT *VehRetarget(OBJECT *obj, OBJECT *t)
{
    VEHAI *ai = VEHAI_OF(obj);
    OBJECT *n;

    if (ai && AIFIELD(int, 0xac) > 0xf8) {
        AIFIELD(int, 0xac) = 0;
        if (*(int *)(ai->def + 0x10) == 1)
            n = FindPlaneTarget(obj);
        else
            n = FindVehicleTarget(obj);
        SetVehicleTarget(obj, n);
        if (n)
            t = n;
    }
    return t;
}

#define pa ((PLANEAI *)(def + 0x3c))

// The combat of a ground vehicle (state 18), as PlaneCombat (attach.cpp):
// the clocks of its weapons and its flares, a burst of
// ATEAM_LOCK shots, a search for a target (without one it turns on the
// spot or follows its path), the aim of its turrets, or the attack: it
// turns to the target, keeps its distance (min_chase_dist,
// max_chase_dist) and fires. A dead vehicle stops (the command 4, or 3
// when it moves).
// near (5614 / 5633 bytes): the logic is retail's, read block by block
// (wave 5 fixed: the three angles of the kept offsets, the pitch 0 of
// the primary weapon between ticks, the 0x314 clear when the aim fails,
// the target that is too far, the limits 0x80, 0x7c, 0x1b2 and 0x26c,
// PlaneFollowPath in the 0x80 branch, no skill test in the spread).
// What is left:
// - The order of the blocks of the two "primary, else secondary" parts.
//   Retail: test of the primary aim (jne P), the secondary part S1 (its
//   count and the kept offsets), P (the primary shot, with its return),
//   S2 (the spread and the shot of the secondary), the failure F. Ours
//   with the local hit: S1, S2, F, P. Tried: P in the `if` of the aim (P
//   comes first), a goto to a label for P (VC6 moves P up), the two aims
//   in one condition with comma expressions (P first), a switch on a
//   weapon number (VC6 keeps the switch), a label in the `if (!aim)`
//   block for the secondary (P first), a block scope around the test.
// - Retail loads obj and def again into edi and esi at the end of each
//   branch that has a PLACE copy; ours loads them at the join.
// - tick is at -0xc in retail (ours -0x8); `2d8 += mode` is `mov mode;
//   add` in retail; the flare time goes through edx in retail.
// - The exit of `t->health <= 0` is a jump to the later copy in retail.
// 0x4523c0
void VehCombat(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    char *def;
    OBJECT *t;
    int tick;
    int fov;
    unsigned int d;
    int angle;
    int dx;
    int dy;
    int r;
    VEHMSG m;
    PLACE pl;

    tick = 0;
    if (!ai)
        return;
    def = ai->def;
    fov = (unsigned int)(pa->viewfov | 0x1000000) >> 24;
    if (obj->health > 0) {
        AIFIELD(int, 0x20) += ai->mode;
        AIFIELD(int, 0xd4) += ai->mode;
        AIFIELD(int, 0xd4) += ai->mode << 16;
        if ((pa->combat & 0x40) && AIFIELD(unsigned int, 0x2d8) && AIFIELD(unsigned int, 0x2d8) <= 0xba)
            AIFIELD(int, 0x2d8) = ai->mode + AIFIELD(int, 0x2d8);
        else
            AIFIELD(int, 0x2d8) = 0;
        if (AIFIELD(int, 0x20) >= 16) {
            AIFIELD(int, 0x20) = 0;
            ai->unknowna4 += 16;
            tick = 1;
            if (pa->evade & 0x10) {
                if (ai->flaretime > 0)
                    FireFlares(obj);
                else
                    ai->flaretime = 0;
            }
            ai->flaretime = ai->flaretime - 16;
            if (ai->flaretime < 0)
                ai->flaretime = 0;
            if ((ai->unknowna8 -= 16) < 0)
                ai->unknowna8 = 0;
            AIFIELD(int, 0xac) += 16;
        }
        if (pa->combat & 0x80) {
            if (AIFIELD(char, 0x315)) {
                ai->unknowna4 = 0;
                if (!ai->unknownc4) {
                    {
                    int hit = 0;
                    if (AIFIELD(int, 0xd8) && (AIFIELD(unsigned int, 0xd4) & 0xffff) >= (unsigned int)pa->weap[0].rate) {
                        WANTAMMO = pa->weap[0].ammo;
                        pl = *(PLACE *)&obj->pos;
                        hit = VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 0);
                    }
                    if (!hit) {
                        if (!AIFIELD(int, 0xdc) || AIFIELD(unsigned int, 0xd4) >> 16 < (unsigned int)pa->weap[1].rate)
                            goto fail1;
                        WANTAMMO = pa->weap[1].ammo;
                        pl = *(PLACE *)&obj->pos;
                        if (!VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 0))
                            goto fail1;
                        if (AIFIELD(int, 0xdc) > 0)
                            AIFIELD(int, 0xdc)--;
                    } else {
                        if (AIFIELD(int, 0xd8) > 0)
                            AIFIELD(int, 0xd8)--;
                        ShotEffects(&pl, obj, WANTAMMO);
                        AIFIELD(int, 0xd4) &= 0xffff0000;
                        AIFIELD(int, 0x1ac) = 1;
                        AIFIELD(char, 0x314) |= 0x40;
                        goto done;
                    }
                    }
                    ShotEffects(&pl, obj, WANTAMMO);
                    AIFIELD(int, 0xd4) &= 0xffff;
                    AIFIELD(int, 0x1ac) = 2;
                    goto done;
fail1:
                    AIFIELD(char, 0x314) = 0;
                    AIFIELD(int, 0x1ac) = 0;
                }
            } else {
                AIFIELD(char, 0x314) = 0;
                if (ai->unknowna4 >= 0x26c)
                    ai->state = ai->unknown18;
            }
done:
            if (!tick)
                return;
            SetVehicleTarget(obj, 0);
            // Retail calls the function of the planes here (RETAIL_BUGS.md).
            if (pa->combat & 1)
                PlaneFollowPath(obj, ai);
            return;
        }
        if ((pa->combat & 0x40) && AIFIELD(int, 0x2d8)) {
            if (ai->unknownc4)
                goto clear;
            {
                switch (AIFIELD(int, 0x1ac)) {
                case 2:
                    if (AIFIELD(int, 0xdc)) {
                        d = AIFIELD(unsigned int, 0xd4) >> 16;
                        if (d >= (unsigned int)pa->weap[1].rate) {
                            WANTAMMO = pa->weap[1].ammo;
                            pl = *(PLACE *)&obj->pos;
                            pl.angle.x += AIFIELD(int, 0x300);
                            pl.angle.y += AIFIELD(int, 0x304);
                            pl.angle.z += AIFIELD(int, 0x308);
                            pl.pos.x += AIFIELD(int, 0x2f4);
                            pl.pos.y += AIFIELD(int, 0x2f8);
                            pl.pos.z += AIFIELD(int, 0x2fc);
                            if (AIFIELD(int, 0xdc) > 0)
                                AIFIELD(int, 0xdc)--;
                            ShotEffects(&pl, obj, WANTAMMO);
                            AIFIELD(int, 0xd4) &= 0xffff;
#ifdef DFSRC_MODERN
                        // the rate of the secondary weapon (RETAIL_BUGS.md)
                        } else if (d >= (unsigned int)pa->weap[1].rate - ((unsigned int)pa->weap[1].rate >> 2))
#else
                        } else if (d >= (unsigned int)pa->weap[0].rate - ((unsigned int)pa->weap[0].rate >> 2))
#endif
                            goto clear;
                    }
                    break;
                case 1:
                    if (AIFIELD(int, 0xd8)) {
                        d = AIFIELD(unsigned int, 0xd4) & 0xffff;
                        if (d >= (unsigned int)pa->weap[0].rate) {
                            WANTAMMO = pa->weap[0].ammo;
                            pl = *(PLACE *)&obj->pos;
                            pl.angle.x += AIFIELD(int, 0x2e8);
                            pl.angle.y += AIFIELD(int, 0x2ec);
                            pl.angle.z += AIFIELD(int, 0x2f0);
                            pl.pos.x += AIFIELD(int, 0x2dc);
                            pl.pos.y += AIFIELD(int, 0x2e0);
                            pl.pos.z += AIFIELD(int, 0x2e4);
                            if (AIFIELD(int, 0xd8) > 0)
                                AIFIELD(int, 0xd8)--;
                            ShotEffects(&pl, obj, WANTAMMO);
                            AIFIELD(int, 0xd4) &= 0xffff0000;
                            AIFIELD(char, 0x314) |= 0x40;
                        } else if (d >= (unsigned int)pa->weap[0].rate - ((unsigned int)pa->weap[0].rate >> 2))
                            goto clear;
                    }
                    break;
                default:
clear:
                    AIFIELD(char, 0x314) = 0;
                    break;
                }
            }
            if (!tick)
                return;
            if (pa->combat & 1)
                VehFollowPath(obj, ai);
            return;
        }
        t = ai->target;
        if (t) {
            if (t->health <= 0) {
                SetVehicleTarget(obj, 0);
                return;
            }
            if (!tick && !ai->unknownc4) {
                switch (AIFIELD(int, 0x1ac)) {
                default:
                    if (pa->weap[0].flags & 1) {
                        pl = *(PLACE *)&obj->pos;
                        VEH_LEAD();
                        VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 1);
                        VEH_KEEP(0x2dc);
                        AIFIELD(char, 0x314) = 0;
                        return;
                    }
                    if (!(pa->weap[1].flags & 1))
                        return;
                    pl = *(PLACE *)&obj->pos;
                    VEH_LEAD();
                    VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 1);
                    VEH_KEEP(0x2f4);
                    AIFIELD(char, 0x314) = 0;
                    return;
                case 2:
                    if (!AIFIELD(int, 0xdc) || AIFIELD(unsigned int, 0xd4) >> 16 < (unsigned int)pa->weap[1].rate)
                        return;
                    VEH_AMMO(&pa->weap[1]);
                    pl = *(PLACE *)&obj->pos;
                    VEH_LEAD();
                    if (!VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 1))
                        goto fail;
                    if (AIFIELD(int, 0xdc) > 0)
                        AIFIELD(int, 0xdc)--;
                    VEH_KEEP(0x2f4);
                    VEH_SPREAD();
                    ShotEffects(&pl, obj, WANTAMMO);
                    VEH_NEXTLEAD();
                    AIFIELD(int, 0xd4) &= 0xffff;
                    return;
                case 1:
                    if (!AIFIELD(int, 0xd8) || (AIFIELD(unsigned int, 0xd4) & 0xffff) < (unsigned int)pa->weap[0].rate)
                        return;
                    VEH_AMMO(&pa->weap[0]);
                    pl = *(PLACE *)&obj->pos;
                    pl.angle.y = 0;
                    VEH_LEAD();
                    if (!VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 1))
                        goto fail;
                    if (AIFIELD(int, 0xd8) > 0)
                        AIFIELD(int, 0xd8)--;
                    VEH_KEEP(0x2dc);
                    VEH_SPREAD();
                    ShotEffects(&pl, obj, WANTAMMO);
                    VEH_NEXTLEAD();
                    AIFIELD(int, 0xd4) &= 0xffff0000;
                    AIFIELD(char, 0x314) |= 0x40;
                    return;
                }
            }
            if (ai->unknowna8) {
                if (pa->combat & 1)
                    VehFollowPath(obj, ai);
                return;
            }
            t = VehRetarget(obj, t);
            dy = t->pos.y - obj->pos.y;
            dx = t->pos.x - obj->pos.x;
            angle = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
            if (pa->combat & 1)
                VehFollowPath(obj, ai);
            else if (!(pa->combat & 4) && !ai->unknownc4) {
                AIFIELD(int, 0x20c) = angle;
                r = Distance(abs(dx), abs(dy), 0);
                if (r > *(int *)(ai->def + 0x4c)) {
                    if (ai->unknowna4 > 0x26c) {
                        ai->state = ai->unknown18;
                        SetVehicleTarget(obj, 0);
                        return;
                    }
                } else if (r < *(int *)(def + 0xbc)) {
                    if (AttachScan(obj))
                        ai->unknowna4 = 0;
                    if (r < *(int *)(ai->def + 0xb8)) {
                        ai->unknown21c = ai->unknownc8;
                        if (VEHAI_OF(t))
                            ai->unknown21c = VEHAI_OF(t)->unknown21c;
                        else
                            ai->unknown21c = Distance(abs(t->vel.x), abs(t->vel.y), 0);
                    } else
                        ai->unknown21c = ai->unknownc8;
                } else {
                    if (AttachScan(obj))
                        ai->unknowna4 = 0;
                    ai->unknown21c = ai->unknownc8;
                }
            } else
                AIFIELD(int, 0x20c) = angle + 0x7fffff80;
            if (ai->unknown21c < 0)
                ai->unknown21c = 0;
            else if (ai->unknown21c > ai->unknownc8)
                ai->unknown21c = ai->unknownc8;
            ai->unknown200 = 0;
            ai->unknown204 = 0;
            ai->unknown210 = 0;
            ai->unknown214 = 0;
            ai->unknown220 = 0;
            d = (unsigned int)(angle - obj->yaw) >> 24;
            if (d >= 0x80)
                d = 0x100 - d;
            if (d > (unsigned int)((fov | 2) >> 1))
                return;
            {
            int hit = 0;
            if (AIFIELD(int, 0xd8) && (AIFIELD(unsigned int, 0xd4) & 0xffff) >= (unsigned int)pa->weap[0].rate) {
                VEH_AMMO(&pa->weap[0]);
                pl = *(PLACE *)&obj->pos;
                VEH_LEAD();
                hit = VehWeaponAim(obj, &pl, ai->numprim, (char **)ai->prim, (char *)&pa->weap[0], AIFIELD(int, 0xd8), 0);
            }
            if (!hit) {
                if (!AIFIELD(int, 0xdc) || AIFIELD(unsigned int, 0xd4) >> 16 < (unsigned int)pa->weap[1].rate)
                    goto fail2;
                VEH_AMMO(&pa->weap[1]);
                pl = *(PLACE *)&obj->pos;
                VEH_LEAD();
                if (!VehWeaponAim(obj, &pl, ai->numsec, (char **)ai->sec, (char *)&pa->weap[1], AIFIELD(int, 0xdc), 0))
                    goto fail2;
                if (AIFIELD(int, 0xdc) > 0)
                    AIFIELD(int, 0xdc)--;
                VEH_KEEP(0x2f4);
            } else {
                if (AIFIELD(int, 0xd8) > 0)
                    AIFIELD(int, 0xd8)--;
                VEH_KEEP(0x2dc);
                VEH_SPREAD();
                ShotEffects(&pl, obj, WANTAMMO);
                VEH_NEXTLEAD();
                AIFIELD(int, 0xd4) &= 0xffff0000;
                AIFIELD(int, 0x1ac) = 1;
                AIFIELD(char, 0x314) |= 0x40;
                return;
            }
            }
            VEH_SPREAD();
            ShotEffects(&pl, obj, WANTAMMO);
            VEH_NEXTLEAD();
            AIFIELD(int, 0xd4) &= 0xffff;
            AIFIELD(int, 0x1ac) = 2;
            return;
fail2:
            AIFIELD(int, 0x1ac) = 0;
fail:
            AIFIELD(char, 0x314) = 0;
            return;
        }
        AIFIELD(int, 0x2d4) = 0xfffd0000;
        ai->unknown200 = 0;
        ai->unknown204 = 0;
        if (pa->combat & 1)
            VehFollowPath(obj, ai);
        else if (pa->combat & 4)
            AIFIELD(int, 0x20c) = obj->yaw;
        else {
            if (ai->unknowna4 <= 0x7c)
                AIFIELD(int, 0x20c) = obj->yaw + 0x3fffffc0;
            else if (ai->unknowna4 <= 0x1b2)
                AIFIELD(int, 0x20c) = obj->yaw;
            else
                AIFIELD(int, 0x20c) = obj->yaw + 0x3fffffc0;
            ai->unknown210 = 0;
            ai->unknown214 = 0;
            ai->unknown21c = ai->unknowncc;
            t = FindVehicleTarget(obj);
            if (t) {
                SetTrigBit4449c0(obj->group, t->group);
                SetTrigBit444a50(obj->pathid, t->group);
                SetTrigBit444ae0(obj->group, t->pathid);
                SetTrigBit444b70(obj->pathid, t->pathid);
                if (VEHAI_OF(t)) {
                    SetVehicleTarget(obj, t);
                    ai->unknowna4 = 0;
                    ai->unknowna8 = *(int *)(def + 0x68);
                    if (ai->unknowna8)
                        ai->unknowna8 += Random() % 62;
                } else {
                    SetVehicleTarget(obj, t);
                    ai->unknowna4 = 0;
                    ai->unknowna8 = *(int *)(def + 0x68);
                    if (ai->unknowna8)
                        ai->unknowna8 += Random() % 62;
                }
                SetTrigBit444a20(obj->group, t->group);
                SetTrigBit444ab0(obj->pathid, t->group);
                SetTrigBit444b40(obj->group, t->pathid);
                SetTrigBit444bf0(obj->pathid, t->pathid);
                return;
            }
        }
        if (ai->unknowna4 > 0x26c) {
            SetVehicleTarget(obj, 0);
            ai->state = ai->unknown18;
        }
        return;
    }
    if (Distance(abs(obj->vel.x), abs(obj->vel.y), 0) < 0x421) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        m.unknown08 = 0;
        AddVehMsg(&m);
    } else {
        m.type = 3;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

#undef pa

// 0x4539b0
void SetAIMode10(OBJECT *obj)
{
    if (VEHAI_OF(obj))
        VEHAI_OF(obj)->mode = 0x10;
}

// 0x4539d0: near: retail keeps the zero of t in ebx for the compare of ai,
// the zero argument and the zero fields (as 0x450630). A mode of a vehicle: it looks for a target (the bits of the
// triggers of the two sides are set) and attacks it, else it follows its
// path; a dead one sends the command 4 when it has stopped, else 3.
// Tried in the m7 round, without result: t in the dead path (a dead use, t
// as the third argument of Distance), the order of the declarations, ai ==
// 0.
void VehHunt(OBJECT *obj)
{
    OBJECT *t = 0;
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;

    if (!ai)
        return;
    if (obj->health > 0) {
        if (!(ai->def[0x64] & 2))
            t = FindVehicleTarget(obj);
        if (ai->def[0x60] & 0x10) {
            if (ai->flaretime > 0)
                FireFlares(obj);
            else
                ai->flaretime = 0;
        }
        if (ai->flaretime > 0)
            ai->flaretime -= ai->mode;
        else
            ai->flaretime = 0;
        if (t) {
        SetTrigBit4449c0(obj->group, t->group);
        SetTrigBit444a50(obj->pathid, t->group);
        SetTrigBit444ae0(obj->group, t->pathid);
        SetTrigBit444b70(obj->pathid, t->pathid);
        if (VEHAI_OF(t)) {
            SetVehicleTarget(obj, t);
            ai->unknowna4 = 0;
            ai->unknowna8 = *(int *)(ai->def + 0x68);
            if (ai->unknowna8)
                ai->unknowna8 += Random() % 62;
            ai->state = 0x12;
            SetTrigBit444a20(obj->group, t->group);
            SetTrigBit444ab0(obj->pathid, t->group);
            SetTrigBit444b40(obj->group, t->pathid);
            SetTrigBit444bf0(obj->pathid, t->pathid);
        } else {
            SetVehicleTarget(obj, t);
            ai->unknowna4 = 0;
            ai->unknowna8 = *(int *)(ai->def + 0x68);
            ai->unknowna8 += RandomB() % 62;
            ai->state = 0x12;
            SetTrigBit444a20(obj->group, t->group);
            SetTrigBit444ab0(obj->pathid, t->group);
            SetTrigBit444b40(obj->group, t->pathid);
            SetTrigBit444bf0(obj->pathid, t->pathid);
        }
        } else
            VehFollowPath(obj, ai);
        return;
    }
    if (Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0) < 0x421) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    } else {
        m.type = 3;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

// 0x453c90: a command to a vehicle.
int VehicleCommand453c90(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            if (ai->state != 22 && ai->laststate != 22 && !(ai->def[0x60] & 2))
                ai->state = 19;
            break;
        case 3:
            ai->state = 22;
            return 1;
        case 4:
            ai->state = 24;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

// 0x453d30
void VehicleMode10b(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        obj->info->unknown108 = 0;
        ai->unknownc0 = 0;
        ai->unknownbc = 0;
        ai->mode = 0x10;
    }
}

// 0x453d60
void Call4539d0(OBJECT *obj)
{
    VehHunt(obj);
}

// 0x453d80: the same as 0x453c90.
int VehicleCommand453d80(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            if (ai->state != 22 && ai->laststate != 22 && !(ai->def[0x60] & 2))
                ai->state = 19;
            break;
        case 3:
            ai->state = 22;
            return 1;
        case 4:
            ai->state = 24;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

// A soldier that rides on a vehicle (8 bytes, VEHAI+0x240).
struct VEHRIDER {
    OBJECT *obj;
    int unknown04;
};

// 0x453e20: a vehicle is killed (mode 0x10): its riders die (when its
// definition says so; def+0x4f6), the command 4 when it has stopped.
void VehicleSink(OBJECT *obj)
{
    VEHAI *ai;
    VEHRIDER *r;
    int i;

    if (!(obj->flags & 8)) {
        KillObjectBy(obj, 0);
        if (g_IsHost && g_Multiplayer)
            Destroyed(obj, 0);
    }
    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    if (*((char *)obj->def + 0x4f6)) {
        for (i = 0; i < OBJ_FIELD(ai, int, 0x238); i++) {
            r = &((VEHRIDER *)((char *)ai + 0x240))[i];
            if (r->obj->health > 0) {
                EVENT *e = GetEvent();

                r->obj->health = 0;
                OBJ_FIELD(e, int, 0x30) = 0;
                r->obj->func22c(r->obj, 1, 0);
            }
        }
    }
    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    ai->mode = 0x10;
    if (Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0) < 0x421)
        SendVehMsg4(ai);
}

// 0x453f90: a vehicle that has stopped (speed under 0x421) sends the
// command 4.
void VehicleStopped(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (!ai)
        return;
    if (Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0) < 0x421) {
        SendVehMsg4(ai);
        return;
    }
    ai->unknown210 = 0;
    ai->unknown214 = 0;
    ai->unknown21c = 0;
}

// 0x454040
int VehicleCommand454040(OBJECT *obj, int *msg)
{
    if (VEHAI_OF(obj)) {
        if (*msg != 4)
            return 0;
        VEHAI_OF(obj)->state = 24;
    }
    return 1;
}

// 0x454070: a vehicle is killed (mode 0x80).
void VehicleKilled(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    obj->info->unknown108 = 2;
    ai->unknownc0 = 2;
    ai->unknownbc = 2;
    SetGroupState2(obj->group);
    AlertVehicles(obj, 0x640000);
    if (!(obj->flags & 8)) {
        KillObjectBy(obj, 0);
        if (g_IsHost && g_Multiplayer)
            Destroyed(obj, 0);
    }
    if (!obj->deathtime)
        obj->deathtime = g_Frame;
    ForgetVehObject(obj);
    if (ai->target)
        SetVehicleTarget(obj, 0);
    ai->mode = 0x80;
}

// 0x454120
void VehicleMode40b(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        obj->info->unknown108 = 0;
        ai->unknownc0 = 0;
        ai->unknownbc = 0;
        ai->mode = 0x40;
    }
}

// 0x454150: a boat (kind 1) that is dead sends the command 3, else it
// stays on the water; another vehicle that is dead sends the command 5.
void VehicleFloat(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;

    if (!ai)
        return;
    if (*(int *)(ai->def + 0x14) == 1) {
        if (obj->health <= 0) {
            m.type = 3;
            m.vehicle = ai - g_VehAIs;
            m.unknown04 = 0;
            m.unknown08 = 0;
            AddVehMsg(&m);
            return;
        }
        *(PLACE *)&ai->unknown200 = obj->place;
        ai->ground = g_Sky.water;
    } else if (obj->health <= 0) {
        m.type = 5;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        *(float *)&m.unknown08 = 0.0f;
        AddVehMsg(&m);
    }
}

// 0x454240: a command to a vehicle.
int VehicleCommand454240(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !VehOrderCommand(obj, msg) && !VehLinkCommand(obj, msg)) {
        switch (*msg) {
        case 3:
            ai->state = 22;
            break;
        case 5:
            ai->state = 24;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

// 0x4542b0: the messages of the vehicles each frame (a jump to
// UpdateVehMsgs, dialog.h: VC6 makes a call at the end a jump).
extern "C" void UpdateVehMsgs(void);                         // 0x44b9c0
extern "C" void Hook4542b0(void)
{
    UpdateVehMsgs();
}

// 0x454580
void Call4545a0(OBJECT *obj)
{
    GunVehicleInit(obj);
}

// 0x4542c0: the soldiers of the same team byte (+0x285) as the vehicle
// obj become its riders (at most 16); each takes the nearest free "agun"
// point of its model as its seat. MoveRiders then moves them with it.
// The pointer p in the two loops over pos gives retail's induction
// pointers (at .z).
void SeatRiders(OBJECT *obj)
{
    VEHAI *ai;
    OBJECT *o;
    USERPOINT *pt;
    MODEL *model;
    VECTOR *offs[16];
    MATRIX m;
    VECTOR pos[16];
    VECTOR v;
    VECTOR *p;
    OBJECT *r;
    unsigned int bestd;
    unsigned int d;
    int best;
    int dx, dy, dz;
    int n;
    int count;
    int i;
    int j;

    ai = VEHAI_OF(obj);
    count = 0;
    if (!ai)
        return;
    n = 0;
    for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
        if (obj != o && OBJ_FIELD(obj, char, 0x285) && OBJ_FIELD(obj, char, 0x285) == OBJ_FIELD(o, char, 0x285)) {
            ai->seats[n].obj = o;
            if (++n >= 16)
                break;
        }
    }
    if (!n)
        return;
    ai->carryfn = (void (*)(OBJECT *))obj->func224;
    obj->func224 = (OBJFN)MoveRiders;
    OBJ_FIELD(obj, int, 0x228) = 0;
    ai->numseats = n;
    model = obj->model;
    pt = model->points;
    for (i = 0; i < model->numpoints; i++, pt++) {
        if (!_strnicmp(pt->name, "agun", 4)) {
            offs[count] = &pt->pos;
            if (++count >= 16)
                break;
        }
    }
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && OBJ_FIELD(obj->def, int, 0x184))
        PlaceMatrixEx(&m, &obj->place, OBJ_FIELD(obj->def, int, 0x184));
    else
        PlaceMatrix(&m, &obj->place);
    for (i = 0; i < count; i++) {
        v.x = offs[i]->x;
        v.y = offs[i]->y;
        v.z = offs[i]->z;
        TransformPoint(&m, &v, &v);
        p = &pos[i];
        p->x = v.x;
        p->y = v.y;
        p->z = v.z;
    }
    for (i = 0; i < ai->numseats; i++) {
        r = ai->seats[i].obj;
        bestd = 0xffffffff;
        best = -1;
        for (j = 0; j < count; j++) {
            if (!offs[j])
                continue;
            p = &pos[j];
            dx = r->pos.x - p->x;
            dy = r->pos.y - p->y;
            dz = r->pos.z - p->z;
            d = FixedMul(dx, dx) + FixedMul(dy, dy) + FixedMul(dz, dz);
            if (d < bestd) {
                best = j;
                bestd = d;
            }
        }
        if (best >= 0) {
            ai->seats[i].offset = offs[best];
            offs[best] = 0;
        }
    }
}
