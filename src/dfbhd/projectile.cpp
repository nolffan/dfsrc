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
int Unknown48e2c0(struct ROUNDREQ *req);                     // 0x48e2c0 (rounds.cpp)
void FreeObject(OBJECT *obj);                                // 0x4418b0
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0 (srvgame.cpp)
int RayModels(OBJECT *objs, int count, HITRAY2 *ray, int flags); // 0x48f6c0 (rounds.cpp)
VECTOR *Unknown48eed0(VECTOR *out, OBJECT *obj, HITRAY2 *ray, OBJECT *model); // 0x48eed0 (rounds.cpp)
void InitObject(OBJECT *obj);                                // 0x466ee0
void Unknown415740(OBJECT *obj);                             // 0x415740 (items.cpp)
void Unknown46d010(OBJECT *obj, int event, int arg);         // 0x46d010 (terrain.cpp)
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

// The dot product of a and b (16.16, in 64 bits; as bms.cpp's).
#pragma warning(disable: 4035)
inline int FixedDot(VECTOR *a, VECTOR *b)
{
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

// 0x4d0f70: message 86. A round of the same type (or of the same owner and
// type2) takes the new place; else obj is made.
// near: retail reloads m before type after the matrix (one swap).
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

    type = m->type;
    obj = &g_Objects[m->obj - 1];
    owner = &g_Objects[m->owner - 1];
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
                Unknown415740(obj);
            }
            r->delay = 1;
            r->flags &= ~0x10000;
            if (obj->carrier)
                obj->func224 = Unknown46d010;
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
    Unknown415740(obj);
    obj->holder = 0;
    obj->carrier = holder;
    if (holder)
        obj->func224 = Unknown46d010;
    else
        obj->func224 = 0;
    SetRoundPlace(obj, m);
}

// 0x4d1320: obj on its carrier: a line goes down from above its aim to its
// position; where it meets the model of the carrier, obj turns to the
// normal there (when turn is set) and slides down the slope. 1 when it
// slides. Nothing calls it.
// near: retail keeps k in esi and stores it for each FixedMul, and
// subtracts 0x1000 after the copy of the position.
int SlideOnCarrier(OBJECT *obj, int turn)
{
    HITRAY2 ray;
    VECTOR tmp;
    VECTOR v;
    int x, y, len, z;
    float d;

    if (!obj->carrier)
        return 0;
    memset(&ray, 0, sizeof(ray));
    ray.start = obj->aim;
    ray.end = obj->pos;
    ray.from = OBJPTR(obj, 0x134);
    ray.start.z -= 0x1000;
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
    v = *Unknown48eed0(&tmp, obj, &ray, obj->carrier);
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
        int k = (int)((d + 1.0f) * 512.0f);
        obj->motion[0] += FixedMul(v.x, k);
        obj->motion[1] += FixedMul(v.y, k);
        return 1;
    }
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
