// rounds.cpp -- the rounds in flight: 512 objects (g_Rounds 0x983970) and
// their flags of use (0x96eb50), the fire of a round from a place.
// Reconstructed for dfsrc from dfbhd.exe (0x48e1c0..0x490bb0). The name of
// the file is ours.

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ammodef.h"
#include "objtype.h"
#include "world.h"
#include "weapon.h"
#include "session.h"
#include "game.h"

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0
int Random(void);                                            // 0x55e820
void RoundUpdate(OBJECT *obj);                             // 0x4d2020
OBJECT *NewRound(void);                                      // 0x492970 (glass.cpp)

void RandomSpread(int *x, int *y, int spread);
OBJECT *GetRounds(void);
int IsRound(OBJECT *obj);
int FireRound(PLACE *place, OBJECT *owner, int speed);
int FireSpread(PLACE *place, OBJECT *owner, int type, short id);
int FireCone(PLACE *place, OBJECT *owner, int type, short id);
void RoundLoseEnergy(int loss, OBJECT *r);
void RoundRicochet(VECTOR *n, OBJECT *r, char *hit, OBJECT *other);
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240 (fixmath.cpp)
void Normalize(int *x, int *y, int *z);                      // 0x55e390 (fixmath.cpp)
void FreeObjectEffect(OBJECT *obj);                          // 0x55ce50
void RemoveLight(int id);                                    // 0x50cbb0 (lights.cpp)
void UntouchObject(OBJECT *obj);                             // 0x441ab0
TRACK *TrackObject(OBJECT *obj, TRACK *t, int arg);          // 0x4941d0 (glass.cpp)
void ClearRounds(void);
int RoundDamage(OBJECT *r, OBJECT *obj, char *hit);
WEAPONDEF *FindWeaponDef(DFINT id);                            // 0x4cabe0 (weapon.cpp)
void Killed(OBJECT *obj, OBJECT *other, float how);          // 0x4a5f90 (server.h: its int is a float)
void Nothing(OBJECT *a, OBJECT *b);                          // 0x5382e0 (an empty function)
void PlayerHitFlash(OBJECT *obj, VECTOR *pos);               // 0x4898b0 (player.cpp)
void MakeEvent(OBJECT *obj, EVENT *e);                       // 0x494120 (glass.cpp)
void SetTrigBit4449f0(int a, int b);                         // 0x4449f0 (triggers.cpp)
void SetTrigBit444a80(unsigned int a, int b);                // 0x444a80
void SetTrigBit444b10(int b, unsigned int a);                // 0x444b10
void SetTrigBit444bb0(unsigned int a, unsigned int b);       // 0x444bb0
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
MATRIX *OrgMatrices(MESH *mesh, OBJECT *obj, int flags);     // 0x48dc90 (effects.cpp)
int RayWorld(HITRAY2 *ray, int size);
int RayFaces(OBJECT *objs, int n, HITRAY2 *ray);
int RayModels(OBJECT *objs, int n, HITRAY2 *ray, int flags);
int FireShot(struct SHOTREQ *req);
int GetPlayerStat(int id, unsigned char n);                  // 0x4a9b70 (srvgame.cpp)
void AddHole2(OBJECT *obj, PLACE *place, DFINT a, DFINT d, short b, int dx, int dy, int dz); // 0x492ce0 (glass.cpp)
void RemoveSatchels(OBJECT *owner);                          // 0x4d1f40 (projectile.cpp)
void InitObject(OBJECT *obj);                                // 0x466ee0
void PlayDialog(struct ROUNDSOUND *sound);                   // 0x4bda00 (dbf.cpp: a DLGSOUND)
int AddLight(VECTOR *pos, int radius, int color, int mode, int time); // 0x50ca40 (lights.cpp: a GColor)
void Error(char *message);                                   // 0x4c5ee0
void InvertMatrix(MATRIX *m, MATRIX *out);                   // 0x55ee80 (fixmath.cpp)
void InvertScaledMatrix(MATRIX *m, MATRIX *out, int scale);  // 0x55ed70 (fixmath.cpp)
int PointInTriangle(int *p, short *idx, short *verts, int axes); // 0x4192f0 (chardefs.cpp: retail pushes the short here)
}

extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
extern int g_AmmoType;                                       // 0x683ef4
extern int g_RoundIndex;                                     // 0x9d7a84
extern int g_NumTracks;                                      // 0x9d7a80
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f21fc;                                         // 0x9f21fc (not defined yet)
extern OBJECT *g_Objects;                                    // 0x715900
extern int g_NumObjects;                                     // 0x683f10
extern AMMODEF *g_Satchel;                                   // 0xa1150c (weapon.cpp)
extern AMMODEF *g_Claymore;                                  // 0xa05350 (weapon.cpp)
extern int g_Frame;                                          // 0x9f374c (gameloop.cpp)
extern PLAYERSTATE g_PlayerState;                            // 0x96c290 (player.cpp)

// The energy that a round loses in a material (HITRAY +0x58; glass.cpp).
struct MATLOSS {
    int material;
    int loss;
};
MATLOSS g_MatLoss[5] = {                                     // 0x63d060
    { 0x13, 0x140000 },
    { 0x10, 0x40000 },
    { 0xf, 0x140000 },
    { 0x11, 0x40000 },
    { 7, 0x40000 },
};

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
    return obj->func224 == (OBJFN)RoundUpdate;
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

// A request of a shot (client.h's SHOTREQ, which this file does not
// include).
struct SHOTREQ {
    PLACE *pl;                                  // +0x00
    OBJECT *obj;                                // +0x04
    int id;                                     // +0x08, the ammunition
    WEAPONDEF *def;                             // +0x0c
    int bar;                                    // +0x10
    unsigned char c;                            // +0x14, the speed (0 and 0xff: full)
    int unknown18;                              // +0x18
    int unknown1c;                              // +0x1c
    int unknown20;                              // +0x20
    int unknown24;                              // +0x24
    DFINT d;                                      // +0x28, the object that the round comes from
};

// A sound that follows an object (dbf.cpp's DLGSOUND, 0x20 bytes).
struct ROUNDSOUND {
    OBJECT *obj;                                // +0x00
    int sound;                                  // +0x04
    VECTOR *pos;                                // +0x08
    VECTOR *vel;                                // +0x0c
    int channel;                                // +0x10
    int kind;                                   // +0x14
    int volume;                                 // +0x18, 16.16
    short unknown1c;                            // +0x1c
};

// 0x48e2c0: a shot of the request req: the ammunition req->id from the
// place req->pl of req->obj. The bursts of the ammunition (AMMODEF+0xca)
// count in OBJINFO+0x100: a round of a burst after the first one is not
// drawn. Some kinds of ammunition are not rounds: a mark (0x1000), the
// satchel charges go off (0x80), a shotgun (0x400000) and a cone
// (0x200000). The spread of the weapon (WEAPONDEF+0x4c, standing still
// +0x50) turns the round when the session asks for it. The round gets its
// speed, its shooter (+0x134), its time (+0x218 and +0x168, AMMODEF+0x08),
// its ammunition (+0x16c), its mass (+0x174), its side, its model (by the side of the player, the claymores
// with the flag 0x20000), its sound and its light. The result is the
// number of the round.
// near: registers and the order of some stores.
int FireShot(SHOTREQ *req)
{
    unsigned char c;
    WEAPONDEF *def;
    int a18;
    int a1c;
    OBJECT *obj;
    int a20;
    int id;
    int a24;
    PLACE *place;
    OBJECT *from;
    AMMODEF *ammo;
    int level;
    int bar;
    int ok;
    OBJINFO *info;
    int dx;
    int dy;
    OBJECT *r;
    int s1;
    int c1;
    int s2;
    int c2;
    int speed;
    int v;
    int moving;
    ROUNDSOUND snd;
    VECTOR p;

    c = req->c;
    def = req->def;
    a18 = req->unknown18;
    a1c = req->unknown1c;
    obj = req->obj;
    a20 = req->unknown20;
    id = req->id;
    a24 = req->unknown24;
    place = req->pl;
    from = (OBJECT *)req->d;
    ammo = &g_AmmoDefs[id];
    level = req->bar >> 7;
    bar = req->bar & 0x3f;
    ok = 1;
    if (obj && bar)
        place->angle.y += GetPlayerStat(FIELD(obj, 0x178, int), bar);
    if (FIELD(ammo, 0xca, char) && obj && (info = obj->info) != 0) {
        if (g_Frame - FIELD(info, 0xfc, int) <= 0xf8) {
            FIELD(info, 0x100, char)++;
            if (FIELD(obj->info, 0x100, unsigned char) >= FIELD(ammo, 0xca, unsigned char))
                FIELD(obj->info, 0x100, char) = 0;
        } else
            FIELD(info, 0x100, char) = 0;
        if (FIELD(obj->info, 0x100, char))
            ok = 0;
        FIELD(obj->info, 0xfc, int) = g_Frame;
    }
    if (ammo->unknown00 & 0x1000) {
        AddHole2((OBJECT *)ammo, place, (DFINT)obj, 0, (short)a18, a1c, a20, a24);
        return 0;
    }
    if (ammo->unknown00 & 0x80) {
        RemoveSatchels(obj);
        return 0;
    }
    if (ammo->unknown00 & 0x400000)
        return FireSpread(place, obj, id, (short)a18);
    if (ammo->unknown00 & 0x200000) {
        v = FireCone(place, obj, id, (short)a18);
        if (obj->def->category == 3)
            obj->spin += FIELD(ammo, 0xcb, unsigned char) << 20;
        return v;
    }
    if (!def) {
        RandomSpread(&dx, &dy, ammo->unknown18);
        place->angle.x += dx;
        place->angle.y += dy;
    } else if ((obj->flags & 1) && def != (WEAPONDEF *)-1) {
        moving = FIELD(obj, 0x100, int) & 0x20;
        if (!g_Multiplayer) {
            if (g_GameFlags & 0x4000) {
                if (level == 0 && !moving)
                    RandomSpread(&dx, &dy, FIELD(def, 0x50, int));
                else
                    RandomSpread(&dx, &dy, FIELD(def, 0x4c, int));
            } else {
                dx = 0;
                dy = 0;
            }
        } else if (g_GameFlags & 0x2000) {
            if (level == 0 && !moving)
                RandomSpread(&dx, &dy, FIELD(def, 0x50, int));
            else
                RandomSpread(&dx, &dy, FIELD(def, 0x4c, int));
        } else {
            dx = 0;
            dy = 0;
        }
        place->angle.x += dx;
        place->angle.y += dy;
    }
    r = NewRound();
    FIELD(r, 0x15e, short) = a18;
    FIELD(r, 0x178, int) = 0;
    v = place->angle.x;
    SinCos2(place->angle.y & 0xffff0000, &s1, &c1);
    SinCos2(v & 0xffff0000, &s2, &c2);
    c2 = FixedMul22(c2, c1);
    s2 = FixedMul22(s2, c1);
    speed = (ammo->unknown04 << 16) / 62;
    if (c && c != 0xff)
        speed = FixedMul(speed, c << 8);
    r->vel.x = FixedMul22(c2, speed);
    r->vel.y = FixedMul22(s2, speed);
    r->vel.z = FixedMul22(s1, speed);
    FIELD(r, 0xd8, int) = ammo->unknown00;
    r->angle.x = place->angle.x;
    r->angle.y = place->angle.y;
    r->pos.x = place->pos.x;
    r->pos.y = place->pos.y;
    r->pos.z = place->pos.z;
    FIELD(r, 0x54, PLACE) = r->place;
    r->unknown134 = (DFINT)obj;
    r->delay = ammo->unknown08;
    r->anim = ammo->unknown08;
    r->wantspeed = id;
    r->unknown164 = ammo->unknown24;
    r->holder = (OBJECT *)ammo->unknown20;
    FIELD(r, 0x108, int) = 3;
    if (from) {
        FIELD(r, 0x234, int) = FIELD(from, 0x234, int);
        FIELD(r, 0x238, int) = FIELD(from, 0x238, int);
        FIELD(r, 0x23c, int) = FIELD(from, 0x23c, int);
        FIELD(r, 0x240, int) = FIELD(from, 0x240, int);
        FIELD(r, 0xdc, int) = FIELD(from, 0xdc, int);
        r->side = from->side;
    } else
        r->side = 0;
    if (r->side == g_PlayerState.player->side || (v = ammo->sound2) == 0)
        v = ammo->sound1;
    if (g_Claymore == ammo && (ammo->unknown00 & 0x20000) && !(g_GameFlags & 0x8000))
        v = ammo->sound2;
    if (!v) {
        r->used = 0;
        r->def = 0;
        r->model = 0;
    } else {
        if (!(g_GameFlags & 1) || (ammo->unknown00 & 0x20000)) {
            r->used = v;
            InitObject(r);
        } else {
            r->used = 0;
            r->def = 0;
            r->model = 0;
        }
        if (r->def && FIELD(r->def, 0x234, int)) {
            snd.obj = r;
            snd.pos = &r->pos;
            snd.vel = &r->vel;
            snd.channel = 0;
            snd.kind = 0xf;
            snd.sound = FIELD(r->def, 0x234, int);
            snd.volume = 0x10000;
            snd.unknown1c = -1;
            PlayDialog(&snd);
        }
    }
    if (obj) {
        if (obj->flags & 0x10) {
            FIELD(r, 0xd8, int) |= 0x200;
            r->flags |= 0x10;
        }
        if (ammo->unknown00 & 4)
            obj->flags |= 0x800;
        if (ammo->unknown00 & 8)
            obj->flags |= 0x1000;
        if (!(ammo->unknown00 & 0x20))
            obj->flags |= 0x4000;
        if (obj->def->category == 3)
            obj->spin += FIELD(ammo, 0xcb, unsigned char) << 20;
        obj->flags |= 0x8000000;
    }
    if ((v = FIELD(ammo, 0x88, int)) != 0) {
        p.x = place->pos.x;
        p.y = place->pos.y;
        p.z = (v >> 1) + place->pos.z;
        FIELD(r, 0x158, short) = AddLight(&p, v, FIELD(ammo, 0x8c, int), 1, -1);
    }
    if (!ok)
        r->model = 0;
    return g_RoundIndex;
}

// 0x48e9c0: the rounds of a shot of the ammunition type (a shotgun: the
// count +0x40 of the definition, 1..32) from place, each turned at random
// in the spread +0x4c (the yaw both ways, the pitch only up: see
// RETAIL_BUGS.md), with the id id. Returns the number of the last round.
int FireSpread(PLACE *place, OBJECT *owner, int type, short id)
{
    AMMODEF *ammo;
    OBJECT *r;
    int cs2;
    int sn2;
    int sn;
    int cs;
    int speed;
    int i;
    int n;
    int t;
    int yaw;
    int pitch;
    int p;
    int turn;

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
        t = FixedMul(Random(), ammo->unknown4c * 2);
        p = FixedMul(Random(), ammo->unknown4c);
        turn = t - ammo->unknown4c + yaw;
        SinCos2(p + pitch, &sn, &cs);
        SinCos2(turn, &sn2, &cs2);
        cs2 = FixedMul22(cs2, cs);
        sn2 = FixedMul22(sn2, cs);
        speed = (ammo->unknown04 << 16) / 62;
        r->vel.x = FixedMul22(cs2, speed);
        r->vel.y = FixedMul22(sn2, speed);
        r->vel.z = FixedMul22(sn, speed);
        FIELD(r, 0xd8, int) = ammo->unknown00;
        if (owner && (owner->flags & 0x10))
            FIELD(r, 0xd8, int) |= 0x200;
        r->angle.x = place->angle.x;
        r->angle.y = place->angle.y;
        r->pos.x = place->pos.x;
        r->pos.y = place->pos.y;
        r->pos.z = place->pos.z;
        r->unknown134 = (DFINT)owner;
        r->delay = ammo->unknown08;
        r->anim = ammo->unknown08;
        r->unknown164 = ammo->unknown24;
        r->wantspeed = type;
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
// The names of the locals set the order of their stack slots.
int FireCone(PLACE *place, OBJECT *owner, int type, short id)
{
    int sn2;
    int sn;
    int cs;
    float ang;
    float rad;
    int n;
    int pitch;
    int yaw;
    AMMODEF *ammo;
    OBJECT *r;
    int i;
    int cs2;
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
        SinCos2((int)(cos(ang) * rad) + pitch, &sn, &cs);
        SinCos2((int)(sin(ang) * rad) + yaw, &sn2, &cs2);
        cs2 = FixedMul22(cs2, cs);
        sn2 = FixedMul22(sn2, cs);
        speed = (ammo->unknown04 << 16) / 62;
        r->vel.x = FixedMul22(cs2, speed);
        r->vel.y = FixedMul22(sn2, speed);
        r->vel.z = FixedMul22(sn, speed);
        FIELD(r, 0xd8, int) = ammo->unknown00;
        if (owner && (owner->flags & 0x10))
            FIELD(r, 0xd8, int) |= 0x200;
        r->angle.x = place->angle.x;
        r->angle.y = place->angle.y;
        r->pos.x = place->pos.x;
        r->pos.y = place->pos.y;
        r->pos.z = place->pos.z;
        r->unknown134 = (DFINT)owner;
        r->delay = ammo->unknown08;
        r->anim = ammo->unknown08;
        r->unknown164 = ammo->unknown24;
        r->wantspeed = type;
        r->holder = (OBJECT *)ammo->unknown20;
        r->used = 0;
        r->def = 0;
        r->model = 0;
    }
#ifdef DFSRC_MODERN
    if (!owner)     // the test of the shooter (RETAIL_BUGS.md)
        return g_RoundIndex;
#endif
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
// The names of the locals set the order of their stack slots.
int FireRound(PLACE *place, OBJECT *owner, int speed)
{
    AMMODEF *ammo;
    OBJECT *r;
    int cs;
    int sn;
    int sn2;
    int cs2;
    int yaw;

    ammo = &g_AmmoDefs[g_AmmoType];
    if (!g_AmmoType)
        return 0;
    r = NewRound();
    yaw = place->angle.x & 0xffff0000;
    SinCos2(place->angle.y & 0xffff0000, &sn, &cs);
    SinCos2(yaw, &sn2, &cs2);
    cs2 = FixedMul22(cs2, cs);
    sn2 = FixedMul22(sn2, cs);
    speed >>= 6;
    r->vel.x = FixedMul22(cs2, speed);
    r->vel.y = FixedMul22(sn2, speed);
    r->vel.z = FixedMul22(sn, speed);
    FIELD(r, 0xd8, int) = 0x10;
    r->angle.x = place->angle.x;
    r->angle.y = place->angle.y;
    r->pos.x = place->pos.x;
    r->pos.y = place->pos.y;
    r->pos.z = place->pos.z;
    r->unknown134 = (DFINT)owner;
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

// The dot product of a and b (16.16, in 64 bits).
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

typedef MATRIX *(*MATRIXFN3)(char *mesh, OBJECT *obj, int a);

// 0x48eed0: the round r glances off the polygon of hit (+0x7c: the part,
// +0x80: the polygon) of other. n is the normal of the polygon (without a
// polygon: the reverse of the direction of r). The velocity of r turns
// along the surface and keeps 0.35 of its horizontal speed. The part
// (+0x7c of hit) is read again in each expression: with a local for it,
// VC6 keeps the matrix in ebx and loses the zero of ebx.
void RoundRicochet(VECTOR *n, OBJECT *r, char *hit, OBJECT *other)
{
    int len;
    int d;
    int k;
    int t;
    float x;
    float y;
    float z;
    float f;
    char *mdl;
    MATRIX *m;
    char *mesh;
    char *poly;
    short *sn;
    VECTOR v;

    v.x = -r->vel.x;
    v.y = -r->vel.y;
    v.z = -r->vel.z;
    z = (float)v.z;
    y = (float)v.y;
    x = (float)v.x;
    len = (int)sqrt(x * x + y * y + z * z);
    if (len) {
        v.x = FixedDiv(v.x, len);
        t = v.y;
        v.y = FixedDiv(t, len);
        t = v.z;
        v.z = FixedDiv(t, len);
    } else {
        v.z = 0;
        v.y = 0;
        v.x = 0;
    }
    if (((other->flags & 8) && (mdl = (char *)other->unknown2c) != 0)
        || (mdl = (char *)other->model) != 0) {
        if (FIELD(mdl, 0x84, char *) && FIELD(mdl, 0x80, MATRIXFN3)) {
            m = FIELD(mdl, 0x80, MATRIXFN3)(FIELD(mdl, 0x84, char *), other, 0);
            if (FIELD(hit, 0x7c, int) >= 0 && FIELD(hit, 0x7c, int) < FIELD(FIELD(mdl, 0x84, char *), 0x48, int)
                && (m += FIELD(hit, 0x7c, int)) != 0
                && (mesh = FIELD(FIELD(mdl, 0x84, char *), 0x4c, char *) + FIELD(hit, 0x7c, int) * 0x80) != 0
                && FIELD(hit, 0x80, int) >= 0 && FIELD(hit, 0x80, int) < FIELD(mesh, 0xc, int)
                && (poly = FIELD(mesh, 0x10, char *) + FIELD(hit, 0x80, int) * 0x2c) != 0
                && (sn = (short *)(FIELD(mesh, 0x18, char *) + FIELD(poly, 6, short) * 8)) != 0) {
                v.x = sn[0] << 2;
                v.y = sn[1] << 2;
                v.z = sn[2] << 2;
                TransformDir(m, &v, &v);
            }
        }
    }
    d = FixedDot(&v, &r->vel);
    k = r->vel.x * r->vel.x + r->vel.y * r->vel.y;
    f = (float)sqrt((float)k) * (1.0f / 65536.0f);
    Normalize(&r->vel.x, &r->vel.y, &r->vel.z);
    r->vel.x -= FixedMul(v.x, d);
    r->vel.y -= FixedMul(v.y, d);
    r->vel.z -= FixedMul(v.z, d);
    f = f * 0.35f;
    r->vel.x += FixedMul(v.x, 0x10000 - abs(d));
    r->vel.y += FixedMul(v.y, 0x10000 - abs(d));
    r->vel.z += FixedMul(v.z, 0x10000 - abs(d));
    r->vel.x = FixedMul(r->vel.x, (int)(f * 65536.0f));
    r->vel.y = FixedMul(r->vel.y, (int)(f * 65536.0f));
    r->vel.z = FixedMul(r->vel.z, (int)(f * 65536.0f));
    n->x = v.x;
    n->y = v.y;
    n->z = v.z;
}

// The dot product of the row p of a matrix and v in 22-bit fixed point
// (rounded), with a 64-bit sum.
#pragma warning(disable: 4035)
inline int RowDot22(int *p, VECTOR *v)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(p[0], v->x, p[1], v->y, p[2], v->z, 22, 0x200000);
#else
    __asm {
        mov esi, p
        mov edi, v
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
        add eax, 0x200000
        adc edx, 0
        shrd eax, edx, 22
    }
#endif
}
#pragma warning(default: 4035)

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


// 0x48f1f0: the line ray against the bones of the objects (their parts
// that a hit can hurt, OBJECT+0x104): the first one that the line passes
// at less than its radius (part+0x64, 65 percent, the bones 15 and 16 at
// most 0x3000) and size goes into the ray (+0x54: the kind of the hit, +0x58
// 0x13, the object and the part at +0x78 and +0x7c). The objects of the
// side of ray->from (OBJECT+0x285) and the objects with the flag 2 are
// skipped. The result is 1 when nothing is hit.
// near: registers and the order of the loads.
int RayWorld(HITRAY2 *ray, int size)
{
    int t;
    OBJECT *o;
    int r;
    int j;
    VECTOR *dir;
    int i;
    int maxx;
    int minx;
    int maxy;
    int miny;
    int maxz;
    int minz;
    MODEL *model;
    MESHPART *part;
    int *m;
    int qx;
    int qy;
    int qz;
    int d;
    VECTOR c;
    VECTOR p;
    VECTOR v;

    maxx = FIELD(ray, 0x38, int);
    minx = FIELD(ray, 0x2c, int);
    maxy = FIELD(ray, 0x3c, int);
    miny = FIELD(ray, 0x30, int);
    maxz = FIELD(ray, 0x40, int);
    minz = FIELD(ray, 0x34, int);
    ray->hit = 0;
    ray->t = ray->len;
    size += 0xccc;
    o = g_Objects;
    for (i = 0; i < g_NumObjects; i++, o++) {
        if (!o->used)
            continue;
        r = o->radius + size;
        if (minx > o->pos.x + r || maxx < o->pos.x - r || miny > o->pos.y + r || maxy < o->pos.y - r
            || minz > o->pos.z + r || maxz < o->pos.z - r)
            continue;
        if (o == ray->from)
            continue;
        if (FIELD(o, 0x285, char) && FIELD(o, 0x285, char) == FIELD(ray->from, 0x285, char))
            continue;
        if (o->flags & 2)
            continue;
        v.x = o->pos.x - ray->start.x;
        v.y = o->pos.y - ray->start.y;
        v.z = o->pos.z - ray->start.z;
        dir = &ray->dir;
        t = FixedDot(&v, dir);
        if (t < 0)
            continue;
        qx = ray->start.x + FixedMul(t, dir->x);
        qy = ray->start.y + FixedMul(t, ray->dir.y);
        qz = ray->start.z + FixedMul(t, ray->dir.z);
        if (Distance(abs(qx - o->pos.x), abs(qy - o->pos.y), abs(qz - o->pos.z)) > r)
            continue;
        model = o->model;
        if (!model)
            continue;
        m = (int *)OrgMatrices(model->mesh, o, 0);
        for (j = model->mesh->numparts - 1; j >= 0; j--) {
            part = &model->mesh->parts[j];
            if (FIELD(o, 0x104, int) & (1 << j))
                continue;
            c = FIELD(part, 0x58, VECTOR);
            p.x = m[j * 16 + 3] + RowDot22(&m[j * 16], &c);
            p.y = m[j * 16 + 7] + RowDot22(&m[j * 16 + 4], &c);
            p.z = m[j * 16 + 11] + RowDot22(&m[j * 16 + 8], &c);
            v.x = p.x - ray->start.x;
            v.y = p.y - ray->start.y;
            v.z = p.z - ray->start.z;
            t = FixedDot(&v, dir);
            if (t < 0 || t > ray->t)
                continue;
            d = Distance(abs(ray->start.x + FixedMul(t, dir->x) - p.x),
                         abs(ray->start.y + FixedMul(t, ray->dir.y) - p.y),
                         abs(ray->start.z + FixedMul(t, ray->dir.z) - p.z));
            r = FIELD(part, 0x64, int) * 65 / 100 + size;
            if ((j == 15 || j == 16) && r > 0x3000)
                r = 0x3000;
            if (d <= r) {
                ray->unknown54 = FIELD(FIELD(part, 0x10, char *), 0x24, int);
                ray->hit = 1;
                ray->t = t - (FIELD(part, 0x64, int) >> 1);
                ray->index = i;
                ray->unknown7c = j;
                ray->unknown58 = 0x13;
                break;
            }
        }
    }
    return ray->hit == 0;
}

// The sum of the squares of x, y and z (16.16), in 64 bits.
inline int FixedSquare3(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(x, x, y, y, z, z, 16, 0);
#else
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
#endif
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

// The dot product of a normal of shorts (2.14) and p, in 64 bits.
#pragma warning(disable: 4035)
inline int ShortDot14(short *n, VECTOR *p)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(n[0], p->x, n[1], p->y, n[2], p->z, 14, 0);
#else
    __asm {
        mov esi, n
        mov edi, p
        movsx eax, word ptr [esi]
        imul dword ptr [edi]
        mov ebx, eax
        movsx eax, word ptr [esi + 2]
        mov ecx, edx
        imul dword ptr [edi + 4]
        add ebx, eax
        movsx eax, word ptr [esi + 4]
        adc ecx, edx
        imul dword ptr [edi + 8]
        add eax, ebx
        adc edx, ecx
        shrd eax, edx, 14
    }
#endif
}

// a * b / c with a 64-bit product.
inline int MulDiv64(int a, int b, int c)
{
#ifdef DFSRC_NOASM
    return (int)((__int64)a * b / c);
#else
    __asm {
        mov eax, a
        imul b
        idiv c
    }
#endif
}
#pragma warning(default: 4035)

// 0x48f6c0: the line ray against the faces of the models of the n objects
// objs (not those of the ray, nor of the side of ray->to, nor those with
// the flags 2 or 0x20000000), by the nearest point of the line to each
// object: the nearest face that the line crosses from its front (both
// sides with the face flag 1, or with flags when the face has not the flag
// 0x800; the special surfaces 0x11 not with the ray flag 0x8000000) goes
// into the ray. The result is 1 when nothing is hit.
// near: (1) retail tests n in memory at the start (`cmp %eax,0xc(%ebp)`),
// ours loads n into edx. (2) `model = objs->model`: retail loads into eax,
// stores, then copies to edx; ours loads into edx. (3) retail has d1 in
// ecx, the flags in esi and abs(d0) in esi; ours esi, edx and ecx. The
// frame is 0x154 in retail, 0x138 in ours (28 bytes: probably a second
// vector as in RayFaces, and more). Found in wave 4 (do not change back):
// fn as a local, px/py/pz and dx/dy, the nested test of the flags, the
// order of the stores of the hit. Tried: `?:` for the model (no change),
// a local for objs+0x2c (worse).
int RayModels(OBJECT *objs, int n, HITRAY2 *ray, int flags)
{
    int maxx;
    int minx;
    int maxy;
    int miny;
    int maxz;
    int minz;
    int i;
    MODEL *model;
    int scale;
    int px, py, pz;
    int dx, dy;
    MODELMATRIXFN fn;
    int r;
    int t;
    MATRIX *m;
    int count;
    int j;
    MESHPART *part;
    char *face;
    int k;
    short *nrm;
    int d0;
    int d1;
    int a;
    int sum;
    VECTOR v;
    VECTOR lo;
    VECTOR hi;
    VECTOR p0;
    VECTOR p1;
    VECTOR d;
    VECTOR q;
    MATRIX inv;
    char buf[0x58];

    maxx = FIELD(ray, 0x38, int);
    minx = FIELD(ray, 0x2c, int);
    maxy = FIELD(ray, 0x3c, int);
    miny = FIELD(ray, 0x30, int);
    maxz = FIELD(ray, 0x40, int);
    minz = FIELD(ray, 0x34, int);
    ray->t = ray->len;
    ray->hit = 0;
    for (i = 0; i < n; i++, objs++) {
        if (!objs->used)
            continue;
        if ((objs->flags & 2) || (objs->flags & 0x20000000))
            continue;
        r = objs->radius;
        if (!r)
            continue;
        if (minx > objs->pos.x + r || maxx < objs->pos.x - r || miny > objs->pos.y + r
            || maxy < objs->pos.y - r || minz > objs->pos.z + r || maxz < objs->pos.z - r)
            continue;
        if (objs == ray->from || objs == ray->to || objs == ray->fromholder || objs == ray->toholder)
            continue;
        if (FIELD(objs, 0x285, char) && ray->to && FIELD(objs, 0x285, char) == FIELD(ray->to, 0x285, char))
            continue;
        if ((objs->flags & 8) && FIELD(objs, 0x2c, MODEL *))
            model = FIELD(objs, 0x2c, MODEL *);
        else
            model = objs->model;
        if (!model)
            continue;
        scale = 0;
        if ((t = objs->unknown12c) != 0 || (t = objs->def->unknown184) != 0)
            scale = t;
        if (scale)
            r = FixedMul(FIELD(model, 0x60, int), scale);
        else
            r = FIELD(model, 0x60, int);
        if (FIELD(ray, 0x2c, int) > objs->pos.x + r || FIELD(ray, 0x38, int) < objs->pos.x - r
            || FIELD(ray, 0x30, int) > objs->pos.y + r || FIELD(ray, 0x3c, int) < objs->pos.y - r
            || FIELD(ray, 0x34, int) > objs->pos.z + r || FIELD(ray, 0x40, int) < objs->pos.z - r)
            continue;
        v.x = objs->pos.x - ray->start.x;
        v.y = objs->pos.y - ray->start.y;
        v.z = objs->pos.z - ray->start.z;
        t = FixedDot(&v, &ray->dir);
        px = ray->start.x + FixedMul(t, ray->dir.x);
        py = ray->start.y + FixedMul(t, ray->dir.y);
        pz = ray->start.z + FixedMul(t, ray->dir.z);
        dx = abs(px - objs->pos.x);
        dy = abs(py - objs->pos.y);
        if (Distance(dx, dy, abs(pz - objs->pos.z)) > r)
            continue;
        fn = model->matrix;
        m = fn(model->mesh, objs, 0);
        if (!m)
            continue;
        count = model->mesh->numparts;
        part = model->mesh->parts;
        for (j = 0; j < count; j++, m++, part++) {
            if (m->m[15] & 3)
                continue;
            if (scale)
                InvertScaledMatrix(m, &inv, scale);
            else
                InvertMatrix(m, &inv);
            v.x = inv.m[3] + ray->start.x;
            v.y = inv.m[7] + ray->start.y;
            v.z = inv.m[11] + ray->start.z;
            p0.x = RowDot22(inv.m, &v);
            p0.y = RowDot22(inv.m + 4, &v);
            p0.z = RowDot22(inv.m + 8, &v);
            v.x = inv.m[3] + ray->end.x;
            v.y = ray->end.y + inv.m[7];
            v.z = ray->end.z + inv.m[11];
            p1.x = RowDot22(inv.m, &v);
            p1.y = RowDot22(inv.m + 4, &v);
            p1.z = RowDot22(inv.m + 8, &v);
            TransformDir(&inv, &ray->dir, &d);
            lo.x = p0.x < p1.x ? p0.x : p1.x;
            hi.x = p0.x > p1.x ? p0.x : p1.x;
            lo.y = p0.y < p1.y ? p0.y : p1.y;
            hi.y = p0.y > p1.y ? p0.y : p1.y;
            lo.z = p0.z < p1.z ? p0.z : p1.z;
            hi.z = p0.z > p1.z ? p0.z : p1.z;
            face = (char *)part->faces;
            for (k = 0; k < part->numfaces; k++, face += 0x2c) {
                if (lo.x > FIELD(face, 0x10, int) || hi.x < FIELD(face, 0x0c, int)
                    || lo.y > FIELD(face, 0x18, int) || hi.y < FIELD(face, 0x14, int)
                    || lo.z > FIELD(face, 0x20, int) || hi.z < FIELD(face, 0x1c, int))
                    continue;
                if (FIELD(face, 0x24, int) & 0x100)
                    continue;
                if (FIELD(face, 0x28, char) == 0x11 && (FIELD(ray, 0x28, int) & 0x8000000))
                    continue;
                nrm = FIELD(part, 0x18, short *) + FIELD(face, 0x06, short) * 4;
                d0 = FIELD(face, 0x08, int) + ShortDot14(nrm, &p0);
                d1 = FIELD(face, 0x08, int) + ShortDot14(nrm, &p1);
                if (d0 <= 0) {
                    if (d1 <= 0)
                        continue;
                } else if (d1 > 0)
                    continue;
                if (!(FIELD(face, 0x24, int) & 1)) {
                    if (flags) {
                        if ((FIELD(face, 0x24, int) & 0x800) && !(d0 > 0 && d1 <= 0))
                            continue;
                    } else if (!(d0 > 0 && d1 <= 0))
                        continue;
                }
                a = abs(d0);
                sum = abs(d1) + a;
                if (a > sum) {
                    sprintf(buf, "Rounds Divide Error: %i / %i", a, sum);
                    Error(buf);
                    t = 0x40000000;
                } else
                    t = MulDiv64(ray->len, a, sum);
                if (t > ray->t)
                    continue;
                q.x = FixedMul(t, d.x) + p0.x;
                q.y = FixedMul(t, d.y) + p0.y;
                q.z = FixedMul(t, d.z) + p0.z;
                if (PointInTriangle((int *)&q, (short *)face, (short *)part->verts, nrm[3])) {
                    ray->unknown54 = FIELD(face, 0x24, int);
                    ray->unknown58 = FIELD(face, 0x28, unsigned char);
                    ray->index = i;
                    ray->hit = 1;
                    ray->t = t;
                    ray->unknown7c = j;
                    ray->unknown80 = k;
                }
            }
        }
    }
    return ray->hit == 0;
}

// 0x48ff40: the line ray against the faces of the models of the n objects
// objs (not those of the ray, nor of the side of ray->to, nor those with
// the flag 2): the first face that the line crosses (in the box of the
// face and in its triangle) goes into the ray (its flags at +0x54, its
// material at +0x58, the object, the part and the face at +0x78..+0x80).
// The result is 1 when nothing is hit.
// near: the loop of the parts (retail 0x4900e6..0x490579) and the stack
// slots. Retail loads scale from its slot at the test (`mov -0x6c(%ebp),
// %ecx; test; je; push %ecx`), has the mesh in ecx before the loop, and
// increments j, m and part in ecx, eax and ebx at the end of the loop. Ours
// keeps scale in edx over the loop, has the mesh in ebx, and increments j
// and part in memory. All other instructions agree. Found in wave 4 (do not
// change back): two vectors (v, w), six ints for the box, np, fn as a
// local, the order of the first statements and of the stores of the hit,
// the if/else form of the test of d0 and d1, nrm[3] as an int. Tried for
// the loop, no change: the order of the declarations, the names of v and w
// (they exchange their slots only), scale through t as in RayModels, the
// order of the operands of the sums of v.
int RayFaces(OBJECT *objs, int n, HITRAY2 *ray)
{
    VECTOR p0;
    VECTOR p1;
    int a;
    int t;
    VECTOR d;
    char *face;
    MESHPART *part;
    VECTOR q;
    MATRIX *m;
    int d0;
    int d1;
    int i;
    VECTOR w;
    int j;
    short *nrm;
    int k;
    int scale;
    VECTOR v;
    int loz, hiz;
    int loy, hiy, lox, hix;
    MATRIX inv;
    int maxx;
    int minx;
    int np;
    int maxy;
    int miny;
    MODEL *model;
    int r;
    MODELMATRIXFN fn;

    minx = FIELD(ray, 0x2c, int) - 0x800000;
    maxx = FIELD(ray, 0x38, int) + 0x800000;
    miny = FIELD(ray, 0x30, int) - 0x800000;
    maxy = FIELD(ray, 0x3c, int) + 0x800000;
    ray->hit = 0;
    ray->t = ray->len;
    for (i = 0; i < n; i++, objs++) {
        if (!objs->used)
            continue;
        if (minx > objs->pos.x || maxx < objs->pos.x)
            continue;
        if (miny > objs->pos.y || maxy < objs->pos.y)
            continue;
        if (objs == ray->from || objs == ray->to || objs == ray->fromholder || objs == ray->toholder)
            continue;
        if (objs->flags & 2)
            continue;
        if (FIELD(objs, 0x285, char) && ray->to && FIELD(objs, 0x285, char) == FIELD(ray->to, 0x285, char))
            continue;
        if (!(objs->flags & 8) || !(model = FIELD(objs, 0x2c, MODEL *)))
            if (!(model = objs->model))
                continue;
        r = FIELD(model, 0x60, int);
        if (FIELD(ray, 0x2c, int) > objs->pos.x + r || FIELD(ray, 0x38, int) < objs->pos.x - r
            || FIELD(ray, 0x30, int) > objs->pos.y + r || FIELD(ray, 0x3c, int) < objs->pos.y - r
            || FIELD(ray, 0x34, int) > objs->pos.z + r || FIELD(ray, 0x40, int) < objs->pos.z - r)
            continue;
        fn = model->matrix;
        m = fn(model->mesh, objs, 0);
        if (!m)
            continue;
        scale = 0;
        if (objs->unknown12c)
            scale = objs->unknown12c;
        else if (objs->def->unknown184)
            scale = objs->def->unknown184;
        np = model->mesh->numparts;
        part = model->mesh->parts;
        for (j = 0; j < np; j++, m++, part++) {
            if (m->m[15] & 3)
                continue;
            if (scale)
                InvertScaledMatrix(m, &inv, scale);
            else
                InvertMatrix(m, &inv);
            v.x = inv.m[3] + ray->start.x;
            v.y = ray->start.y + inv.m[7];
            v.z = ray->start.z + inv.m[11];
            p0.x = RowDot22(inv.m, &v);
            p0.y = RowDot22(inv.m + 4, &v);
            p0.z = RowDot22(inv.m + 8, &v);
            w.x = ray->end.x + inv.m[3];
            w.y = ray->end.y + inv.m[7];
            w.z = ray->end.z + inv.m[11];
            p1.x = RowDot22(inv.m, &w);
            p1.y = RowDot22(inv.m + 4, &w);
            p1.z = RowDot22(inv.m + 8, &w);
            TransformDir(&inv, &ray->dir, &d);
            lox = p0.x < p1.x ? p0.x : p1.x;
            hix = p0.x > p1.x ? p0.x : p1.x;
            loy = p0.y < p1.y ? p0.y : p1.y;
            hiy = p0.y > p1.y ? p0.y : p1.y;
            loz = p0.z < p1.z ? p0.z : p1.z;
            hiz = p0.z > p1.z ? p0.z : p1.z;
            face = (char *)part->faces;
            for (k = 0; k < part->numfaces; k++, face += 0x2c) {
                if (lox > FIELD(face, 0x10, int) || hix < FIELD(face, 0x0c, int)
                    || loy > FIELD(face, 0x18, int) || hiy < FIELD(face, 0x14, int)
                    || loz > FIELD(face, 0x20, int) || hiz < FIELD(face, 0x1c, int))
                    continue;
                if ((FIELD(face, 0x24, int) & 0x100) || (FIELD(face, 0x24, int) & 2))
                    continue;
                nrm = FIELD(part, 0x18, short *) + FIELD(face, 0x06, short) * 4;
                d0 = FIELD(face, 0x08, int) + ShortDot14(nrm, &p0);
                d1 = FIELD(face, 0x08, int) + ShortDot14(nrm, &p1);
                if (d0 <= 0) {
                    if (d1 <= 0)
                        continue;
                } else if (d1 > 0)
                    continue;
                a = abs(d0);
                t = MulDiv64(ray->len, a, abs(d1) + a);
                if (t > ray->t)
                    continue;
                q.x = FixedMul(t, d.x) + p0.x;
                q.y = FixedMul(t, d.y) + p0.y;
                q.z = FixedMul(t, d.z) + p0.z;
                if (PointInTriangle((int *)&q, (short *)face, (short *)part->verts, nrm[3])) {
                    ray->unknown54 = FIELD(face, 0x24, int);
                    ray->unknown58 = FIELD(face, 0x28, unsigned char);
                    ray->t = t;
                    ray->index = i;
                    ray->hit = 1;
                    ray->unknown7c = j;
                    ray->unknown80 = k;
                    return 0;
                }
            }
        }
    }
    return ray->hit == 0;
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

// The object that fired the round r (OBJECT+0x134).
#define SHOOTER(r) ((OBJECT *)(r)->unknown134)

// 0x4907e0: the damage of the round r to obj (hit: the part, +0x7c, and
// the kind of the hit, +0x58): the damage of the ammunition to a soldier
// of the first 256 objects, or to another object (500 on a server with
// 0x9f21fc); none for the parts that a hit does not hurt; six times on
// the head of an animal with flag 0x200 (parts 2, 3, 6, 7), three times
// on part 14 of a soldier; the triggers of the hit; the kill; the event
// of the hit. 0 when the round stops: friendly fire that is not allowed,
// or the hit kinds 0x11, 0x10, 0x13, 7. Retail jumps from the test of the
// friendly fire to the last return 0: a goto to it gives the same code.
int RoundDamage(OBJECT *r, OBJECT *obj, char *hit)
{
    AMMODEF *a;
    OBJDEF *def;
    OBJECT *s;
    int dmg;
    int k;
    int f;
    WEAPONDEF *wd;

    a = (AMMODEF *)GetAmmoDef(r->wantspeed);
    def = obj->def;
    if (!def)
        return 0;
    s = SHOOTER(r);
    if (g_Multiplayer && !g_IsHost)
        dmg = 0;
    else if (s && OBJINDEX(s) < 0x100 && !(s->flags & 1))
        dmg = a->unknown2c;
    else if (g_Multiplayer && g_IsHost && g_9f21fc)
        dmg = 500;
    else
        dmg = a->unknown28;
    if (obj->flags & 0x40000000)
        dmg = 0;
    if (FIELD(def, 0x160, short) == -1)
        dmg = 0;
    if (dmg < FIELD(def, 0x160, short))
        dmg = 0;
    if (FIELD(obj, 0xf8, int))
        dmg = 0;
    if (def->category == 3) {
        if (def->flags & 0x200) {
            k = FIELD(hit, 0x7c, int);
            if (k == 2 || k == 3 || k == 6 || k == 7) {
                dmg *= 6;
                obj->flags |= 0x8000;
            }
        } else if (FIELD(hit, 0x7c, int) == 14) {
            dmg *= 3;
            obj->flags |= 0x8000;
        }
    }
    if ((def->flags & 0x40000000) && dmg >= obj->health)
        dmg = obj->health - 1;
    f = 0;
    if (g_Satchel && (FIELD(g_Satchel, 0x14, int) == obj->used || FIELD(g_Satchel, 0x10, int) == obj->used))
        f = 1;
    if (g_Claymore && (FIELD(g_Claymore, 0x14, int) == obj->used || FIELD(g_Claymore, 0x10, int) == obj->used))
        f = 1;
    if (SHOOTER(r)) {
        if (!f && SHOOTER(r)->side == obj->side && (g_GameFlags & 0x200) && obj->info
            && !(FIELD(obj->info, 0x34, int) & 0x200)) {
            if (g_Multiplayer)
                goto no;
            if (SHOOTER(r) != g_PlayerState.player)
                return 0;
        }
        if (g_IsHost) {
            SetTrigBit4449f0(SHOOTER(r)->group, obj->group);
            SetTrigBit444a80(SHOOTER(r)->pathid, obj->group);
            SetTrigBit444b10(SHOOTER(r)->group, obj->pathid);
            SetTrigBit444bb0(SHOOTER(r)->pathid, obj->pathid);
        }
    }
    if (obj->health > 0 && dmg >= obj->health && !FIELD(obj, 0xf8, int)) {
        if (!(obj->flags & 0xc)) {
            if (r->unknown15e) {
                wd = FindWeaponDef(r->unknown15e);
                if (wd && (wd->flags & 0x1000))
                    obj->flags |= 0x100;
            }
            Killed(SHOOTER(r), obj, 1.0f);
            Nothing(SHOOTER(r), obj);
        }
        if (!g_IsHost)
            goto event;
        if (obj->flags & 1) {
            if (++FIELD(r, 0x178, int) > 1)
                obj->flags |= 0x10000000;
            obj->unknown15e = r->unknown15e;
            obj->explosion = r->unknown134;
            if (obj->func22c)
                ((void (*)(OBJECT *, int, int))obj->func22c)(obj, 4, 0);
        }
    }
    if (g_IsHost && dmg && obj->health > 0) {
        obj->health -= dmg;
        if (!(obj->def->flags & 0x20))
            obj->explosion = r->unknown134;
    }
event:
    MakeEvent(r, &g_Event);
    FIELD(&g_Event, 0x30, int) = dmg;
    g_Event.kind = FIELD(hit, 0x7c, int);
    FIELD(&g_Event, 0x48, OBJECT *) = obj;
    if (obj->func22c)
        ((void (*)(OBJECT *, int, int))obj->func22c)(obj, 1, 0);
    if (!(obj->flags & 0xc) && g_PlayerState.player == obj && dmg > 5)
        PlayerHitFlash(r, &r->pos);
    k = FIELD(hit, 0x58, int);
    if (k) {
        if (k == 0x11)
            return 0;
        if (k == 0x10)
            return 0;
        if (k == 0x13)
            return 0;
        if (k == 7)
no:         return 0;
    }
    return 1;
}
