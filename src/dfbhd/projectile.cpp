// projectile.cpp -- the objects that the weapons throw and put down: the
// flares of the aircraft and of the ground ("aflr", "gflr"), the grenades
// ("nade"), the rockets ("rock"), the satchel charges ("schl") and the
// claymores ("clym"), and the rounds in flight.
// Reconstructed for dfsrc from dfbhd.exe (0x4cf140..0x4d2200; the
// `wingmenu.cpp` row of the first map, which is not a menu). The name of
// the file is ours. The boundaries are not proven: no `.bss` and no
// literal of its own; its only `.data` (0x6431f8) comes before that of
// `arty.cpp` (0x643200), thus the two can be one object.

#define PARTICLE_API
#include "dfint.h"
#include "object.h"
#include "objtype.h"
#include <math.h>
#include "weapon.h"
#include "ammodef.h"
#include "world.h"
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "sky.h"
#include "player.h"
#include "session.h"

void AflrInit(OBJECT *obj, int event, int arg);
void NadeInit(OBJECT *obj, int event, int arg);
void ClymInit(OBJECT *obj, int event, int arg);
void SchlInit(OBJECT *obj, int event, int arg);
int ClymFn(OBJECT *obj, int event, int arg);
void GflrInit(OBJECT *obj, int event, int arg);
void RockInit(OBJECT *obj, int event, int arg);
void RoktInit(OBJECT *obj, int event, int arg);
void SchlUpdate(OBJECT *obj, int event, int arg);

extern "C" {
void RoundUpdate(OBJECT *obj);
void FireCharges(OBJECT *owner);
void RemoveSatchels(OBJECT *owner);
TRACK *TrackObject(OBJECT *obj, TRACK *t, int arg);          // 0x4941d0 (glass.cpp)
int FireShot(struct ROUNDREQ *req);                     // 0x48e2c0 (rounds.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0 (srvgame.cpp)
int RayModels(OBJECT *objs, int count, HITRAY2 *ray, int flags); // 0x48f6c0 (rounds.cpp)
VECTOR *RoundRicochet(VECTOR *out, OBJECT *obj, HITRAY2 *ray, OBJECT *model); // 0x48eed0 (rounds.cpp)
void InitObject(OBJECT *obj);                                // 0x466ee0
void SetupObject(OBJECT *obj);                             // 0x415740 (items.cpp)
void RideCarrier2(OBJECT *obj);                             // 0x46d010 (terrain.cpp): one argument
#define RIDECARRIER2 ((void (*)(OBJECT *, int, int))RideCarrier2) // as the function of an object (+0x224)
void MsgRound(int from, struct MSGROUND *msg);
int EnemyInView(OBJECT *obj, int range, unsigned int fov);   // 0x43de50 (dlgitems.cpp)
}

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern AMMODEF *g_Claymore;                                  // 0xa05350 (weapon.cpp)
extern AMMODEF *g_Satchel;                                   // 0xa1150c (weapon.cpp)
extern AMMODEF *g_SatchelBoom;                               // 0xa05348 (weapon.cpp)
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT g_Rounds[512];                                 // 0x983970 (rounds.cpp)
extern AMMODEF *g_ClaymoreShrapnel;                          // 0xa05354 (weapon.cpp)
extern AMMODEF *g_ClaymoreKillZone;                          // 0xa05358 (weapon.cpp)

void ClymUpdate(OBJECT *obj, int event, int arg);

// A round that is made (0x2c bytes; client.h's SHOTREQ, mapfile.cpp).
struct ROUNDREQ {
    PLACE *pl;                                  // +0x00
    OBJECT *obj;                                // +0x04
    int id;                                     // +0x08
    int def;                                    // +0x0c
    int bar;                                    // +0x10
    char c;                                     // +0x14
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    int d;                                      // +0x28
};

// The blast of a satchel charge at obj: its round and its effect.
inline void SatchelBlast(OBJECT *obj)
{
    ROUNDREQ r;
    IMPACT imp;

    memset(&r, 0, sizeof(r));
    r.pl = &obj->place;
    r.obj = OBJPTR(obj, 0x134);
    r.id = g_SatchelBoom - g_AmmoDefs;
    r.def = 0;
    r.bar = 0;
    r.c = 0;
    r.unknown18 = FIELD(obj, 0x15e, unsigned short);
    r.unknown1c = 0;
    r.unknown20 = 0;
    r.unknown24 = 0;
    r.d = 0;
    FireShot(&r);
    imp.unknown00 = 0;
    imp.unknown04 = 0;
    imp.pos = obj->pos;
    imp.flags = 0xc0000200;
    imp.unknown18 = (DFINT)obj;
    AmmoEffect(g_SatchelBoom, 4, &imp);
}

// A round of def from obj (as the one of SatchelBlast).
inline void ChargeRound(OBJECT *obj, AMMODEF *def, int id)
{
    ROUNDREQ r;

    memset(&r, 0, sizeof(r));
    r.pl = &obj->place;
    r.obj = OBJPTR(obj, 0x134);
    r.id = def - g_AmmoDefs;
    r.def = 0;
    r.bar = 0;
    r.c = 0;
    r.unknown18 = id;
    r.unknown1c = 0;
    r.unknown20 = 0;
    r.unknown24 = 0;
    r.d = 0;
    FireShot(&r);
}

// The blast of a claymore at obj: its two rounds and its effect.
inline void ClaymoreBlast(OBJECT *obj)
{
    IMPACT imp;
    int id;

    id = FIELD(obj, 0x15e, unsigned short);
    ChargeRound(obj, g_ClaymoreShrapnel, id);
    ChargeRound(obj, g_ClaymoreKillZone, id);
    imp.unknown00 = 0;
    imp.unknown04 = 0;
    imp.pos = obj->pos;
    imp.flags = 0xc0000200;
    imp.unknown18 = (DFINT)obj;
    AmmoEffect(g_ClaymoreKillZone, 4, &imp);
}

int g_FlareSide = -1;                                        // 0x6431f8

// 0x4cf140: the start of a flare of an aircraft: it leaves the aircraft
// (OBJECT+0x134) to its left or to its right in turn.
// near: the registers of the arguments of GroundHeight (edx, eax; retail
// eax, ecx).
void AflrInit(OBJECT *obj, int event, int arg)
{
    VECTOR v;
    MATRIX m;
    MATRIX turn;
    int t;
    int s;

    if (OBJPTR(obj, 0x134)) {
        v.x = 0;
        v.y = 0x79eb;
        v.z = 0x1a21;
        if (--g_FlareSide & 1)
            v.y = -0x79eb;
        PlaceMatrix(&m, &OBJPTR(obj, 0x134)->place);
        t = ((g_Frame & ~7) << 5 | g_Frame & 0xfff) << 19;
        if (!t)
            t = 1;
        s = t / abs(t);
        if (t > 0x16c16c0)
            t = 0x16c16c0;
        // the turn is not used (docs/RETAIL_BUGS.md)
        RotateMatrix(&turn, s * t, 0, 0);
        TransformDir(&m, &v, &v);
        obj->motion[0] = OBJPTR(obj, 0x134)->motion[0] + v.x;
        obj->motion[1] = OBJPTR(obj, 0x134)->motion[1] + v.y;
        OBJSHORT(obj, 0x146) = DEFSHORT(obj->def, 0x156);
        obj->used = -1;
    } else {
        obj->motion[0] = 0;
        obj->motion[1] = 0;
        obj->motion[2] = -0x538;
    }
    int y = obj->pos.y;                 // retail loads y before x
    int x = obj->pos.x;
    obj->aim.z = GroundHeight(x, y);
}

// 0x4cf260: the start of a grenade: its spin.
void NadeInit(OBJECT *obj, int event, int arg)
{
    obj->motion[3] = 0xb60b60;
    obj->motion[4] = 0xb60b60;
    obj->motion[5] = 0xb60b60;
}

// 0x4cf280: the start of a claymore: it does not spin, and it is armed.
void ClymInit(OBJECT *obj, int event, int arg)
{
    obj->motion[3] = 0;
    obj->motion[4] = 0;
    obj->motion[5] = 0;
    OBJFIELD(obj, 0x174) = 1;
}

// 0x4cf2a0: the start of a satchel charge: its spin.
void SchlInit(OBJECT *obj, int event, int arg)
{
    obj->motion[3] = 0xb60b60;
    obj->motion[4] = 0xb60b60;
    obj->motion[5] = 0xb60b60;
}

extern "C" {
int DropHeight(VECTOR *pos, OBJECT *obj, OBJECT **carrier, int c); // 0x472290 (bms.cpp)
int TerrainTypeAt(int x, int y);                             // 0x5406c0 (polytrnmp.cpp)
void NadeMove(OBJECT *obj, int event, int arg);
void RockMove(OBJECT *obj, int event, int arg);
int RayWorld(HITRAY2 *ray, int flags);                       // 0x48f1f0 (rounds.cpp)
void RoundHitObject(OBJECT *r, int x, int y, int z, char *hit, char *res, int *out); // 0x491490 (glass.cpp)
}
extern OBJECT *g_Objects2;                                   // 0x715908
extern int g_NumObjects2;                                    // 0x683f14
extern "C" {
void RayEnd(OBJECT *obj, VECTOR *from, VECTOR *to);           // 0x4c3a30 (scan.cpp)
OBJECT *SpawnObject(OBJECT *tmpl);                           // 0x43c930 (savegame.cpp)
void FinishObject(OBJECT *obj);                              // 0x4a8230
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0 (server.cpp)
void SchlMove(OBJECT *obj, int event, int arg);
void ClymMove(OBJECT *obj, int event, int arg);
}
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)

int SlideOnCarrier(OBJECT *obj, int turn);
struct MSGROUND;

// 0x4cf2c0 ("nade" in mapfile.cpp's g_MapObjFns): the flight of a
// grenade: the drag of its ammunition (AMMODEF+0x1c) and of the water,
// the gravity, the bounces on the ground (with the sound of the terrain)
// and on the models (RayModels, RoundRicochet), its rest on the ground or
// on a carrier, and the sound of its fuse (AMMODEF+0x0c).
// near: as RockMove (the same body without RoundHitObject): retail keeps
// speed only in memory and the address of obj->aim in ebx with a slot;
// ours keeps speed in edi. Wave 6 applied the same changes as in RockMove
// (the hit point VECTOR, `best -= 0x800`, the switch cases 1 and 2, the
// gravity form, the two random turns computed before the two additions).
// A structure copy for v is worse here; the pointer local is better.
void NadeMove(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    OBJECT *carrier;
    OBJECT *hit;
    int bounce;
    int speed;
    int kind;
    int ground;
    int which;
    int best;
    int inv;
    int x, y;
    VECTOR *aim;
    VECTOR v;
    VECTOR p;
    HITRAY2 ray;
    IMPACT imp;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    carrier = 0;
    hit = 0;
    bounce = 0;
    if (obj->vel.x) {
        obj->vel.x = FixedMul(a->unknown1c, obj->vel.x);
        obj->pos.x += obj->vel.x;
    }
    if (obj->vel.y) {
        obj->vel.y = FixedMul(a->unknown1c, obj->vel.y);
        obj->pos.y += obj->vel.y;
    }
    if (obj->pos.z <= g_Sky.water)
        obj->vel.z -= 0x37;
    else
        obj->vel.z -= 0xa7;
    obj->pos.z += obj->vel.z;
    obj->yaw += obj->motion[3];
    obj->pitch += obj->motion[4];
    speed = VecLength(obj->vel.x, obj->vel.y, 0);
    if (speed < 0x800)
        speed = 0;
    if (obj->pos.z <= g_Sky.water && obj->aim.z > g_Sky.water) {
        imp.unknown00 = 0;
        imp.unknown04 = 0;
        imp.pos = obj->pos;
        imp.flags = 0xc0000000;
        imp.unknown18 = (DFINT)obj;
        AmmoEffect(a, 11, &imp);
    }
    if (obj->pos.z <= g_Sky.water) {
        obj->motion[3] = FixedMul(0xfae1, obj->motion[3]);
        obj->motion[4] = FixedMul(0xfae1, obj->motion[4]);
        obj->motion[5] = FixedMul(0xfae1, obj->motion[5]);
        obj->vel.x = FixedMul(0xf0a3, obj->vel.x);
        obj->vel.y = FixedMul(0xf0a3, obj->vel.y);
        obj->vel.z = FixedMul(0xf0a3, obj->vel.z);
    }
    if (!(OBJFIELD(obj, 0xd8) & 0x200) && !(obj->flags & 0x10)
        && obj->pos.z < (ground = GroundHeight(obj->pos.x, obj->pos.y))) {
        obj->pos.z = ground;
        obj->motion[3] = FixedMul(0xcccc, obj->motion[3]);
        obj->motion[4] = FixedMul(0xcccc, obj->motion[4]);
        obj->motion[5] = FixedMul(0xcccc, obj->motion[5]);
        obj->vel.x = FixedMul(0xcccc, obj->vel.x);
        obj->vel.y = FixedMul(0xcccc, obj->vel.y);
        if (speed) {
            obj->vel.z = FixedMul(-0x3333, obj->vel.z);
            bounce = 1;
            FIELD(obj, 0x125, char)++;
            kind = TerrainTypeAt(obj->pos.x, obj->pos.y);
            x = (rand() % 10 - 5) * 0xb60b60;
            y = (rand() % 10 - 5) * 0xb60b60;
            obj->motion[3] += x;
            obj->motion[4] += y;
        } else {
            obj->motion[4] = 0;
            obj->motion[5] = 0;
            obj->motion[3] = 0;
            obj->roll = 0x3fffffc0;
            obj->pitch = 0;
        }
    }
    if (obj->carrier)
        RideCarrier2(obj);
    aim = &obj->aim;
    v.x = aim->x;
    v.y = aim->y;
    v.z = aim->z + 0x2000;
    ground = DropHeight(&v, obj, &carrier, obj->flags & 0x10);
    if (speed) {
        inv = FixedDiv(0x10000, speed);
        v.x = FixedMul(obj->vel.x, inv);
        v.y = FixedMul(obj->vel.y, inv);
        v.z = FixedMul(obj->vel.z, inv);
        memset(&ray, 0, sizeof(ray));
        ray.start = obj->aim;
        ray.end = obj->pos;
        ray.from = OBJPTR(obj, 0x134);
        ray.dir = v;
        ray.unknown28 = a->unknown00;
        ray.len = speed;
        if (ray.start.x < ray.end.x) {
            ray.min.x = ray.start.x;
            ray.max.x = ray.end.x;
        } else {
            ray.min.x = ray.end.x;
            ray.max.x = ray.start.x;
        }
        if (ray.start.y < ray.end.y) {
            ray.min.y = ray.start.y;
            ray.max.y = ray.end.y;
        } else {
            ray.min.y = ray.end.y;
            ray.max.y = ray.start.y;
        }
        if (ray.start.z < ray.end.z) {
            ray.min.z = ray.start.z;
            ray.max.z = ray.end.z;
        } else {
            ray.min.z = ray.end.z;
            ray.max.z = ray.start.z;
        }
        best = speed;
        which = -1;
        if (!RayModels(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < best) {
            best = ray.t;
            hit = &g_Objects2[ray.index];
            which = 1;
        }
        if (!RayModels(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < best) {
            best = ray.t;
            hit = &g_ObjectsB[ray.index];
            which = 2;
        } else if (which == -1)
            goto nohit;
        if (best > 0x800)
            best -= 0x800;
        else
            best = 0;
        p.x = FixedMul(best, v.x) + aim->x;
        p.y = FixedMul(best, v.y) + obj->aim.y;
        p.z = FixedMul(best, v.z) + obj->aim.z;
        if (which && hit) {
            RoundRicochet(&v, obj, &ray, hit);
            FIELD(obj, 0x125, char)++;
        }
        switch (which) {
        case 1:
        case 2:
            kind = ray.unknown58;
            break;
        case 3:
            kind = hit == g_PlayerState.player ? -2 : 19;
            break;
        case 4:
            kind = 7;
            break;
        default:
            kind = ray.unknown58;
            break;
        }
        obj->pos.x = p.x;
        obj->pos.y = p.y;
        obj->pos.z = p.z;
    } else {
nohit:
        if (!bounce)
            goto rest;
    }
    imp.unknown00 = 0;
    imp.unknown04 = (DFINT)hit;
    imp.pos = obj->pos;
    imp.flags = FIELD(obj, 0x125, char) > 5 ? 0x400 : 0x80000400;
    imp.unknown18 = (DFINT)obj;
    if (kind)
        AmmoEffect(a, kind + 4, &imp);
rest:
    if (obj->pos.z < ground && obj->vel.z < 0) {
        obj->pos.z = ground;
        obj->carrier = carrier;
        if (carrier) {
            obj->motion[4] = 0;
            obj->motion[3] = 0;
            obj->roll = 0x3fffffc0;
            obj->vel.z = 0;
            obj->vel.x = FixedMul(0xcccc, obj->vel.x);
            obj->vel.y = FixedMul(0xcccc, obj->vel.y);
        }
    }
    if (obj->delay == 2)
        OBJFIELD(obj, 0xd8) |= 0x4000;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    if (a->unknown0c && obj->anim - obj->delay == a->unknown0c) {
        imp.unknown00 = 0;
        imp.unknown04 = 0;
        imp.pos = obj->pos;
        imp.flags = 0xc0000000;
        imp.unknown18 = (DFINT)obj;
        AmmoEffect(a, 4, &imp);
    }
    FIELD(obj, 0x54, PLACE) = obj->place;
}

// 0x4cfa80 ("rock" in mapfile.cpp's g_MapObjFns): the flight of a rock
// (as NadeMove): it slows more in the water, and it also hits the world
// (RayWorld with AMMODEF+0x24) and the objects (RoundHitObject).
// near: retail keeps a in edi (with the slot -0x18, stored at the start
// and loaded again after each block that uses edi for another value) and
// speed only in memory (-0xc); ours keeps speed in edi and a only in
// memory. The first difference is `lea (%ecx,%eax,4),%edi` (ours: ecx).
// The other differences follow from it (the scratch registers, the slots).
// Retail also has the address of obj->aim in the slot -0x4 (`lea
// 0x54(%esi),%eax; mov %eax,-0x4`) and reads the x of the hit point
// through it (`add (%ecx),%eax`); a pointer local for it takes ebx and is
// worse. Wave 6 found from retail: the hit point is a VECTOR below the ray
// (its x in memory, y and z in registers), the distance is `best` itself
// (`sub $0x800`), the switch has the cases 1 and 2 (a jump table), the
// gravity is `vel.z -= k` (`add $-k`), v is a structure copy of the aim.
// Tried for the register of a (no change): the test of the speed in the
// assignment, a second local for the length, the order of the
// declarations, member assignments for v (worse). Retail also has
// `incb 0x125(%esi)` at the bounce (ours: load, inc, store) and keeps
// v.x in ebx after the first FixedMul of the ray direction.
void RockMove(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    OBJECT *carrier;
    OBJECT *hit;
    int bounce;
    int speed;
    int kind;
    int ground;
    int which;
    int best;
    int inv;
    int x, y;
    VECTOR v;
    VECTOR p;
    HITRAY2 ray;
    IMPACT imp;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    carrier = 0;
    hit = 0;
    bounce = 0;
    if (obj->vel.x) {
        obj->vel.x = FixedMul(a->unknown1c, obj->vel.x);
        obj->pos.x += obj->vel.x;
    }
    if (obj->vel.y) {
        obj->vel.y = FixedMul(a->unknown1c, obj->vel.y);
        obj->pos.y += obj->vel.y;
    }
    if (obj->pos.z <= g_Sky.water)
        obj->vel.z -= 0x37;
    else
        obj->vel.z -= 0xa7;
    obj->pos.z += obj->vel.z;
    obj->yaw += obj->motion[3];
    obj->pitch += obj->motion[4];
    speed = VecLength(obj->vel.x, obj->vel.y, 0);
    if (speed < 0x800)
        speed = 0;
    if (obj->pos.z <= g_Sky.water && obj->aim.z > g_Sky.water) {
        imp.unknown00 = 0;
        imp.unknown04 = 0;
        imp.pos = obj->pos;
        imp.flags = 0xc0000000;
        imp.unknown18 = (DFINT)obj;
        AmmoEffect(a, 11, &imp);
        obj->motion[3] = FixedMul(0x3333, obj->motion[3]);
        obj->motion[4] = FixedMul(0x3333, obj->motion[4]);
        obj->motion[5] = FixedMul(0x3333, obj->motion[5]);
        obj->vel.x = FixedMul(0x3333, obj->vel.x);
        obj->vel.y = FixedMul(0x3333, obj->vel.y);
        obj->vel.z = FixedMul(0x3333, obj->vel.z);
    }
    if (!(OBJFIELD(obj, 0xd8) & 0x200) && !(obj->flags & 0x10)
        && obj->pos.z < (ground = GroundHeight(obj->pos.x, obj->pos.y))) {
        obj->pos.z = ground;
        obj->motion[3] = FixedMul(0xcccc, obj->motion[3]);
        obj->motion[4] = FixedMul(0xcccc, obj->motion[4]);
        obj->motion[5] = FixedMul(0xcccc, obj->motion[5]);
        obj->vel.x = FixedMul(0xcccc, obj->vel.x);
        obj->vel.y = FixedMul(0xcccc, obj->vel.y);
        if (speed) {
            obj->vel.z = FixedMul(-0x3333, obj->vel.z);
            bounce = 1;
            FIELD(obj, 0x125, char)++;
            kind = TerrainTypeAt(obj->pos.x, obj->pos.y);
            x = (rand() % 10 - 5) * 0xb60b60;
            y = (rand() % 10 - 5) * 0xb60b60;
            obj->motion[3] += x;
            obj->motion[4] += y;
        } else {
            obj->motion[4] = 0;
            obj->motion[5] = 0;
            obj->motion[3] = 0;
            obj->roll = 0x3fffffc0;
            obj->pitch = 0;
        }
    }
    if (obj->carrier)
        RideCarrier2(obj);
    v = obj->aim;
    v.z += 0x2000;
    ground = DropHeight(&v, obj, &carrier, obj->flags & 0x10);
    if (speed) {
        inv = FixedDiv(0x10000, speed);
        v.x = FixedMul(obj->vel.x, inv);
        v.y = FixedMul(obj->vel.y, inv);
        v.z = FixedMul(obj->vel.z, inv);
        memset(&ray, 0, sizeof(ray));
        ray.start = obj->aim;
        ray.end = obj->pos;
        ray.from = OBJPTR(obj, 0x134);
        ray.dir = v;
        ray.unknown28 = a->unknown00;
        ray.len = speed;
        if (ray.start.x < ray.end.x) {
            ray.min.x = ray.start.x;
            ray.max.x = ray.end.x;
        } else {
            ray.min.x = ray.end.x;
            ray.max.x = ray.start.x;
        }
        if (ray.start.y < ray.end.y) {
            ray.min.y = ray.start.y;
            ray.max.y = ray.end.y;
        } else {
            ray.min.y = ray.end.y;
            ray.max.y = ray.start.y;
        }
        if (ray.start.z < ray.end.z) {
            ray.min.z = ray.start.z;
            ray.max.z = ray.end.z;
        } else {
            ray.min.z = ray.end.z;
            ray.max.z = ray.start.z;
        }
        best = speed;
        which = -1;
        if (!RayModels(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < best) {
            best = ray.t;
            hit = &g_Objects2[ray.index];
            which = 1;
        }
        if (!RayModels(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < best) {
            best = ray.t;
            hit = &g_ObjectsB[ray.index];
            which = 2;
        }
        if (!RayWorld(&ray, a->unknown24) && ray.t < best) {
            best = ray.t;
            hit = &g_Objects[ray.index];
            which = 3;
        } else if (which == -1)
            goto nohit;
        if (best > 0x800)
            best -= 0x800;
        else
            best = 0;
        p.x = FixedMul(best, v.x) + obj->aim.x;
        p.y = FixedMul(best, v.y) + obj->aim.y;
        p.z = FixedMul(best, v.z) + obj->aim.z;
        if (which && hit) {
            RoundRicochet(&v, obj, &ray, hit);
            FIELD(obj, 0x125, char)++;
        }
        switch (which) {
        case 1:
        case 2:
            kind = ray.unknown58;
            break;
        case 3:
            kind = hit == g_PlayerState.player ? -2 : 19;
            RoundHitObject(obj, p.x, p.y, p.z, (char *)&ray, (char *)&ray, 0);
            break;
        case 4:
            kind = 7;
            break;
        default:
            kind = ray.unknown58;
            break;
        }
        obj->pos.x = p.x;
        obj->pos.y = p.y;
        obj->pos.z = p.z;
    } else {
nohit:
        if (!bounce)
            goto rest;
    }
    imp.unknown00 = 0;
    imp.unknown04 = (DFINT)hit;
    imp.pos = obj->pos;
    imp.flags = FIELD(obj, 0x125, char) > 5 ? 0x400 : 0x80000400;
    imp.unknown18 = (DFINT)obj;
    if (kind)
        AmmoEffect(a, kind + 4, &imp);
rest:
    if (obj->pos.z < ground && obj->vel.z < 0) {
        obj->pos.z = ground;
        obj->carrier = carrier;
        if (carrier) {
            obj->motion[4] = 0;
            obj->motion[3] = 0;
            obj->roll = 0x3fffffc0;
            obj->vel.z = 0;
            obj->vel.x = FixedMul(0xcccc, obj->vel.x);
            obj->vel.y = FixedMul(0xcccc, obj->vel.y);
        }
    }
    if (obj->delay == 2)
        OBJFIELD(obj, 0xd8) |= 0x4000;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    if (a->unknown0c && obj->anim - obj->delay == a->unknown0c) {
        imp.unknown00 = 0;
        imp.unknown04 = 0;
        imp.pos = obj->pos;
        imp.flags = 0xc0000000;
        imp.unknown18 = (DFINT)obj;
        AmmoEffect(a, 4, &imp);
    }
    FIELD(obj, 0x54, PLACE) = obj->place;
}

// 0x4d0290: the frame of a satchel charge: it goes off (the server: when
// it is destroyed; else at the event 4).
void SchlUpdate(OBJECT *obj, int event, int arg)
{
    if (!g_IsHost) {
        if (event == 4) {
            SatchelBlast(obj);
            FreeObject(obj);
        }
    } else if (obj->health <= 0) {
        SatchelBlast(obj);
        if (g_Multiplayer)
            Destroyed(obj, 0);
        FreeObject(obj);
    }
}

// 0x4d0440: the frame of a claymore: it goes off (the server: when it is
// destroyed or an enemy is in its range and view; else at the event 4).
void ClymUpdate(OBJECT *obj, int event, int arg)
{
    AMMODEF *def;
    int seen;

    seen = 0;
    def = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    if (!g_IsHost) {
        if (event == 4) {
            ClaymoreBlast(obj);
            FreeObject(obj);
        }
    } else {
        if (EnemyInView(obj, def->unknown44, def->unknown4c))
            seen = 1;
        if (obj->health <= 0 || seen) {
            ClaymoreBlast(obj);
            if (g_Multiplayer)
                Destroyed(obj, 0);
            FreeObject(obj);
        }
    }
}

// 0x4d06f0
int ClymFn(OBJECT *obj, int event, int arg)
{
    if (!arg)
        OBJFIELD(obj, 0x174) = 1;
    return 0;
}

// The dot product of a and b (16.16, in 64 bits; as bms.cpp's).
#pragma warning(disable: 4035)
inline int FixedDot(VECTOR *a, VECTOR *b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a->x, b->x, a->y, b->y, a->z, b->z, 16, 0);
#else
    __asm {
        mov esi, a
        mov edi, b
        mov eax, [esi]
        imul dword ptr [edi]
        mov ebx, eax
        mov eax, [esi + 4]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        mov eax, [esi + 8]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
#endif
}

// Message 86 of the server (dcb.cpp's table): a round that the weapon of
// an object throws or puts down (a grenade, a satchel charge, a claymore).
// The objects are numbers in g_Objects from 1.
struct MSGROUND {
    unsigned short used;                        // +0x00
    unsigned short owner;                       // +0x02
    unsigned short type;                        // +0x04
    unsigned short type2;                       // +0x06: the type for the other side
    unsigned short obj;                         // +0x08
    unsigned short holder;                      // +0x0a
    VECTOR pos;                                 // +0x0c
    unsigned short angle[3];                    // +0x18
};

// The place of obj from the message: its matrix, and it does not move.
inline void SetRoundPlace(OBJECT *obj, MSGROUND *m)
{
    obj->pos = m->pos;
    obj->angle.x = m->angle[0] << 16;
    obj->angle.y = m->angle[1] << 16;
    obj->angle.z = m->angle[2] << 16;
    *(PLACE *)&obj->aim = obj->place;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    obj->motion[0] = 0;
    obj->motion[1] = 0;
    obj->motion[2] = 0;
}

// 0x4d0710 ("clym" in mapfile.cpp's g_MapObjFns): the flight of a
// claymore (as SchlMove): it keeps its yaw on a model and stands upright;
// the water halves its speed.
// near: written from the Ghidra draft, not compared in detail.
void ClymMove(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    OBJECT *hit;
    OBJECT *o;
    OBJECT *p;
    OBJECT *oldest;
    int floor;
    int ground;
    int bounce;
    int kind;
    int dz;
    int speed;
    int inv;
    int best;
    int which;
    int z0;
    int g;
    int d;
    int len;
    int ammo;
    int n;
    int min;
    int i;
    VECTOR from;
    VECTOR to;
    VECTOR nv;
    VECTOR tmp;
    HITRAY2 ray;
    IMPACT imp;
    MSGROUND m;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    floor = 0;
    ground = 0;
    hit = 0;
    bounce = 0;
    if (obj->vel.x) {
        obj->vel.x = FixedMul(a->unknown1c, obj->vel.x);
        obj->pos.x += obj->vel.x;
        if (abs(obj->vel.x) < 0x100)
            obj->vel.x = 0;
    }
    if (obj->vel.y) {
        obj->vel.y = FixedMul(a->unknown1c, obj->vel.y);
        obj->pos.y += obj->vel.y;
        if (abs(obj->vel.y) < 0x100)
            obj->vel.y = 0;
    }
    if (obj->carrier)
        SlideOnCarrier(obj, 0);
    dz = obj->vel.z - 0xa7;
    obj->vel.z = dz;
    obj->pos.z += dz;
    obj->yaw -= obj->motion[3];
    obj->pitch = 0;
    if (dz < 1) {
        from = obj->aim;
        to.x = from.x;
        to.y = from.y;
        to.z = from.z - 0x50000;
        RayEnd(obj, &from, &to);
        floor = to.z;
    }
    if (obj->pos.z <= g_Sky.water) {
        if (obj->aim.z > g_Sky.water) {
            imp.unknown00 = 0;
            imp.unknown04 = 0;
            imp.pos = obj->pos;
            imp.flags = 0xc0000000;
            imp.unknown18 = (DFINT)obj;
            AmmoEffect(a, 11, &imp);
        }
        if (obj->pos.z <= g_Sky.water) {
            obj->vel.x = FixedMul(obj->vel.x, 0x8000);
            obj->vel.y = FixedMul(obj->vel.y, 0x8000);
            if (obj->vel.z < -0xa7)
                obj->vel.z = FixedMul(obj->vel.z, 0x8000);
        }
    }
    speed = VecLength(obj->vel.x, obj->vel.y, obj->vel.z);
    if (speed < 0x100)
        speed = 0;
    if (!(OBJFIELD(obj, 0xd8) & 0x200) && !(obj->flags & 0x10)) {
        g = GroundHeight(obj->pos.x, obj->pos.y);
        ground = g;
        floor = g;
        if (obj->pos.z < g) {
            kind = TerrainTypeAt(obj->pos.x, obj->pos.y);
            obj->pos.z = g;
            obj->vel.x = 0;
            obj->vel.y = 0;
            obj->vel.z = 0;
            obj->carrier = 0;
            speed = 0;
            FIELD(obj, 0x125, char)++;
            bounce = 1;
        }
    }
    if (obj->carrier)
        RideCarrier2(obj);
    if (!speed) {
nohit:
        if (!bounce)
            goto rest;
    } else {
        inv = FixedDiv(0x10000, speed);
        nv.x = FixedMul(obj->vel.x, inv);
        nv.y = FixedMul(obj->vel.y, inv);
        nv.z = FixedMul(obj->vel.z, inv);
        memset(&ray, 0, sizeof(ray));
        ray.start = obj->aim;
        ray.end = obj->pos;
        ray.from = OBJPTR(obj, 0x134);
        ray.dir = nv;
        ray.len = speed;
        if (ray.start.x < ray.end.x) {
            ray.min.x = ray.start.x;
            ray.max.x = ray.end.x;
        } else {
            ray.min.x = ray.end.x;
            ray.max.x = ray.start.x;
        }
        if (ray.start.y < ray.end.y) {
            ray.min.y = ray.start.y;
            ray.max.y = ray.end.y;
        } else {
            ray.min.y = ray.end.y;
            ray.max.y = ray.start.y;
        }
        if (ray.start.z < ray.end.z) {
            ray.min.z = ray.start.z;
            ray.max.z = ray.end.z;
        } else {
            ray.min.z = ray.end.z;
            ray.max.z = ray.start.z;
        }
        which = -1;
        best = speed;
        if (!RayModels(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < best) {
            best = ray.t;
            which = 1;
            hit = &g_Objects2[ray.index];
        }
        if (!RayModels(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < best) {
            which = 2;
            hit = &g_ObjectsB[ray.index];
        } else if (which == -1)
            goto nohit;
        to = obj->aim;
        if (which && hit) {
            nv = *RoundRicochet(&tmp, obj, &ray, hit);
            len = ISqrt(FixedMul(nv.y, nv.y) + FixedMul(nv.x, nv.x));
            obj->roll = 0;
            obj->motion[4] = 0;
            obj->motion[3] = 0;
        }
        switch (which) {
        case 4:
            kind = 7;
            break;
        default:
            kind = ray.unknown58;
            break;
        }
        obj->pos = to;
        obj->carrier = hit;
        FIELD(obj, 0x125, char)++;
    }
    imp.unknown00 = 0;
    imp.unknown04 = (DFINT)hit;
    imp.pos = obj->pos;
    imp.flags = FIELD(obj, 0x125, char) > 5 ? 0x400 : 0x80000400;
    imp.unknown18 = (DFINT)obj;
    if (kind)
        AmmoEffect(a, kind + 4, &imp);
rest:
    z0 = floor;
    g = ground;
    if (obj->pos.z < floor && obj->vel.z < 0) {
        obj->pos.z = floor;
        obj->carrier = 0;
    } else if (FIELD(obj, 0x125, char) > 5) {
        z0 = obj->pos.z;
        obj->vel.z = 0;
        obj->vel.x = 0;
        obj->vel.y = 0;
        g = z0;
    }
    d = obj->pos.z - z0;
    if (d >= 0 && d < 0x100 && (g == z0 || !speed || obj->vel.z <= 0)) {
        if (obj->carrier)
            obj->func224 = RIDECARRIER2;
        else if (obj->pos.z == g) {
            obj->pos.z += 0x1000;
            obj->func224 = 0;
        }
        obj->motion[4] = 0;
        obj->motion[3] = 0;
        obj->vel.z = 0;
        obj->pitch = 0;
        if (obj->holder) {
            if (!g_IsHost) {
                OBJFIELD(obj, 0xd8) &= ~0x10000;
                obj->delay = 0x7c;
            } else {
                o = SpawnObject(obj);
                obj->holder = 0;
                if (obj->def) {
                    *o = *obj;
                    SetupObject(o);
                }
                obj->delay = 1;
                OBJFIELD(obj, 0xd8) &= ~0x10000;
                if (o->carrier)
                    o->func224 = RIDECARRIER2;
                else
                    o->func224 = 0;
                m.used = (unsigned short)o->used;
                m.owner = (unsigned short)(OBJINDEX(OBJPTR(o, 0x134)) + 1);
                m.type = (unsigned short)FIELD(a, 0x10, int);
                m.type2 = (unsigned short)FIELD(a, 0x14, int);
                m.obj = (unsigned short)(OBJINDEX(o) + 1);
                m.holder = o->carrier ? (unsigned short)(OBJINDEX(o->carrier) + 1) : 0;
                m.pos = obj->pos;
                m.angle[0] = (unsigned short)((unsigned int)obj->yaw >> 16);
                m.angle[1] = (unsigned short)((unsigned int)obj->pitch >> 16);
                m.angle[2] = (unsigned short)((unsigned int)obj->roll >> 16);
                g_SendFlags = 0xc;
                ServerSend(0x56, 1, -1, &m, sizeof(m));
                ammo = FIELD(obj->def, 0x30, int);
                min = 0;
                n = 0;
                oldest = 0;
                p = g_ObjectsB;
                for (i = g_NumObjectsB; i > 0; i--, p++) {
                    if (p->used && OBJPTR(p, 0x134) == OBJPTR(obj, 0x134) && FIELD(p->def, 0x30, int) == ammo) {
                        n++;
                        if (p->delay < min) {
                            min = p->delay;
                            oldest = p;
                        }
                    }
                }
                if (n > 8)
                    FinishObject(oldest);
                obj->vel.x = 0;
                obj->vel.y = 0;
                obj->vel.z = 0;
                o->vel.x = 0;
                o->vel.y = 0;
                o->vel.z = 0;
            }
        }
    }
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    FIELD(obj, 0x54, PLACE) = obj->place;
}

// 0x4d0f70: message 86. A round of the same type (or of the same owner and
// type2) takes the new place; else obj is made. The bit 0x10000 is of
// +0xd8, not of the flags (+0x20).
void MsgRound(int from, MSGROUND *m)
{
    OBJECT *obj;
    OBJECT *owner;
    OBJECT *holder;
    OBJECT *r;
    int type;
    int type2;
    int used;
    int found;
    int i;

    obj = &g_Objects[m->obj - 1];
    owner = &g_Objects[m->owner - 1];
    type = m->type;
    type2 = m->type2;
    if (m->holder)
        holder = &g_Objects[m->holder - 1];
    else
        holder = 0;
    used = m->used;
    found = 0;
    r = g_Rounds;
    for (i = 512; i; i--, r++) {
        if (r->used == type || r->used == type2 && OBJPTR(r, 0x134) == owner) {
            if (m->obj - 1 >= g_NumObjectsB)
                g_NumObjectsB = m->obj;
            r->carrier = holder;
            r->holder = 0;
            if (r->def) {
                *obj = *r;
                SetupObject(obj);
            }
            r->delay = 1;
            OBJFIELD(r, 0xd8) &= ~0x10000;
            if (obj->carrier)
                obj->func224 = RIDECARRIER2;
            else
                obj->func224 = 0;
            found = 1;
            SetRoundPlace(obj, m);
        }
    }
    if (found || !m->type || !m->type2)
        return;
    if (m->obj - 1 >= g_NumObjectsB)
        g_NumObjectsB = m->obj;
    memset(obj, 0, sizeof(OBJECT));
    obj->used = used;
    if (owner && g_PlayerState.player && m->type && m->type2) {
        if (owner->side == g_PlayerState.player->side && (g_GameFlags & 0x8000))
            obj->used = m->type;
        else
            obj->used = m->type2;
    } else
        obj->used = m->type;
    InitObject(obj);
    SetupObject(obj);
    obj->holder = 0;
    obj->carrier = holder;
    if (holder)
        obj->func224 = RIDECARRIER2;
    else
        obj->func224 = 0;
    SetRoundPlace(obj, m);
}

// 0x4d1320: obj on its carrier: a line goes down from above its aim to its
// position; where it meets the model of the carrier, obj turns to the
// normal there (when turn is set) and slides down the slope. 1 when it
// slides. Nothing calls it.
// near: retail keeps k in esi and stores it for each FixedMul (in the
// slots of turn and obj; ours keeps k in the slot of turn). Tried: k at
// the top, a dead use of k after the calls, a volatile read of k.
int SlideOnCarrier(OBJECT *obj, int turn)
{
    HITRAY2 ray;
    VECTOR tmp;
    VECTOR v;
    int x, y, len, z;
    float d;
    int k;

    if (!obj->carrier)
        return 0;
    memset(&ray, 0, sizeof(ray));
    ray.start = obj->aim;
    ray.start.z -= 0x1000;
    ray.end = obj->pos;
    ray.from = OBJPTR(obj, 0x134);
    ray.dir.x = 0;
    ray.dir.y = 0;
    ray.dir.z = -0x10000;
    ray.len = 0x400;
    if (ray.start.x < ray.end.x) {
        ray.min.x = ray.start.x;
        ray.max.x = ray.end.x;
    } else {
        ray.min.x = ray.end.x;
        ray.max.x = ray.start.x;
    }
    if (ray.start.y < ray.end.y) {
        ray.min.y = ray.start.y;
        ray.max.y = ray.end.y;
    } else {
        ray.min.y = ray.end.y;
        ray.max.y = ray.start.y;
    }
    if (ray.start.z < ray.end.z) {
        ray.min.z = ray.start.z;
        ray.max.z = ray.end.z;
    } else {
        ray.min.z = ray.end.z;
        ray.max.z = ray.start.z;
    }
    if (RayModels(obj->carrier, 1, &ray, 1) || ray.t >= 0x400)
        return 0;
    v = *RoundRicochet(&tmp, obj, &ray, obj->carrier);
    FIELD(obj, 0x125, char)++;
    x = v.x;
    y = v.y;
    z = v.z;
    len = ISqrt(FixedMul(x, x) + FixedMul(y, y));
    if (turn) {
        obj->yaw = (int)(atan2((double)y, (double)x) * RAD2ANGLE);
        obj->pitch = (int)(atan2((double)z, (double)(len << 8)) * RAD2ANGLE);
    }
    obj->roll = 0;
    d = FixedDot(&v, &ray.dir) / 65536.0f;
    if (d < 0.0f && d > -0.5) {
        k = (int)((d + 1.0f) * 512.0f);
        obj->motion[0] += FixedMul(v.x, k);
        obj->motion[1] += FixedMul(v.y, k);
        return 1;
    }
    return 0;
}

// 0x4d1580 ("schl" in mapfile.cpp's g_MapObjFns): the flight of a
// satchel charge: it sticks where it hits the ground or a model (it
// turns to the normal there). When it rests, a thrown charge is made a
// fixed object (message 86 in a network game); a player has 8 of them
// at most (the oldest goes).
// near: written from the Ghidra draft. Wave 4 compared the start (to
// 0x4d16a8, now as retail but for the stack slots: the frame is 0xe8 in
// retail, 0x110 in ours) and made RideCarrier2 a call with one argument.
// Not compared yet: from 0x4d16a8 on (118 blocks: the switch at 0x4d1adb
// is `cmp $0x3,%edi; ja` in retail, a chain of `sub; je` in ours; the
// message at 0x4d1cd1..0x4d1d2a stores its fields in another order).
void SchlMove(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    OBJECT *hit;
    OBJECT *o;
    OBJECT *p;
    OBJECT *oldest;
    int floor;
    int ground;
    int bounce;
    int kind;
    int dz;
    int speed;
    int inv;
    int best;
    int which;
    int z0;
    int g;
    int d;
    int len;
    int ammo;
    int n;
    int min;
    int i;
    VECTOR from;
    VECTOR to;
    VECTOR nv;
    VECTOR tmp;
    HITRAY2 ray;
    IMPACT imp;
    MSGROUND m;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    floor = 0;
    ground = 0;
    hit = 0;
    bounce = 0;
    if (obj->vel.x) {
        obj->vel.x = FixedMul(a->unknown1c, obj->vel.x);
        obj->pos.x += obj->vel.x;
        if (abs(obj->vel.x) < 0x100)
            obj->vel.x = 0;
    }
    if (obj->vel.y) {
        obj->vel.y = FixedMul(a->unknown1c, obj->vel.y);
        obj->pos.y += obj->vel.y;
        if (abs(obj->vel.y) < 0x100)
            obj->vel.y = 0;
    }
    if (obj->carrier)
        SlideOnCarrier(obj, 1);
    if (obj->pos.z <= g_Sky.water)
        obj->vel.z -= 0xa7;
    else
        obj->vel.z -= 0x37;
    obj->pos.z += obj->vel.z;
    obj->yaw -= obj->motion[3];
    obj->pitch -= obj->motion[4];
    if (obj->vel.z <= 0) {
        from.x = obj->aim.x;
        from.y = obj->aim.y;
        from.z = obj->aim.z;
        to.x = obj->aim.x;
        to.y = obj->aim.y;
        to.z = obj->aim.z;
        to.z -= 0x50000;
        RayEnd(obj, &from, &to);
        floor = to.z;
    }
    if (obj->pos.z <= g_Sky.water) {
        if (obj->aim.z > g_Sky.water) {
            imp.unknown00 = 0;
            imp.unknown04 = 0;
            imp.pos = obj->pos;
            imp.flags = 0xc0000000;
            imp.unknown18 = (DFINT)obj;
            AmmoEffect(a, 11, &imp);
        }
        if (obj->pos.z <= g_Sky.water) {
            obj->motion[3] = FixedMul(0xfae1, obj->motion[3]);
            obj->motion[4] = FixedMul(0xfae1, obj->motion[4]);
            obj->motion[5] = FixedMul(0xfae1, obj->motion[5]);
            obj->vel.x = FixedMul(0xf0a3, obj->vel.x);
            obj->vel.y = FixedMul(0xf0a3, obj->vel.y);
            obj->vel.z = FixedMul(0xf0a3, obj->vel.z);
        }
    }
    speed = VecLength(obj->vel.x, obj->vel.y, obj->vel.z);
    if (speed < 0x100)
        speed = 0;
    if (!(OBJFIELD(obj, 0xd8) & 0x200) && !(obj->flags & 0x10)) {
        g = GroundHeight(obj->pos.x, obj->pos.y);
        if (floor < g)
            floor = g;
        ground = g;
        if (obj->pos.z < g) {
            kind = TerrainTypeAt(obj->pos.x, obj->pos.y);
            obj->pos.z = g;
            obj->vel.x = 0;
            obj->vel.y = 0;
            obj->vel.z = 0;
            obj->carrier = 0;
            speed = 0;
            FIELD(obj, 0x125, char)++;
            bounce = 1;
        }
    }
    if (obj->carrier)
        RideCarrier2(obj);
    if (!speed) {
nohit:
        if (!bounce)
            goto rest;
        ray.unknown58 = kind;
    } else {
        inv = FixedDiv(0x10000, speed);
        nv.x = FixedMul(obj->vel.x, inv);
        nv.y = FixedMul(obj->vel.y, inv);
        nv.z = FixedMul(obj->vel.z, inv);
        memset(&ray, 0, sizeof(ray));
        ray.start = obj->aim;
        ray.end = obj->pos;
        ray.from = OBJPTR(obj, 0x134);
        ray.dir = nv;
        ray.len = speed;
        if (ray.start.x < ray.end.x) {
            ray.min.x = ray.start.x;
            ray.max.x = ray.end.x;
        } else {
            ray.min.x = ray.end.x;
            ray.max.x = ray.start.x;
        }
        if (ray.start.y < ray.end.y) {
            ray.min.y = ray.start.y;
            ray.max.y = ray.end.y;
        } else {
            ray.min.y = ray.end.y;
            ray.max.y = ray.start.y;
        }
        if (ray.start.z < ray.end.z) {
            ray.min.z = ray.start.z;
            ray.max.z = ray.end.z;
        } else {
            ray.min.z = ray.end.z;
            ray.max.z = ray.start.z;
        }
        which = -1;
        best = speed;
        if (!RayModels(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < best) {
            best = ray.t;
            which = 1;
            hit = &g_Objects2[ray.index];
        }
        if (!RayModels(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < best) {
            which = 2;
            hit = &g_ObjectsB[ray.index];
        } else if (which == -1)
            goto nohit;
        to = obj->aim;
        if (which && hit) {
            nv = *RoundRicochet(&tmp, obj, &ray, hit);
            len = ISqrt(FixedMul(nv.y, nv.y) + FixedMul(nv.x, nv.x));
            obj->yaw = (int)(atan2((double)nv.y, (double)nv.x) * RAD2ANGLE);
            obj->pitch = (int)(atan2((double)nv.z, (double)(len << 8)) * RAD2ANGLE);
            obj->roll = 0;
            obj->motion[4] = 0;
            obj->motion[3] = 0;
        }
        switch (which) {
        case 3:
            ray.unknown58 = hit == g_PlayerState.player ? -2 : 19;
            break;
        case 4:
            ray.unknown58 = 7;
            break;
        }
        obj->pos = to;
        obj->carrier = hit;
        FIELD(obj, 0x125, char)++;
    }
    imp.unknown00 = 0;
    imp.unknown04 = (DFINT)hit;
    imp.pos = obj->pos;
    imp.flags = FIELD(obj, 0x125, char) > 5 ? 0x400 : 0x80000400;
    imp.unknown18 = (DFINT)obj;
    if (ray.unknown58)
        AmmoEffect(a, ray.unknown58 + 4, &imp);
rest:
    z0 = floor;
    g = ground;
    if (obj->pos.z < floor && obj->vel.z < 0) {
        obj->pos.z = floor;
        obj->carrier = 0;
    } else if (FIELD(obj, 0x125, char) > 5) {
        z0 = obj->pos.z;
        obj->vel.z = 0;
        obj->vel.x = 0;
        obj->vel.y = 0;
        g = z0;
    }
    d = obj->pos.z - z0;
    if (d >= 0 && d < 0x100 && (g == z0 || !speed || obj->vel.z <= 0)) {
        if (obj->carrier)
            obj->func224 = RIDECARRIER2;
        else if (obj->pos.z == g) {
            obj->pos.z += 0x1000;
            obj->pitch = 0xc0000040;
            obj->func224 = 0;
        }
        obj->motion[4] = 0;
        obj->motion[3] = 0;
        obj->vel.z = 0;
        if (obj->holder) {
            if (!g_IsHost) {
                OBJFIELD(obj, 0xd8) &= ~0x10000;
                obj->delay = 0x7c;
            } else {
                o = SpawnObject(obj);
                obj->holder = 0;
                if (obj->def) {
                    *o = *obj;
                    SetupObject(o);
                }
                obj->delay = 1;
                OBJFIELD(obj, 0xd8) &= ~0x10000;
                if (o->carrier)
                    o->func224 = RIDECARRIER2;
                else
                    o->func224 = 0;
                m.used = (unsigned short)o->used;
                m.owner = (unsigned short)(OBJINDEX(OBJPTR(o, 0x134)) + 1);
                m.type = (unsigned short)FIELD(a, 0x10, int);
                m.type2 = (unsigned short)FIELD(a, 0x14, int);
                m.obj = (unsigned short)(OBJINDEX(o) + 1);
                m.holder = o->carrier ? (unsigned short)(OBJINDEX(o->carrier) + 1) : 0;
                m.pos = obj->pos;
                m.angle[0] = (unsigned short)((unsigned int)obj->yaw >> 16);
                m.angle[1] = (unsigned short)((unsigned int)obj->pitch >> 16);
                m.angle[2] = (unsigned short)((unsigned int)obj->roll >> 16);
                g_SendFlags = 0xc;
                ServerSend(0x56, 1, -1, &m, sizeof(m));
                ammo = FIELD(obj->def, 0x30, int);
                min = 0;
                n = 0;
                oldest = 0;
                p = g_ObjectsB;
                for (i = g_NumObjectsB; i > 0; i--, p++) {
                    if (p->used && OBJPTR(p, 0x134) == OBJPTR(obj, 0x134) && FIELD(p->def, 0x30, int) == ammo) {
                        n++;
                        if (p->delay < min) {
                            min = p->delay;
                            oldest = p;
                        }
                    }
                }
                if (n > 8)
                    FinishObject(oldest);
                obj->vel.x = 0;
                obj->vel.y = 0;
                obj->vel.z = 0;
                o->vel.x = 0;
                o->vel.y = 0;
                o->vel.z = 0;
            }
        }
    }
    if (obj->unknown12c)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJMATRIX(obj), &obj->place);
    FIELD(obj, 0x54, PLACE) = obj->place;
}

// 0x4d1eb0: the satchel charges and the claymores of owner go off.
void FireCharges(OBJECT *owner)
{
    OBJECT *o;
    int i;

    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (o->used && OBJPTR(o, 0x134) == owner) {
            if (&g_AmmoDefs[OBJFIELD(o, 0x16c)] == g_Satchel)
                FinishObject(o);
            if (&g_AmmoDefs[OBJFIELD(o, 0x16c)] == g_Claymore)
                FinishObject(o);
        }
    }
}

// 0x4d1f40: the satchel charges of owner are taken away.
void RemoveSatchels(OBJECT *owner)
{
    OBJECT *o;
    int i;

    o = g_ObjectsB;
    for (i = 0; i < g_NumObjectsB; i++, o++) {
        if (o->used && OBJPTR(o, 0x134) == owner
            && &g_AmmoDefs[OBJFIELD(o, 0x16c)] == g_Satchel)
            o->health = -1;
    }
}

// 0x4d1fb0: the start of a flare of the ground: it takes the motion of
// the object that throws it, and goes up.
void GflrInit(OBJECT *obj, int event, int arg)
{
    OBJECT *from;

    from = OBJPTR(obj, 0x134);
    if (from) {
        obj->motion[0] = from->motion[0];
        obj->motion[1] = from->motion[1];
        obj->motion[2] = from->motion[2] + 0x538;
        OBJSHORT(obj, 0x146) = DEFSHORT(obj->def, 0x156);
        obj->used = -1;
    } else {
        obj->motion[0] = 0;
        obj->motion[1] = 0;
        obj->motion[2] = 0x538;
    }
    obj->aim.z = GroundHeight(obj->pos.x, obj->pos.y);
}

// 0x4d2020: the flight of a flare (and of the rounds in flight,
// rounds.cpp): it slows, falls, smokes, fades and bounces on the ground
// at most 8 times.
// near: retail adds and shifts most fields in a register and stores them
// (ours: add and sar on the memory), and loads vel.z again after the
// store of vel.y. Tried: all fields through vel, a pointer to pos, `x =
// x + y` forms, the stores of pos.y or vel.y through a cast of obj.
void RoundUpdate(OBJECT *obj)
{
    AMMODEF *a;
    VECTOR *vel;
    int p;
    int ground;
    int y;
    char bounces;
    PARTICLE part;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    vel = &obj->vel;
    vel->x = FixedMul(0xf5c2, vel->x);
    y = FixedMul(0xf5c2, obj->vel.y);
    obj->pos.x += vel->x;
    obj->vel.z -= 0xa7;
    obj->pos.y += y;
    obj->vel.y = y;
    obj->pos.z += obj->vel.z;
    p = a->unknown80;
    if (p) {
        memset(&part, 0, sizeof(part));
        part.type = 1;
        part.particle = p;
        part.target = obj;
        part.pos = obj->pos;
        part.dir = *vel;
        SpawnParticle(&part, 0);
    }
    OBJPTR(obj, 0x160) = (OBJECT *)TrackObject(obj, (TRACK *)OBJPTR(obj, 0x160), 10);
    OBJWORD(obj, 0x146) = FixedMul(0xfd70, OBJWORD(obj, 0x146) << 16) >> 16;
    if (!OBJPTR(obj, 0x160))
        obj->delay = -1;
    if (!vel->x && !obj->vel.y)
        ground = obj->aim.z;
    else
        ground = GroundHeight(obj->pos.x, obj->pos.y);
    if (obj->pos.z >= g_Sky.water && obj->pos.z < ground) {
        obj->pos.z = ground;
        bounces = OBJCHAR(obj, 0x125);
        if (bounces < 8) {
            obj->vel.y >>= 1;
            vel->x >>= 1;
            obj->vel.z = -obj->vel.z >> 1;
            OBJCHAR(obj, 0x125) = bounces + 1;
        } else
            obj->delay = -1;
        if (!obj->vel.z)
            obj->delay = -1;
    }
}

// 0x4d21c0
void RockInit(OBJECT *obj, int event, int arg)
{
    RoundUpdate(obj);
}

// 0x4d21e0
void RoktInit(OBJECT *obj, int event, int arg)
{
    memset(&OBJFIELD(obj, 0x18c), 0, 4);
}
