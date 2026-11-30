// explode.cpp -- the explosions and the effects of the deaths (FX00/FX01,
// DEAD, Effect_BoatExp_OilFire, Effect_FireballOnly, Effect_ShockWaterBrdg),
// the debris, the objects that carry others.
// Reconstructed for dfsrc from dfbhd.exe (0x455050..0x45c2b0).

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
void Unknown49fcd0(int type, int a, int b, void *buf, int len); // 0x49fcd0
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
                    Unknown49fcd0(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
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

// 0x45b330
void Explode45b330(OBJECT *obj, int a, int b)
{
    Unknown45b790(obj, a, b);
    Notify(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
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
