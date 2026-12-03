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
#include "object.h"
#include "weapon.h"
#include "ammodef.h"
#include "world.h"
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "sky.h"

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
int Unknown48e2c0(struct ROUNDREQ *req);                     // 0x48e2c0 (rounds.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0 (srvgame.cpp)
}

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern AMMODEF *g_Claymore;                                  // 0xa05350 (weapon.cpp)
extern AMMODEF *g_Satchel;                                   // 0xa1150c (weapon.cpp)
extern AMMODEF *g_SatchelBoom;                               // 0xa05348 (weapon.cpp)
extern AMMODEF *g_ClaymoreShrapnel;                          // 0xa05354 (weapon.cpp)
extern AMMODEF *g_ClaymoreKillZone;                          // 0xa05358 (weapon.cpp)

int EnemyInView(OBJECT *obj, int range, unsigned int fov);   // 0x43de50 (dlgitems.cpp)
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
    Unknown48e2c0(&r);
    imp.unknown00 = 0;
    imp.unknown04 = 0;
    imp.pos = obj->pos;
    imp.flags = 0xc0000200;
    imp.unknown18 = (int)obj;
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
    Unknown48e2c0(&r);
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
    imp.unknown18 = (int)obj;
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

// 0x4d0290: the frame of a satchel charge: it goes off (the server: when
// it is destroyed; else at the event 4).
void SchlUpdate(OBJECT *obj, int event, int arg)
{
    if (!g_Replay) {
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
    if (!g_Replay) {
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
// (ours: add and sar on the memory).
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
