// rounds.cpp -- the rounds in flight: 512 objects (g_Rounds 0x983970) and
// their flags of use (0x96eb50), the fire of a round from a place.
// Reconstructed for dfsrc from dfbhd.exe (0x48e1c0..0x490bb0). The name of
// the file is ours.

#include <math.h>
#include <string.h>
#include "ammodef.h"
#include "objtype.h"
#include "world.h"

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int Random(void);                                            // 0x55e820
void Unknown4d2020(OBJECT *obj);                             // 0x4d2020
OBJECT *NewRound(void);                                      // 0x492970 (glass.cpp)

void RandomSpread(int *x, int *y, int spread);
OBJECT *GetRounds(void);
int IsRound(OBJECT *obj);
int FireRound(PLACE *place, OBJECT *owner, int speed);
int FireSpread(PLACE *place, OBJECT *owner, int type, short id);
int FireCone(PLACE *place, OBJECT *owner, int type, short id);
void RoundLoseEnergy(int loss, OBJECT *r);
void FreeObjectEffect(OBJECT *obj);                          // 0x55ce50
void RemoveLight(int id);                                    // 0x50cbb0 (lights.cpp)
void UntouchObject(OBJECT *obj);                             // 0x441ab0
TRACK *TrackObject(OBJECT *obj, TRACK *t, int arg);          // 0x4941d0 (glass.cpp)
void ClearRounds(void);
}

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern int g_AmmoType;                                       // 0x683ef4
extern int g_RoundIndex;                                     // 0x9d7a84
extern int g_NumTracks;                                      // 0x9d7a80

char g_RoundUsed[512];                                       // 0x96eb50
int g_NumHoles;                                              // 0x96ed50
TRACK g_Tracks[128];                                         // 0x96ed70
int g_96f970[0x1400];                                        // 0x96f970
OBJECT g_Rounds[512];                                        // 0x983970
int g_TrackIndex;                                            // 0x9d7170
EVENT g_Event;                                               // 0x9d7178
HOLE g_Holes[30];                                            // 0x9d71c8

// 0x48e210
OBJECT *GetRounds(void)
{
    return g_Rounds;
}

// 0x48e220: is obj a round in flight?
int IsRound(OBJECT *obj)
{
    if (!obj)
        return 0;
    return obj->func224 == (OBJFN)Unknown4d2020;
}

// 0x48e250: a random offset (x, y) in a cone of spread (degrees).
void RandomSpread(int *x, int *y, int spread)
{
    float r;
    float a;

    *x = 0;
    *y = 0;
    if (spread) {
        r = (float)cos(Random() * 2.3968430468812585e-05f) * (spread * 182.04443359375f);
        a = Random() * 9.587372187525034e-05f;
        *x = (int)(sin(a) * r);
        *y = (int)(cos(a) * r);
    }
}

// 0x48e9c0: the rounds of a shot of the ammunition type (a shotgun: the
// count +0x40 of the definition, 1..32) from place, each turned at random
// in the spread +0x4c (the yaw both ways, the pitch only up: see
// RETAIL_BUGS.md), with the id id. Returns the number of the last round.
// near: retail keeps place in a frame slot and the yaw in ebx (ours keeps
// place in ebx).
int FireSpread(PLACE *place, OBJECT *owner, int type, short id)
{
    AMMODEF *ammo;
    OBJECT *r;
    int d;
    int c;
    int b;
    int a;
    int speed;
    int i;
    int n;
    int t;
    int yaw;
    int pitch;

    ammo = &g_AmmoDefs[type];
    yaw = place->angle.x & 0xffff0000;
    pitch = place->angle.y & 0xffff0000;
    n = FIELD(ammo, 0x40, int);
    if (n > 32)
        n = 32;
    else if (!n)
        n = 1;
    for (i = 0; i < n; i++) {
        r = NewRound();
        r->unknown15e = id;
        t = FixedMul(Random(), ammo->unknown4c * 2) - ammo->unknown4c + yaw;
        SinCos2(FixedMul(Random(), ammo->unknown4c) + pitch, &b, &a);
        SinCos2(t, &c, &d);
        d = FixedMul22(d, a);
        c = FixedMul22(c, a);
        speed = (ammo->unknown04 << 16) / 62;
        r->vel.x = FixedMul22(d, speed);
        r->vel.y = FixedMul22(c, speed);
        r->vel.z = FixedMul22(b, speed);
        FIELD(r, 0xd8, int) = ammo->unknown00;
        if (owner && (owner->flags & 0x10))
            FIELD(r, 0xd8, int) |= 0x200;
        r->angle.x = place->angle.x;
        r->angle.y = place->angle.y;
        r->pos.x = place->pos.x;
        r->pos.y = place->pos.y;
        r->pos.z = place->pos.z;
        r->unknown134 = (int)owner;
        r->delay = ammo->unknown08;
        r->anim = ammo->unknown08;
        r->wantspeed = type;
        r->unknown164 = ammo->unknown24;
        r->holder = (OBJECT *)ammo->unknown20;
        r->used = 0;
        r->def = 0;
        r->model = 0;
    }
    return g_RoundIndex;
}

// 0x48eb90: as FireSpread, but each round is turned at random in a
// circle of the radius +0x4c (the radius is cos of a random quarter turn
// times it); then the flags of the ammunition go to owner (0x800, 0x1000,
// 0x4000 when it is not silent, and 0x8000000).
// near: the stack slots of a and b are exchanged (as in FireRound).
int FireCone(PLACE *place, OBJECT *owner, int type, short id)
{
    int c;
    int b;
    int a;
    float ang;
    float rad;
    int n;
    int pitch;
    int yaw;
    AMMODEF *ammo;
    OBJECT *r;
    int i;
    int d;
    int speed;

    ammo = &g_AmmoDefs[type];
    yaw = place->angle.x & 0xffff0000;
    pitch = place->angle.y & 0xffff0000;
    n = FIELD(ammo, 0x40, int);
    if (n > 32)
        n = 32;
    else if (!n)
        n = 1;
    for (i = 0; i < n; i++) {
        r = NewRound();
        r->unknown15e = id;
        rad = (float)(cos((float)Random() * 2.3968430468812585e-05f) * ammo->unknown4c);
        ang = (float)Random() * 9.587372187525034e-05f;
        SinCos2((int)(cos(ang) * rad) + pitch, &b, &a);
        SinCos2((int)(sin(ang) * rad) + yaw, &c, &d);
        d = FixedMul22(d, a);
        c = FixedMul22(c, a);
        speed = (ammo->unknown04 << 16) / 62;
        r->vel.x = FixedMul22(d, speed);
        r->vel.y = FixedMul22(c, speed);
        r->vel.z = FixedMul22(b, speed);
        FIELD(r, 0xd8, int) = ammo->unknown00;
        if (owner && (owner->flags & 0x10))
            FIELD(r, 0xd8, int) |= 0x200;
        r->angle.x = place->angle.x;
        r->angle.y = place->angle.y;
        r->pos.x = place->pos.x;
        r->pos.y = place->pos.y;
        r->pos.z = place->pos.z;
        r->unknown134 = (int)owner;
        r->delay = ammo->unknown08;
        r->anim = ammo->unknown08;
        r->unknown164 = ammo->unknown24;
        r->wantspeed = type;
        r->holder = (OBJECT *)ammo->unknown20;
        r->used = 0;
        r->def = 0;
        r->model = 0;
    }
    if (ammo->unknown00 & 4)
        owner->flags |= 0x800;
    if (ammo->unknown00 & 8)
        owner->flags |= 0x1000;
    if (!(ammo->unknown00 & 0x20))
        owner->flags |= 0x4000;
    owner->flags |= 0x8000000;
    return g_RoundIndex;
}

// 0x48ed90: a new round of the current ammunition (g_AmmoType) from
// place, at speed (16.16, in the direction of place) and of owner. Its
// number, or 0.
// near: the stack slots of a and b are exchanged (5 instructions).
int FireRound(PLACE *place, OBJECT *owner, int speed)
{
    AMMODEF *ammo;
    OBJECT *r;
    int a;
    int b;
    int c;
    int d;
    int yaw;

    ammo = &g_AmmoDefs[g_AmmoType];
    if (!g_AmmoType)
        return 0;
    r = NewRound();
    yaw = place->angle.x & 0xffff0000;
    SinCos2(place->angle.y & 0xffff0000, &b, &a);
    SinCos2(yaw, &c, &d);
    d = FixedMul22(d, a);
    c = FixedMul22(c, a);
    speed >>= 6;
    r->vel.x = FixedMul22(d, speed);
    r->vel.y = FixedMul22(c, speed);
    r->vel.z = FixedMul22(b, speed);
    FIELD(r, 0xd8, int) = 0x10;
    r->angle.x = place->angle.x;
    r->angle.y = place->angle.y;
    r->pos.x = place->pos.x;
    r->pos.y = place->pos.y;
    r->pos.z = place->pos.z;
    r->unknown134 = (int)owner;
    r->delay = 400;
    r->anim = 400;
    r->unknown164 = 0;
    r->used = 0;
    r->def = 0;
    r->model = 0;
    r->wantspeed = g_AmmoType;
    r->holder = (OBJECT *)ammo->unknown20;
    if (owner && (owner->flags & 0x10))
        FIELD(r, 0xd8, int) = 0x210;
    return g_RoundIndex;
}

// 0x48f190: no rounds.
void ClearRounds(void)
{
    memset(g_96f970, 0, sizeof(g_96f970));
    memset(g_Rounds, 0, sizeof(g_Rounds));
    memset(g_RoundUsed, 0, sizeof(g_RoundUsed));
    memset(&g_Event, 0, sizeof(g_Event));
    g_NumHoles = 0;
    memset(g_Tracks, 0, sizeof(g_Tracks));
    g_NumTracks = 0;
    g_TrackIndex = 0;
}

// The sum of the squares of x, y and z (16.16), in 64 bits.
inline int FixedSquare3(int x, int y, int z)
{
    __asm {
        mov eax, x
        imul x
        mov ebx, eax
        mov ecx, edx
        mov eax, y
        imul y
        add ebx, eax
        adc ecx, edx
        mov eax, z
        imul z
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 16
    }
}

// The round r is no longer in flight: its effect, its track, its light.
static void EndRound(OBJECT *r)
{
    unsigned int i;

    if (FIELD(r, 0x230, int))
        FreeObjectEffect(r);
    i = (unsigned int)((char *)r - (char *)g_Rounds) / sizeof(OBJECT);
    if (FIELD(r, 0x160, int)) {
        TrackObject(r, FIELD(r, 0x160, TRACK *), 0);
        FIELD(r, 0x160, int) = 0;
    }
    if (FIELD(r, 0x158, unsigned short)) {
        RemoveLight(FIELD(r, 0x158, unsigned short));
        FIELD(r, 0x158, unsigned short) = 0;
    }
    UntouchObject(r);
    g_RoundUsed[i] = 0;
    r->delay = 0;
}

// 0x4905f0: the round r loses the energy loss (its mass at +0x174): it
// slows down, or it stops (unless it goes on, flag 0x100000 of +0xd8).
void RoundLoseEnergy(int loss, OBJECT *r)
{
    int v2;
    int e;
    int k;
    int a;

    if (!loss)
        return;
    v2 = FixedSquare3(r->vel.x, r->vel.y, r->vel.z);
    e = FixedMul(FIELD(r, 0x174, int), v2);
    if (e > loss) {
        e -= loss;
        k = FixedDiv(e, FIELD(r, 0x174, int));
        a = ISqrt(v2) << 8;
        k = ISqrt(k) << 8;
        if (!a) {
            EndRound(r);
            return;
        }
        k = FixedDiv(k, a);
        r->vel.x = FixedMul(r->vel.x, k);
        r->vel.y = FixedMul(r->vel.y, k);
        r->vel.z = FixedMul(r->vel.z, k);
        return;
    }
    if (FIELD(r, 0xd8, int) & 0x100000)
        return;
    EndRound(r);
}
