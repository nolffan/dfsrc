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

// 0x48ed90: a new round of the current ammunition (g_AmmoType) from
// place, at speed (16.16, in the direction of place) and of owner. Its
// number, or 0.
// near: retail keeps speed >> 6 in ebx and copies the place with other
// registers.
int FireRound(PLACE *place, OBJECT *owner, int speed)
{
    AMMODEF *ammo;
    OBJECT *r;
    int a;
    int b;
    int c;
    int d;
    int yaw;
    int s;

    ammo = &g_AmmoDefs[g_AmmoType];
    if (!g_AmmoType)
        return 0;
    r = NewRound();
    yaw = place->angle.x & 0xffff0000;
    SinCos2(place->angle.y & 0xffff0000, &b, &a);
    SinCos2(yaw, &c, &d);
    d = FixedMul22(d, a);
    c = FixedMul22(c, a);
    s = speed >> 6;
    r->vel.x = FixedMul22(d, s);
    r->vel.y = FixedMul22(c, s);
    r->vel.z = FixedMul22(b, s);
    FIELD(r, 0xd8, int) = 0x10;
    r->angle.x = place->angle.x;
    r->angle.y = place->angle.y;
    r->pos.x = place->pos.x;
    r->pos.y = place->pos.y;
    r->pos.z = place->pos.z;
    r->delay = 400;
    r->anim = 400;
    r->unknown134 = (int)owner;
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
// near: retail clears the three counts with a new zero register.
void ClearRounds(void)
{
    memset(g_96f970, 0, sizeof(g_96f970));
    memset(g_Rounds, 0, sizeof(g_Rounds));
    memset(g_RoundUsed, 0, sizeof(g_RoundUsed));
    memset(&g_Event, 0, sizeof(g_Event));
    memset(g_Tracks, 0, sizeof(g_Tracks));
    g_NumHoles = g_NumTracks = g_TrackIndex = 0;
}
