// terrain.cpp -- the terrain map: the place of the map in the world, the
// points of the map (a table of 16 bytes each), the textures of the map,
// and the update functions of some objects of the map.
// Reconstructed for dfsrc from dfbhd.exe (0x46acb0..0x46e1a0). The name of
// the file is ours.

#include <stdlib.h>
#include "world.h"

// The opening of a door (0x18 bytes).
struct DOORANIM {
    int state;                                  // +0x00, 1 opening, 2 open, 3 closing, 0 closed
    int pos;                                    // +0x04, 0..0x10000
    int speed;                                  // +0x08
    int unknown0c;                              // +0x0c
    OBJECT *obj;                                // +0x10
    int door;                                   // +0x14
};

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
void DrawDoor(GMODEL *model, int unused, OBJECT *obj);       // 0x48d7d0 (effects.cpp)
MATRIX *DoorMatrices(MODEL *model, OBJECT *obj);             // 0x48d920 (effects.cpp)

int NearestMapPoint(int x, int y);
void MapToWorld(int unused, int *x, int *z);
void DoorPartRemote(OBJECT *obj, int door);                  // 0x4afea0
void Unknown46c4b0(OBJECT *obj);                             // 0x46c4b0

void FloatOnCarrier(OBJECT *obj);
void SinkObject(OBJECT *obj);
void DoorModelFns(OBJECT *obj);
void UpdateDoorAnim(DOORANIM *d);
void Unknown46d670(OBJECT *obj);
}

extern int g_Replay;                                         // 0x9f2190

// A point of the map (0x10 bytes).
struct MAPPOINT {
    int x;                                      // +0x00
    int y;                                      // +0x04
    int unknown08;                              // +0x08
    int id;                                     // +0x0c
};

int g_WorldX0;                                               // 0x95d5f8
int g_WorldZ0;                                               // 0x95d5fc
int g_MapX0;                                                 // 0x95d600
int g_MapZ0;                                                 // 0x95d604
int g_MapScale;                                              // 0x95d60c
MAPPOINT g_MapPoints[1024];                                  // 0x95d630
int g_NumMapPoints;                                          // 0x961630

// 0x46b950: the id of the point of the map that is nearest to (x, y)
// (nearer than 1000 squared), or 0.
int NearestMapPoint(int x, int y)
{
    int best;
    int id;
    int d;
    int dx;
    int dy;
    int i;

    best = 1000;
    id = 0;
    d = 0;
    for (i = 0; i < g_NumMapPoints; i++) {
        dx = abs(g_MapPoints[i].x - x);
        dy = abs(g_MapPoints[i].y - y);
        d = dy * dy + dx * dx;
        if (d < best) {
            best = d;
            id = g_MapPoints[i].id;
        }
    }
    return id;
}

// 0x46c190: a position of the map to the world (16.16).
void MapToWorld(int unused, int *x, int *z)
{
    int dx;
    int dz;

    dx = *x - g_MapX0;
    dz = g_MapZ0 - *z;
    dx = FixedMul(dx, g_MapScale);
    dz = FixedMul(dz, g_MapScale);
    *x = (dx << 16) + g_WorldX0;
    *z = (dz << 16) + g_WorldZ0;
}

// 0x46d3e0: an object that floats with the object at OBJECT+0x170: its
// height and its roll from the height.
void FloatOnCarrier(OBJECT *obj)
{
    OBJECT *p;
    int s;
    int c;

    p = FIELD(obj, 0x170, OBJECT *);
    obj->vel.x = 0;
    obj->vel.y = 0;
    obj->vel.z = 0;
    obj->holder = 0;
    if (p) {
        obj->vel.y = p->vel.y;
        obj->pos.y += p->vel.y;
    }
    SinCos2(obj->pos.y << 11, &s, &c);
    obj->roll = c * 4;
}

// 0x46d520: an object that sinks: its pitch grows with its time
// (OBJECT+0x218), then it goes down faster; under -16 it ends.
void SinkObject(OBJECT *obj)
{
    int t;

    t = obj->delay * 300;
    if (t > 0x10000) {
        obj->pitch = 0x40000000;
        obj->pos.z -= 0xc00;
    } else {
        obj->pitch = t << 14;
        obj->pos.z -= 0x400;
    }
    if (obj->pos.z < -0x100000)
        obj->delay = 0xfffffff;
}

// 0x46d580: the model of obj is drawn as an object with doors.
void DoorModelFns(OBJECT *obj)
{
    MODEL *m;

    m = obj->def->model;
    if (m) {
        FIELD(m, 0x70, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x74, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x78, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x7c, MODELDRAWFN) = DrawDoor;
        FIELD(obj->def->model, 0x80, MODELMATRIXFN2) = DoorMatrices;
    }
}

// 0x46d5e0: the opening and the closing of a door; the server is told
// of the end.
void UpdateDoorAnim(DOORANIM *d)
{
    if (d->state == 1) {
        d->pos += d->speed;
        if (d->pos >= 0x10000) {
            d->pos = 0x10000;
            d->state = 2;
            if (g_Replay)
                DoorPartRemote(d->obj, d->door);
        }
    } else if (d->state == 3) {
        d->pos -= d->speed;
        if (d->pos <= 0) {
            d->pos = 0;
            d->state = 0;
            if (g_Replay)
                DoorPartRemote(d->obj, d->door);
        }
    }
}

// 0x46d670
void Unknown46d670(OBJECT *obj)
{
    int t;
    OBJECT *target;

    target = obj->info->target;
    if (!(obj->flags & 4)) {
        if (!g_Replay) {
            Unknown46c4b0(obj);
            return;
        }
        if (obj->unknown18c) {
            if (target) {
                Unknown46c4b0(obj);
                return;
            }
            Unknown46c4b0(obj);
            if (!obj->holder) {
                t = -obj->turning;
                obj->turning = t;
                obj->wantyaw = t + obj->unknown18c;
                obj->state = obj->unknown190;
            }
        }
    }
}
