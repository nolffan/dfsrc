// helicopter.cpp -- the helicopters of the player (the Comanche flight
// model COMA_*, the rotor sound loops), their weapon bays and loadout
// (BAY_L1..BAY_R3, WPN_HYDRA70, WPN_Hellfire, WPN_Stinger, WPN_20MM),
// the ranges of their sensors, their crash, and the scramble of a block.
// Reconstructed for dfsrc from dfbhd.exe (0x435e60..0x43b560). The name
// of the file is ours. Written so far: the small functions of the flight
// model (0x4364d0, 0x436d80, 0x4380c0, 0x43a960, 0x43aa70) and
// 0x43ac90..0x43b560.

#include <string.h>
#include <stdlib.h>
#include "object.h"
#include "vehicle.h"
#include "game.h"
#include "world.h"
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
void SpawnEffect(int a, int b, VECTOR *pos, int sound);      // 0x55c0e0
}

struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern MSGBUF g_Msg;                                         // 0x71e0b8
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0
extern int g_SendFlags;                                         // 0x9e4798
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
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
extern int g_TargetKind;                                     // 0x96c6f4
extern OBJECT *g_Targets[8];                                 // 0x96c6fc
extern int g_LastTarget;                                     // 0x96c6f8
extern OBJECT *g_LastTargets[8];                             // 0x96c71c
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
void HeliGunPlace(OBJECT *obj, int bay, MATRIX *m, PLACE *pl, int a, int *target); // 0x4364f0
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
void HeliGunPlace(OBJECT *obj, int bay, MATRIX *m, PLACE *pl, int a, int *target)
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
        int target;                             // one block: not in the slot of obj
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
// do not change them), and the operand order of two compares.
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
void QueueRadio(OBJECT *obj, int sound);                     // 0x4be3f0
void PlaySoundDelayed(int sound, VECTOR *pos, OBJECT *src);  // 0x4be660 (dbf.cpp)
extern "C++" int g_9f3710;                                  // 0x9f3710 (gameloop.cpp)
extern "C++" int g_Snd_CMNCHE_BAY_OPEN;                            // 0xa01ff0 (dbf.cpp)
extern "C++" int g_Snd_CMNCHE_BAY_CLOSE;                           // 0xa01ff4
extern "C++" int g_Snd_CMNCHE_GEAR_DOWN;                           // 0xa01ff8
extern "C++" int g_Snd_CMNCHE_GEAR_UP;                             // 0xa01ffc
extern "C++" int g_Snd_OCV_GEARUP;                                 // 0xa02034
extern "C++" int g_Snd_OCV_GEARDOWN;                               // 0xa02038
extern "C++" int g_Snd_OCV_BAYOPEN;                                // 0xa02040
extern "C++" int g_Snd_OCV_BAYCLOSED;                              // 0xa02044
#define g_GearMove (g_FFState.gearmove)                      // 0x817680: 1 down, -1 up
#define g_GearDone (g_FFState.geardone)                      // 0x817681
#define g_BayMove (g_FFState.baymove)                        // 0x81767e: 1 open, -1 closed
#define g_BayDone (g_FFState.baydone)                        // 0x81767f

#define ROTOR_MAX 0x11c71c60                                 // the full speed of the rotor

// near: retail adds and masks the two fields of the first branch in
// memory; ours loads both, then stores both.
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
extern struct SVRPLAYER *g_SendPlayer;                       // 0x9e479c
extern short g_96c770;                                       // 0x96c770 (player.cpp's .bss; not defined yet)
extern OBJECT *g_Objects;                                    // 0x715900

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
    if (g_Replay) \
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
    if (g_Replay)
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
    if (!g_Replay)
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
            if (!g_Replay || !from)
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
            if (!g_Replay || !from)
                return 0;
            g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 2);
            break;
        case 3:
            h = HIOGET(io, short);
            s = HIOGET(io, short);
            obj->health = h;
            OBJ_FIELD(obj, short, 0x1ee) = s;
            if (!g_Replay || !from)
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
            if (!g_Replay || !from)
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
        obj->motion[4] -= 0x100000;
        HELIOF(obj)->flags &= ~0x10;
    } else if (g_Replay && obj->health <= 0)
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

// 0x4380c0: moves *v by step to the value to and keeps it between min and
// max. Returns -1 when it was kept, 1 when it reached to, else 0.
// near: retail tests reached and returns 1 or 0 with branches; ours uses
// setne.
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
// near: 36 bytes short; retail keeps obj in esi from the start and the
// old target in edi and in the slot of obj.
void HeliNextTarget(OBJECT *obj)
{
    OBJECT *old;
    OBJECT *t;
    SCAN scan;

    if (!(g_Replay ? g_SvrAirCfg[6] : g_AirCfg[6]))
        return;
    old = g_PlayerState.player->info->target;
    g_LastTargets[g_LastTarget] = old;
    if (++g_LastTarget == 3)
        g_LastTarget = 0;
    HeliAimPoint(g_PlayerState.player, 1, 1);
    scan.self = g_PlayerState.player;
    scan.fov2 = 0x15555540;
    scan.fov1 = 0x15555540;
    scan.fov4 = 0x15555540;
    scan.place = &g_HeliEyePlace;
    scan.range2 = 0x7d00000;
    scan.range1 = 0x7d00000;
    scan.range10 = 0xc80000;
    scan.side = g_PlayerState.player->side;
    scan.kind = g_TargetKind;
    scan.flags = 0xf7;
    if (g_9f2170 && scan.kind != 4)
        scan.flags = 0xff;
    t = ScanTargets(&scan, g_Targets, 8);
    if (t) {
        switch (g_TargetKind) {
        case 4:
            t = PickUnused(g_PlayerState.player->info->target, 3, g_Targets, g_LastTargets, 3);
            break;
        case 6:
            break;
        default:
            t = PickUnused(g_PlayerState.player->info->target, 8, g_Targets, g_LastTargets, 3);
            break;
        }
        g_PlayerState.player->info->target = t;
        OBJ_FIELD(obj, int, 0x1ac) = 0;
    } else {
        g_PlayerState.player->info->target = 0;
        memset(g_LastTargets, 0, sizeof(g_LastTargets));
    }
    if (!g_Multiplayer)
        return;
    if (g_PlayerState.player->info->target == old)
        return;
    if (g_Replay) {
        g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 1);
        if (g_ServerMsg.len > 0) {
            g_SendFlags = 0xc;
            ServerSend(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
        }
    } else if (g_9f2194 && obj == g_PlayerState.player) {
        g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 1);
        if (g_Msg.len > 0)
            NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
    }
}

// 0x43ac90: clears the kills of an object and tells it to the others.
void ClearKills(OBJECT *obj)
{
    int old;

    old = obj->info->time;
    obj->info->time = 0;
    if (obj == g_PlayerState.player)
        memset(g_LastTargets, 0, sizeof(g_LastTargets));
    if (g_Multiplayer && old != obj->info->time) {
        if (g_Replay) {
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

// 0x43ad70: empties the bays.
void ClearBays(OBJECT *obj)
{
    memset(HELIOF(obj)->bays, 0, HELI_BAYS);
}

// 0x43ad90: the first empty bay (-1: none). The second search is the
// same as the first.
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

// 0x43b030
int SetWings(OBJECT *obj, int keep)
{
    return ToggleWings(HELIOF(obj), keep);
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
                ToggleWings(h, 1);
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
        SpawnEffect((int)obj, 0, &obj->pos, g_ArtySound);
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->health = 0;
        if (g_Replay) {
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
    obj->motion[0] = 0;
    obj->motion[1] = 0;
    obj->motion[2] = 0;
    obj->motion[3] = 0;
    obj->motion[4] = 0;
    obj->motion[5] = 0;
    *(PLACE *)((char *)obj + 0x1f4) = obj->place;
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
    n = strlen(key);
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
