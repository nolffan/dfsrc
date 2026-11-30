// attach.cpp -- the AI of the vehicles (OBJECT+0x34): their states, the
// take-off and the landing ("attach").
// Reconstructed for dfsrc from dfbhd.exe (0x44c380..0x450a00).

#include <string.h>
#include "dialog.h"


extern int g_WaterLevel;                                     // 0xb63374

extern "C" {
int Unknown47fd80(OBJECT *obj, int a, int b, int c, int d, int e); // 0x47fd80
int Unknown53fb90(int x, int y);                             // 0x53fb90
int GroundHeight(int x, int y);                              // 0x5409a0
int Unknown44d360(OBJECT *obj, int a);                       // 0x44d360
int Unknown44d6d0(OBJECT *obj, int *msg);                    // 0x44d6d0
int Unknown44d9f0(OBJECT *obj, int *msg);                    // 0x44d9f0
void Unknown450630(OBJECT *obj);                             // 0x450630
}

// 0x44ca10
void ClearAI98(VEHAI *ai, int flag)
{
    if (flag == 0)
        ai->unknown98 = 0;
}

// The vehicles of a list of objects forget obj.
static inline void ForgetIn(OBJECT *objs, int n, OBJECT *obj)
{
    OBJECT *o;
    VEHAI *ai;
    OBJECT *p;
    int i;

    for (i = 0, o = objs; i < n; i++, o++) {
        ai = VEHAI_OF(o);
        if (ai) {
            if (ai->target == obj)
                SetVehicleTarget(obj, 0);
            if ((OBJECT *)ai->unknown98 == obj)
                ai->unknown98 = 0;
            if ((OBJECT *)ai->unknowna0 == obj)
                ai->unknowna0 = 0;
            if (ai->link && OBJ_FIELD(ai->link, OBJECT *, 0x34) == obj)
                OBJ_FIELD(ai->link, OBJECT *, 0x34) = 0;
        } else if (o->info && o->info->target == obj)
            o->info->target = 0;
    }
}

// 0x44d1a0: the vehicles and the soldiers forget the object obj (it is
// freed). (Retail bug: a vehicle that aims at obj clears the target of obj,
// not its own.)
void ForgetVehObject(OBJECT *obj)
{
    ForgetIn(g_Objects, g_NumObjects, obj);
    ForgetIn(g_ObjectsB, g_NumObjectsB, obj);
}

// 0x44d2b0: near: register allocation of the compares. The highest ground under and around an object.
int GroundAround(OBJECT *obj)
{
    int h = Unknown53fb90(obj->pos.x, obj->pos.y);
    int t;

    t = Unknown53fb90(obj->pos.x + 0x200000, obj->pos.y);
    if (t > h)
        h = t;
    t = Unknown53fb90(obj->pos.x - 0x200000, obj->pos.y);
    if (t > h)
        h = t;
    t = Unknown53fb90(obj->pos.x, obj->pos.y + 0x200000);
    if (t > h)
        h = t;
    t = Unknown53fb90(obj->pos.x, obj->pos.y - 0x200000);
    if (t > h)
        h = t;
    t = Unknown44d360(obj, 0x200000);
    if (t > h)
        h = t;
    return h < g_WaterLevel ? g_WaterLevel : h;
}

// 0x44d360: near: register allocation. The height of a vehicle above the ground at its place (r: the
// distance of the four points around it).
int Unknown44d360(OBJECT *obj, int r)
{
    VEHAI *ai = VEHAI_OF(obj);
    int h;
    int t;

    if (r) {
        h = Unknown47fd80(obj, 0, 0, r << 4, r, 0);
        t = GroundHeight(obj->pos.x + r, obj->pos.y);
        if (h < t)
            h = t;
        t = GroundHeight(obj->pos.x - r, obj->pos.y);
        if (h < t)
            h = t;
        t = GroundHeight(obj->pos.x, obj->pos.y + r);
        if (h < t)
            h = t;
        t = GroundHeight(obj->pos.x, obj->pos.y - r);
        if (h < t)
            h = t;
    } else
        h = Unknown47fd80(obj, 0, 0, 0x200000, 0x20000, 0);
    if (h < g_WaterLevel)
        h = g_WaterLevel;
    if (ai) {
        if (((obj->flags & 4) || obj->health < 1) && obj->unknown2c)
            return h + ai->height2;
        h += ai->height;
    }
    return h;
}

// 0x44d5e0: near: retail keeps ai in ecx and the kind in eax (registers).
// The state of a vehicle for a mode of its orders (planes of
// the kinds 1 and 2).
void SetVehMode(VEHAI *ai, int mode)
{
    if (!ai)
        return;
    if (*(int *)(ai->def + 0x10) == 1) {
        switch (mode) {
        case 1:
            ai->state = ai->unknown18 = 11;
            break;
        case 2:
            ai->state = ai->unknown18 = 12;
            break;
        case 3:
            ai->state = ai->unknown18 = 14;
            break;
        case 4:
            ai->state = ai->unknown18 = 6;
            break;
        case 5:
            ai->state = ai->unknown18 = 7;
            break;
        }
    } else if (*(int *)(ai->def + 0x10) == 2) {
        switch (mode) {
        case 1:
            ai->state = ai->unknown18 = 20;
            break;
        case 2:
            ai->state = ai->unknown18 = 21;
            break;
        case 3:
            ai->state = ai->unknown18 = 23;
            break;
        case 5:
            ai->state = ai->unknown18 = 17;
            break;
        }
    }
}

// 0x44e2c0: the vehicle takes off (a command 4 to itself when it is
// below the ground).
void VehicleTakeOff(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    VEHMSG m;
    int h;

    obj->info->unknown108 = 0;
    ai->unknownc0 = 0;
    ai->unknownbc = 0;
    ai->mode = 8;
    h = Unknown44d360(obj, 0);
    ai->unknown220 = *(int *)(ai->def + 0xd0) >> 1;
    ai->unknown200 = obj->pos.x;
    ai->unknown204 = obj->pos.y;
    ai->ground = h;
    ai->unknown20c = obj->yaw;
    ai->unknown210 = 0;
    ai->unknown214 = 0;
    ai->unknown21c = 0;
    if (h - 0x4000 > obj->pos.z) {
        m.type = 4;
        m.vehicle = ai - g_VehAIs;
        m.unknown04 = 0;
        m.unknown08 = 0;
        AddVehMsg(&m);
    }
}

// 0x44e3a0: the vehicle lands.
void VehicleLand(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    int h;

    if (ai == 0)
        return;
    h = Unknown44d360(obj, 0);
    ai->ground = h;
    ai->unknown21c = 0;
    if (h >= obj->pos.z) {
        obj->pos.z = h;
        ai->unknown220 = 0;
        ai->state = 14;
        return;
    }
    if (obj->pos.z - h < 0x50000) {
        ai->unknown220 = 0x842;
        return;
    }
    ai->unknown220 = *(int *)(ai->def + 0xd0) >> 1;
}

// 0x44e420: a command to a vehicle.
int VehicleCommand(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !Unknown44d6d0(obj, msg) && !Unknown44d9f0(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            break;
        case 3:
            ai->state = 13;
            return 1;
        case 4:
            ai->state = 15;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

// 0x44e9b0
void ClearAI218(OBJECT *obj)
{
    if (VEHAI_OF(obj))
        VEHAI_OF(obj)->unknown218 = 0;
}

// 0x44e9d0
void ClearAI218b(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        ai->unknown218 = 0;
        ai->unknown314 = 0;
    }
}

// 0x450870: a command to a vehicle.
int VehicleCommand450870(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !Unknown44d6d0(obj, msg) && !Unknown44d9f0(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            if (ai->state != 13 && ai->laststate != 13 && !(ai->def[0x60] & 2))
                ai->state = 10;
            break;
        case 3:
            ai->state = 13;
            return 1;
        case 4:
            ai->state = 15;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}

// 0x450910
void VehicleMode10(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    ai->mode = 0x10;
    obj->info->unknown108 = 0;
    ai->unknownc0 = 0;
    ai->unknownbc = 0;
}

// 0x450940
void Call450630(OBJECT *obj)
{
    Unknown450630(obj);
}

// 0x450960
int VehicleCommand450960(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !Unknown44d6d0(obj, msg) && !Unknown44d9f0(obj, msg)) {
        switch (*msg) {
        case 1:
            ai->unknowna0 = msg[3];
            if (ai->state != 13 && ai->laststate != 13 && !(ai->def[0x60] & 2))
                ai->state = 10;
            break;
        case 3:
            ai->state = 13;
            return 1;
        case 4:
            ai->state = 15;
            return 1;
        default:
            return 0;
        }
    }
    return 1;
}
