// helicopter.cpp -- the helicopters of the player (the Comanche flight
// model COMA_*, the rotor sound loops), their weapon bays and loadout
// (BAY_L1..BAY_R3, WPN_HYDRA70, WPN_Hellfire, WPN_Stinger, WPN_20MM),
// the ranges of their sensors, their crash, and the scramble of a block.
// Reconstructed for dfsrc from dfbhd.exe (0x435e60..0x43b560). The name
// of the file is ours. Written so far: the small functions of the flight
// model (0x4364d0, 0x436d80, 0x4380c0, 0x43a960, 0x43aa70), the flight
// of the player's helicopter (0x438150) and
// 0x43ac90..0x43b560.

#include "dfint.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "object.h"
#include "vehicle.h"
#include "game.h"
#include "world.h"
#include "playertail.h"
#include "action.h"
#include "sky.h"
#include "ammodef.h"
#include "weapon.h"

// A line of a loadout file: the bay and the weapon in it.
struct LOADLINE {
    int unknown00;
    char *key;                                  // +0x04
    char *value;                                // +0x08
};

// The save record of the bays.
struct BAYSAVE {
    char unknown00[0x18];
    int bays[HELI_BAYS];                        // +0x18
};

extern "C" {
int BuildObjState(char *buf, int size, OBJECT *obj, int a); // 0x422e70
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0
void RemoveObject(OBJECT *obj);                              // 0x43e2d0
extern "C++" void FarpLand(OBJECT *obj);                             // 0x447e00
extern "C++" void ClearFarp(void);                                    // 0x449410
int Unknown44d360(OBJECT *obj, int a);                       // 0x44d360
void Unknown458090(OBJECT *obj, int a, int b);               // 0x458090
int HeightAt(OBJECT *obj, int a, int b, int c, int d, int e); // 0x47fd80
int BuildCoded(char *buf, int size, OBJECT *obj, int a);  // 0x49e130
void ServerSend(int type, int a, int b, char *buf, int len); // 0x49fcd0
void Destroyed(OBJECT *obj, int kind);                       // 0x4a58e0
void CloseWingmanMenu(OBJECT *obj);                             // 0x4cebc0
void SpawnEffect(DFINT a, DFINT b, VECTOR *pos, int sound);      // 0x55c0e0
}

struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern MSGBUF g_Msg;                                         // 0x71e0b8
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0
extern int g_SendFlags;                                         // 0x9e4798
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_9f217c;                                         // 0x9f217c, -1: easy, 1: hard
extern int g_Frame;                                          // 0x9f374c
extern int g_ArtySound;                                      // 0xe91d68
extern int g_817648;                                         // 0x817648
extern BAYNAME g_BayNames[14];                               // 0x625910
extern WEAPONNAME g_WeaponNames[3];                          // 0x625980
unsigned int g_ScrambleMul = 0x4b05731;                      // 0x625d30, after the literals of this file

// The globals of this file (.bss 0x7f2c50..0x7f2d94).
// The rotor sounds of the helicopters (UpdateHeli 0x433300 in
// airweapons.cpp): the volumes and the pitches of the loops.
MATRIX g_HeliMatrix;                                         // 0x7f2c50
short g_RotorVol;                                            // 0x7f2c90, the medium loop
int g_7f2c94;                                                // 0x7f2c94
WEAPON g_HeliFlare;                                          // 0x7f2c98, the flares of the player's helicopter (HeliInit)
PLACE g_HeliEyePlace;                                        // 0x7f2cf8
#define g_HeliAim (g_HeliEyePlace.pos)                       // 0x7f2cf8, the point that HeliAim returns
short g_RotorVol2;                                           // 0x7f2d10
short g_RotorVol3;                                           // 0x7f2d12
int g_7f2d14;                                                // 0x7f2d14
int g_RotorPitch3;                                           // 0x7f2d18, the cruise loop
int g_RotorPitch2;                                           // 0x7f2d1c
int g_RotorPitch;                                            // 0x7f2d20, the medium loop
int g_RotorSpeed;                                            // 0x7f2d24, the speed of the rotor (0..0x10000)
WEAPON g_HeliWeapon;                                         // 0x7f2d28, the gun of the player's helicopter (airweapons.cpp)
int g_RotorPitch4;                                           // 0x7f2d88
short g_RotorVol4;                                           // 0x7f2d8c, the cruise loop
unsigned int g_ScrambleSeed;                                 // 0x7f2d90
extern PLACE g_HeliTarget;                                   // 0xa034f8, the point that the gun aims at
extern int g_SvrTargeting;                                   // 0x9f22c8
// The loadout bytes of g_ServerInfo (0x71e4f0, SERVERINFO.aircfg of
// client.h).
struct SERVERINFO;
extern SERVERINFO g_ServerInfo;                              // 0x71e4c8 (dcb.cpp)
#define g_AirCfg ((unsigned char *)&g_ServerInfo + 0x28)     // 0x71e4f0 (+6: the targeting)
extern int g_SvrAirCfg[7];                                   // 0x9f22b0 (+6: the targeting)
// g_TargetKind: a field of g_PlayerState (player.h)
// g_Targets: a field of g_PlayerState (player.h)
// g_LastTarget: a field of g_PlayerState (player.h)
// g_LastTargets: a field of g_PlayerState (player.h)
extern int g_9f2170;                                         // 0x9f2170

extern "C" {
// The flight model of the Comanche and the sound loops of its rotor
// (c4ctrl.cfg; airweapons.cpp).
extern int g_ComaMaxVertSpeed;                               // 0x625870
extern int g_ComaMinVertSpeed;                               // 0x625874
extern int g_ComaMaxVertAccel;                               // 0x625878
extern int g_ComaMaxFwrdAccel;                               // 0x62587c
extern int g_ComaMaxForward;                                 // 0x625880
extern int g_ComaMinForward;                                 // 0x625884
extern int g_ComaMaxSide;                                    // 0x625888
extern int g_ComaMinSide;                                    // 0x62588c
extern int g_ComaAltAdjust;                                  // 0x625890
extern int g_ComaAltTime;                                    // 0x625894
extern int g_ComaLowAlt;                                     // 0x625898
extern int g_ComaMedAlt;                                     // 0x62589c
extern int g_ComaHighAlt;                                    // 0x6258a0
extern float g_ComaFDrag;                                    // 0x6258a4
extern float g_ComaLDrag;                                    // 0x6258a8
extern int g_RotorSpinUpTime;                                // 0x6258ac
extern int g_RotorSpinDnTime;                                // 0x6258b0
extern int g_RotorLoops[12];                                 // 0x6258b4: medloop*, crsloop* (in 1/100 of 65536)

// 0x435e60: one line of c4ctrl.cfg: a value of the flight model of the
// Comanche (the speeds in feet for each minute or knots, the heights in
// meters) or of the sound loops of its rotor. The units of the world are
// 21501 for each foot (65536 for each meter); a second is 62 frames.
int ControlLine(TOKENS *tokens, int line)
{
    if (!tokens)
        return 0;
    if (!_stricmp(tokens->token[0], "COMA_MAX_VERT_SPEED")) {
        g_ComaMaxVertSpeed = (int)(1.0 / 3720.0 * (atof(tokens->token[1]) * 21501.0));
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MIN_VERT_SPEED")) {
        g_ComaMinVertSpeed = (int)(1.0 / 3720.0 * (atof(tokens->token[1]) * 21501.0));
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MAX_VERT_ACCEL")) {
        g_ComaMaxVertAccel = (int)(atof(tokens->token[1]) * (160727.0 / 961.0));
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MAX_FWRD_ACCEL")) {
        g_ComaMaxFwrdAccel = (int)(1.0 / 62.0 * (atof(tokens->token[1]) * 21501.0));
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MAX_FORWARD")) {
        g_ComaMaxForward = (int)(1.0 / 223200.0 * (atof(tokens->token[1]) * 130640076.0));
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MIN_FORWARD")) {
        g_ComaMinForward = (int)(1.0 / 223200.0 * (atof(tokens->token[1]) * 130640076.0));
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MAX_SIDE")) {
        g_ComaMaxSide = (int)(1.0 / 223200.0 * (atof(tokens->token[1]) * 130640076.0));
        g_ComaMinSide = -g_ComaMaxSide;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_ALT_ADJST")) {
        g_ComaAltAdjust = (int)(atof(tokens->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_ALT_TIME")) {
        g_ComaAltTime = (int)(atof(tokens->token[1]) * 62.0);
        if (g_ComaAltTime < 1)
            g_ComaAltTime = 1;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_FDRAG_CONST")) {
        g_ComaFDrag = (float)atof(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_LDRAG_CONST")) {
        g_ComaLDrag = (float)atof(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_LOW_ALT")) {
        g_ComaLowAlt = (int)(atof(tokens->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_MED_ALT")) {
        g_ComaMedAlt = (int)(atof(tokens->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "COMA_HIGH_ALT")) {
        g_ComaHighAlt = (int)(atof(tokens->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "RotorSpinUpTime")) {
        g_RotorSpinUpTime = (int)atof(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "RotorSpinDnTime")) {
        g_RotorSpinDnTime = (int)atof(tokens->token[1]);
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medloopfadeinstart")) {
        g_RotorLoops[0] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medloopfadeinend")) {
        g_RotorLoops[1] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medloopfadeoutstart")) {
        g_RotorLoops[2] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medloopfadeoutend")) {
        g_RotorLoops[3] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medlooppitchstart")) {
        g_RotorLoops[4] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medlooppitchend")) {
        g_RotorLoops[5] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medlooppitchstartp")) {
        g_RotorLoops[6] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "medlooppitchendp")) {
        g_RotorLoops[7] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "crsloopfadeinstart")) {
        g_RotorLoops[8] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "crsloopfadeinend")) {
        g_RotorLoops[9] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "crslooppitchstartp")) {
        g_RotorLoops[10] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    if (!_stricmp(tokens->token[0], "crslooppitchendp")) {
        g_RotorLoops[11] = (int)atof(tokens->token[1]) * 655;
        return 0;
    }
    return 0;
}

int ParseTextFile(char *file, int (*fn)(TOKENS *tokens, int line)); // 0x4c63f0

// 0x4364d0: reads the controls of the helicopter (c4ctrl.cfg).
void LoadHeliControls(void)
{
    ParseTextFile("c4ctrl.cfg", ControlLine);
}

int HeliWeaponOf(HELI *h, int slot);                         // 0x436dd0
void HeliFireBay(OBJECT *obj, int bay, ACTION *a);               // 0x4368a0
VECTOR *HeliAim(OBJECT *obj, int a, VECTOR *pos, int *target); // 0x436d80
void HeliGunPlace(OBJECT *obj, int bay, MATRIX *m, PLACE *pl, int a, DFINT *target); // 0x4364f0
PLACE *HeliAimPoint(OBJECT *obj, int keep, int a);           // 0x43a960

extern "C" {
int CanFire(WEAPON *w, OBJECT *obj);                         // 0x4ca6a0 (weapon.cpp)
void QueueCommand2(int cmd, int target, int a, int b, int c); // 0x45f9c0 (pilot.cpp)
EFFECT *SpawnParticle(PARTICLE *p, EFFECTPARAMS *params);    // 0x55bf40
int Random(void);                                            // 0x55e820
int ClientShot(PLACE *pl, OBJECT *obj, OBJECT *target, int flags, int weapon, char c, int d); // 0x423bf0
}

void ModelPointPos(OBJECT *obj, VECTOR *out, int a, int n);  // 0x437020

extern "C" unsigned char g_BayWeapons[16][2];               // 0x6258e4: [0] the part, [1] the point
extern BAYWEAPON g_BayWeaponDefs[];                          // 0x6259a8 (airweapons.cpp)
extern "C++" int g_DebugFlags;                               // 0x9f3718, 0x100: the rounds are not used
extern "C++" int g_StrikesLeft;                                    // 0x9dddd4 (server.cpp)
extern "C++" FFSTATE g_FFState;                              // 0x817658 (farp.cpp)
#define g_FlareFired (g_FFState.flare)                       // 0x81767a
#define g_LeftFired (g_FFState.left)                         // 0x81767b
#define g_RightFired (g_FFState.right)                       // 0x81767c

void HeliGauges(OBJECT *obj);                                // 0x434070 (airweapons.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
FMATRIX *AnimateParts(GMODEL *model, FMATRIX *m, int a);     // 0x4fd850
void FTransformPoint(FMATRIX *m, VECTOR *in, VECTOR *out);   // 0x55e1a0
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0 (fixmath.cpp)
void GetPlace(PLACE *place, OBJECT *obj);                    // 0x441500
extern "C++" void FlightVelocity(VECTOR *out, VECTOR *a, VECTOR *dir, VECTOR *b, AMMODEF *def); // 0x4d3260 (arty.cpp)
void LocalBearing(BEARING *out, MATRIX *m, PLACE *p);        // 0x4d3330 (arty.cpp)
void RotateMatrix(MATRIX *m, int x, int y, int z);           // 0x55fe00 (fixmath.cpp)
void MatrixToPlace(PLACE *place, MATRIX *m);                    // 0x55e450, the angles of a matrix
extern "C++" AMMODEF *g_AmmoDefs;                           // 0x683ee8 (ammodef.cpp)
extern int g_NumBayWeapons;                                  // 0x625908, the entries of g_BayWeapons
extern int g_BayWeaponGun;                                   // 0x625904, the entry 16 of g_BayWeapons

// near: registers (retail keeps obj in edi and a in ebx; the count of
// the rounds in its own slot).
// 0x4364f0: the matrix and the place of the gun of a bay of a helicopter
// (0x10: the gun, 0xe: an air strike, 0xf: a flare): the point of the
// mesh on its part of the animated model; a: the gun of the gunner (the
// view of the turret). The gun aims at the target of the AI (with its
// lead for the gunner seats 3 and 6), else to the angles of the view.
void HeliGunPlace(OBJECT *obj, int bay, MATRIX *m, PLACE *pl, int a, DFINT *target)
{
    unsigned int n;
    WEAPONDEF *def;
    AMMODEF *ammo;
    int lead;
    MESH *mesh;
    GMODEL *gm;
    FMATRIX *fm;
    unsigned int part;
    unsigned int pt;
    unsigned int b;
    OBJECT *t;
    OBJECT *c;
    FMATRIX mats[64];
    FMATRIX f;
    VECTOR in;
    VECTOR out;
    VECTOR vel;
    VECTOR d;
    PLACE p;
    BEARING br;

    def = WeaponDef(OBJ_FIELD(obj, int, 0x178));
    if (!def)
        return;
    if (target)
        *target = 0;
    ammo = &g_AmmoDefs[def->item];
    HeliGauges(obj);
    lead = (OBJ_FIELD(obj, short, 0xf4) == 6) | (OBJ_FIELD(obj, short, 0xf4) == 3);
    if (bay == 0x10)
        n = (unsigned short)HELIOF(obj)->rounds;
    else if (bay == 0xe)
        n = g_StrikesLeft;
    else if (bay == 0xf)
        n = (unsigned char)HELIOF(obj)->unknown67;
    else {
        b = HELIOF(obj)->bays[bay];
        n = b >> 4;
        switch (b & 0xf) {
        case 1:
            part = 1;
            break;
        case 3:
            part = 3;
            break;
        case 5:
            part = 5;
            break;
        }
    }
    mesh = obj->model->mesh;
    gm = (GMODEL *)obj->model->set;
    FPlaceMatrix(&mats[0], &obj->place);
    for (int i = 1; i < gm->numparts; i++)
        mats[i] = mats[0];
    fm = AnimateParts(gm, mats, 0);
    part = 0;
    pt = 0;
    if (bay < g_NumBayWeapons) {
        part = g_BayWeapons[bay][0];
        pt = g_BayWeapons[bay][1];
    }
    if (!n) {
        part = g_BayWeaponGun & 0xff;
        pt = ((unsigned char *)&g_BayWeaponGun)[1];
    }
    if (a) {
        if (OBJ_FIELD(obj->def, MODEL *, 0x100)) {
            mesh = OBJ_FIELD(obj->def, MODEL *, 0x100)->mesh;
            pt = 2;
        } else
            pt = 0;
        part = 0;
    }
    in.x = FIELD(mesh, 0x54, VECTOR *)[pt].y;
    in.y = FIELD(mesh, 0x54, VECTOR *)[pt].z;
    in.z = FIELD(mesh, 0x54, VECTOR *)[pt].x;
    f = fm[part];
    FTransformPoint(&f, &in, &out);
    MatrixFromF(m, &mats[0]);
    if (a) {
        RotateMatrix(m, HELIOF(obj)->viewx << 16, HELIOF(obj)->viewy << 16, 0);
    } else {
        t = obj->info->target;
        if (t && (OBJ_FIELD(obj->info, int, 0x38) & 1)) {
            if (target)
                *target = (int)t;
            p = t->place;
            GetPlace(&p, t);
            if (lead && t->def) {
                if (t->def->category == 3) {
                    vel.x = t->pos.x - t->aim.x;
                    vel.y = t->pos.y - t->aim.y;
                    vel.z = t->pos.z - t->aim.z;
                } else {
                    vel = t->vel;
                    c = t->carrier;
                    if (c) {
                        vel.x += c->vel.x;
                        vel.y += c->vel.y;
                        vel.z += c->vel.z;
                    }
                }
                FlightVelocity(&d, &obj->pos, &vel, &p.pos, ammo);
                p.pos.x += d.x;
                p.pos.y += d.y;
                p.pos.z += d.z;
            }
            m->m[3] = out.z;
            m->m[7] = -out.x;
            m->m[11] = out.y;
            LocalBearing(&br, m, &p);
            RotateMatrix(m, br.yaw, br.pitch, 0);
            m->m[3] = out.z;
            m->m[7] = -out.x;
            m->m[11] = out.y;
            MatrixToPlace(pl, m);
            return;
        }
        RotateMatrix(m, HELIOF(obj)->unknown40 << 16, HELIOF(obj)->unknown42 << 16, 0);
    }
    m->m[3] = out.z;
    m->m[7] = -out.x;
    m->m[11] = out.y;
    MatrixToPlace(pl, m);
}

// 0x4368a0: fires the weapon of a bay of a helicopter (0x10: the gun,
// 0xe: an air strike, 0xf: a flare): one round less, the shot, the
// particle of the action and its sound.
void HeliFireBay(OBJECT *obj, int bay, ACTION *a)
{
    HELI *h;
    unsigned int b;
    int w;
    MATRIX m;
    struct {
        PLACE pl;
        DFINT target;                             // one block: not in the slot of obj
    } shot;
    PARTICLE p;

    shot.target = 0;
    h = HELIOF(obj);
    HeliGunPlace(obj, bay, &m, &shot.pl, 0, &shot.target);
    if (bay == 0x10) {
        h->rounds--;
        w = 6;
    } else if (bay == 0xe) {
        w = 7;
        g_StrikesLeft--;
        goto strike;
    } else if (bay == 0xf) {
        w = 9;
        h->unknown67--;
    } else {
        b = h->bays[bay];
        w = b & 0xf;
        if (!(g_DebugFlags & 0x100)) {
            b >>= 4;
            if (b)
                b--;
            h->bays[bay] = b << 4 | w;
        }
        if (w == 3 || w == 4)
            WeaponDef(OBJ_FIELD(obj, int, 0x178));
        if (w == 1 || w == 2 || w == 5) {
            shot.pl.angle.x = obj->yaw;
            shot.pl.angle.y = obj->pitch;
        }
        if (w == 7) {
strike:
            HeliAim(obj, 0, &shot.pl.pos, 0);
            shot.pl.angle.y = Random() << 16;
            shot.pl.angle.x = Random() << 16;
            shot.pl.angle.z = Random() << 16;
        }
    }
    if ((w == 5) | (w == 4) | (w == 3) | (w == 2) | (w == 1))
        h->boost = 0x136;
    ClientShot(&shot.pl, obj, (OBJECT *)shot.target, 6, OBJ_FIELD(obj, int, 0x178), 0, 0);
    if (a && a->particle) {
        memset(&p, 0, sizeof(p));
        p.type = 1;
        p.particle = a->particle;
        p.target = obj;
        p.pos = shot.pl.pos;
        p.dir = OBJ_FIELD(obj, VECTOR, 0x6c);
        SpawnParticle(&p, 0);
    }
    SoundSetAction(a, 0, obj, &shot.pl.pos);
}

// near: registers (retail keeps obj in ebx and h in edi).
// 0x436aa0: the fire of the weapon of the bay of the weapon slot of a
// helicopter. A missile (types 0x18..0x1d) needs the bays open (HELI
// flag 0x400): the player's helicopter opens them first.
int HeliFire(ACTION *a, WEAPON *w, OBJECT *obj)
{
    int bay;
    int t;
    HELI *h;

    if (!CanFire(w, obj) || !obj)
        return 0;
    h = HELIOF(obj);
    bay = HeliWeaponOf(h, OBJ_FIELD(obj, short, 0xf4));
    if (bay == -1) {
        w->next = 5;
        return 0;
    }
    t = g_BayWeapons[bay][1];
    if ((t == 0x1d) | (t == 0x1c) | (t == 0x1b) | (t == 0x1a) | (t == 0x19) | (t == 0x18)) {
        if (!(h->flags & 0x400) || h->gauges[3]) {
            if (obj == g_PlayerState.player) {
                if (!(h->flags & 0x400)) {
                    h->flags |= 0x400;
                    QueueCommand2(0x95, g_Frame, 0, 0, 0);
                } else
                    QueueCommand2(0x95, g_Frame, 0, 0, 0);
                w->mode = 0;
                w->next = 0;
                return 0;
            }
            h->flags |= 0x400;
        }
    }
    HeliAimPoint(obj, 1, 0);
    HeliFireBay(obj, bay, a);
    if (obj == g_PlayerState.player) {
        if (bay == 7 || bay == 9 || bay == 11 || bay == 13 || bay == 0 || bay == 2 || bay == 4)
            g_LeftFired = 0xff;
        else if (bay == 6 || bay == 8 || bay == 10 || bay == 12 || bay == 1 || bay == 3 || bay == 5) {
            g_RightFired = 0xff;
            return 0;
        }
    }
    return 0;
}

// 0x436c20: the fire of a flare (the weapon slot 9) from the point 0x15
// of the mesh, to the back; the particle of the action and its sound.
int HeliFireFlare(ACTION *a, WEAPON *w, OBJECT *obj)
{
    int slot;
    int weapon;
    HELI *h;
    int flare;
    PLACE pl;
    PARTICLE p;

    if (!CanFire(w, obj) || !obj)
        return 0;
    h = HELIOF(obj);
    slot = OBJ_FIELD(obj, short, 0xf4);
    weapon = OBJ_FIELD(obj, int, 0x178);
    flare = FindWeaponIndex("WPN_FLARE");
    if (HeliWeaponOf(h, 9) == -1)
        return 0;
    OBJ_FIELD(obj, short, 0xf4) = 9;
    OBJ_FIELD(obj, int, 0x178) = flare;
    ModelPointPos(obj, &pl.pos, 3, 0x15);
    h->unknown67--;
    pl.angle.x = obj->yaw + 0x80000000;
    pl.angle.y = 0;
    ClientShot(&pl, obj, 0, 2, OBJ_FIELD(obj, int, 0x178), 0, 0);
    OBJ_FIELD(obj, short, 0xf4) = slot;
    OBJ_FIELD(obj, int, 0x178) = weapon;
    if (a && a->particle) {
        memset(&p, 0, sizeof(p));
        p.type = 1;
        p.particle = a->particle;
        p.target = obj;
        p.pos = pl.pos;
        p.dir = OBJ_FIELD(obj, VECTOR, 0x6c);
        SpawnParticle(&p, 0);
    }
    SoundSetAction(a, 0, obj, &pl.pos);
    if (g_PlayerState.player == obj)
        g_FlareFired = 0xff;
    return 0;
}

// 0x436d80: the aim of a helicopter: its point (+0x1e0) and its target.
// near: retail loads target into eax and the target of the AI into ecx.
// A local for the value, a separate test and an early return do not change
// it; nor do a local for the pointer or for the info, the test of *target
// after the store, an OBJECT ** cast.
VECTOR *HeliAim(OBJECT *obj, int a, VECTOR *pos, int *target)
{
    if (obj) {
        if (pos)
            *pos = OBJ_FIELD(obj, VECTOR, 0x1e0);
        if (target) {
            if ((*target = (int)obj->info->target) == 0)
                *target = OBJ_FIELD(obj, int, 0x1ac);
        }
    }
    return &g_HeliAim;
}

void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400
FMATRIX *AnimateParts(GMODEL *model, FMATRIX *m, int a);     // 0x4fd850
void FTransformPoint(FMATRIX *m, VECTOR *in, VECTOR *out);   // 0x55e1a0

// near: the stack slots of the counts (the declaration order and the names
// do not change them), and the operand order of two compares. The operands
// of "|" the other way do not change it; the sums of the compares the
// other way make it 12 bytes shorter.
// 0x436dd0: the bay to fire the weapon of the slot from (-1: none). The
// slots 6 (the gun), 7 (the air strikes) and 9 (the flares) have no bay.
// Of the bays of the types 10 and 11 (and 12 and 13), it takes the side
// that has the more weight, to keep the helicopter in balance.
int HeliWeaponOf(HELI *h, int slot)
{
    int first13;
    int w11;
    int w10;
    int n12;
    int n13;
    int first12;
    int w13;
    int w12;
    int n10;
    int n11;
    int last10;
    int last11;
    int total;
    int i;
    unsigned int b;
    unsigned int n;
    int w;

    last10 = -1;
    last11 = -1;
    first13 = -1;
    first12 = -1;
    i = 0;
    total = 0;
    w11 = 0;
    w10 = 0;
    w13 = 0;
    w12 = 0;
    n11 = 0;
    n10 = 0;
    n13 = 0;
    n12 = 0;
    if (slot == 6)
        return h->rounds ? 0x10 : -1;
    if (slot == 7)
        return g_StrikesLeft ? 0xe : -1;
    if (slot == 9)
        return h->unknown67 ? 0xf : -1;
    for (i = 0; i < HELI_BAYS; i++) {
        b = h->bays[i];
        n = b >> 4;
        if (!n)
            continue;
        b &= 0xf;
        w = g_BayWeaponDefs[b].mul * n + g_BayWeaponDefs[b].add;
        if (b != slot && g_BayWeaponDefs[b].slot != slot)
            n = 0;
        total += n;
        switch (g_BayWeapons[i][0]) {
        case 10:
            n10 += n;
            w10 += w;
            if (n)
                last10 = i;
            break;
        case 11:
            n11 += n;
            w11 += w;
            if (n)
                last11 = i;
            break;
        case 12:
            n12 += n;
            w12 += w;
            if (n && first12 == -1)
                first12 = i;
            break;
        case 13:
            n13 += n;
            w13 += w;
            if (n && first13 == -1)
                first13 = i;
            break;
        }
    }
    if (total) {
        if (n13 | n12) {
            if (!n12)
                return first13;
            if (!n13)
                return first12;
            if (w10 + w12 == w11 + w13 && w10 == w11 && n13 >= n12)
                return first13;
            if (w10 + w12 <= w11 + w13)
                return first13;
            return first12;
        }
        if (n11 | n10) {
            if (!n10)
                return last11;
            if (!n11)
                return last10;
            if (w10 + w12 == w11 + w13) {
                if (n11 >= n10)
                    return last11;
            } else if (w10 + w12 <= w11 + w13)
                return last11;
            return last10;
        }
    }
    return -1;
}

// 0x437020: the place in the world of the point n of the mesh of obj
// (MESH+0x54), on the part 3 of its animated model.
void ModelPointPos(OBJECT *obj, VECTOR *out, int a, int n)
{
    MESH *mesh = obj->model->mesh;
    GMODEL *gm = (GMODEL *)obj->model->set;
    FMATRIX mats[64];
    FMATRIX m;
    FMATRIX *fm;
    VECTOR in;
    VECTOR r;
    int i;

    FMatrixFrom(&mats[0], OBJMATRIX(obj));
    for (i = 1; i < gm->numparts; i++)
        mats[i] = mats[0];
    fm = AnimateParts(gm, mats, 0);
    in.x = FIELD(mesh, 0x54, VECTOR *)[n].y;
    in.y = FIELD(mesh, 0x54, VECTOR *)[n].z;
    in.z = FIELD(mesh, 0x54, VECTOR *)[n].x;
    m = fm[3];
    FTransformPoint(&m, &in, &r);
    out->x = r.z;
    out->y = -r.x;
    out->z = r.y;
}

void HeliCrash(OBJECT *obj);                                 // 0x43b310
void QueueRadio(OBJECT *obj, DFINT sound);                     // 0x4be3f0
void PlaySoundDelayed(DFINT sound, VECTOR *pos, OBJECT *src);  // 0x4be660 (dbf.cpp)
extern "C++" int g_9f3710;                                  // 0x9f3710 (gameloop.cpp)
extern "C++" DFINT g_Snd_CMNCHE_BAY_OPEN;                            // 0xa01ff0 (dbf.cpp)
extern "C++" DFINT g_Snd_CMNCHE_BAY_CLOSE;                           // 0xa01ff4
extern "C++" DFINT g_Snd_CMNCHE_GEAR_DOWN;                           // 0xa01ff8
extern "C++" DFINT g_Snd_CMNCHE_GEAR_UP;                             // 0xa01ffc
extern "C++" DFINT g_Snd_OCV_GEARUP;                                 // 0xa02034
extern "C++" DFINT g_Snd_OCV_GEARDOWN;                               // 0xa02038
extern "C++" DFINT g_Snd_OCV_BAYOPEN;                                // 0xa02040
extern "C++" DFINT g_Snd_OCV_BAYCLOSED;                              // 0xa02044
#define g_GearMove (g_FFState.gearmove)                      // 0x817680: 1 down, -1 up
#define g_GearDone (g_FFState.geardone)                      // 0x817681
#define g_BayMove (g_FFState.baymove)                        // 0x81767e: 1 open, -1 closed
#define g_BayDone (g_FFState.baydone)                        // 0x81767f

#define ROTOR_MAX 0x11c71c60                                 // the full speed of the rotor

// The save and the load of the state of an object (the fourth function of
// its type; arty.cpp's OBJIO), and the player that sent it.
struct HELIIO {
    int unknown00;
    int unknown04;
    char *end;                                  // +0x08
    char *p;                                    // +0x0c
    OBJECT *obj;                                // +0x10
    int op;                                     // +0x14, 1, 3: save; 2, 4: load
    int kind;                                   // +0x18
    struct SVRPLAYER *from;                     // +0x1c
};

// A value of the type t to the save (when it has space) and from the load.
#define HIOPUT(io, t, v) { (io)->p += sizeof(t); if ((io)->p < (io)->end) ((t *)(io)->p)[-1] = (v); }
#define HIOGET(io, t) ((io)->p += sizeof(t), ((t *)(io)->p)[-1])

extern "C" {
void LimitLoadout(OBJECT *obj);                              // 0x433040 (airweapons.cpp)
int HeliIO(HELIIO *io);
}
extern "C++" struct SVRPLAYER *g_SendPlayer;                 // 0x9e479c
struct PLAYERSTATE;
extern "C++" PLAYERSTATE g_PlayerState;
#define g_96c770 (*(short *)((char *)&g_PlayerState + 0x4e0)) // g_PlayerState+0x4e0; 0x96c770
extern "C++" OBJECT *g_Objects;                              // 0x715900

// The place and the motion of a helicopter to the save (in a block that
// declares unsigned a, b, c and PLACE pl).
#define HELIPUTSTATE(io, obj) \
    { \
    if (g_9f3710) \
        return -1; \
    if (obj->flags & 4) \
        return -1; \
    MatrixToPlace(&pl, &OBJ_FIELD(obj, MATRIX, 0x88)); \
    HIOPUT(io, int, pl.pos.x); \
    HIOPUT(io, int, pl.pos.y); \
    HIOPUT(io, int, pl.pos.z); \
    HIOPUT(io, char, ((char *)&pl.angle.x)[3]); \
    HIOPUT(io, char, ((char *)&pl.angle.y)[3]); \
    HIOPUT(io, char, ((char *)&pl.angle.z)[3]); \
    HIOPUT(io, int, OBJ_FIELD(obj, int, 0x6c)); \
    HIOPUT(io, int, OBJ_FIELD(obj, int, 0x70)); \
    HIOPUT(io, int, OBJ_FIELD(obj, int, 0x74)); \
    HIOPUT(io, int, OBJ_FIELD(obj, int, 0x18c)); \
    HIOPUT(io, int, OBJ_FIELD(obj, int, 0x1cc)); \
    a = OBJ_FIELD(obj, unsigned int, 0x1e0); \
    b = OBJ_FIELD(obj, unsigned int, 0x1e4); \
    c = OBJ_FIELD(obj, unsigned int, 0x1e8); \
    HIOPUT(io, short, (short)(a >> 16)); \
    HIOPUT(io, short, (short)(b >> 16)); \
    HIOPUT(io, short, (short)(c >> 16)); \
    if (g_IsHost) \
        return 0; \
    HIOPUT(io, short, g_96c770); \
    g_96c770 = 0; \
    return 0; \
    }

// A place from the load (3 ints and the high bytes of the angles); none:
// skips it.
#define HELIGETPLACE(io, pl) \
    { \
        if (pl) { \
            (pl)->pos.x = HIOGET(io, int); \
            (pl)->pos.y = HIOGET(io, int); \
            (pl)->pos.z = HIOGET(io, int); \
            (pl)->angle.x = HIOGET(io, char) << 24; \
            (pl)->angle.y = HIOGET(io, char) << 24; \
            (pl)->angle.z = HIOGET(io, char) << 24; \
        } else \
            (io)->p += 15; \
    }

// The place and the motion of a helicopter from the load; in a replay the
// damage of the frame.
inline int HeliGetState(HELIIO *io, OBJECT *obj)
{
    PLACE pl;
    int m0, m1, m2, f, g;
    unsigned short a;
    short b;
    unsigned short c;
    short d;

    HELIGETPLACE(io, &pl);
    m0 = HIOGET(io, int);
    m1 = HIOGET(io, int);
    m2 = HIOGET(io, int);
    f = HIOGET(io, int);
    g = HIOGET(io, int);
    a = HIOGET(io, unsigned short);
    b = HIOGET(io, short);
    c = HIOGET(io, unsigned short);
    if (g_IsHost)
        d = HIOGET(io, short);
    else
        d = 0;
    if (obj->flags & 4)
        return 0;
    if (g_9f3710)
        return 0;
    obj->flags &= ~2;
    OBJ_FIELD(obj, PLACE, 0x1f4) = pl;
    OBJ_FIELD(obj, int, 0x6c) = m0;
    OBJ_FIELD(obj, int, 0x70) = m1;
    OBJ_FIELD(obj, int, 0x74) = m2;
    OBJ_FIELD(obj, int, 0x18c) = f;
    OBJ_FIELD(obj, short, 0x1cc) = (short)g;
    OBJ_FIELD(obj, short, 0x1ce) = (short)((unsigned int)g >> 16);
    OBJ_FIELD(obj, unsigned int, 0x1e0) = (unsigned int)a << 16;
    OBJ_FIELD(obj, int, 0x1e4) = b << 16;
    OBJ_FIELD(obj, unsigned int, 0x1e8) = (unsigned int)c << 16;
    if (!g_IsHost)
        return 0;
    if (OBJ_FIELD(obj, int, 0xf8))
        return 0;
    obj->health -= d;
    if (obj->health < 0)
        obj->health = 0;
    return 0;
}

// near: about 200 bytes short (the stores of io->p of the reads, the
// shared blocks of the cases).
// 0x437100 ("cmch"): the save (op 1, 3) and the load (op 2, 4) of the state
// of a helicopter: kind 1 its target, 2 its rounds and bays, 3 its health
// and +0x1ee, 11 and 12 (10 for op 3, 4) its place and motion. In a
// replay the server sends a loaded state to the others.
int HeliIO(HELIIO *io)
{
    OBJECT *obj = io->obj;
    struct SVRPLAYER *from = io->from;
    OBJECT *t;
    int v;
    short h, s;
    unsigned int a, b, c;
    PLACE pl;

    switch (io->op) {
    case 1:
        switch (io->kind) {
        case 1:
        put1:
            if (!obj->info || !(t = obj->info->target))
                v = -1;
            else
                v = OBJINDEX(t);
            HIOPUT(io, int, v);
            return 0;
        case 2:
            HIOPUT(io, short, OBJ_FIELD(obj, short, 0x1d0));
            if (io->end - io->p < 14)
                return 0;
            memcpy(io->p, (char *)obj + 0x1d2, 14);
            io->p += 14;
            return 0;
        case 3:
            HIOPUT(io, short, obj->health);
            HIOPUT(io, short, OBJ_FIELD(obj, short, 0x1ee));
            return 0;
        case 11:
        case 12:
            HELIPUTSTATE(io, obj);
        }
        return 0;
    case 2:
        switch (io->kind) {
        case 1:
        get1:
            v = HIOGET(io, int);
            if (g_PlayerState.player != obj) {
                if (v == -1)
                    obj->info->target = 0;
                else
                    obj->info->target = &g_Objects[v];
            }
            if (!g_IsHost || !from)
                return 0;
            g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 1);
            if (g_ServerMsg.len < 1)
                return 0;
            g_SendFlags = 0xe;
            g_SendPlayer = from;
            ServerSend(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
            return 0;
        case 2:
            OBJ_FIELD(obj, short, 0x1d0) = HIOGET(io, short);
        get2b:
            if ((char *)obj + 0x1d2)
                memcpy((char *)obj + 0x1d2, io->p, 14);
            io->p += 14;
            LimitLoadout(obj);
            if (!g_IsHost || !from)
                return 0;
            g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 2);
            break;
        case 3:
            h = HIOGET(io, short);
            s = HIOGET(io, short);
            obj->health = h;
            OBJ_FIELD(obj, short, 0x1ee) = s;
            if (!g_IsHost || !from)
                return 0;
            g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 3);
            break;
        case 11:
        case 12:
            return HeliGetState(io, obj);
        default:
            return 0;
        }
        break;
    case 3:
        switch (io->kind) {
        case 1:
            goto put1;
        case 2:
            HIOPUT(io, short, OBJ_FIELD(obj, short, 0x1d0));
            if (io->end - io->p < 14)
                return 0;
            memcpy(io->p, (char *)obj + 0x1d2, 14);
            io->p += 14;
            return 0;
        case 3:
            HIOPUT(io, short, obj->health);
            HIOPUT(io, short, OBJ_FIELD(obj, short, 0x1ee));
            return 0;
        case 10:
            HELIPUTSTATE(io, obj);
        }
        return 0;
    case 4:
        switch (io->kind) {
        case 1:
            goto get1;
        case 2:
            OBJ_FIELD(obj, short, 0x1d0) = HIOGET(io, short);
            goto get2b;
        case 3:
            h = HIOGET(io, short);
            s = HIOGET(io, short);
            obj->health = h;
            OBJ_FIELD(obj, short, 0x1ee) = s;
            if (!g_IsHost || !from)
                return 0;
            g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 3);
            break;
        case 10:
            return HeliGetState(io, obj);
        default:
            return 0;
        }
        break;
    default:
        return -1;
    }
    if (g_ServerMsg.len > 0) {
        g_SendFlags = 1;
        g_SendPlayer = from;
        ServerSend(0x12, 1, -1, g_ServerMsg.data, g_ServerMsg.len);
    }
    return 0;
}

// 0x437d30: moves the parts of a helicopter in a frame: the three parts
// of the gear (gauges 0..2, flag 8: down), the doors of the bays (gauge
// 3, flag 0x400: open), with their sounds and radio messages, and the
// speed and the angle of the rotor (flag 0x10: the engine is on).
void MoveHeliParts(OBJECT *obj)
{
    int a, b, c, d;

    if (obj->flags & 4) {
        // The pointer gives retail's "add" and "and" in memory.
        int *m = &obj->motion[4];

        *m -= 0x100000;
        HELIOF(obj)->flags &= ~0x10;
    } else if (g_IsHost && obj->health <= 0)
        HeliCrash(obj);
    a = HELIOF(obj)->gauges[0];
    b = HELIOF(obj)->gauges[1];
    c = HELIOF(obj)->gauges[2];
    if (HELIOF(obj)->flags & 8) {
        if (a != 0xffff) {
            if (a == 0)
                PlaySoundDelayed(g_Snd_CMNCHE_GEAR_DOWN, &obj->pos, obj);
            a += 0x63e;
            if (a > 0xffff)
                a = 0xffff;
        } else if (b != 0xffff) {
            b += 0x63e;
            if (b > 0xffff)
                b = 0xffff;
        } else if (c != 0xffff) {
            c += 0x63e;
            if (c >= 0xffff) {
                c = 0xffff;
                if (!g_9f3710)
                    QueueRadio(obj, g_Snd_OCV_GEARDOWN);
            }
        }
    } else {
        if (c) {
            if (c == 0xffff)
                PlaySoundDelayed(g_Snd_CMNCHE_GEAR_UP, &obj->pos, obj);
            c -= 0x63e;
            if (c < 0)
                c = 0;
        } else if (b) {
            b -= 0x63e;
            if (b < 0)
                b = 0;
        } else if (a) {
            a -= 0x63e;
            if (a <= 0) {
                a = 0;
                if (!g_9f3710)
                    QueueRadio(obj, g_Snd_OCV_GEARUP);
            }
        }
    }
    HELIOF(obj)->gauges[0] = a;
    HELIOF(obj)->gauges[1] = b;
    HELIOF(obj)->gauges[2] = c;
    if (obj == g_PlayerState.player) {
        if (g_GearMove)
            g_GearDone = 0xff;
        g_GearMove = 0;
        if (HELIOF(obj)->flags & 8) {
            if (HELIOF(obj)->gauges[2] != 0xffff) {
                g_GearMove = 1;
                g_GearDone = 0;
            }
        } else if (HELIOF(obj)->gauges[0] != 0) {
            g_GearMove = 0xff;
            g_GearDone = 0;
        }
    }
    d = HELIOF(obj)->gauges[3];
    if (HELIOF(obj)->flags & 0x400) {
        if (d) {
            if (d == 0xffff)
                PlaySoundDelayed(g_Snd_CMNCHE_BAY_OPEN, &obj->pos, obj);
            d -= 0x842;
            if (d <= 0) {
                d = 0;
                if (!g_9f3710)
                    QueueRadio(obj, g_Snd_OCV_BAYOPEN);
            }
        }
    } else if (d != 0xffff) {
        if (!d)
            PlaySoundDelayed(g_Snd_CMNCHE_BAY_CLOSE, &obj->pos, obj);
        d += 0x842;
        if (d >= 0xffff) {
            d = 0xffff;
            if (!g_9f3710)
                QueueRadio(obj, g_Snd_OCV_BAYCLOSED);
        }
    }
    HELIOF(obj)->gauges[3] = d;
    if (obj == g_PlayerState.player) {
        if (g_BayMove)
            g_BayDone = 0xff;
        g_BayMove = 0;
        if (HELIOF(obj)->flags & 0x400) {
            if (HELIOF(obj)->gauges[3] != 0) {
                g_BayMove = 1;
                g_BayDone = 0;
            }
        } else if (HELIOF(obj)->gauges[3] != 0xffff) {
            g_BayMove = 0xff;
            g_BayDone = 0;
        }
    }
    if ((HELIOF(obj)->flags & 0x10) && obj->health > 0) {
        HELIOF(obj)->unknown04 += ROTOR_MAX / (g_RotorSpinUpTime * 62);
        if (HELIOF(obj)->unknown04 > ROTOR_MAX)
            HELIOF(obj)->unknown04 = ROTOR_MAX;
    } else if (HELIOF(obj)->unknown04) {
        HELIOF(obj)->unknown04 -= ROTOR_MAX / (g_RotorSpinDnTime * 62);
        if ((int)HELIOF(obj)->unknown04 < 0)
            HELIOF(obj)->unknown04 = 0;
        if (obj->health <= 0)
            HELIOF(obj)->unknown04 <<= 1;
    }
    a = HELIOF(obj)->unknown04;
    if ((unsigned int)a > ROTOR_MAX / 2)
        a = (unsigned int)a >> 1;
    HELIOF(obj)->unknown08 += a;
}

// Retail calls it from FlyHeli (the inline budget).
#pragma auto_inline(off)
// 0x4380c0: moves *v by step to the value to and keeps it between min and
// max. Returns -1 when it was kept, 1 when it reached to, else 0.
// near: retail tests reached and returns 1 or 0 with branches; ours uses
// setne. Retail also jumps back to the first "return -1". Tried (no
// change): "if (reached) return 1; return 0;", a goto, "return clamped"
// or "return reached" as the last return, "clamped = 1" in the min
// branch, the -1 return last; "reached == 1" gives sete.
int Approach(int *v, int to, int step, int max, int min)
{
    int clamped = 0;
    int reached = 0;
    int d;

    d = *v - to;
    if (abs(d) < step) {
        *v = to;
        reached = 1;
    } else if (d < 0)
        *v += step;
    else
        *v -= step;
    if (*v > max) {
        *v = max;
        clamped = 1;
    }
    if (*v < min) {
        *v = min;
        return -1;
    }
    if (clamped)
        return -1;
    if (!reached)
        return 0;
    return 1;
}
#pragma auto_inline(on)

// The flight of the player's helicopter (0x438150).

// A point of a test of the spheres (bms.cpp's VECTOR4).
struct VECTOR4 {
    int x;
    int y;
    int z;
    int unknown0c;
};

// The sound of the dialog channels (dbf.cpp's PlayDialog 0x4bda00).
struct DLGSOUND {
    DFINT unknown00;                              // +0x00, the object
    DFINT sound;                                  // +0x04
    DFINT unknown08;                              // +0x08, its position
    DFINT unknown0c;                              // +0x0c, its move
    int channel;                                // +0x10
    int unknown14;                              // +0x14
    int volume;                                 // +0x18
    short unknown1c;                            // +0x1c
};

extern "C" {
void PlayDialog(DLGSOUND *sound);                            // 0x4bda00 (dbf.cpp)
void PlaySoundVolume(DFINT sound, VECTOR *pos, int volume);    // 0x4be930 (dbf.cpp)
void AddHull(struct HULLMODEL *model, int kind, VECTOR *vel, PLACE *place); // 0x4f3e60 (hull.cpp)
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
int Distance(int adx, int ady, int adz);                     // 0x55e6a0 (fixmath.cpp)
int SpheresHitObject(VECTOR4 *pts, int *radius, int n, OBJECT *obj, VECTOR *push); // 0x47f2e0 (bms.cpp)
void FlagTouch(OBJECT *obj, OBJECT *item);                   // 0x472650 (bms.cpp)
OBJECT *RayHit2(OBJECT *from, VECTOR *a, VECTOR *b);         // 0x4c3d60 (scan.cpp)
void OrthoMatrix(MATRIX *m);                                 // 0x55fb10 (fixmath.cpp)
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out);     // 0x543350
}

#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern "C++" int g_9f212c;                                         // 0x9f212c (links.cpp)
extern "C++" int g_9f2174;                                         // 0x9f2174, the flight model is simple
extern "C++" int g_9f2178;                                         // 0x9f2178
extern "C++" int g_9f2180;                                         // 0x9f2180, the rotor damage is high
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_b63374 (*(int *)((char *)&g_Sky + 0x54)) // 0xb63374, g_Sky.water, the height of the water
struct OPTIONS;
extern "C++" OPTIONS g_Options;
#define g_a34384 (*(int *)((char *)&g_Options + 0x1cc)) // g_Options+0x1cc; 0xa34384, the volume of the engine
extern "C++" int g_Unknowna0224c;                                  // 0xa0224c (dbf.cpp)
extern "C++" int g_872360;                                         // 0x872360 (overlay.cpp), the keys
extern "C++" int g_872364;                                         // 0x872364 (overlay.cpp)
extern "C++" short g_CmdAxes[8];                                   // 0x872384 (overlay.cpp)
extern "C++" int g_Effect_BullVMud;                                // 0xe91d80 (ptlfiles.cpp)
extern "C++" int g_Effect_sboatwake;                               // 0xe91dc4 (ptlfiles.cpp)
extern "C++" DFINT g_Snd_EFAMS_OFF;                            // 0xa02000 (dbf.cpp)
extern "C++" DFINT g_Snd_ENG_CMNCH_STRT;                       // 0xa02004
extern "C++" DFINT g_Snd_GS_20MMTAIL;                          // 0xa02008
extern "C++" DFINT g_Snd_OCV_GEARDMG;                          // 0xa0203c
extern "C++" DFINT g_Snd_OCV_BAYDMG;                           // 0xa02048
extern "C++" DFINT g_Snd_OCV_FANTAILDMG;                       // 0xa02060
extern "C++" DFINT g_Snd_OCV_ROTORDMG;                         // 0xa02064
extern "C++" DFINT g_Snd_OCV_ENGINESDMG;                       // 0xa02068
extern "C++" DFINT g_Snd_IMP_CMNCHE_GRND;                      // 0xa02114
extern "C++" DFINT g_Snd_IMP_ROTOR_THING;                      // 0xa02118
#define g_CamShake (*(int *)((char *)&g_PlayerState + 0x190)) // 0x96c420, the shake of the view

#define RAD2ANGLE 683565275.57643158                         // 0x611420, 2^31/pi

#pragma warning(disable: 4035)
// a * b / c with a 64-bit product.
inline int HeliMulDiv(int a, int b, int c)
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

// (a * b) >> 16 rounded.
inline int FixedMulRound(int a, int b)
{
#ifdef DFSRC_NOASM
    return dfsrc_dot3_shr(a, b, 0, 0, 0, 0, 16, 0x8000);
#else
    __asm {
        mov eax, a
        imul b
        add eax, 0x8000
        adc edx, 0
        shrd eax, edx, 16
    }
#endif
}
#pragma warning(default: 4035)

// The second flags of a helicopter (HELI.unknown62): the damage that the
// radio told.
#define HELIDMG(h) (*(unsigned short *)&(h)->unknown62)

// The damage d to the helicopter obj: on the server to its health, on a
// client to the damage of the frame (g_96c770, which the client sends).
#define HELIHURT(obj, d) { \
    if (g_IsHost) { \
        (obj)->health -= (d); \
        if ((obj)->health < 0) \
            (obj)->health = 0; \
    } else \
        g_96c770 += (d); \
}

// The shake of the view grows by n (at most 255).
#define CAMSHAKE(n) { \
    g_CamShake += (n); \
    if (g_CamShake > 0xff) \
        g_CamShake = 0xff; \
}

// The motion of the target t (for the lead of a shot): of a soldier the
// last move, else its speed and the speed of its carrier.
#define TARGETMOTION(t, v) { \
    if ((t)->def->category == 3) { \
        (v).x = (t)->pos.x - (t)->aim.x; \
        (v).y = (t)->pos.y - (t)->aim.y; \
        (v).z = (t)->pos.z - (t)->aim.z; \
    } else { \
        (v) = (t)->vel; \
        if ((t)->carrier) { \
            (v).x += (t)->carrier->vel.x; \
            (v).y += (t)->carrier->vel.y; \
            (v).z += (t)->carrier->vel.z; \
        } \
    } \
}

#define HMATRIX(obj) (&OBJ_FIELD(obj, MATRIX, 0x88))
#define HPOSX(obj) (HMATRIX(obj)->m[3])
#define HPOSY(obj) (HMATRIX(obj)->m[7])
#define HPOSZ(obj) (HMATRIX(obj)->m[11])

extern "C" void FlyHeli(OBJECT *obj);
inline int ToggleWings(HELI *h, int keep);

// near: about 70 bytes longer (registers and the stack slots of the
// locals).
// 0x438150: the flight of the player's helicopter in a frame: the keys and
// the axes of the controls (the view, the throttle, the gear, the bays, the
// wings, the altitude keys), the damage, the aim of the gun, the lift and
// the turn from the flight model of the Comanche, the hits of the rotor,
// the water and the ground, and the sounds of the rotor.
void FlyHeli(OBJECT *obj)
{
    OBJINFO *info;
    HELI *h;
    WEAPONDEF *def;
    WEAPONDEF *def2;
    AMMODEF *ammo;
    OBJECT *t;
    OBJECT **list;
    int keys, keys2;
    int oldviewx, oldviewy;
    int x, y, v;
    short yawrate;
    short pedal;
    int s, c, s2, c2;
    int dx, dy, h1, h2, h3, h4;
    int ground, low, hit, rollt, pitcht;
    int r, diff, reached, clamped, lead;
    int lift, up, a, b, e, f, rel, ang, yawt, speed, side, fwd, p, rpm, rs;
    int fx, fy, i, j, d, k, dmg, turn, vol;
    int key;
    VECTOR *pos;

    info = obj->info;
    h = HELIOF(obj);
    if (g_CmdAxes[4]) {
        g_872360 |= 0x100;
        g_CmdAxes[3] = g_CmdAxes[4];
    }
    oldviewx = h->viewx;
    oldviewy = h->viewy;
    if (obj->health <= 0)
        h->unknown62 = -1;
    if (obj->health <= (obj->def->maxhealth << 4) >> 6 && !(HELIDMG(h) & 8)) {
        HELIDMG(h) |= 8;
        QueueRadio(obj, g_Snd_OCV_ENGINESDMG);
    }
    if (obj->health <= (obj->def->maxhealth * 11) >> 6 && !(HELIDMG(h) & 1))
        HELIDMG(h) |= 1;
    if (obj->health <= (obj->def->maxhealth * 3) >> 6 && !(HELIDMG(h) & 4)) {
        HELIDMG(h) |= 4;
        QueueRadio(obj, g_Snd_OCV_FANTAILDMG);
    }
    def = WeaponDef(obj->weapondef);
    h->unknown3e = obj->pitch >> 16;
    if (!obj->def)
        h->clearance = 0x20000;
    else if (!obj->def->model)
        h->clearance = 0x20000;
    else
        h->clearance = abs(*(int *)((char *)obj->def->model->mesh + 0x28)) /* +0x28: the field after maxy (retail 0x438291) */;
    keys = g_872360;
    keys2 = g_872364;
    h->oldthrottle = h->throttle;

    // the view
    y = (h->viewy + g_CmdAxes[6]) << 16;
    if (y > 0x18e38e20)
        y = 0x18e38e20;
    if (g_PlayerState.player == obj && !g_CamMode && (g_9f212c & 1)) {
        if (y < (int)0xf1111120)
            y = 0xf1111120;
    } else if (y < (int)0xe71c71e0)
        y = 0xe71c71e0;
    h->viewy = (y + 0x8000) >> 16;
    x = (h->viewx + g_CmdAxes[7]) << 16;
    if (x > 0x471c7180)
        x = 0x471c7180;
    else if (x < (int)0xb8e38e80)
        x = 0xb8e38e80;
    h->viewx = (x + 0x8000) >> 16;
    yawrate = 0;
    if (keys & 0x10)
        h->flags ^= 0x4000;
    if (h->flags & 0x4000)
        x = 0;
    else {
        if (g_PlayerState.player == obj && g_CamMode) {
            x = (x + 4) >> 3;
            if (x > 0x2800000)
                x = 0x2800000;
            else if (x < (int)0xfd800000)
                x = 0xfd800000;
        }
        yawrate = -((x + 0x8000) >> 16);
    }

    // the tail rotor
    if (obj->health <= (obj->def->maxhealth * 3) >> 6 && !(h->flags & 0x10000))
        h->pedal -= 60;
    pedal = h->pedal + g_CmdAxes[5];
    h->pedal = pedal - ((pedal + 4) >> 3);
    v = h->pedal * 0xc00;
    if (abs(v) > abs(x))
        x = v;
    obj->motion[3] = x;

    // the engine, the gear, the bays and the wings
    if (keys2 & 0x10) {
        h->flags ^= 0x10;
        if (h->flags & 0x10)
            PlaySoundVolume(g_Snd_ENG_CMNCH_STRT, &obj->pos, g_a34384);
    }
    if (keys2 & 0x20) {
        if (!(HELIDMG(h) & 0x10))
            h->flags = (h->flags ^ 8) | 0x80000;
        else
            QueueRadio(obj, g_Snd_OCV_GEARDMG);
    }
    if (keys2 & 0x40) {
        if (!(HELIDMG(h) & 0x20))
            h->flags ^= 0x400;
        else
            QueueRadio(obj, g_Snd_OCV_BAYDMG);
    }
    if ((keys2 & 0x80) && (h->flags & HELI_WINGS)) {
        VECTOR vel;
        PLACE pl;

        vel.x = 0;
        vel.z = 0;
        vel.y = 0x1084;
        TransformDir(HMATRIX(obj), &vel, &vel);
        MatrixToPlace(&pl, HMATRIX(obj));
        ModelPointPos(obj, &pl.pos, 0xd, 0x22);
        AddHull((struct HULLMODEL *)obj->model, 0xc, &vel, &pl);
        vel.x = 0;
        vel.y = -0x1084;
        vel.z = 0;
        TransformDir(HMATRIX(obj), &vel, &vel);
        ModelPointPos(obj, &pl.pos, 0xc, 0x1e);
        AddHull((struct HULLMODEL *)obj->model, 0xd, &vel, &pl);
        ToggleWings(h, 1);
        PlaySoundDelayed(g_Snd_EFAMS_OFF, &obj->pos, obj);
        if (g_PlayerState.player == obj)
            g_FFState.crash = 0xff;
    }

    // the ground under the helicopter
    SinCos(obj->yaw, &s, &c);
    dx = FixedMul22(0x58000, s);
    dy = FixedMul22(0x58000, c);
    h1 = HeightAt(obj, dy, dx, 0, 0x10000, 0);
    h2 = HeightAt(obj, -dy, -dx, 0, 0x10000, 0);
    rollt = h2 - h1;
    if (rollt > 0xa0000)
        rollt = 0xa0000;
    else if (rollt < -0xa0000)
        rollt = -0xa0000;
    rollt <<= 10;
    dx >>= 2;
    dy >>= 2;
    h3 = HeightAt(obj, -dx, dy, 0, 0x10000, 0);
    h4 = HeightAt(obj, dx, -dy, 0, 0x10000, 0);
    pitcht = h4 - h3;
    if (pitcht > 0x28000)
        pitcht = 0x28000;
    else if (pitcht < -0x28000)
        pitcht = -0x28000;
    pitcht <<= 12;
    ground = (h1 + h2 + h3 + h4 + 2) >> 2;
    hit = 0;
    if (h1 > ground + 0x20000) {
        rollt -= 0x16c16c0;
        ground = h1;
        hit = 1;
    }
    if (h2 > ground + 0x20000) {
        rollt += 0x16c16c0;
        ground = h2;
        hit = 1;
    }
    if (h3 > ground + 0x20000) {
        ground = h3;
        hit = 1;
    }
    if (h4 > ground + 0x20000) {
        ground = h4;
        hit = 1;
    }
    low = ground;
    if (low < g_b63374)
        low = g_b63374;
    v = GroundHeight(obj->pos.x + 0x80000, obj->pos.y);
    if (v > low)
        low = v;
    v = GroundHeight(obj->pos.x - 0x80000, obj->pos.y);
    if (v > low)
        low = v;
    v = GroundHeight(obj->pos.x, obj->pos.y + 0x80000);
    if (v > low)
        low = v;
    v = GroundHeight(obj->pos.x, obj->pos.y - 0x80000);
    if (v > low)
        low = v;
    ground += h->clearance;
    low += h->clearance;

    // the throttle
    key = keys & 0xf;
    switch (key) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        h->throttle = ((unsigned char)key - 1) * 0x333;
        h->wantthrottle = 0;
        h->flags &= ~0x20000;
        g_CmdAxes[4] = 0;
        break;
    case 9:
        h->wantthrottle = 0;
        h->flags &= ~0x20000;
        if (h->throttle < 0x200) {
            if (h->throttle > 0x1fff - 15)
                h->throttle = 0x1fff;
            else
                h->throttle += 15;
        } else if (h->throttle > 0x1fff - 25)
            h->throttle = 0x1fff;
        else
            h->throttle += 25;
        break;
    case 10:
        h->wantthrottle = 0;
        h->flags &= ~0x20000;
        if (h->throttle < 0x200) {
            if (h->throttle < 15)
                h->throttle = 0;
            else
                h->throttle -= 15;
        } else if (h->throttle < 25)
            h->throttle = 0;
        else
            h->throttle -= 25;
        break;
    case 11:
        h->flags &= ~0x20000;
        h->wantthrottle = 0;
        g_CmdAxes[4] = 0;
        v = abs(obj->motion[2]) < 0x43bb ? 6 : 5;
        if (h->throttle < 0x200)
            v = 3;
        if (h->throttle < v)
            h->throttle = 0;
        else
            h->throttle -= v;
        break;
    case 12:
        h->wantthrottle = 0;
        h->flags &= ~0x20000;
        g_CmdAxes[4] = 0;
        v = abs(obj->motion[2]) < 0x43bb ? 6 : 5;
        if (h->throttle < 0x200)
            v = 3;
        if (h->throttle > 0x1fff - v)
            h->throttle = 0x1fff;
        else
            h->throttle += v;
        break;
    case 15:
        h->wantthrottle = g_ComaHighAlt / 0x960;
        h->flags &= ~0x20000;
        g_CmdAxes[4] = 0;
        break;
    case 14:
        h->wantthrottle = g_ComaMedAlt / 0x960;
        h->flags &= ~0x20000;
        g_CmdAxes[4] = 0;
        break;
    case 13:
        h->wantthrottle = g_ComaLowAlt / 0x960;
        h->flags &= ~0x20000;
        g_CmdAxes[4] = 0;
        break;
    }
    if (keys & 0x100) {
        if (h->flags & 0x20000) {
            d = 0x7d;
            if (h->throttle < 0x200) {
                k = g_CmdAxes[3] > 0 ? 0x1c2 : 0x96;
                d = (((0x200 - h->throttle) * 0x8c) >> 8) + 0x7d;
                if (d > k)
                    d = k;
            }
            h->collective = g_CmdAxes[3];
            h->throttle -= ((d >> 1) + g_CmdAxes[3]) / d;
            if (h->throttle < 0)
                h->throttle = 0;
            if (h->throttle > 0x1fff)
                h->throttle = 0x1fff;
            h->wantthrottle = 0;
        } else if (abs(h->collective - g_CmdAxes[3]) > 100)
            h->flags |= 0x20000;
    }
    if (h->wantthrottle) {
        v = h->throttle;
        if (h->wantthrottle == v)
            h->wantthrottle = 0;
        else {
            r = obj->pos.z - ground;
            r = (r >> 18) + (r >> 17);
            diff = h->wantthrottle - v;
            if (obj->motion[2] > -0x200) {
                if (r < 3)
                    r = 3;
                else if (r > 9)
                    r = 9;
            } else {
                r = r * 2 / 3;
                if (r > 9)
                    r = 9;
            }
            if (diff > r)
                diff = r;
            if (diff < -r)
                diff = -r;
            h->throttle = diff + v;
        }
    }

    // the aim of the gun
    OBJ_FIELD(info, unsigned int, 0x38) &= ~3;
    if (obj->info->target) {
        VECTOR vel;
        VECTOR lv;
        PLACE pl;
        BEARING br;

        clamped = 0;
        reached = 0;
        ammo = &g_AmmoDefs[WeaponDef(obj->weapondef)->item];
        lead = (OBJ_FIELD(obj, short, 0xf4) == 6) | (OBJ_FIELD(obj, short, 0xf4) == 3);
        pl = info->target->place;
        GetPlace(&pl, info->target);
        if (lead) {
            TARGETMOTION(obj->info->target, vel);
            FlightVelocity(&lv, &obj->pos, &vel, &pl.pos, ammo);
            pl.pos.x += lv.x;
            pl.pos.y += lv.y;
            pl.pos.z += lv.z;
        }
        LocalBearing(&br, HMATRIX(obj), &pl);
        x = OBJ_FIELD(obj, short, 0x1cc) << 16;
        r = Approach(&x, br.yaw, 0x7fffff80, OBJ_FIELD(def, int, 0xb4), OBJ_FIELD(def, int, 0xb8));
        if (r == 1)
            reached++;
        else if (r == -1)
            clamped++;
        OBJ_FIELD(obj, short, 0x1cc) = x >> 16;
        x = OBJ_FIELD(obj, short, 0x1ce) << 16;
        r = Approach(&x, br.pitch, 0x7fffff80, OBJ_FIELD(def, int, 0xac), OBJ_FIELD(def, int, 0xb0));
        if (r == 1)
            reached++;
        else if (r == -1)
            clamped++;
        OBJ_FIELD(obj, short, 0x1ce) = x >> 16;
        if (reached == 2)
            OBJ_FIELD(info, unsigned int, 0x38) |= 1;
        if (clamped)
            OBJ_FIELD(info, unsigned int, 0x38) |= 2;
        OBJ_FIELD(obj, VECTOR, 0x1e0) = pl.pos;
    } else {
        def2 = WeaponDef(obj->weapondef);
        if (def2) {
            VECTOR vel;
            VECTOR lv;
            PLACE pl;
            BEARING br;
            MATRIX m;

            lead = (OBJ_FIELD(obj, short, 0xf4) == 6) | (OBJ_FIELD(obj, short, 0xf4) == 3);
            clamped = 0;
            m = *HMATRIX(obj);
            pl = *HeliAimPoint(obj, 0, 0);
            m.m[3] = g_HeliMatrix.m[3];
            m.m[7] = g_HeliMatrix.m[7];
            m.m[11] = g_HeliMatrix.m[11];
            if (g_PlayerState.player == obj && g_CamMode) {
                pl = *HeliAimPoint(obj, 1, 1);
                WaterCross(&g_CamPlace.pos, &pl.pos, &pl.pos);
                Unknown543350(&g_CamPlace, &pl.pos, &pl.pos);
                h->aimtarget = RayHit2(obj, &g_CamPlace.pos, &pl.pos);
            } else {
                pl = *HeliAimPoint(obj, 0, 1);
                h->aimtarget = RayHit2(obj, &g_CamPlace.pos, &pl.pos);
            }
            if (lead && h->aimtarget) {
                ammo = &g_AmmoDefs[def2->item];
                t = h->aimtarget;
                TARGETMOTION(t, vel);
                FlightVelocity(&lv, &obj->pos, &vel, &pl.pos, ammo);
                pl.pos.x += lv.x;
                pl.pos.y += lv.y;
                pl.pos.z += lv.z;
            }
            LocalBearing(&br, &m, &pl);
            x = OBJ_FIELD(obj, short, 0x1cc) << 16;
            if (Approach(&x, br.yaw, 0x7fffff80, OBJ_FIELD(def, int, 0xb4), OBJ_FIELD(def, int, 0xb8)) == -1)
                clamped++;
            OBJ_FIELD(obj, short, 0x1cc) = x >> 16;
            x = OBJ_FIELD(obj, short, 0x1ce) << 16;
            if (Approach(&x, br.pitch, 0x7fffff80, OBJ_FIELD(def, int, 0xac), OBJ_FIELD(def, int, 0xb0)) == -1)
                clamped++;
            OBJ_FIELD(obj, short, 0x1ce) = x >> 16;
            if (clamped)
                OBJ_FIELD(info, unsigned int, 0x38) |= 2;
            OBJ_FIELD(obj, VECTOR, 0x1e0) = pl.pos;
        }
    }

    // the lift
    lift = h->throttle * 0x960;
    if (keys & 0x200)
        lift = 0x12c0000;
    if (!(h->flags & 0x10))
        lift = 0;
    if (lift > 0xa00000)
        up = lift;
    else
        up = HeliMulDiv(0xa00000 - low, lift, 0xa00000);
    a = (up - obj->pos.z + low) >> 8;
    if (a < 0)
        a = 0;
    else if (a > 0xa00)
        a = 0xa00;
    if (lift > 0xeffff)
        lift = 0xf0000;
    b = (lift - obj->pos.z + low) >> 9;
    if (b < 0)
        b = 0;
    else if (b > 0x500)
        b = 0x500;
    if (b > a)
        a = b;
    if (a > 0 && obj->pos.z > 0xb40000)
        a = HeliMulDiv(a, 0x1f40000 - obj->pos.z, 0x1400000);

    // the turn
    ang = (int)(atan2((double)obj->vel.y, (double)obj->vel.x) * RAD2ANGLE);
    rel = obj->yaw - ang;
    yawt = rel >> 16;
    if (rel > 0x40000000)
        yawt = 0x3000;
    if (rel < (int)0xc0000000)
        yawt = 0xd000;
    SinCos2(rel, &s2, &c2);
    speed = Distance(abs(obj->vel.x), abs(obj->vel.y), 0);
    if (speed < 0x800)
        yawt >>= 2;
    if (speed < 0x400)
        yawt >>= 2;
    h->unknown3c += ((short)yawt - h->unknown3c + 8) >> 4;
    if (speed > 0x10000)
        speed = 0x10000;
    side = FixedMul22(s2, speed);
    fwd = FixedMul22(c2, speed);
    if (g_9f2174)
        obj->roll += side << 13;
    else {
        if (rel > 0x40000000)
            rel = 0x80000000 - rel;
        if (rel < (int)0xc0000000)
            rel -= 0x80000000;
        if (rel > 0x20000000)
            rel = 0x20000000;
        else if (rel < (int)0xe0000000)
            rel = 0xe0000000;
        v = (rel + 0x20) >> 6;
        obj->motion[3] -= FixedMul(v, speed);
    }
    side = (side >> 7) + (side >> 6);
    if ((keys & 0x200) && a > 0) {
        k = abs(fwd);
        k = (k >> 6) + (k >> 5);
        v = (obj->pos.z - ground) & 0xffff0000;
        if (v > 0x100000)
            k = k > 1;
        if (v > 0x200000)
            k = k > 1;
        if (v > 0x300000)
            k = k > 1;
        a += k;
    }
    SinCos2(obj->pitch, &s2, &c2);
    p = FixedMul22(s2, fwd);
    if (p < 0) {
        v = (obj->pos.z - ground) & 0xffff0000;
        if (v < 0x140000)
            p >>= 1;
        if (v < 0x280000)
            p >>= 1;
        p >>= 2;
    }
    a += p >> 2;
    rpm = abs(side >> 6) + (h->throttle - h->oldthrottle) * 6 + 0x41 + (p >> 8);
    if (!(keys & 0x200)) {
        if (rpm < 35)
            rpm = 35;
        else if (rpm > 100)
            rpm = 100;
    } else
        rpm = 100;
    v = (FixedMul(rpm, h->unknown04 / 0x11c7) - h->unknown26 + 4) >> 3;
    if (v > 3)
        v = 3;
    else if (v < -3)
        v = -3;
    h->unknown26 += v;
    up = FixedMul(a, h->unknown04 / 0x11c7);
    if (g_9f2178) {
        SinCos2(obj->pitch, &s, &c);
        SinCos2(obj->roll, &s2, &c2);
    } else {
        v = FixedMul(obj->pitch, 0x8000);
        k = obj->roll;
        if (!g_9f2174)
            k = FixedMul(k, 0x8000);
        SinCos2(v, &s, &c);
        SinCos2(k, &s2, &c2);
    }
    c2 = FixedMul22(c2, c2);
    c = FixedMul22(c, c);
    c = FixedMul22(c, c);
    c = FixedMul22(c, c);
    fx = FixedMul22(-FixedMul22(s, 0xd0c), c2);
    if (!g_9f2174)
        side >>= 3;
    fy = FixedMul22(FixedMul22(s2, 0x9c9), c) - side;
    SinCos2(obj->yaw, &s2, &c2);
    obj->vel.x += FixedMul22(c2, fx) + FixedMul22(s2, fy);
    obj->vel.y += FixedMul22(s2, fx) - FixedMul22(c2, fy);
    obj->vel.z += up - 0x538;
    if (g_9f2174)
        obj->motion[5] = g_CmdAxes[2] << 15;
    else
        obj->motion[5] = g_CmdAxes[2] << 13;
    obj->motion[4] = g_CmdAxes[0] << 14;
    if (!g_9f2178) {
        if (!g_9f2174)
            obj->motion[5] = FixedMul(obj->motion[5], 0x21000);
        obj->motion[4] = FixedMul(obj->motion[4], 0x21000);
    }
    if (keys & 0x200)
        obj->motion[4] -= (obj->pitch + 8) >> 4;

    // the rotor against the objects near
    if (OBJ_FIELD(obj, int, 0x220)) {
        int radii[6];
        VECTOR4 pts[4];
        VECTOR4 tail[2];
        VECTOR push;
        PARTICLE part;
        PLACE shot;

        list = OBJ_FIELD(obj, OBJECT **, 0x21c);
        SinCos(obj->yaw, &s, &c);
        a = FixedMul22(0x44000, s);
        b = FixedMul22(0x44000, c);
        e = FixedMul22(0x74000, s);
        f = FixedMul22(0x74000, c);
        pts[0].x = HPOSX(obj) - a;
        pts[0].y = HPOSY(obj) + b;
        pts[0].z = HPOSZ(obj) - 0x4000;
        pts[1].x = HPOSX(obj) + a;
        pts[1].y = HPOSY(obj) - b;
        pts[1].z = HPOSZ(obj) - 0x4000;
        pts[2].x = HPOSX(obj) + b;
        pts[2].y = HPOSY(obj) + a;
        pts[2].z = HPOSZ(obj) - 0x4000;
        pts[3].x = HPOSX(obj);
        pts[3].y = HPOSY(obj);
        pts[3].z = HPOSZ(obj) - 0x4000;
        tail[0].x = HPOSX(obj) - f;
        tail[0].y = HPOSY(obj) - e;
        tail[0].z = HPOSZ(obj) - 0x12000;
        tail[1].x = HPOSX(obj) + b;
        tail[1].y = HPOSY(obj) + a;
        tail[1].z = HPOSZ(obj) - 0x14000;
        radii[0] = 0x18000;
        radii[1] = 0x18000;
        radii[2] = 0x14000;
        radii[3] = 0x14000;
        radii[4] = 0x1c000;
        radii[5] = 0x14000;
        for (i = 0; i < OBJ_FIELD(obj, int, 0x220); i++, list++) {
            if (SpheresHitObject(tail, &radii[4], 2, *list, &push)) {
                if ((*list)->def && ((*list)->def->flags & 1))
                    FlagTouch(obj, *list);
                else {
                    HPOSX(obj) -= push.x;
                    HPOSY(obj) -= push.y;
                    HPOSZ(obj) -= push.z;
                }
            }
            for (j = 0; j < 4; j++) {
                if (!SpheresHitObject(&pts[j], &radii[j], 1, *list, &push))
                    continue;
                if ((*list)->def && ((*list)->def->flags & 1)) {
                    FlagTouch(obj, *list);
                    continue;
                }
                x = push.x;
                y = push.y;
                if (abs(y) + abs(x) > 0x10000) {
                    x >>= 1;
                    y >>= 1;
                }
                if (abs(y) + abs(x) > 0x10000) {
                    x >>= 1;
                    y >>= 1;
                }
                HPOSY(obj) -= push.y;
                obj->vel.x = (obj->vel.x >> 1) - x * 2;
                HPOSX(obj) -= push.x;
                obj->vel.y = (obj->vel.y >> 1) - y * 2;
                if (h->pedal < 12000)
                    h->pedal += 4000;
                if (!(HELIDMG(h) & 2)) {
                    HELIDMG(h) |= 2;
                    QueueRadio(obj, g_Snd_OCV_ROTORDMG);
                }
                if (g_9f2180)
                    HELIHURT(obj, 100)
                else
                    HELIHURT(obj, 6)
                CAMSHAKE(100)
                memset(&part, 0, sizeof(part));
                part.unknown08 = 0;
                part.particle = g_Effect_BullVMud;
                part.pos.x = pts[j].x;
                part.pos.y = pts[j].y;
                part.pos.z = pts[j].z;
                part.dir.x = -push.x;
                part.dir.y = -push.y;
                part.dir.z = -push.z;
                part.type = 1;
                part.target = obj;
                SpawnParticle(&part, 0);
                shot.angle.x = obj->yaw;
                if (j == 1)
                    shot.angle.x += 0xc0000040;
                else if (j == 0)
                    shot.angle.x += 0x3fffffc0;
                shot.angle.y = 0;
                shot.angle.z = 0;
                shot.pos.x = pts[j].x;
                shot.pos.y = pts[j].y;
                shot.pos.z = pts[j].z;
                v = FindAmmoDef("ROTOR_BLADE");
                PlaySoundDelayed(g_Snd_IMP_ROTOR_THING, &obj->pos, obj);
                ClientShot(&shot, obj, 0, 1, v, 0, 0);
            }
        }
    }

    // the shake of the view
    if (g_CamShake) {
        k = g_CamShake << 15;
        obj->yaw += (int)(sin(g_CamShake * 0.4000000059604645f) * k);
        obj->pitch += (int)(sin(g_CamShake * 0.2857142984867096f) * k);
        obj->roll += (int)(sin(g_CamShake * 0.1818181872367859f) * k);
        obj->pitch -= (int)(sin(g_Frame * 0.7352941036224365f) * k) >> 2;
        obj->roll -= (int)(cos(g_Frame * 0.8620690107345581f) * k) >> 2;
    }

    // the water
    if (g_b63374 + h->clearance > HPOSZ(obj)) {
        obj->vel.x = (obj->vel.x * 216 + 0x80) >> 8;
        obj->vel.y = (obj->vel.y * 216 + 0x80) >> 8;
        if (obj->vel.z < 0)
            obj->vel.z = ((obj->vel.z + 1) << 7) >> 8;
        else
            obj->vel.z = (obj->vel.z * 192 + 0x80) >> 8;
        obj->motion[4] -= (obj->pitch + 4) >> 3;
        obj->motion[3] -= (obj->motion[3] + 1) >> 1;
        yawrate -= (yawrate + 1) >> 1;
        obj->motion[5] -= (obj->roll + 8) >> 4;
        if (g_b63374 + h->clearance - 0x8000 > HPOSZ(obj)) {
            HELIHURT(obj, 1)
            CAMSHAKE(6)
        }
        if (abs(obj->vel.x) > 0x1000 || abs(obj->vel.y) > 0x1000) {
            PARTICLE part;

            memset(&part, 0, sizeof(part));
            part.pos.x = HPOSX(obj);
            part.pos.y = HPOSY(obj);
            part.particle = g_Effect_sboatwake;
            part.pos.z = g_b63374;
            part.type = 2;
            part.target = obj;
            part.dir.x = -obj->vel.x >> 11;
            part.dir.y = -obj->vel.y >> 11;
            part.dir.z = 0;
            SpawnParticle(&part, 0);
        }
    }
    obj->motion[4] -= (obj->pitch + 4) >> 3;
    obj->motion[5] -= (obj->roll + 8) >> 4;
    obj->vel.z = (obj->vel.z * 240) >> 8;
    HPOSZ(obj) += obj->vel.z;

    // the damage of the engines
    if (obj->health < 0x80) {
        k = 0x80 - obj->health;
        obj->motion[5] += (int)(sin(g_Frame * 0.21978020668029785f) * (k * 2958));
        obj->motion[4] += (int)(sin(g_Frame * 0.19417475163936615f) * (k * 2700));
        obj->motion[5] += (int)((k * 4740) * cos(g_Frame * 1.25f));
        obj->motion[4] += (int)(cos(g_Frame * 1.4285714626312256f) * (k * 4500));
        obj->motion[5] += (int)((k * 4740) * cos(g_Frame * 0.625f));
        obj->motion[4] += (int)(sin(g_Frame * 0.6666666865348816f) * (k * 4500));
    }

    // the ground
    if (HPOSZ(obj) <= ground) {
        d = Distance(abs(obj->vel.x), abs(obj->vel.y), abs(obj->vel.z) >> 2);
        if (!(h->flags & 8) && !(h->flags & 0x10000)) {
            dmg = obj->health < 25 ? obj->health : 25;
            HELIHURT(obj, dmg)
            if (obj->vel.z < -0x1000) {
                PlaySoundDelayed(g_Snd_IMP_CMNCHE_GRND, &obj->pos, obj);
                if ((h->flags & 0x400) && !(HELIDMG(h) & 0x20)) {
                    HELIDMG(h) |= 0x20;
                    QueueRadio(obj, g_Snd_OCV_BAYDMG);
                }
            }
            CAMSHAKE(100)
        }
        if (d > 0x4000) {
            dmg = d >> 10;
            if (dmg > obj->health)
                dmg = obj->health;
            if (hit == 1)
                PlaySoundDelayed(g_Snd_IMP_ROTOR_THING, &obj->pos, obj);
            else
                PlaySoundDelayed(g_Snd_IMP_CMNCHE_GRND, &obj->pos, obj);
            HELIHURT(obj, dmg)
            if (h->flags & 8) {
                if (!(HELIDMG(h) & 0x10)) {
                    HELIDMG(h) |= 0x10;
                    QueueRadio(obj, g_Snd_OCV_GEARDMG);
                }
            } else if ((h->flags & 0x400) && !(HELIDMG(h) & 0x20)) {
                HELIDMG(h) |= 0x20;
                QueueRadio(obj, g_Snd_OCV_BAYDMG);
            }
            CAMSHAKE(100)
        }
        HPOSZ(obj) = ground;
        if (abs(obj->roll) < 0xaaaaaa0 && abs(obj->pitch) < 0xaaaaaa0) {
            obj->vel.x = 0;
            obj->vel.y = 0;
            if (obj->vel.z < -0x2000)
                obj->vel.z = abs(obj->vel.z << 6) >> 7;
            else if (obj->vel.z < 0)
                obj->vel.z = 0;
            if (!obj->vel.z)
                h->flags = (h->flags & ~0x80000) | 0x10000;
        } else {
            // Retail bug: the speed x is made from the speed y.
#ifdef DFSRC_MODERN
            obj->vel.x = abs(obj->vel.x * 120) >> 7;
#else
            obj->vel.x = abs(obj->vel.y * 120) >> 7;
#endif
            obj->vel.y = abs(obj->vel.x * 120) >> 7;
            obj->vel.z = abs(obj->vel.z * 120) >> 7;
        }
        obj->motion[4] = (0x16c16be - obj->pitch - rollt) >> 2;
        obj->motion[3] = (obj->motion[3] + 2) >> 2;
        obj->motion[5] = (-2 - obj->roll - pitcht) >> 2;
        if (abs(obj->motion[3]) < 0x40000)
            obj->motion[3] = 0;
        turn = (yawrate + 2) >> 2;
        if (obj->carrier) {
            t = obj->carrier;
            HPOSX(obj) += t->vel.x;
            HPOSY(obj) += t->vel.y;
            HPOSZ(obj) += t->vel.z;
            if (t->motion[3]) {
                dx = HPOSX(obj) - t->pos.x;
                dy = HPOSY(obj) - t->pos.y;
                SinCos2(t->motion[3], &s, &c);
                HPOSX(obj) = obj->carrier->pos.x - FixedMul22(s, dy) + FixedMul22(c, dx);
                HPOSY(obj) = obj->carrier->pos.y + FixedMul22(c, dy) + FixedMul22(s, dx);
                obj->motion[3] += obj->carrier->motion[3];
                obj->motion[4] += obj->carrier->motion[4];
                obj->motion[5] += obj->carrier->motion[5];
            }
        }
    } else {
        h->flags &= ~0x10000;
        if (h->flags & HELI_WINGS) {
            obj->vel.x = FixedMulRound(obj->vel.x, 0xffa0);
            obj->vel.y = FixedMulRound(obj->vel.y, 0xffa0);
        }
        if (h->flags & 0x400) {
            obj->vel.x = FixedMulRound(obj->vel.x, 0xffe0);
            obj->vel.y = FixedMulRound(obj->vel.y, 0xffe0);
        }
        if (h->flags & 8) {
            obj->vel.x = FixedMulRound(obj->vel.x, 0xffe8);
            obj->vel.y = FixedMulRound(obj->vel.y, 0xffe8);
        }
        obj->vel.x = FixedMulRound(obj->vel.x, 0xfe00);
        obj->vel.y = FixedMulRound(obj->vel.y, 0xfe00);
        HPOSX(obj) += obj->vel.x;
        HPOSY(obj) += obj->vel.y;
        turn = yawrate;
    }
    if (!obj->info->target)
        OBJ_FIELD(obj, short, 0x1cc) += turn;
    h->viewx += turn;

    // the move of the frame
    pos = &obj->pos;
    obj->aim.x = HPOSX(obj) - pos->x;
    obj->aim.y = HPOSY(obj) - obj->pos.y;
    obj->aim.z = HPOSZ(obj) - obj->pos.z;
    HPOSX(obj) = pos->x;
    HPOSY(obj) = obj->pos.y;
    HPOSZ(obj) = obj->pos.z;
    h->viewdx = h->viewx - oldviewx;
    h->viewx = oldviewx;
    h->viewdy = h->viewy - oldviewy;
    h->viewy = oldviewy;
    if (g_Frame - obj->anim > 0x136) {
        OrthoMatrix(HMATRIX(obj));
        obj->anim = g_Frame;
    }
    if (obj->flags & 0x800)
        h->unknown66 = 12;

    // the sounds of the rotor
    if (g_Unknowna0224c) {
        DLGSOUND snd;

        snd.unknown08 = (DFINT)pos;
        snd.unknown0c = (DFINT)obj->motion;
        g_RotorSpeed = h->unknown04 / 0x11c7;
        snd.unknown00 = (DFINT)obj;
        snd.unknown14 = 0xf;
        if (g_RotorSpeed)
            rpm = ((h->unknown26 * 0x28f5c + 0x80) >> 8) - 0x800;
        else
            rpm = 0;
        if (g_RotorSpeed > 0x10000)
            g_RotorSpeed = 0x10000;
        g_RotorPitch = 0;
        g_RotorVol = 0;
        g_RotorPitch3 = 0;
        g_RotorVol4 = 0;
        g_RotorPitch4 = 0;
        g_RotorVol2 = 0;
        g_RotorPitch2 = 0;
        g_RotorVol3 = 0;
        if (h->flags & 0x10) {
            v = 0;
            if (g_RotorSpeed <= g_RotorLoops[1])
                FixInterp(&v, g_RotorSpeed, g_RotorLoops[0], g_RotorLoops[1], 0, 0xffff);
            else if (g_RotorSpeed <= g_RotorLoops[2])
                v = 0xffff;
            else if (g_RotorSpeed <= g_RotorLoops[3])
                FixInterp(&v, g_RotorSpeed, g_RotorLoops[2], g_RotorLoops[3], 0xffff, 0);
            g_RotorVol = v;
            FixInterp(&g_RotorPitch, g_RotorSpeed, g_RotorLoops[4], g_RotorLoops[5], g_RotorLoops[6], g_RotorLoops[7]);
            FixInterp(&v, g_RotorSpeed, g_RotorLoops[8], g_RotorLoops[9], 0, 0xffff);
            FixInterp(&g_RotorPitch3, g_RotorSpeed, g_RotorLoops[8], g_RotorLoops[9], g_RotorLoops[10], g_RotorLoops[11]);
            if (rpm > 0xffff)
                rpm = 0xffff;
            g_RotorVol4 = ((v & 0xffff) * g_a34384 + 0x80) >> 8;
            g_RotorVol = ((g_RotorVol & 0xffff) * g_a34384 + 0x80) >> 8;
            if (g_PlayerState.player == obj)
                g_FFState.rumble = rpm & 0xffff;
            vol = ((rpm & 0xffff) * g_a34384 + 0x80) >> 8;
            if (g_PlayerState.player == obj && !g_CamMode) {
                snd.unknown0c = 0;
                if (OBJ_FIELD(obj->def, int, 0x23c)) {
                    snd.channel = 2;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x23c);
                    snd.unknown1c = g_RotorVol4;
                    snd.volume = g_RotorPitch3;
                    PlayDialog(&snd);
                }
                if (OBJ_FIELD(obj->def, int, 0x238)) {
                    snd.channel = 1;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x238);
                    snd.unknown1c = g_RotorVol;
                    snd.volume = g_RotorPitch;
                    PlayDialog(&snd);
                }
                if (OBJ_FIELD(obj->def, int, 0x234)) {
                    snd.channel = 0;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x234);
                    snd.volume = g_RotorSpeed;
                    snd.unknown1c = vol;
                    PlayDialog(&snd);
                }
            } else {
                if (OBJ_FIELD(obj->def, int, 0x244)) {
                    snd.channel = 4;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x244);
                    snd.volume = g_RotorPitch3;
                    snd.unknown1c = g_RotorVol4;
                    PlayDialog(&snd);
                }
                if (OBJ_FIELD(obj->def, int, 0x240)) {
                    snd.channel = 3;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x240);
                    snd.volume = g_RotorPitch;
                    snd.unknown1c = g_RotorVol;
                    PlayDialog(&snd);
                }
                if (OBJ_FIELD(obj->def, int, 0x234)) {
                    snd.channel = 0;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x234);
                    snd.volume = g_RotorSpeed;
                    snd.unknown1c = vol;
                    PlayDialog(&snd);
                }
            }
        } else {
            if (rpm > 0xffff)
                rpm = 0xffff;
            if (g_PlayerState.player == obj)
                g_FFState.rumble = rpm & 0xffff;
            if (OBJ_FIELD(obj->def, int, 0x234)) {
                snd.channel = 0;
                snd.sound = OBJ_FIELD(obj->def, int, 0x234);
                snd.volume = g_RotorSpeed;
                snd.unknown1c = ((rpm & 0xffff) * g_a34384 + 0x80) >> 8;
                PlayDialog(&snd);
            }
        }
        if (h->unknown66) {
            if (g_PlayerState.player == obj)
                g_FFState.unknown25 = 1;
            if (g_PlayerState.player == obj && !g_CamMode) {
                if (OBJ_FIELD(obj->def, int, 0x248)) {
                    snd.unknown0c = 0;
                    snd.channel = 5;
                    snd.sound = OBJ_FIELD(obj->def, int, 0x248);
                    snd.volume = 0x10000;
                    snd.unknown1c = (short)0xffff;
                    PlayDialog(&snd);
                }
            } else if (OBJ_FIELD(obj->def, int, 0x24c)) {
                // Retail bug: the test is of the sound 0x24c, the sound is 0x248.
                snd.unknown0c = (DFINT)obj->motion;
                snd.channel = 6;
#ifdef DFSRC_MODERN
                snd.sound = OBJ_FIELD(obj->def, int, 0x24c);    // as UpdateHeli
#else
                snd.sound = OBJ_FIELD(obj->def, int, 0x248);
#endif
                snd.volume = 0x10000;
                snd.unknown1c = (short)0xffff;
                PlayDialog(&snd);
            }
        } else if (g_PlayerState.player == obj)
            g_FFState.unknown25 = 0;
        if (g_PlayerState.player == obj) {
            g_FFState.unknown00[2] = obj->pitch;
            g_FFState.unknown00[1] = obj->roll;
            g_FFState.unknown00[3] = obj->yaw;
        }
    }
    if (h->unknown66 && !--h->unknown66)
        PlaySoundDelayed(g_Snd_GS_20MMTAIL, pos, obj);
}

void MatrixToPlace(PLACE *place, MATRIX *m);                    // 0x55e450, the angles of a matrix
void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
void GetPlace(PLACE *place, OBJECT *obj);                    // 0x441500
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out);     // 0x543350

// 0x43a960: the point that the weapon of a helicopter aims at: 750 units
// in front of the gun, or the target of its AI.
PLACE *HeliAimPoint(OBJECT *obj, int keep, int a)
{
    VECTOR fwd;
    PLACE p;
    PLACE eye;
    HELI *h = HELIOF(obj);
    int w;

    w = HeliWeaponOf(h, OBJ_FIELD(obj, short, 0xf4));
    HeliGunPlace(obj, w, &g_HeliMatrix, &eye, a, 0);
    g_HeliTarget.angle.x = 0;
    g_HeliTarget.angle.y = 0;
    g_HeliTarget.angle.z = 0;
    fwd.x = 0x2ee0000;
    fwd.y = 0;
    fwd.z = 0;
    MatrixToPlace(&g_HeliEyePlace, &g_HeliMatrix);
    TransformPoint(&g_HeliMatrix, &fwd, &g_HeliTarget.pos);
    if (keep)
        return &g_HeliTarget;
    if (obj->info->target) {
        p.angle.y = 0;
        p.angle.x = 0;
        p.angle.z = 0;
        p.pos = OBJ_FIELD(h, VECTOR, 0x54);
        GetPlace(&p, obj->info->target);
        OBJ_FIELD(h, VECTOR, 0x54) = p.pos;
        return &g_HeliTarget;
    }
    WaterCross((VECTOR *)&eye, &g_HeliTarget.pos, &g_HeliTarget.pos);
    Unknown543350(&eye, &g_HeliTarget.pos, &g_HeliTarget.pos);
    return &g_HeliTarget;
}

OBJECT *ScanTargets(SCAN *scan, OBJECT **out, int max);      // 0x4c2790
OBJECT *PickUnused(OBJECT *unused, int n, OBJECT **list, OBJECT **used, int m); // 0x4c3420

// 0x43aa70: the next target of the player's helicopter (when targeting
// is on); the server or the host tells the change.
// near: 1 place. Retail stores scan.place before scan.range2; ours after
// it. The value of range2 must be set before the angles: retail loads it
// into edx before the store of scan.self. Tried: 17 orders of the
// statements of scan, chains of assignments, a local for the range.
void HeliNextTarget(OBJECT *obj)
{
    OBJECT *self = obj;
    OBJECT *t;
    SCAN scan;

    if (!(g_IsHost ? g_SvrAirCfg[6] : g_AirCfg[6]))
        return;
    obj = g_PlayerState.player->info->target;
    g_LastTargets[g_LastTarget] = obj;
    if (++g_LastTarget == 3)
        g_LastTarget = 0;
    HeliAimPoint(g_PlayerState.player, 1, 1);
    scan.self = g_PlayerState.player;
    scan.range2 = 0x7d00000;
    scan.fov2 = 0x15555540;
    scan.fov1 = scan.fov2;
    scan.fov4 = scan.fov2;
    scan.place = &g_HeliEyePlace;
    scan.range1 = scan.range2;
    scan.range10 = 0xc80000;
    scan.side = g_PlayerState.player->side;
    scan.kind = g_TargetKind;
    scan.flags = 0xf7;
    if (g_9f2170 && scan.kind != 4)
        scan.flags = 0xff;
    t = ScanTargets(&scan, g_Targets, 8);
    if (t) {
        if (g_TargetKind == 4) {
            g_PlayerState.player->info->target =
                PickUnused(g_PlayerState.player->info->target, 3, g_Targets, g_LastTargets, 3);
            OBJ_FIELD(self, int, 0x1ac) = 0;
        } else if (g_TargetKind == 6) {
            g_PlayerState.player->info->target = t;
            OBJ_FIELD(self, int, 0x1ac) = 0;
        } else {
            g_PlayerState.player->info->target =
                PickUnused(g_PlayerState.player->info->target, 8, g_Targets, g_LastTargets, 3);
            OBJ_FIELD(self, int, 0x1ac) = 0;
        }
    } else {
        g_PlayerState.player->info->target = 0;
        memset(g_LastTargets, 0, sizeof(g_LastTargets));
    }
    if (!g_Multiplayer)
        return;
    if (obj == g_PlayerState.player->info->target)
        return;
    if (g_IsHost) {
        g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, self, 1);
        if (g_ServerMsg.len > 0) {
            g_SendFlags = 0xc;
            ServerSend(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
        }
    } else if (g_9f2194 && self == g_PlayerState.player) {
        g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 1);
        if (g_Msg.len > 0)
            NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
    }
}

// 0x43ac90: clears the target of an object (and, for the player, the
// last targets) and tells it to the others. (The name is old: it is the
// target at +0x5c, not the kills.)
void ClearKills(OBJECT *obj)
{
    OBJECT *old;

    old = obj->info->target;
    obj->info->target = 0;
    // Retail clears the last targets as a part of g_PlayerState (0x96c290
    // + 0x48c): thus VC6 reads g_PlayerState.player again after it.
    if (obj == g_PlayerState.player)
        memset((char *)&g_PlayerState + 0x48c, 0, sizeof(g_LastTargets));
    if (g_Multiplayer && old != obj->info->target) {
        if (g_IsHost) {
            if ((g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 1)) > 0) {
                g_SendFlags = 0xc;
                ServerSend(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
            }
        } else if (g_9f2194 && obj == g_PlayerState.player) {
            if ((g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 1)) > 0)
                NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
        }
    }
}

// 0x43ad70: empties the bays. It returns the result of memset (the
// bays): this gives retail's registers (the address in eax, the zero in
// ecx). The callers do not use the result (farp.cpp declares it void).
char *ClearBays(OBJECT *obj)
{
    char *b = (char *)HELIOF(obj)->bays;

    return (char *)memset(b, 0, HELI_BAYS);
}

// 0x43ad90: the first empty bay (-1: none). The second search is the
// same as the first.
// near: retail reads the flags with movsx and does the and/or/shr on 32
// bits; ours reads one zero-extended byte. Tried: the cast after the
// and, an int expression (gives byte operations and sar), a local int
// (no change), a volatile char read in a local (movsx, but other
// registers), two statements. A dead use of an int local with the value
// ("int f = (char)flags; { int t = 0; if (t) Trace(f); }") gives movsx,
// but in eax with a copy to ecx (1 byte longer). No change: an inline
// function with a char, int or unsigned parameter, a char field, a
// bit-field of 8 bits (VC6 then shifts after the or). Wave 6, also no
// change (VC6 reads one byte with xor and mov for each): a char field
// with `((f >> 3) & 8) | 5` (VC6 makes the same and/or/shr from it),
// `((f & 0x40) >> 3) | 5`, an unsigned division by 8, separate
// statements on an unsigned local, an inline function with an int
// parameter or a pointer to the struct. `((unsigned)(f >> 3) & 8) | 5`
// gives byte operations, then movsx and a separate test (retail has the
// separate `test eax,eax` in FindBayWeapon, but after 32-bit operations).
int FreeBay(OBJECT *obj)
{
    unsigned int n;
    int i;

    n = ((unsigned int)(char)HELIOF(obj)->flags & HELI_WINGS | 0x30) >> 3;
    for (i = 0; i < (int)n; i++) {
        if (!HELIOF(obj)->bays[i])
            return i;
    }
    for (i = 0; i < (int)n; i++) {
        if (!HELIOF(obj)->bays[i])
            return i;
    }
    return -1;
}

// 0x43ade0
void ClearBay(OBJECT *obj, int bay)
{
    HELIOF(obj)->bays[bay] = 0;
}

// 0x43ae00: the last bay that holds a weapon (-1: none).
// near: as FreeBay, retail reads the flags with movsx; ours reads a
// zero-extended byte.
int FindBayWeapon(OBJECT *obj, unsigned int weapon)
{
    int i;

    for (i = ((unsigned int)(char)HELIOF(obj)->flags & HELI_WINGS | 0x28) >> 3; i >= 0; i--) {
        if ((HELIOF(obj)->bays[i] & 0xf) == weapon)
            return i;
    }
    return -1;
}

// 0x43ae40: puts a weapon in a bay (6: the rounds of the gun). Returns 1
// when the bay cannot take it.
int SetBay(OBJECT *obj, int weapon, int bay)
{
    HELI *h = HELIOF(obj);
    unsigned char v;

    v = 0;
    switch (weapon) {
    case 6:
        if (g_9f217c == -1) {
            h->rounds = 999;
            return 0;
        }
        h->rounds = 500;
        return 0;
    case 3:
        v = 0x43;
        break;
    case 1:
        v = 0x21;
        break;
    case 5:
        v = 0x15;
        break;
    case 9:
        h->unknown67 = bay;
        break;
    default:
        return 1;
    }
    switch (bay) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (h->flags & HELI_INNER)
            break;
        return 1;
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        if (!(h->flags & HELI_WINGS))
            return 1;
        break;
    default:
        return 1;
    }
    h->bays[bay] = v;
    return 0;
}

// 0x43af10: a line of the loadout of the player's helicopter.
int LoadoutLine(LOADLINE *l)
{
    OBJECT *p = g_PlayerState.player;
    int i, j, bay;

    if (!l)
        return 0;
    if (!p)
        return 0;
    if (!_stricmp(l->key, "WPN_20MM")) {
        SetBay(p, 6, atoi(l->value));
        return 0;
    }
    for (i = 0; i < 14; i++) {
        if (!_stricmp(l->key, g_BayNames[i].name)) {
            bay = g_BayNames[i].bay;
            if (bay < 0)
                return 1;
            if (bay >= 6 && bay <= 9)
                HELIOF(p)->flags |= HELI_WINGS;
            if (bay >= 10 && bay <= 13)
                HELIOF(p)->flags |= HELI_WINGS;
            for (j = 0; j < 3; j++) {
                if (!_stricmp(l->value, g_WeaponNames[j].name)) {
                    SetBay(p, g_WeaponNames[j].weapon, bay);
                    return 0;
                }
            }
            return 1;
        }
    }
    return 1;
}

// Puts the wings on or takes them off (keep: the weapons stay in the
// wing bays).
inline int ToggleWings(HELI *h, int keep)
{
    unsigned char *wing;
    int i;

    if (h->flags & HELI_WINGS) {
        h->flags &= ~HELI_WINGS;
        wing = &h->bays[6];
        if (keep) {
            for (i = 6; i < HELI_BAYS; i++)
                h->bays[i] &= 0xf;
        } else
            memset(wing, 0, 8);
        return 0;
    }
    h->flags |= HELI_WINGS;
    return 1;
}

// near: 2 instructions have another register. Retail loads keep into eax
// after the store of the flags (`mov 0xc(%ebp),%eax; test %eax,%eax; lea
// 0x4c(%ecx),%eax; je`); ours has the same sequence with keep in edx. The
// volatile read gives the load after the store (the call of the inline
// ToggleWings loads keep before the store). Tried: the wing pointer set
// in each arm (keep is in eax, but VC6 does not move the lea above the
// je: 82 bytes), a pointer loop (91 bytes), a pointer to the parameter
// (VC6 loads keep before the store again).
// 0x43b030
int SetWings(OBJECT *obj, int keep)
{
    HELI *h = HELIOF(obj);
    unsigned char *wing;
    int i;
    int k;

    if (h->flags & HELI_WINGS) {
        h->flags &= ~HELI_WINGS;
        k = *(int volatile *)&keep;
        wing = &h->bays[6];
        if (k) {
            for (i = 6; i < HELI_BAYS; i++)
                h->bays[i] &= 0xf;
        } else
            memset(wing, 0, 8);
        return 0;
    }
    h->flags |= HELI_WINGS;
    return 1;
}

// 0x43b080: rearms a helicopter: the rounds of the gun and the weapons of
// its bays.
void RearmHeli(OBJECT *obj)
{
    HELI *h = HELIOF(obj);
    int i;

    if (g_9f217c == -1)
        h->rounds = 999;
    else
        h->rounds = 500;
    h->unknown67 = (char)200;
    if (h->flags & HELI_INNER) {
        for (i = 0; i < 6; i++)
            SetBay(obj, h->bays[i] & 0xf, i);
    }
    if (!(h->flags & HELI_WINGS)) {
        for (i = 6; i < HELI_BAYS; i++) {
            if (h->bays[i] & 0xf) {
                ToggleWings(HELIOF(obj), 1);
                break;
            }
        }
        if (!(h->flags & HELI_WINGS))
            return;
    }
    for (i = 6; i < HELI_BAYS; i++)
        SetBay(obj, h->bays[i] & 0xf, i);
}

// 0x43b140: the weapons of the bays for the save record.
void SaveBays(OBJECT *obj, BAYSAVE *s)
{
    int i;
    int *p;

    g_817648 = 1;
    for (i = 0, p = s->bays; i < HELI_BAYS; i++, p++) {
        *p = HELIOF(obj)->bays[i] & 0xf;
        if (!(HELIOF(obj)->flags & HELI_WINGS) && i > 5)
            *p = 0;
    }
}

// 0x43b190: the weapons of the bays from the save record.
int LoadBays(OBJECT *obj, int *bays)
{
    int i, w;

    HELIOF(obj)->flags &= ~HELI_WINGS;
    for (i = 0; i < HELI_BAYS; i++, bays++) {
        w = *bays & 0xf;
        if (w) {
            if (i > 5 && !(HELIOF(obj)->flags & HELI_WINGS))
                HELIOF(obj)->flags |= HELI_WINGS;
            SetBay(obj, w, i);
        } else
            HELIOF(obj)->bays[i] = 0;
    }
    return 1;
}

// 0x43b1f0
void SetHeliFlag10(OBJECT *obj)
{
    HELIOF(obj)->flags |= 0x10;
}

// 0x43b200: the ranges of the sensors of a helicopter (they grow with
// the height).
void HeliRanges(OBJECT *obj)
{
    int range, range2, ground, d;
    unsigned int f;

    range = 300;
    range2 = 300;
    if (HELIOF(obj)->boost) {
        HELIOF(obj)->boost--;
        range = 800;
        range2 = 400;
    }
    f = HELIOF(obj)->flags;
    if (f & HELI_WINGS) {
        range += 150;
        range2 += 150;
    }
    if (f & 0x400) {
        if (f & HELI_WINGS) {
            range += 50;
            range2 += 50;
        } else {
            range += 100;
            range2 += 100;
        }
    }
    if (f & 8) {
        range += 50;
        range2 += 50;
    }
    ground = HeightAt(obj, 0, 0, 0, 0x10000, 0);
    if (g_Sky.water > ground)
        ground = g_Sky.water;
    d = ((obj->pos.z - ground) >> 16) * 4 - 40;
    if (d > 0) {
        if (d > 400)
            d = 400;
        range += d;
    }
    d = ((obj->pos.z >> 16) - 110) * 15;
    if (d > 0) {
        if (d > 400)
            d = 400;
        range += d;
    }
    if (range2 > 1500)
        range2 = 1500;
    if (range > 1500)
        range = 1500;
    OBJ_NEAR(obj) = range2;
    OBJ_FAR(obj) = range;
}

// 0x43b310: the crash of a helicopter.
void HeliCrash(OBJECT *obj)
{
    if (!(obj->flags & 4)) {
        if (Unknown44d360(obj, 0) < obj->pos.z)
            Unknown458090(obj, 1, 0);
        else
            Unknown458090(obj, 0, 0);
        SpawnEffect((DFINT)obj, 0, &obj->pos, g_ArtySound);
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->health = 0;
        if (g_IsHost) {
            Destroyed(obj, 0);
            if (!obj->deathtime)
                obj->deathtime = g_Frame;
        }
        FarpLand(obj);
        CloseWingmanMenu(obj);
        if (obj == g_PlayerState.player)
            ClearFarp();
    }
}

// 0x43b3c0: stops a helicopter and keeps its place.
void StopHeli(OBJECT *obj)
{
    PLACE *old = (PLACE *)((char *)obj + 0x1f4);

    obj->motion[0] = 0;
    obj->motion[1] = 0;
    obj->motion[2] = 0;
    obj->motion[3] = 0;
    obj->motion[4] = 0;
    obj->motion[5] = 0;
    *old = obj->place;
    obj->aim.x = 0;
    obj->aim.y = 0;
    obj->aim.z = 0;
}

// 0x43b400: scrambles a block with a key: a sum to each byte, the bytes
// in the other order (by a flag of the key), and two series of sums.
void Scramble(unsigned char *buf, int len, char *key)
{
    unsigned int seed, r1, r2;
    int n, i, sum, flip;
    unsigned char a, b, t;
    unsigned char *p, *q;

    if (!buf || len < 1)
        return;
    if (!key)
        seed = 0xcb4;
    else {
        n = strlen(key);
        sum = 0;
        for (i = 0; i < n; i++)
            sum += key[i] * key[i] + i;
        seed = sum + n + 0x32;
    }
    r1 = (g_ScrambleMul * seed + 1) & 0xffff;
    r2 = (g_ScrambleMul * r1 + 1) & 0xffff;
    g_ScrambleSeed = (g_ScrambleMul * r2 + 1) & 0xffff;
    a = (unsigned char)r1;
    b = (unsigned char)r2;
    flip = g_ScrambleSeed & 1;
#ifdef DFSRC_MODERN
    n = key ? strlen(key) : 0;  // retail: strlen(0) (RETAIL_BUGS.md)
#else
    n = strlen(key);
#endif
    if (n > 0) {
        for (i = 0; i < len; i++)
            buf[i] += key[i % n];
    }
    if (flip) {
        p = buf;
        q = buf + len - 1;
        for (i = len >> 1; i > 0; i--) {
            t = *p;
            *p++ = *q;
            *q-- = t;
        }
    }
    for (i = 0; i < len; i++) {
        buf[i] += a + i;
        a += b;
    }
    for (p = buf, i = len; i > 0; i--) {
        g_ScrambleSeed = (g_ScrambleMul * g_ScrambleSeed + 1) & 0xffff;
        *p++ += (unsigned char)g_ScrambleSeed;
    }
}

}
