// glass.cpp -- the rounds in flight and what they hit: the new rounds (the
// ring of 512 objects of rounds.cpp), the marks of the hits (HOLE), the
// objects that are tracked (TRACK), the hits on the side of the shooter,
// the glass of the windows (GLASS1..4) and the event of a hit.
// Reconstructed for dfsrc from dfbhd.exe (0x490bb0..0x494400). The name of
// the file is ours.

#include "dfint.h"
#include <math.h>
#include <string.h>
#include "ammodef.h"
#include "objtype.h"
#include "game.h"
#include "world.h"
#include "script.h"
#include "sky.h"

extern "C" {
int MaxHealth(OBJECT *obj);                                  // 0x441b90
void FreeObjectEffect(OBJECT *obj);                          // 0x55ce50
void RemoveLight(int id);                                    // 0x50cbb0 (lights.cpp)
void UntouchObject(OBJECT *obj);                             // 0x441ab0
void TouchObject(OBJECT *obj);                               // 0x441a80
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void ServerTeamKill(OBJECT *obj, OBJECT *src);               // 0x4aee40
void ServerTeamHurt(OBJECT *obj, OBJECT *src);               // 0x4af0d0

void RoundDrag(OBJECT *r);
OBJECT *NewRound(void);
void MoveRound(OBJECT *r);
void MoveRounds(void);
void AddPointHoles(OBJECT *src, OBJECT *obj, MODEL *model, char *name, short b);
void AddHole(OBJECT *obj, VECTOR *pos, int a, short b, int u1, int u2, int u3, float c);
void AddHole2(OBJECT *obj, PLACE *place, DFINT a, DFINT d, short b, int dx, int dy, int dz);
void FriendlyHit(OBJECT *obj, char *hit);
EVENT *GetEvent(void);
void MakeEvent(OBJECT *obj, EVENT *e);
OBJECT *FindRound(int id);
TRACK *TrackObject(OBJECT *obj, TRACK *t, int arg);
int IsThirdPerson(void);                                     // 0x52ce00
int WeaponMode1(void);                                       // 0x488d90 (player.cpp)
void TracerSound(OBJECT *r);
void SoldierRoundHit(OBJECT *obj, char *hit);
void RoundPassBy(char *ray, OBJECT *r);
void RoundHitGround(OBJECT *r, int x, int y, int z, VECTOR *n);
void RoundHitObject(OBJECT *r, int x, int y, int z, char *hit, char *res, int *out);
void RoundHitWater(OBJECT *r, int x, int y, int z);
void FindObjectPlane(OBJECT *obj);                           // 0x475460 (bms.cpp)
void RoundHitThing(OBJECT *r, int x, int y, int z, int kind, char *hit, int *out, int *flags);
void PartHitSound(OBJECT *obj, int part, DFINT unused, VECTOR *pos); // 0x43cc60 (savegame.cpp)
int GroundHeight(int x, int y);                              // 0x5409a0 (polytrnmp.cpp)
int TerrainTypeAt(int x, int y);                             // 0x5406c0 (polytrnmp.cpp)
int GroundZ(int x, int y);                                   // 0x540900 (polytrnmp.cpp)
void MapCrater(int x, int y, int kind);                      // 0x5432e0 (tiles.cpp)
int RoundDamage(OBJECT *r, OBJECT *obj, char *hit);          // 0x4907e0 (rounds.cpp)
void RoundLoseEnergy(int loss, OBJECT *r);                   // 0x4905f0 (rounds.cpp)
void AddHudHit(OBJECT *obj, VECTOR *pos, int arg);           // 0x50afb0 (hudmisc.cpp: hud.h has int kind)
struct MATLOSS {
    int material;
    int loss;
};
extern "C++" MATLOSS g_MatLoss[5];                                 // 0x63d060 (rounds.cpp)
extern "C++" OBJECT *g_Objects2;                                   // 0x715908
extern "C++" int ChooseAnim(OBJECT *obj, int kind, int side, int flags);  // 0x43dc00 (dlgitems.cpp)
void Killed(OBJECT *obj, OBJECT *other, float how);          // 0x4a5f90 (server.h: its int is a float)
void Nothing(OBJECT *a, OBJECT *b);                          // 0x5382e0 (an empty function)
void BlastObject(OBJECT *obj, struct BLAST *b, int dist, int radius);
void UpdateBlasts(void);
int HasCharAttr(char id, int bit);                           // 0x418ec0 (chardefs.cpp)
void SoldierHit(OBJECT *obj, struct HITDEF *def, DFINT a);     // 0x4758c0 (bms.cpp)
void FriendlyHit(OBJECT *obj, char *hit);
int VisibleParts(OBJECT *obj, int a, struct AINODE *node, VECTOR *pos, int dist, int b, int c); // 0x4c3fa0
int VisibleParts2(OBJECT *a, OBJECT *b, VECTOR *p, VECTOR *q, int h); // 0x4c4140
int PlaySound3(DFINT soundset, VECTOR *pos, OBJECT *obj);      // 0x4be5d0 (dbf.cpp)
void StopEffect(EFFECT *effect);                             // 0x55d190
int SpawnParticle(PARTICLE *particle, int flags);            // 0x55bf40
void PlayerKilledPlayer(OBJECT *source, OBJECT *obj, DFINT a, int b); // 0x4a60a0
extern "C++" void TreeUpdate(OBJECT *obj, int event);                     // 0x403890 (objtype.cpp)
void BlastGlass(OBJECT *obj, struct BLAST *b, int radius, char *name); // 0x527850 (not written yet)
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int AttachPoint(VECTOR *out, OBJECT *obj);                   // 0x441800
void PlayerHitFlash(OBJECT *obj, VECTOR *pos);               // 0x4898b0 (player.cpp)
void Killed(OBJECT *obj, OBJECT *other, float how);          // 0x4a5f90 (srvgame.cpp)
void Nothing(OBJECT *a, OBJECT *b);                          // 0x5382e0 (an empty function)
void AmmoEffect(AMMODEF *a, int type, IMPACT *p);            // 0x40f5f0 (ammodef.cpp)
void AddMarker(int x, int y, int z, int r, int kind, int flags, int perm, int value); // 0x43d1b0
int Random(void);                                            // 0x55e820
void InvertMatrix(MATRIX *m, MATRIX *out);                   // 0x55ee80 (fixmath.cpp)
void InvertScaledMatrix(MATRIX *m, MATRIX *out, int scale);  // 0x55ed70 (fixmath.cpp)
}

extern int g_Multiplayer;                                    // 0x9f2188
extern LISTENER g_Listener;                                  // 0x9fbaa0 (dbf.cpp)

OBJECT g_PassBy;                                             // 0x9d77e0, the place where a round passed the listener
extern OBJECT *g_Objects;                                    // 0x715900

extern int g_IsHost;                                         // 0x9f2190
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
// The drag of a round is relative to the place of the sun (g_Wind, the
// x, y and z of g_Sun at 0xe19dc0, sky.h).
extern OBJECT g_Rounds[512];                                 // 0x983970
extern char g_RoundUsed[512];                                // 0x96eb50
extern int g_NumHoles;                                       // 0x96ed50
extern HOLE g_Holes[30];                                     // 0x9d71c8
extern TRACK g_Tracks[128];                                  // 0x96ed70
extern int g_TrackIndex;                                     // 0x9d7170
extern EVENT g_Event;                                        // 0x9d7178

#include "blk_client.h"

unsigned short g_RoundId;                                    // 0x9d7a7c, 0xffff: a new number
extern "C" char g_Camera[];                                  // 0x715930 (render.cpp)
#define g_EyePos (*(VECTOR *)(g_Camera + 0x04))             // 0x715934
extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_TracerNear (g_CtrlRegs[56])                        // 0xb5bbd4
#define g_TracerFar (g_CtrlRegs[57])                         // 0xb5bbd8

int g_NumTracks;                                             // 0x9d7a80
int g_RoundIndex;                                            // 0x9d7a84
int g_RoundSeq;                                              // 0x9d7a88

// 0x490bc0: the round r on the ray (+0x00 the start, +0x18 the direction,
// 16.16; +0x44 the shooter) passes the listener: the sound of the pass by
// at the nearest point (in g_PassBy), and the hit mark of the HUD from
// an enemy shooter. Once a round (+0xd8 flag 0x800000).
// near: retail keeps r in ebx and a in a frame slot, and puts dx and the
// operands of FixedMul in the home slots of ray and r (ours: a in ebx).
void RoundPassBy(char *ray, OBJECT *r)
{
    AMMODEF *a;
    int dx;
    int dy;
    int dz;
    int t;
    int x;
    int y;
    int z;
    OBJECT *s;
    IMPACT e;

    a = &g_AmmoDefs[FIELD(r, 0x16c, int)];
    dx = g_Listener.x - FIELD(ray, 0, int);
    dy = g_Listener.y - FIELD(ray, 4, int);
    dz = g_Listener.z - FIELD(ray, 8, int);
    t = FixedMul(dx, FIELD(ray, 0x18, int)) + FixedMul(dy, FIELD(ray, 0x1c, int)) + FixedMul(dz, FIELD(ray, 0x20, int));
    if (g_PlayerState.player && t >= 0 && t < a->unknown9c
        && (FIELD(r, 0x134, int) != FIELD(ray, 0x44, int) || t >= 0x10000)) {
        x = FIELD(ray, 0, int) + FixedMul(t, FIELD(ray, 0x18, int));
        y = FixedMul(t, FIELD(ray, 0x1c, int)) + FIELD(ray, 4, int);
        z = FixedMul(t, FIELD(ray, 0x20, int)) + FIELD(ray, 8, int);
        memset(&g_PassBy, 0, sizeof(g_PassBy));
        g_PassBy.pos.x = x;
        g_PassBy.pos.y = y;
        g_PassBy.pos.z = z;
        e.unknown00 = 0;
        e.unknown04 = 0;
        e.pos.x = x;
        e.pos.y = y;
        e.pos.z = z;
        e.flags = 0xc0000000;
        e.unknown18 = (DFINT)r;
        AmmoEffect(a, 3, &e);
        s = FIELD(r, 0x134, OBJECT *);
        if (s && !(a->unknown00 & 0x20) && s->side != g_PlayerState.player->side)
            AddHudHit(s, &s->pos, 1);
        FIELD(r, 0xd8, int) |= 0x800000;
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

// The length of (x, y, z) (16.16; the square root is rounded by the FPU).
inline int FixedLength(int z, int y, int x)
{
    x = FixedMul(x, x) + FixedMul(y, y) + FixedMul(z, z);
#ifdef DFSRC_NOASM
    x = dfsrc_isqrt(x);
#else
    __asm {
        fild x
        fsqrt
        fistp x
    }
#endif
    return x;
}

// 0x490d60: the round r hits the water at x, y, z: the plane under that
// place (g_PassBy), the mark (when the ammunition makes one and r is
// still fast), the effect of the impact on the ground type there, the
// crater of the map, the event of the round. A round that goes on (flag
// 0x100000 of +0xd8) is slowed down in the water and rests on the ground
// when it is slow; another one ends.
// Retail bug: it reads OBJECT+0x16c of r before it tests r for 0.
void RoundHitWater(OBJECT *r, int x, int y, int z)
{
    AMMODEF *a;
    int v;
    int t;
    IMPACT e;
    PLACE pl;

#ifdef DFSRC_MODERN
    if (!r)     // the test before the reads (RETAIL_BUGS.md)
        return;
#endif
    a = &g_AmmoDefs[r->wantspeed];
    pl.pos.x = x;
    pl.pos.y = y;
    pl.pos.z = z;
    pl.angle.y = r->angle.y;
    pl.angle.z = r->angle.z;
    pl.angle.x = r->angle.x;
    if (!r)
        return;
    g_PassBy = *r;
    g_PassBy.pos.x = x;
    g_PassBy.pos.y = y;
    g_PassBy.pos.z = z;
    FindObjectPlane(&g_PassBy);
    if (a->unknown38) {
        if (r->anim - r->delay >= a->unknown0c)
            AddHole2((OBJECT *)a, &pl, r->unknown134, 0, r->unknown15e, 0, 0, 0);
        else {
            EndRound(r);
            return;
        }
    }
    e.unknown00 = 0;
    e.unknown04 = 0;
    e.pos.x = x;
    e.pos.y = y;
    e.pos.z = GroundHeight(x, y);
    e.flags = 0xc0000200;
    e.unknown18 = (DFINT)r;
    t = TerrainTypeAt(x, y);
    AmmoEffect(a, t + 4, &e);
    MapCrater(x, y, *(unsigned short *)((char *)a + 0x84));
    MakeEvent(r, &g_Event);
    FIELD(&g_Event, 0x30, int) = 0;
    FIELD(&g_Event, 0x48, int) = 0;
    if (FIELD(r, 0xd8, int) & 0x100000) {
        v = FixedLength(r->vel.z, r->vel.y, r->vel.x);
        r->vel.x -= FixedMul(r->vel.x, 0x8000);
        r->vel.y -= FixedMul(r->vel.y, 0x8000);
        r->vel.z -= FixedMul(r->vel.z, 0x18000);
        if (v < 0x21 && r->vel.z > 0) {
            r->vel.x = 0;
            r->vel.y = 0;
            r->vel.z = 0;
            y = r->pos.y;
            x = r->pos.x;
            r->pos.z = GroundZ(x, y);
            FIELD(r, 0xd8, int) |= 0x402;
        }
        return;
    }
    r->delay = 0;
    EndRound(r);
}

// 0x491060: the round r hits the vehicle (kind 1) or the static thing of
// hit (its number at +0x78) at x, y, z. A round that flew less than the
// time of its ammunition (+0x0c) ends. Else the thing gets its velocity,
// r loses the energy of the material (+0x58) and a static thing of the
// category 5 the part (+0x7c); the impact (a copy of r a little back,
// at its plane), the damage, the mark, and the end of r. *out is 1 while
// r goes on.
// near: our compiler merges the two inlined copies of EndRound (retail
// keeps both: the first with a zero in edi and its own epilogue).
void RoundHitThing(OBJECT *r, int x, int y, int z, int kind, char *hit, int *out, int *flags)
{
    AMMODEF *a;
    OBJECT *obj;
    int mat;
    int len;
    int dx;
    int dy;
    int dz;
    float fx;
    float fy;
    float fz;
    int i;
    PLACE pl;
    IMPACT e;
    OBJECT copy;

    a = GetAmmoDef(r->wantspeed);
    pl.pos.x = x;
    pl.pos.y = y;
    pl.pos.z = z;
    pl.angle.y = r->angle.y;
    pl.angle.z = r->angle.z;
    pl.angle.x = r->angle.x;
    if (r->anim - r->delay < FIELD(a, 0xc, int)) {
        EndRound(r);
        return;
    }
    if (kind == 1)
        obj = &g_Objects2[FIELD(hit, 0x78, int)];
    else
        obj = &g_ObjectsB[FIELD(hit, 0x78, int)];
    if (obj && obj->def) {
        mat = FIELD(hit, 0x58, int);
        if (obj->info)
            *(PLACE *)((char *)obj->info + 0xd8) = *(PLACE *)r->motion;
        for (i = 0; i < 5; i++) {
            if (g_MatLoss[i].material == mat) {
                RoundLoseEnergy(g_MatLoss[i].loss, r);
                break;
            }
        }
        if (mat == 0xf && !(obj->flags & 8) && obj->def->category == 5) {
            PartHitSound(obj, FIELD(hit, 0x7c, int), (DFINT)flags, &pl.pos);
            obj->hitmask |= 1 << FIELD(hit, 0x7c, int);
            if (FIELD(r, 0xd8, int) & 0x1c0000)
                *out = 1;
        }
        if (r->delay > 0)
            *out = 1;
        dz = -r->vel.z;
        dy = -r->vel.y;
        dx = -r->vel.x;
        fz = (float)dz;
        fy = (float)dy;
        fx = (float)dx;
        len = (int)sqrt(fx * fx + fy * fy + fz * fz);
        if (len) {
            dx = FixedDiv(dx, len);
            dy = FixedDiv(dy, len);
            dz = FixedDiv(dz, len);
        } else {
            dz = 0;
            dy = 0;
            dx = 0;
        }
        e.unknown00 = (DFINT)hit;
        e.unknown04 = (DFINT)obj;
        e.pos.x = x;
        e.pos.y = y;
        e.pos.z = z;
        e.unknown18 = (DFINT)&copy;
        copy = *r;
        copy.pos.x += dx;
        copy.pos.y += dy;
        copy.pos.z += dz;
        e.flags = 0xc0000200;
        FindObjectPlane(&copy);
        AmmoEffect(a, mat + 4, &e);
        if (obj == g_PlayerState.player)
            AmmoEffect(a, 2, &e);
    }
    if (RoundDamage(r, obj, hit)) {
        r->delay = 0;
        if (FIELD(a, 0x38, short)) {
            AddHole2((OBJECT *)a, &pl, r->unknown134, (DFINT)obj, r->unknown15e, 0, 0, 0);
            r->delay = 0;
        }
    } else
        *out = 0;
    if (r->delay <= 0)
        EndRound(r);
}

// 0x491490: the round r hits the object of hit (its number at +0x78) at
// x, y, z: the round goes through it or loses energy, the effect of the
// impact (on the player: without the sound of a hit by his own side; on
// another soldier: not when he is of the group of the player and has at
// least half of his health), the mark (not on a client of a network game),
// and the end of r. When r goes on and out is given, *out is 0 and res
// gets the object.
void RoundHitObject(OBJECT *r, int x, int y, int z, char *hit, char *res, int *out)
{
    AMMODEF *a;
    OBJECT *obj;
    OBJECT *s;
    int n;
    IMPACT e;
    PLACE pl;

    a = &g_AmmoDefs[r->wantspeed];
    obj = &g_Objects[FIELD(hit, 0x78, int)];
    pl.pos.x = x;
    pl.pos.y = y;
    pl.pos.z = z;
    pl.angle.y = r->angle.y;
    pl.angle.z = r->angle.z;
    pl.angle.x = r->angle.x;
    if (r->delay > 0 && !(FIELD(r, 0xd8, int) & 1)) {
        if (RoundDamage(r, obj, hit))
            r->delay = 0;
    }
    if (!a->unknown38)
        RoundLoseEnergy(0x140000, r);
    e.unknown00 = (DFINT)hit;
    e.unknown04 = (DFINT)obj;
    e.pos.x = x;
    e.pos.y = y;
    e.pos.z = z;
    e.flags = 0xc0000200;
    e.unknown18 = (DFINT)r;
    if (obj == g_PlayerState.player) {
        if (r->unknown134 && FIELD(r->unknown134, 0xf6, char) == g_PlayerState.player->side)
            e.flags = 0x200;
        AmmoEffect(a, 2, &e);
    } else if (g_PlayerState.player->group != obj->group || obj->health < FIELD(obj->def, 0x15c, short) >> 1)
        AmmoEffect(a, 0x17, &e);
    if (a->unknown38) {
        s = (OBJECT *)r->unknown134;
        if (!g_Multiplayer || g_IsHost) {
            if (s && OBJINDEX(s) < 0x100 && !(s->flags & 1))
                n = (unsigned short)a->unknown3c;
            else
                n = (unsigned short)a->unknown3a;
            if (n) {
                AddHole2((OBJECT *)a, &pl, (DFINT)s, (DFINT)obj, r->unknown15e, 0, 0, 0);
                r->delay = 0;
            }
        }
    }
    if (r->delay > 0 && out) {
        *out = 0;
        FIELD(res, 0x44, OBJECT *) = &g_Objects[FIELD(hit, 0x78, int)];
        return;
    }
    if (r->delay <= 0)
        EndRound(r);
}

// 0x491720: the round r hits the ground at x, y, z (n: the normal): the
// mark (when the ammunition makes one, +0x38, and r is still fast), the
// effect of the impact a little above the ground (0x6000 along n), and the
// end of r.
// near: retail keeps z in ebx and x in its home slot (ours: x in ebx).
// Retail puts x + FixedMul(0x6000, n->x) in edi and keeps y in its slot
// (y += ...): the inline FixedMul then uses the dead slot of x. Tried: a
// new local for that x (then y goes to ebx, z to edi), and also for y.
void RoundHitGround(OBJECT *r, int x, int y, int z, VECTOR *n)
{
    AMMODEF *a;
    PLACE pl;
    IMPACT e;

    a = &g_AmmoDefs[r->wantspeed];
    pl.pos.x = x;
    pl.pos.y = y;
    pl.angle.y = r->angle.y;
    pl.angle.z = r->angle.z;
    pl.angle.x = r->angle.x;
    memset(&g_PassBy, 0, sizeof(g_PassBy));
    g_PassBy.pos.x = x;
    g_PassBy.pos.y = y;
    g_PassBy.pos.z = z;
    pl.pos.z = z;
    r->delay = 0;
    if (a->unknown38) {
        if (r->anim > a->unknown0c)
            AddHole2((OBJECT *)a, &pl, r->unknown134, 0, r->unknown15e, 0, 0, 0);
        e.flags = 0xc0000000;
    } else
        e.flags = 0xc0000200;
    x += FixedMul(0x6000, n->x);
    y += FixedMul(0x6000, n->y);
    z += FixedMul(0x6000, n->z);
    if ((FIELD(r, 0xd8, int) & 0x100000) && z < g_Sky.water) {
        r->vel.x >>= 4;
        r->vel.y >>= 4;
        r->vel.z >>= 4;
    } else {
        r->vel.x >>= 3;
        r->vel.y >>= 3;
        r->vel.z >>= 3;
    }
    e.unknown00 = 0;
    e.unknown04 = 0;
    e.pos.x = x;
    e.pos.y = y;
    e.pos.z = z;
    e.unknown18 = (DFINT)r;
    AmmoEffect(a, 11, &e);
    FIELD(r, 0xd8, int) |= 1;
    EndRound(r);
}

// 0x491930: the drag of the air on a round (AMMODEF+0x1c, 16.16) above
// the height at 0xb63374 the drag is relative to the wind.
void RoundDrag(OBJECT *r)
{
    int drag;

    drag = g_AmmoDefs[r->wantspeed].unknown1c;
    if (drag != 0x10000) {
        if (r->pos.z > g_Sky.water) {
            r->vel.x += g_Wind.x;
            r->vel.y += g_Wind.y;
            r->vel.z += g_Wind.z;
            r->vel.x = FixedMul(r->vel.x, drag);
            r->vel.y = FixedMul(r->vel.y, drag);
            r->vel.z = FixedMul(r->vel.z, drag);
            r->vel.x -= g_Wind.x;
            r->vel.y -= g_Wind.y;
            r->vel.z -= g_Wind.z;
            return;
        }
        r->vel.x = FixedMul(r->vel.x, drag);
        r->vel.y = FixedMul(r->vel.y, drag);
        r->vel.z = FixedMul(r->vel.z, drag);
    }
}

// 0x491a40: the move of the rounds in flight (the flags of use are
// tested four at a time), the end of the tracks.
void MoveRounds(void)
{
    OBJECT *r;
    unsigned int *used;
    unsigned int u;
    int n;
    int i;
    TRACK *t;

    r = g_Rounds;
    used = (unsigned int *)g_RoundUsed;
    n = 128;
    do {
        u = *used;
        if (u) {
            if (u & 0xff)
                MoveRound(r);
            r++;
            if (u & 0xff00)
                MoveRound(r);
            r++;
            if (u & 0xff0000)
                MoveRound(r);
            r++;
            if (u & 0xff000000)
                MoveRound(r);
            r++;
        } else
            r += 4;
        used++;
    } while (--n);
    t = g_Tracks;
    for (i = 0; i < g_NumTracks; i++, t++) {
        if (t->obj && --t->arg == 0)
            t->obj = 0;
    }
}

extern "C" {
int TerrainRay(VECTOR *a, VECTOR *dir, int len);             // 0x543320 (tiles.cpp)
int Unknown543350(VECTOR *a, VECTOR *b, VECTOR *out);        // 0x543350 (tiles.cpp)
int RayModels(OBJECT *objs, int count, HITRAY2 *ray, int flags); // 0x48f6c0 (rounds.cpp)
int RayWorld(HITRAY2 *ray, int dist);                        // 0x48f1f0 (rounds.cpp)
void MoveObjectEffect(OBJECT *obj);                          // 0x55ccf0 (ptlfiles.cpp)
void MoveLight(int id, VECTOR *pos);                         // 0x50cd30 (lights.cpp)
}
extern int g_NumAmmoDefs;                                    // 0x683eec (ammodef.cpp)
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern int g_9f2200;                                         // 0x9f2200 (menus.cpp: the fat bullets)
struct SERVER;
extern SERVER *g_Server;                                     // 0x9ed600 (server.cpp)

// The length of (x, y, z) with the float unit (rounded by the FPU).
#pragma warning(disable: 4035)
inline int FloatLength(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    x = dfsrc_length3(x, y, z);
#else
    __asm {
        fild x
        fmul st, st(0)
        fild y
        fmul st, st(0)
        fild z
        fmul st, st(0)
        faddp st(1), st
        faddp st(1), st
        fsqrt
        fistp x
    }
#endif
    return x;
}

// The length of (x, y, z) in 16.16 with a 64-bit sum of the squares.
inline int FixedLength64(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    x = dfsrc_isqrt(dfsrc_dot3_shr(x, x, y, y, z, z, 16, 0));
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
        mov x, eax
        fild x
        fsqrt
        fistp x
    }
#endif
    return x;
}
#pragma warning(default: 4035)

// The count down of the time of a round (OBJECT+0x218) to 0.
#define COUNTDOWN(r) { \
    if ((r)->delay > 1) \
        (r)->delay--; \
    else if ((r)->delay == 1) \
        (r)->delay = 0; \
}

// The point of the ray at t.
#define RAYPOINT(t) { \
    x = FixedMul(t, dir.x) + ray.start.x; \
    y = FixedMul(t, dir.y) + ray.start.y; \
    z = FixedMul(t, dir.z) + ray.start.z; \
}

// 0x491b00: the move of the round r in one frame: a round without an
// ammunition or out of time ends; the flags of +0xd8: 0x4000 a mark and the
// effect 4 at its place, 0x8000 it moves with its function (+0x224), 2 it
// waits for its time (the effect 5 with 0x100000). Else the ray of its
// velocity is tested against the water (kind 0), the vehicles (1), the
// static things (2), the objects (3) and the ground (4); the nearest hit is
// handled, the effect and the light move with it, the listener hears it
// pass, and gravity (less in the water) and the drag change its velocity.
// near: 280 bytes less (our compiler merges two of the seven inlined copies
// of EndRound).
void MoveRound(OBJECT *r)
{
    AMMODEF *a;
    void (*fn)(OBJECT *);
    unsigned int f;
    int len;
    int inv;
    int t;
    int kind;
    int flag;
    int x, y, z;
    int d, dz;
    int h;
    OBJECT *s;
    VECTOR *vel;
    VECTOR *pos;
    VECTOR dir;
    VECTOR w;
    IMPACT e;
    PARTICLE pt;
    HITRAY2 ray;
    HITRAY2 hit;

    if (r->wantspeed < 0 || r->wantspeed > g_NumAmmoDefs) {
        EndRound(r);
        return;
    }
    if (r->delay < 1) {
        EndRound(r);
        return;
    }
    a = &g_AmmoDefs[r->wantspeed];
    r->partmask >>= 1;
    if (FIELD(r, 0xd8, int) & 0x4000) {
        if (FIELD(a, 0x38, short)) {
            AddHole2((OBJECT *)a, &r->place, FIELD(r, 0x134, int), 0, FIELD(r, 0x15e, short), 0, 0, 0);
            e.pos.x = r->pos.x;
            e.pos.y = r->pos.y;
            e.pos.z = r->pos.z;
            e.unknown00 = 0;
            e.unknown04 = 0;
            e.flags = 0xc0000200;
            e.unknown18 = (DFINT)r;
            AmmoEffect(a, 4, &e);
            EndRound(r);
        }
        EndRound(r);
        return;
    }
    fn = (void (*)(OBJECT *))r->func224;
    if (FIELD(r, 0xd8, int) & 0x8000) {
        if (fn && (void *)fn != (void *)Nothing) {
            fn(r);
            FindObjectPlane(r);
        }
        if (!(FIELD(r, 0xd8, int) & 0x10000))
            COUNTDOWN(r);
        if (!a->unknown80)
            return;
        if (r->effect || !r->delay) {
            if (a->unknown80)
                MoveObjectEffect(r);
            return;
        }
        memset(&pt, 0, sizeof(pt));
        pt.pos.x = r->pos.x;
        pt.pos.y = r->pos.y;
        pt.pos.z = r->pos.z;
        pt.dir.x = r->vel.x;
        pt.dir.y = r->vel.y;
        pt.dir.z = r->vel.z;
        pt.type = 1;
        pt.target = r;
        pt.particle = a->unknown80;
        FIELD(r, 0x230, int) = SpawnParticle(&pt, 0);
        return;
    }
    if (fn && (void *)fn != (void *)Nothing)
        fn(r);
    f = FIELD(r, 0xd8, int);
    if (f & 2) {
        COUNTDOWN(r);
        if (r->delay > 10)
            return;
        if (!(f & 0x100000))
            return;
        e.pos.x = r->pos.x;
        e.pos.y = r->pos.y;
        e.pos.z = r->pos.z;
        e.unknown00 = 0;
        e.unknown04 = 0;
        e.flags = 0xc0000200;
        e.unknown18 = (DFINT)r;
        AmmoEffect(a, 5, &e);
        FindObjectPlane(r);
        EndRound(r);
        return;
    }
    if (!(f & 0x200) && r->pos.z < -0x10000) {
        EndRound(r);
        return;
    }
    vel = &r->vel;
    len = FloatLength(r->vel.x, r->vel.y, r->vel.z);
    if (r->pos.z < g_Sky.water && len < 0x4000) {
        r->delay = 0;
        r->used = 0;
    }
    if (!len) {
        r->vel.z -= 0xa7;
        COUNTDOWN(r);
        return;
    }
    inv = FixedDiv(0x10000, len);
    dir.x = FixedMul(vel->x, inv);
    dir.y = FixedMul(r->vel.y, inv);
    dir.z = FixedMul(r->vel.z, inv);
    memset(&ray, 0, sizeof(ray));
    memset(&hit, 0, sizeof(hit));
    pos = &r->pos;
    ray.start.x = pos->x;
    ray.start.y = r->pos.y;
    ray.start.z = r->pos.z;
    ray.end.x = vel->x + pos->x;
    ray.end.y = r->pos.y + r->vel.y;
    ray.end.z = r->vel.z + r->pos.z;
    ray.dir = dir;
    ray.len = len;
    ray.unknown28 = a->unknown00;
    f = FIELD(r, 0xd8, int);
    if (!(f & 0x10)) {
        s = FIELD(r, 0x134, OBJECT *);
        ray.from = s;
        if (s && s->attached) {
            ray.fromholder = FIELD(r, 0x134, OBJECT *)->attached->carrier;
            ray.to = s->attached;
        }
    } else
        ray.from = 0;
    ray.toholder = r->partner;
    ray.unknown54 = 0;
    ray.unknown58 = 0;
    if (ray.end.z < -0x3e800000) {
        EndRound(r);
        return;
    }
    t = len;
    flag = 0;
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
    kind = -1;
    if (!(f & 0x200) && !(r->flags & 0x10)) {
        h = TerrainRay(pos, &dir, len);
        if (h == 1) {
            if (Unknown543350(&ray.start, &ray.end, &w) != 1) {
                d = FixedLength64(w.x - ray.start.x, w.y - ray.start.y, w.z - ray.start.z);
                t = d << 8;
                if (t > ray.len) {
                    h = GroundHeight(ray.end.x, ray.end.y);
                    if (ray.end.z < h) {
                        dz = abs(ray.start.z - ray.end.z);
                        if (dz < 0x199a) {
                            t = len;
                            kind = 0;
                            goto water;
                        }
                        d = abs(h - ray.start.z);
                        d = FixedDiv(d, dz);
                        t = FixedMul(ray.len, d);
                    }
                }
                kind = 0;
            }
        } else
            t = -h;
    }
water:
    if (g_Sky.water) {
        if (ray.start.z > g_Sky.water && ray.end.z < g_Sky.water) {
            d = ray.start.z - g_Sky.water;
            ray.t = -FixedDiv(d, ray.dir.z);
            if (ray.t < t) {
                kind = 4;
                t = ray.t;
            }
        } else if (ray.start.z < g_Sky.water && ray.end.z > g_Sky.water) {
            d = g_Sky.water - ray.start.z;
            ray.t = -FixedDiv(d, ray.dir.z);
            if (ray.t < t) {
                kind = 4;
                t = ray.t;
            }
        }
    }
    if (!RayModels(g_Objects2, g_NumObjects2, &ray, 1) && ray.t < t) {
        kind = 1;
        hit = ray;
        t = ray.t;
    }
    if (!RayModels(g_ObjectsB, g_NumObjectsB, &ray, 1) && ray.t < t) {
        kind = 2;
        hit = ray;
        t = ray.t;
    }
    d = r->unknown164;
    if (g_Multiplayer && g_IsHost && g_9f2200 && (s = FIELD(r, 0x134, OBJECT *)) != 0 && (s->flags & 1)
        && s != FIELD(FIELD(g_Server, 4, char *), 0x18, OBJECT *) && d < 0x1999)
        d = 0x1999;
    if (!RayWorld(&ray, d) && ray.t < t) {
        kind = 3;
        hit = ray;
        t = ray.t;
    } else if (kind == -1) {
        x = ray.end.x;
        y = ray.end.y;
        z = ray.end.z;
        goto moved;
    }
    t -= 0x800;
    RAYPOINT(t);
    hit.unknown5c[0] = r->yaw;
    hit.unknown5c[1] = r->pitch;
    hit.unknown5c[2] = vel->x;
    hit.unknown5c[3] = r->vel.y;
    hit.unknown5c[4] = r->vel.z;
    switch (kind) {
    case 0:
        RoundHitWater(r, x, y, z);
        t += 0x1000;
        RAYPOINT(t);
        break;
    case 1:
    case 2:
        RoundHitThing(r, x, y, z, kind, (char *)&hit, &flag, (int *)&dir);
        t += 0x1000;
        RAYPOINT(t);
        break;
    case 3:
        RoundHitObject(r, x, y, z, (char *)&hit, (char *)&ray, &flag);
        t += 0x1000 + g_Objects[hit.index].radius;
        RAYPOINT(t);
        break;
    case 4:
        RoundHitGround(r, x, y, z, &dir);
        t += 0x1000;
        RAYPOINT(t);
        break;
    }
moved:
    if (a->unknown80) {
        if (!r->effect && r->delay) {
            memset(&pt, 0, sizeof(pt));
            pt.pos.x = pos->x;
            pt.pos.y = pos->y;
            pt.pos.z = pos->z;
            pt.dir.x = vel->x;
            pt.dir.y = vel->y;
            pt.dir.z = vel->z;
            pt.type = 1;
            pt.particle = a->unknown80;
            pt.target = r;
            FIELD(r, 0x230, int) = SpawnParticle(&pt, 0);
        } else if (a->unknown80)
            MoveObjectEffect(r);
    }
    if (!(FIELD(r, 0xd8, int) & 0x980000)
        && (abs(ray.start.x - g_Listener.x) < a->unknown9c || abs(x - g_Listener.x) < a->unknown9c)
        && (abs(ray.start.y - g_Listener.y) < a->unknown9c || abs(y - g_Listener.y) < a->unknown9c))
        RoundPassBy((char *)&ray, r);
    FIELD(r, 0x54, PLACE) = r->place;
    pos->x = x;
    r->pos.y = y;
    r->pos.z = z;
    if ((void *)r->func224 == (void *)Nothing || !r->func224) {
        if (!(FIELD(r, 0xd8, int) & 0x400)) {
            if (!(FIELD(r, 0xd8, int) & 0x100000) || z > g_Sky.water)
                r->vel.z -= 0xa7;
            else
                r->vel.z -= 0x14;
        }
        RoundDrag(r);
    }
    COUNTDOWN(r);
    MoveLight(FIELD(r, 0x158, short), pos);
}

// 0x492970: the next round of the ring of 512; a round that is in use
// is removed, except one with the flag 0x10000000 (OBJECT+0xd8). Its number
// is g_RoundId, or a new one of the slot of the player.
OBJECT *NewRound(void)
{
    int start;
    unsigned short id;
    OBJECT *r;
    unsigned int n;

    start = g_RoundIndex;
    if (g_RoundId == 0xffff) {
        g_RoundSeq = (g_RoundSeq + 1) & 0x1ff;
        id = g_7c7234 << 9 | g_RoundSeq;
    } else
        id = g_RoundId;
    g_RoundIndex = (g_RoundIndex + 1) & 0x1ff;
    r = &g_Rounds[g_RoundIndex];
    while (g_RoundUsed[g_RoundIndex] && start != g_RoundIndex) {
        if (FIELD(r, 0xd8, int) & 0x10000000) {
            g_RoundIndex = (g_RoundIndex + 1) & 0x1ff;
            r = &g_Rounds[g_RoundIndex];
        } else {
            if (r->effect)
                FreeObjectEffect(r);
            n = (unsigned int)((char *)r - (char *)g_Rounds) / sizeof(OBJECT);
            if (r->speed) {
                TrackObject(r, (TRACK *)r->speed, 0);
                r->speed = 0;
            }
            if (FIELD(r, 0x158, unsigned short)) {
                RemoveLight(FIELD(r, 0x158, unsigned short));
                FIELD(r, 0x158, unsigned short) = 0;
            }
            UntouchObject(r);
            g_RoundUsed[n] = 0;
            r->delay = 0;
        }
    }
    memset(r, 0, sizeof(OBJECT));
    FIELD(r, 0x48, int) = id;
    TouchObject(r);
    g_RoundUsed[g_RoundIndex] = 1;
    return r;
}

// A new mark (inlined): 0 when there are 30.
static HOLE *NewHole(void)
{
    HOLE *h;

    if (g_NumHoles >= 30)
        return 0;
    h = &g_Holes[g_NumHoles];
    memset(h, 0, sizeof(HOLE));
    g_NumHoles++;
    return h;
}

// 0x492ae0: marks of src at the user points name of the model of obj
// (AddHole is inlined).
void AddPointHoles(OBJECT *src, OBJECT *obj, MODEL *model, char *name, short b)
{
    int i;
    char *point;
    VECTOR v;

    point = (char *)model->points;
    for (i = 0; i < model->numpoints; i++, point += 0x30) {
        if (!_stricmp(point + 0x20, name)) {
            if (!(obj->flags & 0x80000)) {
                if (obj->unknown12c)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->unknown12c);
                else if (obj->def && obj->def->unknown184)
                    PlaceMatrixEx(OBJMATRIX(obj), &obj->place, obj->def->unknown184);
                else
                    PlaceMatrix(OBJMATRIX(obj), &obj->place);
            }
            v.x = FIELD(point, 0, int);
            v.y = FIELD(point, 4, int);
            v.z = FIELD(point, 8, int);
            TransformPoint(OBJMATRIX(obj), &v, &v);
            AddHole(src, &v, 0, b, 0, 0, 0, 5.0f);
        }
    }
}

// 0x492c50: a mark on obj at pos.
void AddHole(OBJECT *obj, VECTOR *pos, int a, short b, int u1, int u2, int u3, float c)
{
    HOLE *h;

    h = NewHole();
    if (h && obj) {
        h->pos = *pos;
        h->angle.x = 0;
        h->angle.y = 0;
        h->angle.z = 0;
        h->id = FIELD(obj, 0x38, unsigned short);
        h->obj = obj;
        h->unknown20 = a;
        h->unknown24 = 0;
        h->unknown28 = b;
        h->unknown2c = c;
    }
}

// 0x492ce0: a mark on obj at a place moved by (dx, dy, dz).
void AddHole2(OBJECT *obj, PLACE *place, DFINT a, DFINT d, short b, int dx, int dy, int dz)
{
    HOLE *h;

    h = NewHole();
    if (h) {
        h->pos.x = place->pos.x + dx;
        h->pos.y = place->pos.y + dy;
        h->pos.z = place->pos.z + dz;
        h->angle.x = place->angle.x;
        h->angle.y = place->angle.y;
        h->angle.z = place->angle.z;
        h->id = FIELD(obj, 0x38, unsigned short);
        h->obj = obj;
        h->unknown20 = a;
        h->unknown24 = d;
        h->unknown28 = b;
        h->unknown2c = 0;
    }
}

// 0x492d80: the soldier obj is hit by the round hit (+0x00 x, +0x04 y,
// +0x1c its definition: the damage +0x3a, +0x3c from a soldier of the
// first 256 that is not the player; +0x20 the shooter): the animation of
// the hit from its side, and the kill.
// near: retail keeps health in bx and hit in edi (ours: the other way).
// Tried: the order of the declarations, initialisers, before from
// obj->health, health -= damage, the flags test through hit again.
// Wave 6: the code is all of retail's but for the two registers (first
// pair: retail 0x492d89 `mov 0xe2(%esi),%bx`, ours `%di` after `push
// %edi`). No change from: a local copy of hit, the shooter without a local
// or with a local before the store of +0x138 (worse), an inline function
// for the damage, `before = health = obj->health`, obj->health in the
// test, an unsigned damage, an int side, the declarations in the opposite
// order. An int `before` set first and a short damage give other code.
void SoldierRoundHit(OBJECT *obj, char *hit)
{
    short health;
    int before;
    unsigned int side;
    int damage;
    OBJECT *src;

    health = obj->health;
    before = health;
    if (obj->def->category == 3 && !(obj->flags & 4) && obj != FIELD(hit, 0x20, OBJECT *)
        && !(obj->flags & 0x40000000)) {
        side = (int)(atan2((double)(FIELD(hit, 4, int) - obj->pos.y), (double)(FIELD(hit, 0, int) - obj->pos.x)) * 683565275.5764316)
            - obj->yaw + 0x1fffffff;
        if (!(obj->flags & 0xc) && health > 0) {
            obj->explosion = FIELD(hit, 0x20, int);
            src = FIELD(hit, 0x20, OBJECT *);
            if (g_Multiplayer && !g_IsHost)
                damage = 0;
            else if (src && (unsigned)((char *)src - (char *)g_Objects) / sizeof(OBJECT) < 0x100 && !(src->flags & 1))
                damage = FIELD(FIELD(hit, 0x1c, char *), 0x3c, unsigned short);
            else
                damage = FIELD(FIELD(hit, 0x1c, char *), 0x3a, unsigned short);
            obj->health = health - damage;
            FIELD(obj, 0x168, int) = ChooseAnim(obj, 2, side >> 30, 1);
            obj->flags |= 0x10400;
            obj->func22c(obj, 3, 0);
            if (obj->health <= 0 && before > 0) {
                Killed(FIELD(hit, 0x20, OBJECT *), obj, 1.0f);
                Nothing(FIELD(hit, 0x20, OBJECT *), obj);
            }
        }
    }
}

// 0x492ee0: a hit of a soldier (category 3) by a soldier of his side: the
// server is told of the kill or of the hurt.
void FriendlyHit(OBJECT *obj, char *hit)
{
    if (obj->def->category == 3) {
        if (obj != FIELD(hit, 0x20, OBJECT *) && !(FIELD(hit, 0x20, OBJECT *)->flags & 4)
            && obj->side == FIELD(hit, 0x20, OBJECT *)->side) {
            if (obj->flags & 4) {
                if (!FIELD(obj, 0x248, int) && g_IsHost)
                    ServerTeamKill(obj, FIELD(hit, 0x20, OBJECT *));
            } else if (obj->health < MaxHealth(obj) && g_IsHost)
                ServerTeamHurt(obj, FIELD(hit, 0x20, OBJECT *));
        }
    }
}

// The function of OBJECT+0x22c: obj is hit.
typedef void (*OBJHITFN)(OBJECT *obj, int event, int arg);
extern int g_9f21d4;                                         // 0x9f21d4
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
extern int g_NumObjectsB;                                    // 0x70dddc
extern "C" struct SESSION g_Session;                         // 0x9fb150 (gameloop.cpp)
#define g_GameFlags (*(unsigned int *)((char *)&g_Session + 0x2c)) // 0x9fb17c
// C++ linkage, as bms.cpp defines it.
void HitImpulse(OBJECT *obj, char flag, unsigned char kind, POINT3 pos, OBJECT *src); // 0x4755b0

// A blast that hits the objects near it (explode.cpp).
struct BLAST {
    VECTOR pos;                                 // +0x00
    VECTOR angle;                               // +0x0c, x is the yaw
    int kind;                                   // +0x18, 3 and 7: no flash / a fall
    AMMODEF *ammo;                              // +0x1c
    OBJECT *src;                                // +0x20
    int unknown24;                              // +0x24
    int unknown28;                              // +0x28
    float unknown2c;                            // +0x2c
    int unknown30;                              // +0x30
};

// The squared length of (x, y, z) (16.16) with a 64-bit sum.
#pragma warning(disable: 4035)
inline int FixedSquare(int x, int y, int z)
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

// The dot product of the row p of a matrix and v in 22-bit fixed point
// (rounded), with a 64-bit sum.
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

// near (11 bytes less; retail's frame). Wave 4: the three RowDot22 calls
// at the end (retail does not use their results), copies of the vectors
// as structures, int locals, the limits as retail has them. Left: (1)
// the slots: retail has c at -0x1c, j at -0x20, p at -0x2c and ammo at
// -0x30; ours has ammo at -0x14, c at -0x20 and j at -0x30 (the order
// and the names of the declarations do not change them). (2) Retail
// loads model->matrix into eax before the pushes. (3) Retail reads the
// flag of the part into cl (`mov (%eax,%edx,1),%cl; test $0x2,%cl`).
// (4) `len <<= 8` is load, shift, store in retail. (5) The order of
// the loads of `im.m[3] + v.x` and of the stores of e.
// 0x492f70: the blast b hurts obj at the distance dist (radius: its
// radius). The damage of the ammunition (AMMODEF+0x3a, or +0x3c from a
// soldier that is not a player) falls from AMMODEF+0x44 to the radius;
// the minimum of the definition (OBJDEF+0x162) and the flag 0x40000000 (it
// is not killed) apply. A soldier falls in the direction of the blast; the
// parts of another object near the blast are hurt (their sounds and
// markers).
void BlastObject(OBJECT *obj, BLAST *b, int dist, int radius)
{
    int dmg;
    VECTOR dir;
    VECTOR c;
    int j;
    int d;
    AMMODEF *ammo;
    int count;
    VECTOR v;
    MATRIX *m;
    MESH *mesh;
    MATRIX im;
    MATRIX pm;
    OBJECT *src;
    int yaw;
    int kind;
    int anim;
    int health;
    MODEL *model;
    char *part;
    int scale;
    int len;
    int inv;

    if (obj->flags & 4)
        return;
    if (g_Multiplayer && (!g_IsHost || (obj->def->category == 5 && !g_9f21d4)))
        return;
    if (b->src && b->src->side == obj->side && (obj->def->flags & 0x8000))
        return;
    if (obj->flags & 0x40000000)
        return;
    FIELD(obj, 0x15e, short) = (short)b->unknown28;
    ammo = b->ammo;
    src = b->src;
    if (!g_Multiplayer || g_IsHost) {
        if (!src || (unsigned int)((char *)src - (char *)g_Objects) / sizeof(OBJECT) >= 0x100 || (src->flags & 1))
            dmg = FIELD(ammo, 0x3a, unsigned short);
        else
            dmg = FIELD(ammo, 0x3c, unsigned short);
    } else
        dmg = 0;
    if (dist > radius || !obj->model)
        return;
    if (!AttachPoint(&c, obj)) {
        c = *(VECTOR *)&obj->pos;
    }
    v = b->pos;
    if (dist > FIELD(ammo, 0x44, int) && (j = radius - FIELD(ammo, 0x44, int)) != 0)
        dmg = FixedMul(0x10000 - FixedDiv(dist - FIELD(ammo, 0x44, int), j), dmg);
    if (FIELD(obj->def, 0x162, short) == -1)
        dmg = 0;
    if (dmg < FIELD(obj->def, 0x162, short))
        dmg = 0;
    if (FIELD(obj, 0xf8, int))
        dmg = 0;
    if ((obj->def->flags & 0x40000000) && dmg >= obj->health)
        dmg = obj->health - 1;
    if (obj->def->category == 3) {
        yaw = (int)(atan2((double)(b->pos.y - obj->pos.y), (double)(b->pos.x - obj->pos.x)) * RAD2ANGLE);
        d = (unsigned int)(yaw - obj->yaw + 0x1fffffff) >> 30;
        if (dist < 0x40000 || dist >= 0x80000)
            kind = 2;
        else
            kind = (Random() < 0x4000) + 2;
        if (b->kind == 7)
            kind = 4;
        anim = ChooseAnim(obj, 1, d, kind);
        health = obj->health;
        if (dmg > 0 && !(obj->flags & 0xc) && obj->health > 0) {
            if (dmg >= health)
                obj->health = 0;
            else
                obj->health -= dmg;
            obj->explosion = (DFINT)b->src;
            FIELD(obj, 0x168, int) = anim;
            obj->flags |= 0x400;
            FIELD(obj, 0x22c, OBJHITFN)(obj, 2, 0);
            if (g_PlayerState.player == obj && b->kind != 3)
                PlayerHitFlash(b->src, &b->pos);
            if (obj->health <= 0 && health > 0) {
                obj->explosion = (DFINT)b->src;
                Killed(b->src, obj, 1.0f);
                Nothing(b->src, obj);
            }
        }
        IMPACT e;

        e.pos = b->pos;
        e.unknown00 = 0;
        e.unknown18 = 0;
        e.unknown04 = (DFINT)obj;
        e.flags = 0xc0000001;
        AmmoEffect(b->ammo, 0x17, &e);
        return;
    }
    model = obj->model;
    mesh = model->mesh;
    if (model) {
        m = model->matrix(mesh, obj, 0);
        count = mesh->numparts;
        for (j = 0; j < count; j++) {
            VECTOR p;

            part = (char *)&mesh->parts[j];
            if (!(*part & 2))
                continue;
            p.x = FIELD(part, 0x44, int) + FIELD(part, 0x40, int) >> 1;
            p.y = FIELD(part, 0x4c, int) + FIELD(part, 0x48, int) >> 1;
            p.z = FIELD(part, 0x54, int) + FIELD(part, 0x50, int) >> 1;
            TransformPoint(m, &p, &p);
            if (p.x < b->pos.x - radius || p.x > b->pos.x + radius || p.y < b->pos.y - radius
                || p.y > b->pos.y + radius || p.z < b->pos.z - radius || p.z > b->pos.z + radius)
                continue;
            dir.x = p.x - b->pos.x;
            dir.y = p.y - b->pos.y;
            dir.z = p.z - b->pos.z;
            len = FixedSquare(dir.x, dir.y, dir.z);
#ifdef DFSRC_NOASM
            len = dfsrc_isqrt(len);
#else
            __asm {
                fild len
                fsqrt
                fistp len
            }
#endif
            len <<= 8;
            if (!len)
                len = 1;
            inv = FixedDiv(0x10000, len);
            dir.x = FixedMul(dir.x, inv);
            dir.y = FixedMul(dir.y, inv);
            dir.z = FixedMul(dir.z, inv);
            PartHitSound(obj, j, (DFINT)&dir, &p);
            AddMarker(p.x, p.y, p.z, 0x140000, 0, 0, 0, 0);
            obj->hitmask |= 1 << j;
        }
    }
    scale = obj->unknown12c;
    if (!scale)
        scale = obj->def->unknown184;
    if (scale) {
        PlaceMatrixEx(&pm, &obj->place, scale);
        InvertScaledMatrix(&pm, &im, scale);
    } else {
        PlaceMatrix(&pm, &obj->place);
        InvertMatrix(&pm, &im);
    }
    dir.x = im.m[3] + v.x;
    dir.y = im.m[7] + v.y;
    dir.z = im.m[11] + v.z;
    RowDot22(&im.m[0], &dir);
    RowDot22(&im.m[4], &dir);
    RowDot22(&im.m[8], &dir);
    health = obj->health;
    if (!(obj->flags & 0xc) && health > 0) {
        obj->explosion = (DFINT)b->src;
        if (dmg < health)
            obj->health = health - (short)dmg;
        else
            obj->health = 0;
        if (FIELD(obj, 0x22c, void *))
            FIELD(obj, 0x22c, OBJHITFN)(obj, 2, 0);
        if (obj->health <= 0 && health > 0) {
            Killed(b->src, obj, 1.0f);
            Nothing(b->src, obj);
        }
    }
}

// A function that a blast calls for each object that it reaches.
typedef void (*BLASTFN)(OBJECT *obj, BLAST *b, int dist, int radius);

// The distance of a blast at p from the box of obj (the half sizes of its
// model, +0x64 and +0x68) in one axis.
#define BOXDIST(d, a, c, h) \
    if ((a) + (h) < (c)) \
        d = (c) - (a) - (h); \
    if ((c) < (a) - (h)) \
        d = (a) - (h) - (c)

// 1 when the blast b sees the object o (both points 0x4000 higher).
// Inline functions: each use has its own two vectors in retail's frame.
inline int BlastSees(OBJECT *o, BLAST *b)
{
    VECTOR a;
    VECTOR c;

    a.x = o->pos.x;
    a.y = o->pos.y;
    c.x = b->pos.x;
    c.y = b->pos.y;
    a.z = o->pos.z + 0x4000;
    c.z = b->pos.z + 0x4000;
    return VisibleParts(o, 0, (AINODE *)&a, &c, 0, 1, 0);
}

inline int BlastSees2(OBJECT *o, BLAST *b)
{
    VECTOR a;
    VECTOR c;

    a.x = o->pos.x;
    a.y = o->pos.y;
    c.x = b->pos.x;
    c.y = b->pos.y;
    a.z = o->pos.z + 0x4000;
    c.z = b->pos.z + 0x4000;
    return VisibleParts2(o, 0, &a, &c, 0);
}

// near (12 bytes more; retail's frame, 0xb4). Wave 4: the order of the
// cases of the switch (2/5/6/7, 3 that falls into 0, 1, 4), the inline
// functions BlastSees and BlastSees2, the limits as retail has them.
// Left: in the loop over the objects retail keeps d in edi and adx in
// ecx (`lea (%ecx,%edx,2),%edi; sub (%esi),%eax`); ours loads b->pos.x
// into ecx and keeps d in a slot. One variable for ady and hit does not
// change it. The slots of fn, cone and r are 4 or 8 bytes lower.
// 0x493670: the blasts of this frame (the marks of g_Holes; g_NumHoles is
// set to 0): each kind (1 the soldiers, 2 and 4..7 the objects, 3 a hit
// of the own side) has its radius (AMMODEF+0x48, the radius of the source
// for the kind 4; times the scale +0x2c) and its function. The soldiers in
// the radius (and in the cone of +0x4c of the source, that the blast can
// see) are pushed, get the sound and the particle of the ammunition, the
// flash of the player and the report of the server; the static things
// (unless the flag 0x2000000 of the ammunition) and the other objects (the
// glass of their models, unless 0x4000000) are hurt.
void UpdateBlasts(void)
{
    BLAST *b;
    int i;
    int cone;
    BLASTFN fn;
    int radius;
    OBJECT *o;
    int r;
    int dx;
    int dy;
    int adx;
    int ady;
    int adz;
    int d;
    int hit;
    OBJECT *src;
    short dmg;
    int snd;
    int hz;
    int hw;
    PARTICLE pt;

    b = (BLAST *)g_Holes;
    for (i = 0; i < g_NumHoles; i++, b++) {
        cone = b->ammo ? FIELD(b->ammo, 0x4c, int) : 0;
        switch (b->kind) {
        case 2:
        case 5:
        case 6:
        case 7:
            fn = BlastObject;
            radius = FIELD(b->ammo, 0x48, int);
            break;
        case 3:
            if (HasCharAttr(FIELD(b->src, 0x244, char), 8)) {
                radius = FIELD(b->ammo, 0x48, int);
                fn = (BLASTFN)FriendlyHit;
                break;
            }
        case 0:
            fn = 0;
            radius = 0;
            break;
        case 1:
            radius = FIELD(b->ammo, 0x48, int);
            fn = (BLASTFN)SoldierRoundHit;
            if (HasCharAttr(FIELD(b->src, 0x244, char), 4))
                radius += 0x10000;
            break;
        case 4:
            radius = FIELD(b->ammo, 0x48, int);
            fn = BlastObject;
            if (b->src)
                radius = b->src->radius;
            break;
        }
        if (b->unknown2c != 0.0f)
            radius = (int)(b->unknown2c * 65536.0f);
        if (!radius)
            continue;
        if (!(b->ammo->unknown00 & 0x1000000)) {
            o = g_Objects;
            for (r = 0; r < g_NumObjects; r++, o++) {
                if (!o->used || (o->flags & 2))
                    continue;
                d = o->radius + radius * 2;
                dx = o->pos.x - b->pos.x;
                adx = abs(dx);
                if (adx > d)
                    continue;
                dy = o->pos.y - b->pos.y;
                ady = abs(dy);
                if (ady > d)
                    continue;
                adz = abs(o->pos.z - b->pos.z);
                if (adz > d)
                    continue;
                hit = Distance(adx, ady, adz);
                if (hit > d)
                    continue;
                if (!FIELD(o, 0xf8, int)) {
                    if (b->kind == 1) {
                        if (!g_Multiplayer || hit > FIELD(b->ammo, 0x44, int))
                            if (abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - b->angle.x) > cone)
                                continue;
                    } else if (cone) {
                        if (abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - b->angle.x) > cone)
                            continue;
                    }
                    if (b->kind == 7 && (src = b->src) != 0 && (o == src
                        || (src->info && ((src = FIELD(src->info, 0x5c, OBJECT *)) == 0 || src != o))))
                        continue;
                    if (b->kind == 1 && o == b->src)
                        continue;
                    hit -= o->radius;
                    if (hit < 0)
                        hit = 0;
                    if (o->def->category == 3)
                        SoldierHit(o, (HITDEF *)b->ammo, (DFINT)b->src);
                    if (hit > radius)
                        continue;
                    if (g_Multiplayer && (g_GameFlags & 0x200) && (src = b->src) != 0
                        && o->side == src->side && o != src && b->kind != 3)
                        continue;
                    if (b->kind != 1 && b->kind != 3) {
                        if (radius > 0x10000) {
                            if (!BlastSees2(o, b))
                                continue;
                        }
                    } else {
                        if (!BlastSees(o, b))
                            continue;
                    }
                }
                FIELD(o, 0x15e, short) = (short)b->unknown28;
                if (!FIELD(o, 0xf8, int) && b->ammo) {
                    snd = FIELD(b->ammo, 0x58, int);
                    if (o->def->category == 3)
                        HitImpulse(o, FIELD(b->ammo, 0xc8, char), FIELD(b->ammo, 0xc9, unsigned char), b->pos, b->src);
                    if (FIELD(b->ammo, 0x5c, int))
                        PlaySound3(FIELD(b->ammo, 0x5c, int), &o->pos, o);
                    if (snd) {
                        memset(&pt, 0, sizeof(pt));
                        if (FIELD(o, 0x230, EFFECT *)) {
                            if (*(OBJECT **)FIELD(o, 0x230, EFFECT *) == o)
                                StopEffect(FIELD(o, 0x230, EFFECT *));
                            FIELD(o, 0x230, int) = 0;
                        }
                        pt.pos.x = o->pos.x;
                        pt.pos.y = o->pos.y;
                        pt.dir.x = 0;
                        pt.dir.y = 0;
                        pt.unknown08 = 0;
                        pt.particle = snd;
                        pt.pos.z = o->pos.z;
                        pt.type = 1;
                        pt.dir.z = 0xffff8000;
                        pt.target = o;
                        FIELD(o, 0x230, int) = SpawnParticle(&pt, 0);
                    }
                    src = b->src;
                    if (!g_Multiplayer || g_IsHost) {
                        if (!src || (unsigned int)((char *)src - (char *)g_Objects) / sizeof(OBJECT) >= 0x100
                            || (src->flags & 1))
                            dmg = FIELD(b->ammo, 0x3a, short);
                        else
                            dmg = FIELD(b->ammo, 0x3c, short);
                        if (dmg)
                            goto hurt;
                    }
                    if (b->kind != 3)
                        continue;
                }
hurt:
                if ((o->flags & 1) && !(o->flags & 4)) {
                    if (!FIELD(o, 0xf8, int) && g_PlayerState.player == o && b->kind != 3)
                        PlayerHitFlash(b->src, &b->pos);
                    PlayerKilledPlayer(0, o, (DFINT)b->src, (short)b->unknown28);
                }
                if (!FIELD(o, 0xf8, int))
                    fn(o, b, hit, radius);
            }
        }
        if (b->kind == 3 || b->kind == 1)
            continue;
        if (b->ammo) {
            src = b->src;
            if (g_Multiplayer && !g_IsHost)
                continue;
            if (!src || (unsigned int)((char *)src - (char *)g_Objects) / sizeof(OBJECT) >= 0x100 || (src->flags & 1))
                dmg = FIELD(b->ammo, 0x3a, short);
            else
                dmg = FIELD(b->ammo, 0x3c, short);
            if (!dmg)
                continue;
        }
        if (!(b->ammo->unknown00 & 0x2000000)) {
            o = g_ObjectsB;
            for (r = 0; r < g_NumObjectsB; r++, o++) {
                if (!o->used || (o->flags & 2) || (o->flags & 0x40000000))
                    continue;
                dx = o->pos.x - b->pos.x;
                d = radius + o->radius;
                adx = abs(dx);
                if (adx > d)
                    continue;
                dy = o->pos.y - b->pos.y;
                ady = abs(dy);
                if (ady > d)
                    continue;
                adz = abs(o->pos.z - b->pos.z);
                if (adz > d)
                    continue;
                hit = Distance(adx, ady, adz);
                if (hit > d)
                    continue;
                if (radius > 0x10000) {
                    if (!BlastSees2(o, b))
                        continue;
                }
                if (g_Multiplayer && (o->def->flags & 0x8000) && b->src && o->side == b->src->side)
                    continue;
                if (cone && abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - b->angle.x) > cone)
                    continue;
                if (!o->radius)
                    continue;
                if (FIELD(o, 0x22c, BLASTFN) == (BLASTFN)TreeUpdate && o->health > 0) {
                    FIELD(o, 0x54, int) = b->pos.x;
                    FIELD(o, 0x58, int) = b->pos.y;
                    FIELD(o, 0x5c, int) = b->pos.z;
                }
                hit -= o->radius;
                if (hit < 0)
                    hit = 0;
                FIELD(o, 0x15e, short) = (short)b->unknown28;
                fn(o, b, hit, radius);
            }
        }
        if (!(b->ammo->unknown00 & 0x4000000)) {
            o = g_Objects2;
            for (r = 0; r < g_NumObjects2; r++, o++) {
                if (!o->used || (o->flags & 2))
                    continue;
                dx = o->pos.x - b->pos.x;
                d = radius + o->radius;
                adx = abs(dx);
                if (adx > d)
                    continue;
                dy = o->pos.y - b->pos.y;
                ady = abs(dy);
                if (ady > d)
                    continue;
                adz = abs(o->pos.z - b->pos.z);
                if (adz > d)
                    continue;
                if (Distance(adx, ady, adz) > d || !o->model)
                    continue;
                if (g_Multiplayer && (o->def->flags & 0x8000) && b->src && o->side == b->src->side)
                    continue;
                if (cone && abs((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - b->angle.x) > cone)
                    continue;
                hz = FIELD(o->model, 0x68, int);
                hw = FIELD(o->model, 0x64, int);
                ady = 0;
                adx = 0;
                adz = 0;
                BOXDIST(adx, o->pos.x, b->pos.x, hw);
                if (adx > radius)
                    continue;
                BOXDIST(ady, o->pos.y, b->pos.y, hw);
                if (ady > radius)
                    continue;
                BOXDIST(adz, o->pos.z, b->pos.z, hz);
                if (adz > radius)
                    continue;
                hit = Distance(adx, ady, adz);
                if (hit > radius)
                    continue;
                if (radius > 0x10000) {
                    if (!BlastSees2(o, b))
                        continue;
                }
                BlastGlass(o, b, FIELD(b->ammo, 0x48, int), "GLASS1");
                BlastGlass(o, b, FIELD(b->ammo, 0x48, int), "GLASS2");
                BlastGlass(o, b, FIELD(b->ammo, 0x48, int), "GLASS3");
                BlastGlass(o, b, FIELD(b->ammo, 0x48, int), "GLASS4");
                FIELD(o, 0x15e, short) = (short)b->unknown28;
                fn(o, b, hit, radius);
            }
        }
    }
    g_NumHoles = 0;
}

// 0x494110: the event of the hit that is handled.
EVENT *GetEvent(void)
{
    return &g_Event;
}

// 0x494120: the event of the round obj (its place, its velocity, its
// owner). The event is 0x50 bytes (objtype.h's EVENT names 0x44).
void MakeEvent(OBJECT *obj, EVENT *e)
{
    memset(e, 0, 0x50);
    e->place.pos.x = obj->pos.x;
    e->place.pos.y = obj->pos.y;
    e->place.pos.z = obj->pos.z;
    e->place.angle.x = obj->angle.x;
    e->place.angle.y = obj->angle.y;
    e->place.angle.z = obj->angle.z;
    FIELD(e, 0x18, int) = obj->motion[0];
    FIELD(e, 0x1c, int) = obj->motion[1];
    FIELD(e, 0x20, int) = obj->motion[2];
    FIELD(e, 0x24, int) = obj->motion[3];
    FIELD(e, 0x28, int) = obj->motion[4];
    FIELD(e, 0x2c, int) = obj->motion[5];
    e->source = obj;
    FIELD(e, 0x44, int) = obj->unknown134;
    FIELD(e, 0x4c, short) = FIELD(obj, 0x15e, short);
}

// 0x4941a0: the round with the number id (OBJECT+0x48).
OBJECT *FindRound(int id)
{
    OBJECT *r;
    int i;

    r = g_Rounds;
    for (i = 0; i < 512; i++, r++) {
        if (FIELD(r, 0x48, int) == id)
            return r;
    }
    return 0;
}

// 0x4941d0: obj is tracked: a new entry of the ring of 128 (t is 0), or
// the entry t again (arg 0 ends it).
TRACK *TrackObject(OBJECT *obj, TRACK *t, int arg)
{
    if (t && obj) {
        if (t->obj != obj)
            return 0;
        if (arg) {
            t->arg = arg;
            t->pos = obj->pos;
            t->time = 0x20000;
            return t;
        }
        t->obj = 0;
        return t;
    }
    if (++g_TrackIndex >= 128)
        g_TrackIndex = 0;
    if (++g_NumTracks > 128)
        g_NumTracks = 128;
    t = &g_Tracks[g_TrackIndex];
    t->arg = arg;
    t->obj = obj;
    t->pos = obj->pos;
    t->time = FIELD(obj, 0x274, int);
    return t;
}

// 0x494290 ("trcr", before the draw): the volumes of the sound of a
// tracer by the nearest of its speed and its flight (0xb5bbd4), and by
// its distance to the eye (0xb5bbd8, a quarter in the scope).
void TracerSound(OBJECT *r)
{
    int speed;
    int flight;
    int dist;
    int v;

    speed = VecLength(r->vel.x, r->vel.y, r->vel.z);
    flight = VecLength(r->pos.x - r->aim.x, r->pos.y - r->aim.y, r->pos.z - r->aim.z);
    dist = VecLength(g_EyePos.x - r->pos.x, g_EyePos.y - r->pos.y, g_EyePos.z - r->pos.z);
    if (flight < speed)
        speed = flight;
    if (speed <= 0x842)
        g_TracerNear = 0;
    else if (speed >= 0x14a529)
        g_TracerNear = 0xffff;
    else {
        speed -= 0x842;
        g_TracerNear = FixedDiv(speed, 0x14a529);
    }
    g_TracerNear &= 0xffff;
    if (dist <= 0xa0000)
        v = 0;
    else if (dist >= 0x5000000)
        v = 0xffff;
    else
        v = FixedDiv(dist - 0xa0000, 0x5000000);
    if ((IsThirdPerson() && WeaponMode1()) || g_PlayerState.unknown220)
        v /= 4;
    g_TracerFar = v & 0xffff;
}
