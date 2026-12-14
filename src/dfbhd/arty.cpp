// arty.cpp -- the artillery ("ARTYRND", "USEGUN") and the weapons of the
// vehicles: the ammunition of a vehicle (OBJECT+0x190; -1: it does not
// run out; the maximum is in its definition) and its weapon (+0x1a4).
// Reconstructed for dfsrc from dfbhd.exe (0x4d2200..0x4d4e00 in the map;
// its boundaries are not proven). The name of the file is ours.
// Written: the ammunition of the vehicles 0x4d47b0..0x4d4880. Todo: the
// other functions.

#define PARTICLE_API
#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "action.h"
#include "ammodef.h"
#include "objtype.h"
#include "weapon.h"
#include "world.h"
#include "game.h"

// The state of a round of artillery (OBJECT+0x18c, 0x14 bytes).
struct ARTYSTATE {
    int unknown00;
    int time;                                   // +0x04, the frame of the start
    int unknown08;                              // +0x08
    int count;                                  // +0x0c
    int unknown10;                              // +0x10
};
#define ARTY(obj) ((ARTYSTATE *)((char *)(obj) + 0x18c))

// The state of an emplaced weapon or of the weapon of a vehicle
// (OBJECT+0x18c, 0x88 bytes).
struct EWEP {
    int unknown00;
    int ammo;                                   // +0x04, OBJECT+0x190: -1, it does not run out
    char unknown08[0x18 - 0x08];
    WEAPON w;                                   // +0x18, OBJECT+0x1a4
    unsigned short yaw;                         // +0x78, OBJECT+0x204: the angles of the parts
    unsigned short pitch;                       // +0x7a
    char unknown7c[0x80 - 0x7c];
    DFINT sound;                                  // +0x80
    char camera;                                // +0x84, the user point "CAMERA" + 1
    char seat;                                  // +0x85
    char usegun;                                // +0x86, the user point "USEGUN" + 1
    char unknown87;
};
#define EWEPOF(obj) ((EWEP *)((char *)(obj) + 0x18c))
#define DEFCHAR(def, offset) (*(char *)((char *)(def) + (offset)))

void EwepInit(OBJECT *obj, int event, int arg);
void EwepUpdate(OBJECT *obj, int event, int arg);
extern "C" void SendControl(OBJECT *obj, OBJECT *veh, int kind);        // 0x430de0 (control.cpp)
extern "C" void LeaveControl(OBJECT *obj, OBJECT *veh, int kind);       // 0x430ee0 (control.cpp)
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern unsigned int g_Time7c72d0;                            // 0x7c72d0
// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Time7c72d0 (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0
extern int g_HiddenParts;                                    // 0x96d1c0
extern FMATRIX g_DrawMatrices[50];                           // 0x96d208
extern "C" {
void DrawEwep(GMODEL *model, int unused, OBJECT *obj);
void VehicleEye(PLACE *out, VECTOR *dir, MATRIX *m, OBJECT *veh, WEAPON *w, USERPOINT *pt);
void PartPointPlace(VECTOR *pos, MATRIX *m, VECTOR *dir, OBJECT *obj, USERPOINT *point, MODEL *model); // 0x4ebec0
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400
void DrawModels(GMODEL *model, FMATRIX *m);              // 0x4ffb20
void DrawModels2(GMODEL *model, FMATRIX *m);             // 0x4ffba0
void Nothing2(OBJECT *obj, int a);                           // 0x5382e0 (a folded empty function)
void RemoveObject(OBJECT *obj);                              // 0x43e2d0
void PlaySoundDelayed(DFINT sound, VECTOR *pos, OBJECT *src);  // 0x4be660 (dbf.cpp)
EVENT *GetEvent(void);                                       // 0x494110
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0
void ServerObjectKilled(OBJECT *killer, OBJECT *obj);        // 0x4aa710
}

void ArtyInit(OBJECT *obj, int event, int arg);
void MissileInit(OBJECT *obj, int event, int arg);
void RoktThink(OBJECT *obj, int event, int arg);
void StngInit(OBJECT *obj, int event, int arg);
void ArtyUpdate(OBJECT *obj, int event, int arg);
void FlightVelocity(VECTOR *out, VECTOR *a, VECTOR *dir, VECTOR *b, AMMODEF *def);
void TurnRound(OBJECT *obj, int *turn, int speed);
// control.cpp (P1) declares seat as an int; retail gives a char (0x4d4a24).
extern "C" void UseControl(OBJECT *obj, OBJECT *veh, int kind, char seat); // 0x430950

// The length of (x, y, z) (script.h).
inline int Length3(int x, int y, int z)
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
extern "C" {
OBJECT *ScanTargets(SCAN *scan, OBJECT **out, int max);      // 0x4c2790 (scan.cpp)
OBJECT *FindRoundTarget(OBJECT *obj);
void SelectWeapon(WEAPON *w);                                // 0x487270
int EwepEnter(OBJECT *obj, OBJECT *veh, unsigned char seat, int force);
int EwepLeave(OBJECT *obj, OBJECT *veh);
void BeforeEwep(OBJECT *obj);
WEAPON *TakeNearestGun(OBJECT *obj);
void EwepAttach(OBJECT *obj, OBJECT *gun);
void EwepPlace(OBJECT *obj);
void LocalBearing(BEARING *out, MATRIX *m, PLACE *p);
void GunnerPlace(PLACE *out, OBJECT *obj);
FMATRIX *AnimateParts(MESHSET *set, FMATRIX *mats, int a);    // 0x4fd850 (mdtcache.cpp)
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0 (fixmath.cpp)
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160 (fixmath.cpp)
void MatrixToPlace(PLACE *place, MATRIX *m);                  // 0x55e450 (fixmath.cpp)
}

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8

extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_b5bbc8 (g_CtrlRegs[53])                           // 0xb5bbc8
#define g_b5bbcc (g_CtrlRegs[54])                           // 0xb5bbcc
#define g_b5bbd0 (g_CtrlRegs[55])                           // 0xb5bbd0

SCAN g_RoundScan;                                            // 0xa116a8

extern "C" {
WEAPON *VehicleWeapon(OBJECT *obj);
int VehicleAmmo(OBJECT *obj, int cls);
int VehicleUseAmmo(int n, OBJECT *obj, int cls);
int VehicleAddAmmo(OBJECT *obj, int n, int cls);
int VehicleSetAmmo(OBJECT *obj, int n, int cls);
}

// 0x4d2200: the start of a round of artillery.
void ArtyInit(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    ARTYSTATE *st;

    st = ARTY(obj);
    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    memset(st, 0, sizeof(*st));
    st->time = g_Frame;
    st->count = 10;
    st->unknown08 = a->unknown08;
    st->unknown10 = a->unknown0c;
    OBJFIELD(obj, 0x178) = FindAmmoDef("ARTYRND");
}

// 0x4d2270: the start of a missile (rokt, stng, hlfr, arty).
void MissileInit(OBJECT *obj, int event, int arg)
{
    obj->delay = 0x1000000;
}

// 0x4d2290
void RoktThink(OBJECT *obj, int event, int arg)
{
    if (!OBJSHORT(obj, 0x18e))
        OBJSHORT(obj, 0x18e) = 1;
}

// 0x4d22b0
void StngInit(OBJECT *obj, int event, int arg)
{
    int *p;

    p = &OBJFIELD(obj, 0x1ac);
    if (g_Multiplayer && !g_IsHost)
        *p = -1;
    else
        *p = 15;
}

extern "C" {
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
int Unknown53fb90(int x, int y);                             // 0x53fb90
void ShotEffects(PLACE *pl, OBJECT *obj, int ammo);          // 0x4c95c0 (weapon.cpp)
int BuildCarriedData(OBJECT *obj, char *buf, int size, int kind, int *len); // 0x485be0
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0 (server.cpp)
}
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)

extern "C" {
int IsRound(OBJECT *obj);                                    // 0x48e220 (rounds.cpp)
void GetPlace(PLACE *place, OBJECT *obj);                    // 0x441500
void AddHudTarget(OBJECT *obj);                              // 0x50af40 (hudmisc.cpp)
}
// The volume of the warning of a missile at the player (a field of
// g_PlayerState).
#define g_MissileWarning (*(int *)((char *)&g_PlayerState + 0x1a0)) // 0x96c430

// A function of an object definition (OBJDEF+0x120): the target of a
// missile that obj fires.
typedef void (*AIMFN)(OBJECT *obj, int a, PLACE *place, OBJECT **target);

// The server sends the state of the round obj (message 0x41).
inline void SendRound(OBJECT *obj, int kind, int retries)
{
    char buf[0x80];
    int len;

    if (BuildCarriedData(obj, buf, sizeof(buf), kind, &len) >= 0) {
        g_SendFlags = 0xc;
        ServerSend(0x41, 1, retries, buf, len);
    }
}

// The search for a target of a guided missile: a round (a flare) takes
// it to the place of the round.
inline void StngTarget(OBJECT *obj)
{
    OBJECT *target;

    OBJFIELD(obj, 0x1ac) = 15;
    target = FindRoundTarget(obj);
    OBJPTR(obj, 0x1a8) = target;
    if (!target)
        return;
    if (IsRound(target)) {
        FIELD(obj, 0x190, PLACE) = OBJPTR(obj, 0x1a8)->place;
        OBJPTR(obj, 0x1a8) = 0;
        StngInit(obj, 0, 0);
        if (g_Multiplayer)
            SendRound(obj, 8, 0x10);
    } else {
        OBJWORD(obj, 0x18c) |= 2;
        if (g_Multiplayer)
            SendRound(obj, 6, 0x50);
    }
}

// 0x4d22f0 ("stng"): the frame of a guided missile: the target from its
// launcher (OBJDEF+0x120), the search for a target, the turn to the
// target; it is lost when it goes out of the angle of the ammunition
// (AMMODEF+0x68) or when it is near (OBJECT+0x1c4, the range).
// near: retail ors the flag 0x4000 of OBJECT+0xd8 in memory (ours loads
// it before the "orb" of OBJECT+0x18c).
void StngUpdate(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    OBJECT *owner;
    PLACE *p;
    unsigned int lim;
    BEARING b;
    int t[4];
    unsigned short *flags;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    flags = &OBJWORD(obj, 0x18c);
    if (*flags & 1)
        return;
    if (OBJFIELD(obj, 0x1ac) > 0)
        OBJFIELD(obj, 0x1ac)--;
    if (g_Multiplayer && obj->delay == -1)
        SendRound(obj, 4, 0x20);
    if (obj->anim - obj->delay < 2) {
        if (*flags & 4)
            return;
        *flags |= 4;
        owner = (OBJECT *)obj->unknown134;
        if (owner && owner->def && FIELD(owner->def, 0x120, AIMFN))
            FIELD(owner->def, 0x120, AIMFN)(owner, 0, &FIELD(obj, 0x190, PLACE), &OBJPTR(obj, 0x1a8));
        if (OBJPTR(obj, 0x1a8)) {
            *flags |= 2;
            StngInit(obj, 0, 0);
            return;
        }
        StngInit(obj, 0, 0);
        if (g_Multiplayer && g_IsHost)
            OBJFIELD(obj, 0x1ac) = -1;
        return;
    }
    if (g_IsHost) {
        if ((*flags & 2) && OBJPTR(obj, 0x1a8)->health <= 0) {
            *flags &= ~2;
            OBJFIELD(obj, 0x1ac) = 0;
            OBJPTR(obj, 0x1a8) = 0;
            if (g_Multiplayer)
                SendRound(obj, 5, 0x50);
        }
        if (!(*flags & 2)) {
            if (!OBJFIELD(obj, 0x1ac))
                StngTarget(obj);
        } else if (!OBJFIELD(obj, 0x1ac))
            StngTarget(obj);
    } else if ((*flags & 2) && OBJPTR(obj, 0x1a8) && OBJPTR(obj, 0x1a8)->health <= 0) {
        *flags &= ~2;
        OBJFIELD(obj, 0x1ac) = -1;
        OBJPTR(obj, 0x1a8) = 0;
    }
    if (!OBJPTR(obj, 0x1a8))
        OBJWORD(obj, 0x18c) &= ~2;
    p = &FIELD(obj, 0x190, PLACE);
    if (*flags & 2)
        GetPlace(p, OBJPTR(obj, 0x1a8));
    else if (!p->pos.x && !OBJFIELD(obj, 0x194) && !OBJFIELD(obj, 0x198))
        return;
    {
        MATRIX m;

        PlaceMatrix(&m, &obj->place);
        LocalBearing(&b, &m, p);
    }
    t[0] = b.pitch;
    t[1] = b.yaw;
    t[3] = b.range;
    t[2] = b.x;
    if (!g_Multiplayer || g_IsHost) {
        if (abs(b.pitch) > 0x16c16c0 || abs(b.yaw) > 0x16c16c0)
            OBJFIELD(obj, 0x1ac) = 15;
        if (*flags & 2) {
            lim = abs(a->unknown68 << 3);
            if ((unsigned int)abs(b.pitch) > lim || (unsigned int)abs(b.yaw) > lim) {
                *flags &= ~2;
                OBJFIELD(obj, 0x1ac) = 0;
                if (g_Multiplayer)
                    SendRound(obj, 5, 0x50);
            }
        }
        if (abs(t[0]) > 0x3fffffc0 || abs(t[1]) > 0x3fffffc0) {
            *flags |= 1;
            FIELD(obj, 0xd8, unsigned int) |= 0x4000;
            if (g_Multiplayer && g_IsHost)
                SendRound(obj, 4, 0x20);
        }
        OBJFIELD(obj, 0x1c4) = t[3];
        if (t[3] < 0x8000) {
            *flags |= 1;
            FIELD(obj, 0xd8, unsigned int) |= 0x4000;
            if (g_Multiplayer && g_IsHost)
                SendRound(obj, 4, 0x20);
            return;
        }
    }
    if (OBJPTR(obj, 0x1a8) == g_PlayerState.player) {
        g_MissileWarning = 0x1f;
        AddHudTarget(obj);
    }
    TurnRound(obj, t, (unsigned int)(a->unknown04 << 16) / 62);
}

extern "C" void UpdateHeliView(OBJECT *obj);                  // 0x433210 (airweapons.cpp)

// The stages of the flight of a Hellfire missile (OBJECT+0x18e): a stage
// ends when the part of the distance to the target that is left is less
// than limit; climb is the height over the target (a part of the
// distance at the start, OBJECT+0x1b4).
struct HLFRSTAGE {
    int limit;
    int climb;
};
HLFRSTAGE g_HlfrStages[5] = {                                // 0x643200
    { 0x10000, 0x9999 },
    { 0x8ccc, 0x8000 },
    { 0x8000, 0x6666 },
    { 0x4ccc, 0x2666 },
    { 0x2666, 0 },
};

// The square of the length of (x, y, z) (16.16, in 64 bits).
#pragma warning(disable: 4035)
inline int FixedLength2(int x, int y, int z)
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
#pragma warning(default: 4035)

// 0x4d2a70 ("hlfr"): the frame of a Hellfire missile of a helicopter: the
// target of the helicopter (its OBJINFO+0x5c, or OBJDEF+0x120), the
// climb over the stages of the flight, the turn to the target and the
// speed (between a quarter and 1.5 of the speed of the ammunition).
// near: the stack slots (retail puts the bearing under the scalars and
// the ammunition among the temporaries of the inline functions).
void HlfrUpdate(OBJECT *obj, int event, int arg)
{
    AMMODEF *a;
    int retries;
    HLFRSTAGE *stage;
    OBJECT *owner;
    int f;
    int max, min, speed;
    BEARING b;
    int t[4];
    unsigned short *flags;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    flags = &OBJWORD(obj, 0x18c);
    if (!obj->unknown134)
        *flags |= 1;
    if (*flags & 1)
        return;
    if (((OBJECT *)obj->unknown134)->func224 != (OBJFN)UpdateHeliView)
        return;
    retries = g_IsHost ? 0x50 : -1;
    stage = &g_HlfrStages[OBJWORD(obj, 0x18e)];
    switch (OBJWORD(obj, 0x18e)) {
    case 0:
        if (OBJFIELD(obj, 0x1ac) < 6) {
            OBJFIELD(obj, 0x1ac)++;
            t[0] = 0;
            t[1] = 0;
            break;
        }
        if (!(*flags & 4)) {
            *flags |= 4;
            if (OBJPTR(obj, 0x134)->info && OBJPTR(obj, 0x134)->info->target) {
                *flags |= 2;
                OBJPTR(obj, 0x1a8) = OBJPTR(obj, 0x134)->info->target;
                GetPlace(&FIELD(obj, 0x190, PLACE), OBJPTR(obj, 0x1a8));
            } else if ((owner = OBJPTR(obj, 0x134)) && owner->def && FIELD(owner->def, 0x120, AIMFN))
                FIELD(owner->def, 0x120, AIMFN)(owner, 5, &FIELD(obj, 0x190, PLACE), &OBJPTR(obj, 0x1a8));
            {
                MATRIX m;
    
                PlaceMatrix(&m, &obj->place);
                LocalBearing(&b, &m, &FIELD(obj, 0x190, PLACE));
            }
            t[0] = b.pitch;
            t[1] = b.yaw;
            t[3] = b.range;
            t[2] = b.x;
            if (!t[2]) {
                *flags |= 1;
                OBJFIELD(obj, 0xd8) |= 0x4000;
                if (g_Multiplayer && g_IsHost)
                    SendRound(obj, 4, 0x20);
                return;
            }
            OBJFIELD(obj, 0x1b4) = t[2];
            if (t[2] > 0x3e80000)
                OBJFIELD(obj, 0x1b4) = 0x3e80000;
            if (OBJFIELD(obj, 0x1b4) < 0x12c0000)
                OBJFIELD(obj, 0x1b4) = 0x12c0000;
            FIELD(obj, 0x1b8, VECTOR) = FIELD(obj, 0x190, VECTOR);
        }
        if (g_Multiplayer)
            SendRound(obj, 9, retries);
        stage++;
        *flags |= 8;
        OBJWORD(obj, 0x18e) = 1;
    case 1:
    case 2:
        FIELD(obj, 0x190, VECTOR) = FIELD(obj, 0x1b8, VECTOR);
        OBJFIELD(obj, 0x198) += FixedMul(stage->climb, OBJFIELD(obj, 0x1b4));
        {
            MATRIX m;

            PlaceMatrix(&m, &obj->place);
            LocalBearing(&b, &m, &FIELD(obj, 0x190, PLACE));
        }
        t[0] = b.pitch;
        t[1] = b.yaw;
        t[3] = b.range;
        t[2] = b.x;
        if (t[2] == OBJFIELD(obj, 0x1b4))
            f = 0x10000;
        else
            f = FixedDiv(t[2], OBJFIELD(obj, 0x1b4));
        if (f < stage->limit) {
            OBJWORD(obj, 0x18e)++;
            *flags |= 8;
        }
        break;
    case 3:
        owner = (OBJECT *)obj->unknown134;
        if (owner && owner->def && FIELD(owner->def, 0x120, AIMFN))
            FIELD(owner->def, 0x120, AIMFN)(owner, 5, &FIELD(obj, 0x190, PLACE), &OBJPTR(obj, 0x1a8));
        OBJFIELD(obj, 0x198) += FixedMul(stage->climb, OBJFIELD(obj, 0x1b4));
        {
            MATRIX m;

            PlaceMatrix(&m, &obj->place);
            LocalBearing(&b, &m, &FIELD(obj, 0x190, PLACE));
        }
        t[0] = b.pitch;
        t[1] = b.yaw;
        t[3] = b.range;
        t[2] = b.x;
        if (t[2] == OBJFIELD(obj, 0x1b4))
            f = 0x10000;
        else
            f = FixedDiv(t[2], OBJFIELD(obj, 0x1b4));
        if (f < stage->limit) {
            *flags |= 8;
            OBJWORD(obj, 0x18e) = 4;
            OBJFIELD(obj, 0x1c4) = 0x7fffffff;
            OBJFIELD(obj, 0x1ac) = 0;
        }
        break;
    }
    if (*flags & 8) {
        *flags &= ~8;
        if (g_Multiplayer)
            SendRound(obj, 7, retries);
    }
    if (OBJWORD(obj, 0x18e) >= 4) {
        owner = (OBJECT *)obj->unknown134;
        if (owner && owner->def && FIELD(owner->def, 0x120, AIMFN))
            FIELD(owner->def, 0x120, AIMFN)(owner, 5, &FIELD(obj, 0x190, PLACE), &OBJPTR(obj, 0x1a8));
        {
            MATRIX m;

            PlaceMatrix(&m, &obj->place);
            LocalBearing(&b, &m, &FIELD(obj, 0x190, PLACE));
        }
        t[0] = b.pitch;
        t[1] = b.yaw;
        t[3] = b.range;
        t[2] = b.x;
        if ((abs(t[0]) > 0x471c7180 || abs(t[1]) > 0x471c7180) && OBJFIELD(obj, 0x1c4) < t[3]) {
            *flags |= 1;
            OBJFIELD(obj, 0xd8) |= 0x4000;
            if (g_Multiplayer && g_IsHost)
                SendRound(obj, 4, 0x20);
        }
    }
    OBJFIELD(obj, 0x1c4) = t[3];
    speed = (a->unknown04 << 16) / 62;
    max = FixedMul(0x18000, speed);
    min = FixedMul(0x4000, max);
    speed = ISqrt(FixedLength2(obj->vel.x, obj->vel.y, obj->vel.z)) << 8;
    if (speed > max)
        speed = max;
    if (speed < min)
        speed = min;
    TurnRound(obj, t, speed);
    obj->vel.z -= 0xa7;
}

// 0x4d30d0: the frame of a round of artillery: after its delay, a shell
// falls at a random place near it on each 32nd frame, until its count
// is 0. The server sends the state of the round (message 0x41).
// The locals of the shell are in the if block (seed is used by __asm,
// thus its scope sets its slot); the names s and c give retail's slots
// of the sine and the cosine (sin and cos do not).
void ArtyUpdate(OBJECT *obj, int event, int arg)
{
    char buf[0x80];
    int retries;
    PLACE p;
    ARTYSTATE *st;
    int n;

    obj->vel.x = 0;
    obj->vel.y = 0;
    obj->vel.z = 0;
    retries = g_IsHost ? 0x50 : -1;
    st = ARTY(obj);
    if (st->time && st->count && (n = g_Frame - st->time) > st->unknown10
        && (int)(((unsigned int)obj->roll >> 16) & 0x1f) == (n & 0x1f)) {
        int seed;
        int a;
        int s, c;

        seed = obj->pitch;
#ifdef DFSRC_NOASM
        a = (int)(dfsrc_rol(dfsrc_rol((unsigned int)seed, 11) + (unsigned int)seed, 4) ^ 1);
        seed = (int)(dfsrc_rol(dfsrc_rol((unsigned int)a, 11) + (unsigned int)a, 4) ^ 1);
#else
        __asm {
            mov eax, seed
            rol eax, 11
            add eax, seed
            rol eax, 4
            xor eax, 1
            mov a, eax
            mov seed, eax
            rol eax, 11
            add eax, seed
            rol eax, 4
            xor eax, 1
            mov seed, eax
        }
#endif
        obj->pitch = seed;
        p = obj->place;
        SinCos(obj->yaw - (seed << 16), &s, &c);
        seed = FixedMul(0x320000, a & 0x1ffff);
        p.pos.x += FixedMul22(seed, c);
        p.pos.y += FixedMul22(seed, s);
        p.pos.z = Unknown53fb90(p.pos.x, p.pos.y) + 0x2bc0000;
        p.angle.y = 0xc0000040;
        ShotEffects(&p, (OBJECT *)obj->unknown134, obj->weapondef);
        st->count--;
    }
    if (g_Multiplayer) {
        int len;

        if (BuildCarriedData(obj, buf, sizeof(buf), 9, &len) >= 0) {
            g_SendFlags = 0xc;
            ServerSend(0x41, 1, retries, buf, len);
        }
    }
}

// 0x4d3260: the velocity out along dir that takes a round of the speed
// of a (AMMODEF+0x04) from b to a in the time of the flight.
void FlightVelocity(VECTOR *out, VECTOR *a, VECTOR *dir, VECTOR *b, AMMODEF *def)
{
    int speed;
    int dx, dy, dz;
    int d;
    int t;

    speed = (def->unknown04 << 16) / 62;
    dx = a->x - b->x;
    dy = a->y - b->y;
    dz = a->z - b->z;
    d = FixedMul(dx >> 8, dx >> 8) + FixedMul(dy >> 8, dy >> 8) + FixedMul(dz >> 8, dz >> 8);
    d = ISqrt(d) << 16;
    t = FixedDiv(d, speed) >> 16;
    out->x = dir->x * t;
    out->y = dir->y * t;
    out->z = dir->z * t;
}

// 0x4d3330: where the place p is from the matrix m: the distance in the
// plane and in space, and the angles.
void LocalBearing(BEARING *out, MATRIX *m, PLACE *p)
{
    MATRIX inv;
    VECTOR v;
    int d2;
    int r;

    InvertMatrix(m, &inv);
    v.x = p->pos.x - m->m[3];
    v.y = p->pos.y - m->m[7];
    v.z = p->pos.z - m->m[11];
    TransformDir(&inv, &v, &v);
    d2 = FixedMul(v.x >> 8, v.x >> 8) + FixedMul(v.y >> 8, v.y >> 8);
    r = d2 + FixedMul(v.z >> 8, v.z >> 8);
    d2 = ISqrt(d2) << 16;
    out->x = d2;
    out->range = ISqrt(r) << 16;
    out->pitch = (int)(atan2((double)v.z, (double)d2) * RAD2ANGLE);
    out->yaw = (int)(atan2((double)v.y, (double)v.x) * RAD2ANGLE);
}

// v, to -max..max.
#define LIMIT(v, max) (abs(v) > (max) ? ((v) > 0 ? (max) : -(max)) : (v))

// 0x4d3420: turns the round obj by turn (pitch, yaw), to the limits of
// its ammunition (AMMODEF+0x60, +0x64), and sets its speed.
void TurnRound(OBJECT *obj, int *turn, int speed)
{
    MATRIX m;
    int maxpitch;
    int maxyaw;
    AMMODEF *a;
    int dp;
    int dy;
    int yaw;
    int pitch;

    maxpitch = 0x66c43e;
    maxyaw = maxpitch;
    if (OBJFIELD(obj, 0x16c)) {
        a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
        if (a->unknown60 > 0)
            maxpitch = a->unknown60;
        if (a->unknown64 > 0)
            maxyaw = a->unknown64;
    }
    yaw = obj->yaw;
    pitch = obj->pitch;
    dp = turn[0];
    dy = turn[1];
    pitch += LIMIT(dp, maxpitch);
    yaw += LIMIT(dy, maxyaw);
    obj->motion[0] = speed;
    obj->motion[1] = 0;
    obj->motion[2] = 0;
    IdentityMatrix(&m);
    RotateMatrix(&m, yaw, pitch, 0);
    TransformDir(&m, &obj->vel, &obj->vel);
    obj->yaw = yaw;
    obj->pitch = pitch;
}

// 0x4d3500: the search for a target of the round obj (the range and the
// angle of its ammunition). StngUpdate calls it (not inlined).
#pragma auto_inline(off)
OBJECT *FindRoundTarget(OBJECT *obj)
{
    AMMODEF *a;

    a = &g_AmmoDefs[OBJFIELD(obj, 0x16c)];
    g_RoundScan.place = &obj->place;
    g_RoundScan.kind = g_Multiplayer ? 11 : 6;
    g_RoundScan.self = obj;
    g_RoundScan.range2 = a->unknown74 << 16;
    g_RoundScan.range1 = 0;
    g_RoundScan.range10 = 0;
    g_RoundScan.fov4 = 0;
    g_RoundScan.fov1 = 0;
    g_RoundScan.fov2 = a->unknown68;
    if (OBJPTR(obj, 0x134))
        g_RoundScan.side = OBJPTR(obj, 0x134)->side;
    else
        g_RoundScan.side = obj->side;
    g_RoundScan.flags = 0x662;
    return ScanTargets(&g_RoundScan, 0, 0);
}
#pragma auto_inline(on)

// The save and the load of the state of an object (as landmine.cpp's).
struct OBJIO {
    int unknown00;
    int unknown04;
    char *end;                                  // +0x08
    char *p;                                    // +0x0c
    OBJECT *obj;                                // +0x10
    int op;                                     // +0x14, 1, 3: save; 2, 4: load
    int kind;                                   // +0x18
};

// A value of the type t to the save (when it has space) and from the load.
#define IOPUT(io, t, v) { (io)->p += sizeof(t); if ((io)->p < (io)->end) ((t *)(io)->p)[-1] = (v); }
#define IOGET(io, t) ((io)->p += sizeof(t), ((t *)(io)->p)[-1])

extern OBJECT *g_Objects;                                    // 0x715900
extern "C" int RoktIO(OBJIO *io);

// 0x4d35c0 ("rokt"): the save (op 1, 3) and the load (op 2, 4; not in a
// replay) of the state of a rocket: its target (OBJECT+0x18c flags,
// +0x1a8 the object, +0x18e and +0x190..+0x198 the place) and, with
// op 3 and 4, +0x1b8..+0x1c0. Other ops and kinds return -1.
// near: registers and the shared blocks of the cases (VC6 merges other
// tails than retail).
int RoktIO(OBJIO *io)
{
    OBJECT *obj;
    int v;

    obj = io->obj;
    switch (io->op) {
    case 1:
        switch (io->kind) {
        case 4:
        case 5:
            IOPUT(io, char, 0);
            return 0;
        case 6:
            IOPUT(io, unsigned int, (unsigned int)((char *)OBJPTR(obj, 0x1a8) - (char *)g_Objects) / sizeof(OBJECT));
            return 0;
        case 7:
            IOPUT(io, int, FIELD(obj, 0x18e, unsigned short));
            IOPUT(io, int, FIELD(obj, 0x190, int));
            IOPUT(io, int, FIELD(obj, 0x194, int));
            IOPUT(io, int, FIELD(obj, 0x198, int));
            return 0;
        case 8:
            IOPUT(io, int, FIELD(obj, 0x190, int));
            IOPUT(io, int, FIELD(obj, 0x194, int));
            IOPUT(io, int, FIELD(obj, 0x198, int));
            return 0;
        case 9:
            return 0;
        }
        break;
    case 2:
        if (g_IsHost)
            return 0;
        switch (io->kind) {
        case 4:
            FIELD(obj, 0x18c, char) |= 1;
            FIELD(obj, 0xd8, int) |= 0x4000;
            return 0;
        case 5:
            FIELD(obj, 0x18c, short) &= ~2;
            OBJPTR(obj, 0x1a8) = 0;
            FIELD(obj, 0x1ac, int) = -1;
            return 0;
        case 6:
            v = IOGET(io, int);
            FIELD(obj, 0x18c, char) |= 2;
            OBJPTR(obj, 0x1a8) = &g_Objects[v];
            FIELD(obj, 0x1ac, int) = -1;
            return 0;
        case 7:
            FIELD(obj, 0x18e, short) = (short)IOGET(io, int);
            FIELD(obj, 0x190, int) = IOGET(io, int);
            FIELD(obj, 0x194, int) = IOGET(io, int);
            FIELD(obj, 0x198, int) = IOGET(io, int);
            return 0;
        case 8:
            FIELD(obj, 0x190, int) = IOGET(io, int);
            FIELD(obj, 0x194, int) = IOGET(io, int);
            v = IOGET(io, int);
            FIELD(obj, 0x18c, short) &= ~2;
            OBJPTR(obj, 0x1a8) = 0;
            FIELD(obj, 0x198, int) = v;
            FIELD(obj, 0x1ac, int) = -1;
            return 0;
        case 9:
            return 0;
        }
        break;
    case 3:
        switch (io->kind) {
        case 4:
        case 5:
            IOPUT(io, char, 0);
            return 0;
        case 6:
            IOPUT(io, unsigned int, (unsigned int)((char *)OBJPTR(obj, 0x1a8) - (char *)g_Objects) / sizeof(OBJECT));
            return 0;
        case 7:
            IOPUT(io, int, FIELD(obj, 0x18e, unsigned short));
            IOPUT(io, int, FIELD(obj, 0x190, int));
            IOPUT(io, int, FIELD(obj, 0x194, int));
            IOPUT(io, int, FIELD(obj, 0x198, int));
            return 0;
        case 8:
            IOPUT(io, int, FIELD(obj, 0x190, int));
            IOPUT(io, int, FIELD(obj, 0x194, int));
            IOPUT(io, int, FIELD(obj, 0x198, int));
            return 0;
        case 9:
            IOPUT(io, int, FIELD(obj, 0x1b8, int));
            IOPUT(io, int, FIELD(obj, 0x1bc, int));
            IOPUT(io, int, FIELD(obj, 0x1c0, int));
            return 0;
        }
        break;
    case 4:
        if (g_IsHost)
            return 0;
        switch (io->kind) {
        case 4:
            FIELD(obj, 0x18c, char) |= 1;
            FIELD(obj, 0xd8, int) |= 0x4000;
            return 0;
        case 5:
            FIELD(obj, 0x18c, short) &= ~2;
            OBJPTR(obj, 0x1a8) = 0;
            FIELD(obj, 0x1ac, int) = -1;
            return 0;
        case 6:
            v = IOGET(io, int);
            FIELD(obj, 0x18c, char) |= 2;
            OBJPTR(obj, 0x1a8) = &g_Objects[v];
            FIELD(obj, 0x1ac, int) = -1;
            return 0;
        case 7:
            FIELD(obj, 0x18e, short) = (short)IOGET(io, int);
            FIELD(obj, 0x190, int) = IOGET(io, int);
            FIELD(obj, 0x194, int) = IOGET(io, int);
            FIELD(obj, 0x198, int) = IOGET(io, int);
            return 0;
        case 8:
            FIELD(obj, 0x190, int) = IOGET(io, int);
            FIELD(obj, 0x194, int) = IOGET(io, int);
            v = IOGET(io, int);
            FIELD(obj, 0x18c, short) &= ~2;
            OBJPTR(obj, 0x1a8) = 0;
            FIELD(obj, 0x198, int) = v;
            FIELD(obj, 0x1ac, int) = -1;
            return 0;
        case 9:
            FIELD(obj, 0x1b8, int) = IOGET(io, int);
            FIELD(obj, 0x1bc, int) = IOGET(io, int);
            FIELD(obj, 0x1c0, int) = IOGET(io, int);
            return 0;
        }
        break;
    }
    return -1;
}

extern "C" int ClampInt(int *v, int max, int min);            // 0x4cd8c0 (weapon.cpp)
extern int g_Unknowna0224c;                                  // 0xa0224c (dbf.cpp)
// The sound of the dialog channels (dbf.cpp's PlayDialog 0x4bda00).
struct DLGSOUND {
    OBJECT *obj;                                // +0x00
    DFINT sound;                                  // +0x04
    VECTOR *pos;                                // +0x08
    VECTOR *vel;                                // +0x0c
    int channel;                                // +0x10
    int count;                                  // +0x14
    int volume;                                 // +0x18
    short unknown1c;                            // +0x1c
};
extern "C" void PlayDialog(DLGSOUND *sound);                 // 0x4bda00 (dbf.cpp)

// 0x4d3ac0: the place of an emplaced weapon on its carrier (at the user
// point OBJECT+0x211 of the carrier, else at the place of the carrier),
// the limits of its angles (the definition at OBJECT+0x1dc) and the
// sounds and the recoil of its shots (OBJECT+0x1fe, +0x213).
// near (781 of 783 bytes): the sound block (retail stores s.sound from eax
// late and leaves al unused, then `decb 0x1fe(%ebx)`; ours stores s.sound
// first and decrements al). Tried: other orders of the stores of s, s.sound
// read again from def (a reload), the test and the decrement with other
// types, a volatile decrement (load, dec, store). Wave 6 (no change): the
// store of 60 without volatile, the decrement through a second pointer
// (obj + 0x1a4, the weapon), the decrement and the test as two statements.
void EwepPlace(OBJECT *obj)
{
    char *def;
    OBJECT *carrier;
    USERPOINT *pt;
    OBJECT *gunner;
    DLGSOUND s;
    int snd;
    char c;

    def = (char *)OBJFIELD(obj, 0x1dc);
    if (obj->carrier) {
        carrier = obj->carrier;
        if (OBJCHAR(obj, 0x211) && carrier->model) {
            pt = &((MODEL * volatile *)&carrier->model)[0]->points[OBJCHAR(obj, 0x211) - 1];
            if (pt) {
                UpdateObjMatrix(carrier);
                PartPointMatrix(OBJMATRIX(obj), OBJMATRIX(carrier), obj->carrier, (PARTPOINT *)pt, (GMODELINST *)obj->carrier->model);
                FIELD(obj, 0x54, PLACE) = obj->place;
                MatrixToPlace(&obj->place, OBJMATRIX(obj));
            }
        } else if (!(carrier->flags & 0x80000)) {
            if (carrier->unknown12c)
                PlaceMatrixEx(OBJMATRIX(carrier), &carrier->place, carrier->unknown12c);
            else if (carrier->def && carrier->def->unknown184)
                PlaceMatrixEx(OBJMATRIX(carrier), &carrier->place, carrier->def->unknown184);
            else
                PlaceMatrix(OBJMATRIX(carrier), &carrier->place);
            obj->place = carrier->place;
            FIELD(obj, 0x54, PLACE) = FIELD(carrier, 0x54, PLACE);
            *OBJMATRIX(obj) = *OBJMATRIX(carrier);
        }
        obj->flags |= 0x80000;
    }
    gunner = (OBJECT *)obj->unknown134;
    if (gunner && gunner->attached == obj) {
        int yaw, pitch;

        yaw = OBJWORD(obj, 0x204) << 16;
        pitch = OBJWORD(obj, 0x206) << 16;
        if (ClampInt(&yaw, FIELD(def, 0xb4, int), FIELD(def, 0xb8, int))) {
            FIELD(obj, 0x204, volatile short) = (unsigned int)yaw >> 16;
            ((OBJECT *)obj->unknown134)->yaw = obj->yaw - yaw;
        }
        if (ClampInt(&pitch, FIELD(def, 0xac, int), FIELD(def, 0xb0, int))) {
            FIELD(obj, 0x206, volatile short) = (unsigned int)pitch >> 16;
            ((OBJECT *)obj->unknown134)->pitch = obj->pitch - pitch;
        }
    }
    if (g_Unknowna0224c && OBJCHAR(obj, 0x1fe) && (snd = FIELD(def, 0x1b0, int)) != 0) {
        s.pos = &obj->pos;
        s.count = OBJCHAR(obj, 0x1fe);
        s.obj = obj;
        s.vel = &obj->vel;
        s.channel = 0;
        s.sound = snd;
        s.volume = 0x10000;
        s.unknown1c = -1;
        PlayDialog(&s);
    }
    if (OBJCHAR(obj, 0x1fe)) {
        FIELD(obj, 0x213, volatile char) = 60;
        if (!--OBJCHAR(obj, 0x1fe))
            PlaySoundDelayed(FIELD(def, 0x1b4, int), &obj->pos, obj);
    }
    if (OBJCHAR(obj, 0x213)) {
        c = --OBJCHAR(obj, 0x213);
        if (c)
            OBJWORD(obj, 0x208) += (short)c << 5;
    }
}

// 0x4d43f0: obj takes the emplaced weapon veh (force: also when another
// object holds it). The player takes its weapon in his hands.
// near: the registers (retail: veh in ebx, loaded before the pushes of
// esi and edi; ok in edi). The rest is identical. Tried (no change): ok
// set with if/else, the locals in the other order, w set at the start.
int EwepEnter(OBJECT *obj, OBJECT *veh, unsigned char seat, int force)
{
    int ok;
    WEAPON *w;

    ok = 0;
    if (force)
        ok = 1;
    if (g_IsHost && (!OBJPTR(veh, 0x134) || OBJPTR(veh, 0x134) == obj))
        ok = 1;
    else if (!ok)
        goto end;
    if (g_PlayerState.player == obj && OBJFIELD(obj, 0xdc)) {
        w = (WEAPON *)((char *)veh + 0x1a4);
        if ((WEAPON *)OBJFIELD(obj, 0xdc) != w)
            OBJFIELD(veh, 0x194) = OBJFIELD(obj, 0xdc);
        SelectWeapon(w);
    }
    if (ok) {
        obj->flags &= ~0x2000;
        OBJPTR(obj, 0x130) = veh;
        OBJPTR(veh, 0x134) = obj;
        OBJPTR(veh, 0x1e0) = obj;
    }
end:
    return ok;
}

// 0x4d4480: obj leaves the emplaced weapon veh. The player takes his own
// weapon again.
// near: retail saves ebx and edi before the first test (no shrink-wrapping)
// and keeps w in ebx. Tried: w set before the test of veh->def, w declared
// after the tests, one positive guard `if (veh && veh->def) {...}` (worse).
// Wave 5 (no change): `return (int)veh` or a zero local for the first
// return, else-if for the second guard; w set in its declaration gives
// 200 bytes. This is the open case of docs/DFBHD.md (SetGameMenu).
int EwepLeave(OBJECT *obj, OBJECT *veh)
{
    WEAPON *w;

    if (!veh)
        return 0;
    if (!veh->def)
        return 0;
    w = (WEAPON *)((char *)veh + 0x1a4);
    if (w->delay)
        w->delay = 7;
    if (obj->def && obj->used && DEFFIELD(veh->def, 0x13c)) {
        if (obj == g_PlayerState.player && OBJPTR(obj, 0x130) == veh) {
            if ((WEAPON *)OBJFIELD(veh, 0x194) != w) {
                SelectWeapon((WEAPON *)OBJFIELD(veh, 0x194));
                if ((WEAPON *)OBJFIELD(g_PlayerState.player, 0xdc) == w)
                    SelectWeapon(&g_PlayerState.weapons[g_PlayerState.unknown14c]);
            } else
                SelectWeapon(&g_PlayerState.weapons[g_PlayerState.unknown14c]);
        }
        OBJFIELD(veh, 0x194) = 0;
    }
    OBJPTR(obj, 0x130) = 0;
    OBJPTR(veh, 0x134) = 0;
    return 1;
}

// 0x4d4550: before the model of an emplaced weapon is drawn: the angles
// of its parts (OBJECT+0x204). The object is the first argument
// (effects.cpp declares it as the third).
void BeforeEwep(OBJECT *obj)
{
    g_b5bbc8 = OBJWORD(obj, 0x204);
    g_b5bbcc = OBJWORD(obj, 0x206);
    g_b5bbd0 = OBJWORD(obj, 0x208);
}

// 0x4d4880: obj takes the nearest emplaced weapon of its list (OBJECT+0x21c,
// +0x220) that is free and in 3 m of it; its weapon, or 0.
WEAPON *TakeNearestGun(OBJECT *obj)
{
    MATRIX m;
    OBJECT *best;
    char seat;
    WEAPON *w;
    int range;
    OBJECT *gun;
    int i;
    int n;
    OBJECT **list;
    int dx, dy, dz;
    int d;

    n = OBJFIELD(obj, 0x220);
    list = (OBJECT **)OBJFIELD(obj, 0x21c);
    best = 0;
    seat = 0;
    w = 0;
    if (!n)
        return 0;
    range = 0x30000;
    for (i = 0; i < n; i++) {
        gun = list[i];
        if (!gun->def || !(gun->def->flags & 0x20))
            continue;
        if (OBJPTR(gun, 0x134) && OBJPTR(gun, 0x134) != obj)
            continue;
        if (!OBJCHAR(gun, 0x212) || (gun->flags & 4))
            continue;
        UpdateObjMatrix(gun);
        PartPointMatrix(&m, OBJMATRIX(gun), gun, (PARTPOINT *)&gun->model->points[OBJCHAR(gun, 0x212) - 1], (GMODELINST *)gun->model);
        dx = abs(m.m[3] - obj->pos.x);
        if (dx > range)
            continue;
        dy = abs(m.m[7] - obj->pos.y);
        if (dy > range)
            continue;
        dz = abs(m.m[11] - obj->pos.z);
        if (dz > range)
            continue;
        d = Length3(dx, dy, dz);
        if (d > range)
            continue;
        best = gun;
        seat = OBJCHAR(gun, 0x212);
        w = (WEAPON *)((char *)gun + 0x1a4);
        range = d;
    }
    if (best) {
        UseControl(obj, best, 2, seat);
        EwepAttach(obj, best);
        OBJPTR(obj, 0x130) = best;
        OBJPTR(best, 0x134) = obj;
        w->owner = obj;
    }
    return w;
}

// 0x4d4a60: puts obj on the seat of the emplaced weapon gun: at the user
// point of the seat (OBJECT+0x212) with the parts of the gun animated by
// its angles (OBJECT+0x204..0x208), else at the point of its mesh
// (+0x54). obj keeps its yaw and pitch.
// near: registers (retail keeps obj, then the place, in esi, gun in ebx
// and the model in edi; ours obj and the place in ebx, gun in esi). The
// first different instruction is 0x4d4a6e (`push %esi` before the load of
// obj). Retail's slots: the model in the slot of gun (0xc), the set in
// the slot of obj (8), the place at -0x1c; ours: the model at -0x20, the
// yaw in the slot of obj. Wave 4 found: the positions are copied through
// pointer locals (`*d = *s`: no zero register, retail's load and store
// order), and the point of the mesh is read field by field. Tried for
// the registers: the EWEP fields of gun (the same code).
void EwepAttach(OBJECT *obj, OBJECT *gun)
{
    MODEL *model;
    MESHSET *set;
    PLACE *place;
    USERPOINT *pt;
    FMATRIX *parts;
    int i;
    int yaw, pitch;
    VECTOR *s, *d;
    VECTOR v, v2;
    MATRIX m, m2;
    FMATRIX fm[64];

    if (!obj || !gun || (obj->flags & 4))
        return;
    model = gun->model;
    if (!model)
        return;
    pitch = obj->pitch;
    yaw = obj->yaw;
    place = &obj->place;
    if (EWEPOF(gun)->usegun) {
        pt = &model->points[EWEPOF(gun)->usegun - 1];
        UpdateObjMatrix(gun);
        FMatrixFrom(&fm[0], OBJMATRIX(gun));
        set = model->set;
        for (i = 1; i < set->numgroups; i++)
            fm[i] = fm[0];
        g_b5bbc8 = EWEPOF(gun)->yaw;
        g_b5bbcc = EWEPOF(gun)->pitch;
        g_b5bbd0 = FIELD(gun, 0x208, unsigned short);
        parts = AnimateParts(model->set, fm, 0);
        MatrixFromF(&m, &parts[FIELD(pt, 0x18, int)]);
        v = pt->pos;
        TransformPoint(&m, &v, &v);
        MatrixToPlace(place, &m);
        d = &place->pos;
        *d = v;
        place->angle.x = yaw;
        place->angle.y = pitch;
        return;
    }
    s = &gun->place.pos;
    d = &place->pos;
    *d = *s;
    place->angle.x = gun->yaw;
    place->angle.y = 0;
    place->angle.z = 0;
    PlaceMatrix(&m2, place);
    v2.x = FIELD(model->mesh, 0x54, VECTOR *)->x;
    v2.y = FIELD(model->mesh, 0x54, VECTOR *)->y;
    v2.z = FIELD(model->mesh, 0x54, VECTOR *)->z;
    TransformPoint(&m2, &v2, &v2);
    d = &place->pos;
    *d = v2;
    place->angle.x = yaw;
    place->angle.y = pitch;
}

// 0x4d3dd0 ("ewep"): the draw of an emplaced weapon, but not while the
// player uses it with a first-person model; as effects.cpp's DrawGeneric.
void DrawEwep(GMODEL *model, int unused, OBJECT *obj)
{
    FMATRIX m;
    int i;

    if (g_PlayerState.player && OBJPTR(g_PlayerState.player, 0x130) == obj && !g_CamMode
        && EWEPOF(obj)->w.def->fpmodel)
        return;
    if (obj->def && DEFFIELD(obj->def, 0x118))
        ((void (*)(OBJECT *))DEFFIELD(obj->def, 0x118))(obj);
    if (model->anim.rate && &model->anim) {
        g_AnimRegs[1] = g_Time7c72d0 / (unsigned int)model->anim.rate;
        g_AnimRegs[1] %= model->anim.frames;
    }
    if (!(obj->flags & 0x80000))
        FPlaceMatrix(&m, &obj->place);
    else
        FMatrixFrom(&m, OBJMATRIX(obj));
    for (i = 0; i < model->numparts; i++)
        g_DrawMatrices[i] = m;
    if (!OBJFIELD(obj, 0x30)) {
        for (i = 0; i < model->numparts; i++) {
            if ((obj->partmask | g_HiddenParts) & (1 << i))
                *(int *)&g_DrawMatrices[i].m[15] = 0;
        }
    }
    if (model->flags & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    g_AnimRegs[1] = 0;
}

// The place of the vehicle veh as the place of the eye, and its matrix.
inline void PlainEye(PLACE *out, MATRIX *m, OBJECT *veh)
{
    out->pos = veh->pos;
    out->angle.x = veh->yaw;
    out->angle.y = veh->pitch;
    out->angle.z = veh->roll;
    PlaceMatrix(m, out);
}

// 0x4d3f30: the place of the eye of the weapon w (the weapon of the
// vehicle veh when it is 0): the user point pt (or the point of its
// definition) of its model, else the place of veh.
// The place of veh is written three times (PlainEye). VC6 merges the
// first into the second after the address of the position, and keeps the
// third, only when the test of w jumps into the block of the test of its
// definition (`if (!w) goto plain;`): with `!w || !def` it merges all.
void VehicleEye(PLACE *out, VECTOR *dir, MATRIX *m, OBJECT *veh, WEAPON *w, USERPOINT *pt)
{
    WEAPONDEF *def;
    MODEL *model;
    char point;

    if (!veh->def) {
        PlainEye(out, m, veh);
        return;
    }
    if (DEFFIELD(veh->def, 0x118))
        ((void (*)(OBJECT *))DEFFIELD(veh->def, 0x118))(veh);
    if (!w)
        w = (WEAPON *)((char *)veh + 0x1a4);
    if (!w)
        goto plain;
    def = w->def;
    if (!def) {
plain:
        PlainEye(out, m, veh);
        return;
    }
    model = def->model;
    point = def->point;
    if (!point || !model) {
        PlainEye(out, m, veh);
        return;
    }
    if (!pt) {
        pt = &model->points[point - 1];
        if (!pt)
            return;
    }
    UpdateObjMatrix(veh);
    PartPointPlace(&out->pos, OBJMATRIX(veh), dir, veh, pt, model);
    PlaceMatrix(m, out);
}

// 0x4d40c0: the start of an emplaced weapon: its weapon (the definition
// of the name at OBJDEF+0x4f9), its camera and the place of its gunner.
void EwepInit(OBJECT *obj, int event, int arg)
{
    EWEP *e;
    OBJDEF *d;
    int id;
    WEAPONDEF *def;
    MODEL *model;
    USERPOINT *pt;

    e = EWEPOF(obj);
    d = obj->def;
    memset(e, 0, sizeof(*e));
    if (DEFCHAR(d, 0x4f9)) {
        id = FindWeaponIndex(&DEFCHAR(d, 0x4f9));
        def = WeaponDef(id);
        OBJFIELD(obj, 0x178) = id;
        OBJSHORT(obj, 0xf4) = (short)def->item;
        e->w.def = def;
        e->w.clips = -1;
        e->w.unknown10 = def->unknown34;
        e->ammo = def->unknown10;
        model = obj->model;
        pt = 0;
        if (model)
            pt = FindUserPoint(model, "CAMERA");
        if (pt)
            e->camera = pt - model->points + 1;
        else
            e->camera = 0;
        if (model)
            pt = FindUserPoint(model, "USEGUN");
        if (pt)
            e->usegun = pt - model->points + 1;
        else
            e->usegun = 0;
        e->sound = d->sound;
    }
    if (obj->carrier) {
        e->seat = DEFCHAR(obj->carrier->def, 0x28c + OBJCHAR(obj, 0x284));
        EwepPlace(obj);
    }
}

// 0x4d41f0: the update of an emplaced weapon: the angles of its parts
// follow its gunner; it is destroyed (event 4, or no health on the
// server). The angles are stored through a pointer to the EWEP: VC6 then
// reads the gunner and the flags again after each store, as retail.
void EwepUpdate(OBJECT *obj, int event, int arg)
{
    EVENT *e;
    EWEP *w;

    w = EWEPOF(obj);
    if (obj->flags & 8) {
        obj->delay = 0x3e0;
        return;
    }
    if (OBJPTR(obj, 0x134)) {
        w->pitch = (unsigned int)(obj->pitch - OBJPTR(obj, 0x134)->spin - OBJPTR(obj, 0x134)->pitch) >> 16;
        w->yaw = (unsigned int)(obj->yaw - OBJPTR(obj, 0x134)->yaw) >> 16;
        obj->delay = 1;
    }
    if (!g_IsHost) {
        if (event != 4)
            return;
        obj->flags |= 0xc;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
        obj->delay = 0x3e0;
        Nothing2(obj, 1);
        RemoveObject(obj);
        if (obj->def->deathsound)
            PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
        if (!obj->def->effect[0])
            return;
    } else if (obj->flags & 4) {
        e = GetEvent();
        if (OBJPTR(obj, 0x134))
            LeaveControl(OBJPTR(obj, 0x134), obj, 2);
        Destroyed(obj, e->kind);
        obj->flags |= 8;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
        obj->delay = 0x1f;
        return;
    } else {
        if (obj->health > 0)
            return;
        if (OBJPTR(obj, 0x134) && OBJPTR(OBJPTR(obj, 0x134), 0x130) == obj)
            SendControl(OBJPTR(obj, 0x134), obj, 2);
        Nothing2(obj, 1);
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->delay = 0x1f;
        obj->deathtime = g_Frame;
        ServerObjectKilled((OBJECT *)obj->explosion, obj);
        if (obj->def->deathsound)
            PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
        if (!obj->def->effect[0])
            return;
    }
    SpawnNamedEffect(0, 0, obj->pos.x, obj->pos.y, obj->pos.z, obj->def->effect);
}

// The ammunition of a vehicle and its maximum (the definition at +0x1dc).
#define VEHAMMO(obj) OBJFIELD(obj, 0x190)
#define VEHMAXAMMO(obj) (((int *)OBJFIELD(obj, 0x1dc))[4])

// A function of an object definition (OBJDEF+0x118: before the place of
// a gunner is taken).
typedef void (*GUNNERFN)(OBJECT *obj);

// 0x4d4590: the place of the gunner obj of an emplaced weapon (OBJECT+0x130):
// the place of the user point "USEGUN" of the weapon (OBJECT+0x210) with
// its parts animated; the place of the weapon when it has no such point,
// and the place of obj with its offsets when the weapon has no model.
// near: retail keeps obj in ebx and the model in the place of the argument
// obj (551 against 541 bytes).
void GunnerPlace(PLACE *out, OBJECT *obj)
{
    OBJECT *gun;
    MODEL *model;
    USERPOINT *pt;
    FMATRIX *parts;
    int i;
    VECTOR v;
    MATRIX m;
    FMATRIX fm[64];

    gun = FIELD(obj, 0x130, OBJECT *);
    if (!gun->def) {
        out->pos = gun->place.pos;
        out->angle.x = gun->yaw;
        out->angle.y = gun->pitch;
        out->angle.z = gun->roll;
        return;
    }
    if (!(gun->def->flags & 0x20)) {
        out->pos = gun->place.pos;
        out->angle.x = gun->yaw;
        out->angle.y = gun->pitch;
        out->angle.z = gun->roll;
        return;
    }
    if (FIELD(gun->def, 0x118, GUNNERFN))
        FIELD(gun->def, 0x118, GUNNERFN)(gun);
    model = gun->model;
    if (model && !FIELD(FIELD(gun, 0x1dc, char *), 0xc0, int)) {
        if (OBJCHAR(gun, 0x210)) {
            pt = &model->points[OBJCHAR(gun, 0x210) - 1];
            UpdateObjMatrix(gun);
            FMatrixFrom(&fm[0], OBJMATRIX(gun));
            for (i = 1; i < model->set->numgroups; i++)
                fm[i] = fm[0];
            parts = AnimateParts(model->set, fm, 0);
            MatrixFromF(&m, &parts[FIELD(pt, 0x18, int)]);
            v = pt->pos;
            TransformPoint(&m, &v, &v);
            MatrixToPlace(out, &m);
            out->pos = v;
        } else {
            out->pos = gun->place.pos;
            out->angle.x = gun->yaw;
            out->angle.y = gun->pitch;
            out->angle.z = gun->roll;
        }
        return;
    }
    *out = obj->place;
    out->pos.x += FIELD(obj, 0x3c, int);
    out->pos.y += FIELD(obj, 0x40, int);
    out->pos.z += FIELD(obj, 0x44, int);
    out->angle.y += FIELD(obj, 0x68, int);
}

// 0x4d47b0: the weapon of the vehicle obj (its definition has the flag
// 0x20), or 0.
WEAPON *VehicleWeapon(OBJECT *obj)
{
    if (obj->def && (obj->def->flags & 0x20))
        return (WEAPON *)((char *)obj + 0x1a4);
    return 0;
}

// 0x4d47d0: the rounds of the vehicle obj (of every class).
int VehicleAmmo(OBJECT *obj, int cls)
{
    return VEHAMMO(obj);
}

// 0x4d47e0: takes n rounds from the vehicle obj.
int VehicleUseAmmo(int n, OBJECT *obj, int cls)
{
    int a;

    a = VEHAMMO(obj);
    if (a == -1)
        return a;
    a -= n;
    if (a < 0)
        a = 0;
    VEHAMMO(obj) = a;
    return a;
}

// 0x4d4810: gives n rounds to the vehicle obj, to its maximum.
int VehicleAddAmmo(OBJECT *obj, int n, int cls)
{
    int a;
    int max;

    a = VEHAMMO(obj);
    if (a == -1)
        return a;
    a = VEHAMMO(obj) + n;
    max = VEHMAXAMMO(obj);
    if (a > max)
        a = max;
    VEHAMMO(obj) = a;
    return a;
}

// 0x4d4850: sets the rounds of the vehicle obj to n, to its maximum.
int VehicleSetAmmo(OBJECT *obj, int n, int cls)
{
    int a;
    int max;

    if (VEHAMMO(obj) == -1)
        return -1;
    a = n;
    max = VEHMAXAMMO(obj);
    if (a > max)
        a = max;
    VEHAMMO(obj) = a;
    return a;
}
