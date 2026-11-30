// explode.cpp -- the explosions and the effects of the deaths (FX00/FX01,
// DEAD, Effect_BoatExp_OilFire, Effect_FireballOnly, Effect_ShockWaterBrdg),
// the debris, the objects that carry others.
// Reconstructed for dfsrc from dfbhd.exe (0x455050..0x45c2b0).

#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "client.h"

// A piece of debris.
struct DEBRIS {
    int unknown00;                              // +0x00
    VECTOR pos;                                 // +0x04
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
    VECTOR vel;                                 // +0x1c
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
};

extern int g_WaterLevel;                                     // 0xb63374
extern void *g_a0534c;                                       // 0xa0534c
extern void *g_a0208c;                                       // 0xa0208c, a sound
extern void *g_a0209c;                                       // 0xa0209c, a sound
extern void *g_a020a4;                                       // 0xa020a4, a sound
extern void *g_a020ac;                                       // 0xa020ac, a sound
extern void *g_a11490;                                       // 0xa11490
extern int g_e91e2c;                                         // 0xe91e2c, an effect
extern int g_e91e70;                                         // 0xe91e70, an effect
extern int g_Frame;                                          // 0x9f374c
// The death effect of a kind of object (0x10 bytes).
struct DEATHFX {
    unsigned int kind;                          // +0x00, OBJDEF+0x166
    unsigned int flags;                         // +0x04, for OBJECT+0x20
    int arg;                                    // +0x08
    void (*fn)(OBJECT *obj, int a, int b);      // +0x0c
};

extern DEATHFX g_DeathFx[];                                  // 0x626b58
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0
extern int g_9e4798;                                         // 0x9e4798
extern int g_b5bb94;                                         // 0xb5bb94
extern int g_b5bba8;                                         // 0xb5bba8
extern int g_b5bbac;                                         // 0xb5bbac
extern unsigned int g_b5bbc0;                                // 0xb5bbc0
extern unsigned int g_b5bbc4;                                // 0xb5bbc4
extern int g_b5bbdc;                                         // 0xb5bbdc
extern unsigned int g_b5bbe0;                                // 0xb5bbe0

extern "C" {
void Notify(void *list, VECTOR *pos, OBJECT *obj, int a, int b, int c, int d, int e); // 0x492c50
void ObjectLight(OBJECT *obj);                               // 0x4679b0
void Unknown45b790(OBJECT *obj, int a, int b);               // 0x45b790
void Unknown4d5530(OBJECT *obj);                             // 0x4d5530
void Unknown45bdb0(OBJECT *obj, int a);                      // 0x45bdb0
int Unknown49e130(char *buf, int size, OBJECT *obj, int a);  // 0x49e130
void ServerSend(int type, int a, int b, void *buf, int len); // 0x49fcd0
void Unknown455050(OBJECT *obj);                             // 0x455050
void Unknown45b420(OBJECT *obj);                             // 0x45b420
void StopObjectMove(OBJECT *obj);                            // 0x45b370
void RemoveHullSounds(OBJECT *owner);                        // 0x4f38c0
EFFECT *SpawnNamedEffect(OBJECT *owner, struct EFFECTPARAMS *params, int x, int y, int z, char *name); // 0x55c130
void StopEffect(EFFECT *effect);                             // 0x55d190
void PlaySoundDelayed(void *sound, VECTOR *pos, OBJECT *src); // 0x4be660
int RandomRange(float min, float max);                       // 0x4f3e10
EFFECT *SpawnEffect(OBJECT *owner, struct EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0
void Unknown457ea0(OBJECT *obj, int event, int arg);         // 0x457ea0
void Unknown458090(OBJECT *obj, int fall, int b);            // 0x458090
}

// 0x455c30
void Call455050(OBJECT *obj)
{
    Unknown455050(obj);
}

// 0x457390: near: register allocation. The place and the object of the target of a vehicle.
void VehicleTarget(OBJECT *obj, int unused, PLACE *place, OBJECT **target)
{
    VEHAI *ai;

    if (obj && (ai = VEHAI_OF(obj)) != 0) {
        if (place && ai->target)
            *place = ai->target->place;
        if (target)
            *target = ai->target;
    }
}

// 0x4573e0: a vehicle takes a new target (the targets count the vehicles
// that aim at them).
void SetVehicleTarget(OBJECT *obj, OBJECT *target)
{
    VEHAI *ai;

    if (obj && (ai = VEHAI_OF(obj)) != 0 && obj->info) {
        if (ai->target != target) {
            if (ai->target) {
                OBJ_FIELD(ai->target, short, 0x282)--;
                if (OBJ_FIELD(ai->target, short, 0x282) < 0)
                    OBJ_FIELD(ai->target, short, 0x282) = 0;
            }
            ai->target = target;
            obj->info->target = target;
            if (ai->target)
                OBJ_FIELD(ai->target, short, 0x282)++;
            if (g_Replay && g_Multiplayer) {
                g_ServerMsg.len = Unknown49e130(g_ServerMsg.data, 0x400, obj, 1);
                if (g_ServerMsg.len > 0) {
                    g_9e4798 = 0xc;
                    ServerSend(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
                }
            }
        }
    }
}

// 0x457a00: the light of a vehicle.
void VehicleLight(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    ObjectLight(obj);
    g_b5bba8 = (obj->unknown190 >> 16) & 0xffff;
    g_b5bbac = (obj->unknown190 >> 16) & 0xffff;
    g_b5bb94 = OBJ_FIELD(obj, unsigned short, 0x1dc);
    if (ai) {
        g_b5bbc0 = OBJ_FIELD(ai, unsigned int, 0x1dc) >> 16;
        g_b5bbc4 = OBJ_FIELD(ai, unsigned int, 0x1e0) >> 16;
    }
}

// 0x457e10: near: retail keeps obj in edi and the pitch in esi (registers).
// Turns the pitch of an object to the wanted pitch (at most
// 0x16c16c0 in a step); it stops there.
void TurnPitch(OBJECT *obj)
{
    int pitch;
    int want;
    int d;

    pitch = obj->pitch;
    want = obj->motion[4];
    d = pitch - want;
    if (d == 0) {
        obj->func224 = 0;
        StopObjectMove(obj);
        return;
    }
    if (abs(d) < 0x2d82d80) {
        obj->pitch = want;
        Unknown45b420(obj);
        return;
    }
    if (d < -0x16c16c0)
        d = -0x16c16c0;
    else if (d > 0x16c16c0)
        d = 0x16c16c0;
    obj->pitch = pitch - d;
    Unknown45b420(obj);
}

// 0x458090: an object is destroyed: the effect and the sound of the
// explosion (on the water or on the ground), or (fall) it falls with
// 0x457ea0; it turns.
void Unknown458090(OBJECT *obj, int fall, int b)
{
    VECTOR p;

    if (!obj)
        return;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (g_Replay) {
        Notify(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
        Notify(g_a11490, &obj->pos, obj, 0, 0, 0, 0, 0);
    }
    Unknown45b790(obj, 0, b);
    Unknown45bdb0(obj, b);
    if (!fall) {
        if (!(b & 1)) {
            if (obj->pos.z > g_WaterLevel) {
                SpawnEffect(0, 0, &obj->pos, g_e91e70);
                PlaySoundDelayed(g_a020ac, &obj->pos, obj);
            } else {
                p.x = obj->pos.x;
                p.y = obj->pos.y;
                p.z = g_WaterLevel;
                SpawnEffect(0, 0, &p, g_e91e2c);
                PlaySoundDelayed(g_a020a4, &obj->pos, obj);
            }
        }
    } else {
        if (!(obj->flags & 0x80000)) {
            if (obj->unknown12c)
                PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
            else if (obj->def && obj->def->unknown184)
                PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
            else
                PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
        }
        obj->func224 = Unknown457ea0;
    }
    obj->flags |= 0xc;
    OBJ_FIELD(obj, int, 0x80) = RandomRange(0.45f, 0.65f);
    obj->motion[4] = -RandomRange(0.15f, 0.35f);
}

// 0x458c20: the weapon that a vehicle has chosen (-1: none).
int VehicleWeapon2(OBJECT *obj, int *out)
{
    VEHAI *ai = VEHAI_OF(obj);
    char i;
    int w;
    int n;

    if (obj->flags & 4)
        return -1;
    if (ai == 0)
        return -1;
    if (!(ai->unknown314 & 0x80))
        return -1;
    i = ai->unknown314 & 0x7f;
    if (i & 0x40) {
        i &= 0x3f;
        w = OBJ_FIELD(ai, int, 0xe4 + i * 4);
        n = OBJ_FIELD(ai, int, 0xe0);
    } else {
        w = OBJ_FIELD(ai, int, 0x128 + i * 4);
        n = OBJ_FIELD(ai, int, 0x124);
    }
    if (i > n)
        return -1;
    if (out)
        *out = w;
    return *(int *)(w + 0x18);
}

// 0x458de0: the light of an object.
void ObjectLight2(OBJECT *obj)
{
    unsigned int v;

    g_b5bbdc = (obj->doormask >> 16) & 0xffff;
    v = (unsigned int)obj->weapondef >> 16;
    g_b5bbe0 = 0x10000;
    if (v <= 0x10000)
        g_b5bbe0 = v;
    ObjectLight(obj);
}

// 0x459090: near: register allocation. The light of a vehicle with a
// turret.
void TurretLight(OBJECT *obj)
{
    unsigned int v;

    g_b5bba8 = (obj->unknown190 >> 16) & 0xffff;
    g_b5bbac = (obj->unknown190 >> 16) & 0xffff;
    g_b5bbdc = (obj->doormask >> 16) & 0xffff;
    v = (unsigned int)obj->weapondef >> 16;
    g_b5bbe0 = 0x10000;
    if (v <= 0x10000)
        g_b5bbe0 = v;
    ObjectLight(obj);
}

// 0x459460
void NoTarget(OBJECT *obj, int *out)
{
    *out = 0;
}

// 0x459470: moves a piece of debris (it slows down in the water).
void MoveDebris(DEBRIS *d)
{
    if (d->pos.z < g_WaterLevel) {
        d->vel.x >>= 1;
        d->vel.z = -0x1000;
        d->vel.y >>= 1;
    } else
        d->vel.z -= 0x14e;
    d->pos.x += d->vel.x;
    d->pos.y += d->vel.y;
    d->pos.z += d->vel.z;
    d->unknown10 += d->unknown28;
    d->unknown14 += d->unknown2c;
}

// 0x45acf0: the death of a boat: it sinks (fn moves it) with a fireball
// on the water.
void DeathFireball(OBJECT *obj, int fn, int b)
{
    VECTOR pos;
    int model;

    model = OBJ_FIELD(obj, int, 0x30);
    if (!model)
        model = obj->unknown2c;
    pos.x = obj->pos.x;
    pos.y = obj->pos.y;
    pos.z = g_WaterLevel + 0x4000;
    if (!model)
        return;
    Unknown45b790(obj, fn, b);
    Notify(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
    OBJ_FIELD(obj, int, 0x74) = -0xa7;
    PlaySoundDelayed(g_a0208c, &obj->pos, 0);
    obj->func224 = (OBJFN)fn;
    OBJ_FIELD(obj, int, 0x228) = 0;
    OBJ_FIELD(obj, int, 0x74) = 0;
    OBJ_FIELD(obj, int, 0x78) = RandomRange(8.0f, 12.0f) / 62;
    OBJ_FIELD(obj, int, 0x80) = RandomRange(25.0f, 75.0f);
    if (g_Frame & 1) {
        OBJ_FIELD(obj, int, 0x80) = -OBJ_FIELD(obj, int, 0x80);
        OBJ_FIELD(obj, int, 0x78) = -OBJ_FIELD(obj, int, 0x78);
    }
    SpawnNamedEffect(0, 0, pos.x, pos.y, pos.z, "Effect_FireballOnly");
}

// 0x45ae00: the death of a vehicle that falls and turns (fn moves it).
void DeathFall(OBJECT *obj, int fn, int b)
{
    if (!OBJ_FIELD(obj, int, 0x30) && !obj->unknown2c)
        return;
    Unknown45b790(obj, fn, b);
    Notify(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
    PlaySoundDelayed(g_a0209c, &obj->pos, obj);
    OBJ_FIELD(obj, int, 0x74) = 0;
    obj->func224 = (OBJFN)fn;
    OBJ_FIELD(obj, int, 0x228) = 0;
    OBJ_FIELD(obj, int, 0x78) = RandomRange(8.0f, 12.0f) / 62;
    OBJ_FIELD(obj, int, 0x80) = RandomRange(25.0f, 75.0f);
    if (g_Frame & 1) {
        OBJ_FIELD(obj, int, 0x80) = -OBJ_FIELD(obj, int, 0x80);
        OBJ_FIELD(obj, int, 0x78) = -OBJ_FIELD(obj, int, 0x78);
    }
}

// 0x45b330
void Explode45b330(OBJECT *obj, int a, int b)
{
    Unknown45b790(obj, a, b);
    Notify(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
}

// 0x45b370: near: retail stores the two zeros as constants, VC6 here with
// a zero register. An object stops moving: the effect of its stop, and its
// sounds and effects end.
void StopObjectMove(OBJECT *obj)
{
    char *name = (char *)obj->def + 0x324;
    EFFECT **e;
    int i;

    if (*name)
        SpawnNamedEffect(0, 0, obj->pos.x, obj->pos.y, obj->pos.z, name);
    RemoveHullSounds(obj);
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    obj->func224 = 0;
    OBJ_FIELD(obj, int, 0x228) = 0;
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x18c); i < 4; i++, e++) {
        if (*e) {
            StopEffect(*e);
            *e = 0;
        }
    }
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x19c); i < 4; i++, e++) {
        if (*e) {
            StopEffect(*e);
            *e = 0;
        }
    }
}

// 0x45c070: an object carries another one.
int AttachObject(OBJECT *obj, OBJECT *other, char seat)
{
    if (obj->attached == other && OBJ_FIELD(other, OBJECT *, 0x134) == obj)
        return 0;
    if (OBJ_FIELD(other, OBJECT *, 0x134))
        return 0;
    if (!(other->def->flags & 0x40))
        return 0;
    obj->attached = other;
    OBJ_FIELD(other, OBJECT *, 0x134) = obj;
    OBJ_FIELD(obj, char, 0x144) = seat;
    return 1;
}

// 0x45c0d0
int DetachObject(OBJECT *obj, OBJECT *other)
{
    if (obj) {
        obj->attached = 0;
        OBJ_FIELD(obj, char, 0x144) = 0;
    }
    if (other)
        OBJ_FIELD(other, OBJECT *, 0x134) = 0;
    return 1;
}

// 0x45bfb0: near: retail pushes esi and edi after the first call
// (shrink-wrapping) and keeps other registers. Kills an object with the effect of its kind.
void KillObjectBy(OBJECT *obj, int arg)
{
    DEATHFX *d;

    if (obj == 0)
        return;
    if (OBJ_FIELD(obj, char, 0x285))
        Unknown4d5530(obj);
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    d = g_DeathFx;
    if (obj->def) {
        for (; d->kind; d++) {
            if (d->kind == OBJ_FIELD(obj->def, unsigned char, 0x166)) {
                d->fn(obj, d->arg, arg);
                obj->flags |= d->flags;
                Unknown45bdb0(obj, arg);
                return;
            }
        }
        Unknown45b790(obj, 0, arg);
        obj->flags = (obj->flags & ~0x80000) | 0xc;
    }
    Unknown45bdb0(obj, arg);
}
