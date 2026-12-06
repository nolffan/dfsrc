// flares.cpp -- the commands of the vehicles (the queue of VEHMSG) and the
// flares ("flare", "prim", "sec", GROUND_FLARE).
// Reconstructed for dfsrc from dfbhd.exe (0x44b6a0..0x44c380).

#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "ammodef.h"

extern "C" {
int DropHeight(VECTOR *pos, OBJECT *obj, int *out, int c);     // 0x472290
short PackInt(int v);                                        // 0x432a20 (netmsg.cpp)
int UnpackInt(short v);                                      // 0x432a70 (netmsg.cpp)
int VehicleIO(struct OBJIO *io);                             // 0x44bab0
}

// The save and the load of the state of an object (bms.cpp's OBJIO).
struct OBJIO {
    int unknown00;
    int unknown04;
    char *end;                                  // +0x08
    char *p;                                    // +0x0c
    OBJECT *obj;                                // +0x10
    int op;                                     // +0x14, 1: save, 2: load
    int kind;                                   // +0x18
};
// A value of the type T from the stream of io.
#define IOREAD(io, T) (*(T *)(((io)->p += sizeof(T)) - sizeof(T)))
// The value v of the type T to the stream of io, if it has the room.
#define IOWRITE(io, T, v) { (io)->p += sizeof(T); if ((io)->p < (io)->end) ((T *)(io)->p)[-1] = (v); }
// A position packed into 16 bits (PackInt is called also without room).
#define IOPACK(io, v) { if (((io)->p += 2) >= (io)->end) PackInt(v); else ((short *)(io)->p)[-1] = PackInt(v); }

// The places that the packed positions are relative to (client.h,
// server.h).
struct CLIENTCOUNTS {
    int a, b, c;
};
struct SVRCOUNTS {
    int a, b, c;
};
extern CLIENTCOUNTS g_ClientCounts;                          // 0x71f3d0 (dcb.cpp)
extern SVRCOUNTS g_ServerCounts;                             // 0x9e06a8 (serverlog.cpp)


// 0x44b6a0: retail reads the kind of the definition again for the second
// compare (a volatile read gives it). Gives a free AI to the vehicle obj with the definition name,
// and finds the points of its weapons and flares in its model.
void NewVehAI(OBJECT *obj, char *name)
{
    VEHAI *ai;
    char *def;
    MODEL *model;
    USERPOINT *p;
    int i;

    ai = 0;
    for (i = 0; i < 0x100; i++) {
        if (!g_VehAIs[i].obj) {
            ai = &g_VehAIs[i];
            break;
        }
    }
    if (!ai)
        return;
    memset(ai, 0, sizeof(*ai));
    VEHAI_OF(obj) = ai;
    ai->obj = obj;
    ai->extra = &g_VehData.extra[i];
    memset(ai->extra, 0, sizeof(VEHEXTRA));
    def = LoadPlaneDef(name);
    ai->def = def;
    ai->state = ai->laststate = ai->unknown18 = *(int *)(def + 0x18);
    ai->unknownb0 = *(int *)(def + 0x1c);
    ai->unknownb4 = *(int *)(def + 0x20);
    ai->unknownc0 = *(int *)(def + 0x24);
    ai->unknown1b4 = *(int *)(def + 0x38);
    ai->unknown2d4 = -0x30000;
    ai->unknown2d8 = 0;
    if (*(int *)(def + 0x10) == 1 || *(volatile int *)(def + 0x10) == 2) {
        ai->unknown318 = *(int *)(def + 0xb4);
        ai->unknown318 = *(int *)(def + 0x94);
    }
    ai->place = obj->place;
    model = obj->model;
    if (!model)
        return;
    for (i = 0, p = model->points; i < model->numpoints; i++, p++) {
        if (strncmp(p->unknown00 + 0x20, "prim", 4) == 0) {
            ai->prim[ai->numprim] = (VECTOR *)p;
            if (++ai->numprim == 0x10)
                break;
        }
    }
    model = obj->model;
    for (i = 0, p = model->points; i < model->numpoints; i++, p++) {
        if (strncmp(p->unknown00 + 0x20, "sec", 3) == 0) {
            ai->sec[ai->numsec] = (VECTOR *)p;
            if (++ai->numsec == 0x10)
                break;
        }
    }
    model = obj->model;
    for (i = 0, p = model->points; i < model->numpoints; i++, p++) {
        if (strncmp(p->unknown00 + 0x20, "flare", 5) == 0) {
            ai->flares[ai->numflares] = (VECTOR *)p;
            if (++ai->numflares == 0x10)
                break;
        }
    }
}

// 0x44b900: tests that a vehicle is 4 units above the ground at least (the
// vehicles of the kinds 3, 14, 15, 23 and 24 are never).
int AboveGround(OBJECT *obj)
{
    int *kind = OBJ_FIELD(obj, int *, 0x34);
    int out;

    if (kind == 0)
        return 0;
    switch (kind[4]) {
    case 3:
    case 14:
    case 15:
    case 23:
    case 24:
        return 0;
    }
    return obj->pos.z - DropHeight(&obj->pos, obj, &out, 0) >= 0x40000;
}

// 0x44b980: puts a command into the queue.
void QueueVehMsg(VEHMSG *msg)
{
    AddVehMsg(msg);
}

// 0x44b9c0: gives the commands of the queue whose time has come to their
// vehicles (the AI state handles the command and can change the state).
void UpdateVehMsgs(void)
{
    VEHMSG *m;
    VEHAI *ai;
    int i;

    i = 0;
    if (g_VehQueue.count > 0) {
        m = g_VehQueue.msgs;
        do {
            *(float *)&m->unknown08 -= 0.016f;
            if (*(float *)&m->unknown08 <= 0.0f) {
                ai = &g_VehAIs[(unsigned short)m->vehicle];
                if (ai->obj) {
                    g_VehStates[ai->laststate].message(ai->obj, m);
                    if (ai->state != ai->laststate) {
                        g_VehStates[ai->laststate].leave(ai->obj);
                        g_VehStates[ai->state].enter(ai->obj);
                        ai->laststate = ai->state;
                    }
                }
                *m = g_VehQueue.msgs[g_VehQueue.count - 1];
                g_VehQueue.count--;
                i--;
                m--;
            }
            i++;
            m++;
        } while (i < g_VehQueue.count);
    }
}

// 0x44bab0: the save and the load of the state of a vehicle (the fourth
// function of its object type): its target (1), its place, its speed and
// its states (11), or its position only (12). The save writes the VEHAI
// fields +0x1dc and +0x1e0, the load sets +0x1f4 and +0x1f8.
// near: retail keeps ai of the load in the home slot of io.
int VehicleIO(OBJIO *io)
{
    OBJECT *obj = io->obj;
    int n;
    int c1, c2, c3, c4;
    PLACE pl;
    VECTOR v;
    int vx, vy, vz;

    switch (io->op) {
    case 1: {
        VEHAI *ai = VEHAI_OF(obj);

        if (!ai)
            return -1;
        if (obj->flags & 4)
            return -1;
        switch (io->kind) {
        case 1:
            IOWRITE(io, int, ai->target ? ai->target - g_Objects : -1);
            break;
        case 11:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            IOWRITE(io, char, (unsigned int)obj->yaw >> 24);
            IOWRITE(io, char, (unsigned int)obj->pitch >> 24);
            IOWRITE(io, char, (unsigned int)obj->roll >> 24);
            IOPACK(io, obj->vel.x);
            IOPACK(io, obj->vel.y);
            IOPACK(io, obj->vel.z);
            IOWRITE(io, char, (unsigned int)OBJ_FIELD(ai, int, 0x1dc) >> 24);
            IOWRITE(io, char, (unsigned int)OBJ_FIELD(ai, int, 0x1e0) >> 24);
            IOWRITE(io, char, (char)ai->laststate);
            IOWRITE(io, char, (char)ai->state);
            break;
        case 12:
            IOPACK(io, obj->pos.x - g_ServerCounts.a);
            IOPACK(io, obj->pos.y - g_ServerCounts.b);
            IOPACK(io, obj->pos.z - g_ServerCounts.c);
            break;
        default:
            return -1;
        }
        break;
    }
    case 2: {
        VEHAI *ai = VEHAI_OF(obj);

        switch (io->kind) {
        case 1:
            n = IOREAD(io, int);
            if (ai) {
                if (n == -1) {
                    ai->target = 0;
                    if (obj->info)
                        obj->info->target = 0;
                } else {
                    ai->target = &g_Objects[n];
                    if (obj->info)
                        obj->info->target = ai->target;
                }
            }
            break;
        case 11:
            pl.pos.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            pl.pos.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            pl.pos.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            pl.angle.x = IOREAD(io, char) << 24;
            pl.angle.y = IOREAD(io, char) << 24;
            pl.angle.z = IOREAD(io, char) << 24;
            vx = UnpackInt(IOREAD(io, short));
            vy = UnpackInt(IOREAD(io, short));
            vz = UnpackInt(IOREAD(io, short));
            c1 = IOREAD(io, char) << 24;
            c2 = IOREAD(io, char) << 24;
            c3 = IOREAD(io, char);
            c4 = IOREAD(io, char);
            if (!(obj->flags & 4)) {
                obj->flags &= ~2;
                if (ai) {
                    ai->place = pl;
                    OBJ_FIELD(ai, int, 0x1f4) = c1;
                    OBJ_FIELD(ai, int, 0x1f8) = c2;
                    ai->laststate = c3;
                    ai->state = c4;
                } else {
                    obj->place = pl;
                }
                obj->vel.z = vz;
                obj->vel.x = vx;
                obj->vel.y = vy;
            }
            break;
        case 12:
            v.x = UnpackInt(IOREAD(io, short)) + g_ClientCounts.a;
            v.y = UnpackInt(IOREAD(io, short)) + g_ClientCounts.b;
            v.z = UnpackInt(IOREAD(io, short)) + g_ClientCounts.c;
            if (!(obj->flags & 4)) {
                obj->flags &= ~2;
                if (ai)
                    ai->place.pos = v;
                else
                    obj->pos = v;
            }
            break;
        default:
            return -1;
        }
        break;
    }
    default:
        return -1;
    }
    return 0;
}

// 0x44c0f0: a vehicle fires its flares (FLARE; GROUND_FLARE for the
// vehicles of the kind 2) from its flare points.
void FireFlares(OBJECT *obj)
{
    int weapon;
    VEHAI *ai = VEHAI_OF(obj);
    VECTOR v;
    PLACE place;
    MATRIX m;
    VECTOR *p;
    int i;

    if (!ai)
        return;
    weapon = obj->weapondef;
    if (((int *)ai->def)[4] == 2) {
        if (!g_GroundFlareAmmo)
            g_GroundFlareAmmo = FindAmmoDef("GROUND_FLARE");
        obj->weapondef = g_GroundFlareAmmo;
    } else {
        if (!g_FlareAmmo)
            g_FlareAmmo = FindAmmoDef("FLARE");
        obj->weapondef = g_FlareAmmo;
    }
    place = obj->place;
    if (ai->numflares) {
        if (obj->unknown12c)
            PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&m, &obj->place);
        if (ai->flare >= ai->numflares)
            ai->flare = 0;
        for (i = ai->flare; i < ai->numflares; i++) {
            p = ai->flares[i];
            v.x = p->x;
            v.y = p->y;
            v.z = p->z;
            TransformPoint(&m, &v, &v);
            place.pos.x = v.x;
            place.pos.y = v.y;
            place.pos.z = v.z;
            ShotEffects(&place, obj, obj->weapondef);
        }
        ai->flare++;
        if (ai->flare >= ai->numflares)
            ai->flare = 0;
    } else
        ShotEffects(&place, obj, obj->weapondef);
    obj->weapondef = weapon;
}

// 0x44c2a0: the vehicles of the side of obj that are near it (100 units;
// the range that the callers give is not used)
// are alerted.
void AlertVehicles(OBJECT *obj, int range)
{
    OBJECT *o;
    VEHAI *ai;
    int dx;
    int dy;
    int dz;
    int n;
    int i;

    if (!VEHAI_OF(obj))
        return;
    n = g_NumObjectsB;
    for (i = 0, o = g_ObjectsB; i < n; i++, o++) {
        ai = VEHAI_OF(o);
        if (!o->used || !obj->info || o->side != obj->side || (o->flags & 4)
            || o->health <= 0 || o == obj || (o->flags & 1))
            continue;
        dx = o->pos.x - obj->pos.x;
        dy = o->pos.y - obj->pos.y;
        dz = o->pos.z - obj->pos.z;
        if (Distance(abs(dx), abs(dy), abs(dz)) <= 0x640000) {
            obj->info->unknown108 = 2;
            if (ai)
                ai->unknownbc = 2;
        }
    }
}
