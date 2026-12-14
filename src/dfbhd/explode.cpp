// explode.cpp -- the explosions and the effects of the deaths (FX00/FX01,
// DEAD, Effect_BoatExp_OilFire, Effect_FireballOnly, Effect_ShockWaterBrdg),
// the debris, the objects that carry others.
// Reconstructed for dfsrc from dfbhd.exe (0x455050..0x45c2b0).

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "client.h"
#include "sky.h"

// A piece of debris.
// The kind of a piece of debris: its effects and sounds.
struct DEBRISDEF {
    char name[0x10];
    float speed;                                // +0x10
    float spread;                               // +0x14, the part of the direction of the hit
    float spinmin;                              // +0x18
    float spinmax;                              // +0x1c
    float chance;                               // +0x20, 1: always
    unsigned char bounces;                      // +0x24
    char unknown25[0x28 - 0x25];
    float bounce;                               // +0x28, the part of the speed z after a bounce
    int *effect;                                // +0x2c, the trail
    char unknown30[0x34 - 0x30];
    int *bouncefx;                              // +0x34, the effect of a bounce
    void **bouncesnd;                           // +0x38, the sound of a bounce
    int *splashfx;                              // +0x3c, the effect where it enters the water
    void **splashsnd;                           // +0x40, the sound of it
    int *landfx;                                // +0x44, the effect where it stops
    void **landsnd;                             // +0x48, the sound of it
    unsigned char flags;                        // +0x4c, for DEBRIS +0x77
    char unknown4d[0x50 - 0x4d];
};

// A piece of debris (0xb4 bytes).
struct DEBRIS {
    int unknown00;                              // +0x00
    VECTOR pos;                                 // +0x04
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
    VECTOR vel;                                 // +0x1c
    unsigned int unknown28;                     // +0x28, a turn
    unsigned int unknown2c;                     // +0x2c, a turn
    char unknown30[0x74 - 0x30];
    signed char part;                           // +0x74, the part of the model
    signed char bounces;                        // +0x75, the bounces that are left
    char unknown76;
    unsigned char flags;                        // +0x77, 1: it stays where it stops
    char unknown78[0x7c - 0x78];
    unsigned int hidden;                        // +0x7c, the parts that it does not draw
    int unknown80;                              // +0x80
    int radius;                                 // +0x84
    float scale;                                // +0x88
    EFFECT *effect;                             // +0x8c, the trail
    char unknown90[0xa8 - 0x90];
    DEBRISDEF *def;                             // +0xa8
    void (*fn)(DEBRIS *d);                      // +0xac, the update
    char unknownb0[0xb4 - 0xb0];
};

struct AMMODEF;
extern AMMODEF *g_KzOrganicBlast;                            // 0xa0534c (weapon.cpp)
#define g_a0534c ((void *)g_KzOrganicBlast)
extern void *g_a0208c;                                       // 0xa0208c, a sound
extern void *g_a0209c;                                       // 0xa0209c, a sound
extern void *g_a020a0;                                       // 0xa020a0, a sound
extern void *g_a020a4;                                       // 0xa020a4, a sound
extern void *g_a020ac;                                       // 0xa020ac, a sound
struct AMMODEF;
extern AMMODEF *g_KzMItemBlast;                              // 0xa11490 (weapon.cpp)
extern int g_e91e2c;                                         // 0xe91e2c, an effect
extern int g_e91de0;                                         // 0xe91de0, an effect
extern int g_e91df0;                                         // 0xe91df0, an effect
extern int g_e91df4;                                         // 0xe91df4, an effect
extern int g_e91e20;                                         // 0xe91e20, an effect
extern int g_e91e70;                                         // 0xe91e70, an effect
extern int g_e91e7c;                                         // 0xe91e7c, an effect
extern int g_e91e80;                                         // 0xe91e80, an effect
extern int g_Frame;                                          // 0x9f374c
// The death effect of a kind of object (0x10 bytes).
struct DEATHFX {
    unsigned int kind;                          // +0x00, OBJDEF+0x166
    unsigned int flags;                         // +0x04, for OBJECT+0x20
    DFINT arg;                                    // +0x08
    void (*fn)(OBJECT *obj, DFINT a, int b);      // +0x0c
};

extern MSGBUF g_ServerMsg;                                   // 0x9e47b0
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)
#define g_9e4798 g_SendFlags
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_b5bb94 (g_CtrlRegs[40])                            // 0xb5bb94
#define g_b5bba8 (g_CtrlRegs[45])                            // 0xb5bba8
#define g_b5bbac (g_CtrlRegs[46])                            // 0xb5bbac
#define g_b5bbc0 (*(unsigned int *)&g_CtrlRegs[51])          // 0xb5bbc0
#define g_b5bbc4 (*(unsigned int *)&g_CtrlRegs[52])          // 0xb5bbc4
#define g_b5bbdc (g_CtrlRegs[58])                            // 0xb5bbdc
#define g_b5bbe0 (*(unsigned int *)&g_CtrlRegs[59])          // 0xb5bbe0

extern "C" {
void AddHole(void *list, VECTOR *pos, OBJECT *obj, int a, int b, int c, int d, int e); // 0x492c50
void ObjectLight(OBJECT *obj);                               // 0x4679b0
void BreakVehicle(OBJECT *obj, DFINT a, int b);                // 0x45b790
float NormalizeVec(float *out, float *v);                    // 0x5271f0 (render.cpp)
int RandomC(void);                                           // 0x55e7d0 (fixmath.cpp)
struct DEBRISDEF *GetHullType(int i);                        // 0x4f3840 (hull.cpp)
struct DEBRIS *NewHull(void);                                // 0x4f39e0 (hull.cpp)
int AddLight(VECTOR *pos, int radius, int color, int mode, int time); // 0x50ca40
void SetLightFlags(int id, int set, int mask);               // 0x50cc40
void UpdateDebris(struct DEBRIS *d);                         // 0x4594e0
void ClearMineField(OBJECT *obj);                             // 0x4d5530
void StartDeathEffects(OBJECT *obj, int b);                  // 0x45bdb0
int GroundHeight(int x, int y);                              // 0x5409a0
void AddPointHoles(void *list, OBJECT *obj, MODEL *model, char *name, int a, int b, int c, int d); // 0x492ae0 (glass.cpp)
void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240
int SpawnPointEffectsN(OBJECT *obj, MODEL *model, char *point, char *name, EFFECT **out, int max); // 0x55d020 (ptlfiles.cpp)
void SetEffectCallback(EFFECT *effect, DFINT fn, WEAPON *data); // 0x55c180 (ptlfiles.cpp)
int BuildCoded(char *buf, int size, OBJECT *obj, int a);  // 0x49e130
void ServerSend(int type, int a, int b, void *buf, int len); // 0x49fcd0
void GroundVehicleUpdate(OBJECT *obj);                       // 0x455050
void MoveDeathEffects(OBJECT *obj);                          // 0x45b420
int ModelPoint(OBJECT *obj, MODEL *model, char *name, VECTOR *out, int n); // 0x4f42f0
void MoveParticle(EFFECT *effect, VECTOR *pos, int a);       // 0x55ce20
int RandomD(void);                                           // 0x55e870 (fixmath.cpp)
void StopObjectMove(OBJECT *obj);                            // 0x45b370
void RemoveHullSounds(OBJECT *owner);                        // 0x4f38c0
EFFECT *SpawnNamedEffect(OBJECT *owner, struct EFFECTPARAMS *params, int x, int y, int z, char *name); // 0x55c130
void StopEffect(EFFECT *effect);                             // 0x55d190
void PlaySoundDelayed(void *sound, VECTOR *pos, OBJECT *src); // 0x4be660
int RandomRange(float min, float max);                       // 0x4f3e10
EFFECT *SpawnEffect(OBJECT *owner, struct EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0
void FallMove(OBJECT *obj, int event, int arg);              // 0x457ea0
int GroundTilt(OBJECT *obj, int *pitch, int *roll, int all); // 0x480090 (bms.cpp)
void MapCrater(int x, int y, int n);                     // 0x5432e0
void Unknown458090(OBJECT *obj, int fall, int b);            // 0x458090
}

// The death effects of the objects by their kind (OBJDEF+0x166): the
// flags for OBJECT+0x20, the argument (a function) and the function.
// A kind 0 ends the table (its function is the default one).
extern "C" {
void VehFallObject(OBJECT *obj);                             // 0x459760
void VehSinkObject(OBJECT *obj);                             // 0x459920
void ShipSinkObject(OBJECT *obj);                            // 0x459b40
void ShipBurnSink(OBJECT *obj);                              // 0x459f90
void ShipBurnObject(OBJECT *obj);                            // 0x45a870
void DeathSink(OBJECT *obj, DFINT fn, int b);                  // 0x45b0c0
}

void DeathFireball(OBJECT *obj, DFINT fn, int b);              // 0x45acf0
void DeathFall(OBJECT *obj, DFINT fn, int b);                  // 0x45ae00
void DeathShipFire(OBJECT *obj, DFINT fn, int b);              // 0x45aed0
void Explode45b330(OBJECT *obj, DFINT a, int b);               // 0x45b330
void DeathBridge(OBJECT *obj, DFINT a, int b);                 // 0x45b600

DEATHFX g_DeathFx[] = {                                      // 0x626b58
    { 5, 0x4, (DFINT)VehSinkObject, DeathFireball },
    { 6, 0xc, (DFINT)ShipSinkObject, DeathFall },
    { 7, 0xc, (DFINT)ShipBurnSink, DeathShipFire },
    { 8, 0xc, (DFINT)ShipBurnObject, DeathSink },
    { 1, 0xc, (DFINT)VehFallObject, Explode45b330 },
    { 2, 0xc, (DFINT)VehFallObject, Explode45b330 },
    { 10, 0xc, (DFINT)VehFallObject, Explode45b330 },
    { 11, 0xc, 0, DeathBridge },
    { 3, 0xc, (DFINT)FallMove, Explode45b330 },
    { 0, 0xc, 0, BreakVehicle },
};
// 0x626bf8..0x626c08: 0 (the end of the table or another global), then
// the literals of this file.

extern "C++" void VehicleBob(OBJECT *obj);                  // 0x44c910 (attach.cpp)
extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
void MatrixColumn0(MATRIX *m, VECTOR *v);                    // 0x560310 (fixmath.cpp)
void PointEffects(OBJECT *obj, MODEL *model, char *name, int particle); // 0x454eb0 (rockets.cpp)
void PointAhead(VECTOR *out, PLACE *place, DFINT dist);        // 0x560340 (fixmath.cpp)
void PlayDialogSound(OBJECT *obj, DFINT sound, VECTOR *pos, int, int, int, int, int *handle); // 0x4bd9b0
}
extern int g_Unknowna0224c;                                  // 0xa0224c
#ifndef RAD2ANGLE
#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi
#endif

extern int g_Effect_snowmobilewake;                          // 0xe91dcc (ptlfiles.cpp)
extern int g_Effect_DirtWake;                                // 0xe91dd0 (ptlfiles.cpp)
extern int g_7c72ac;                                         // 0x7c72ac (client.cpp)
extern DFINT g_Snd_TIRE_SKID;                                  // 0xa0211c (dbf.cpp)
extern "C" int HeightAt(OBJECT *obj, int dx, int dy, int up, int len, int all); // 0x47fd80 (bms.cpp)
extern "C" void PlaceMatrix(MATRIX *m, PLACE *place);        // 0x55eee0 (fixmath.cpp)

#define GV(type, off) OBJ_FIELD(obj, type, off)

// 0x455050: the update of a ground vehicle (a car, a truck): a client
// moves it to the place from the server; the server drives it: the turn
// to its heading, the speed (VEHAI+0x21c) on its axis, the tilt on the
// heights of its four corners, its fall to the ground, the push of the
// other vehicles near it, the move on its carrier, the wakes "FX00" and
// "FX01", the sound of the tires in a fast turn and the engine sound.
// near: the registers and the stack slots. Retail has 8 scalar slots
// (-0x4..-0x20: s at -0x4, ai at -0x8), then axis (-0x2c), then pos and m
// on one area (-0x38 and -0x40: locals of their blocks), then mat
// (-0x80); it keeps ai in esi and &obj->pos in edi in the server part,
// and uses the home slot of obj for vol2, for co and for the operand of
// FixedMul. Ours has 9 scalar slots in two groups, ai in edi and the
// position in esi. Wave 6 corrected the source from retail's code: the
// order of the two abs() before Distance, "if (sp > 0x100)" with the
// copy of +0x178 to +0x1a8 after the test of the sound (two places), the
// limits of the volumes (see docs/RETAIL_BUGS.md), the turn before its
// limit, FixedMul with +0x160 read again, the product by -12 as two
// shifts, FixedMul22 with the constant first, m and pos in their blocks.
// Not tried: other scopes for the scalar locals (which ones retail
// declares in the inner blocks).
void GroundVehicleUpdate(OBJECT *obj)
{
    VEHAI *ai;
    OBJECT *o;
    OBJECT *c;
    unsigned int sp;
    int vol;
    int vol2;
    int turn;
    int max;
    int s;
    int co;
    int fx;
    int fy;
    int bx;
    int by;
    int h1, h2, h3, h4;
    int low;
    int z;
    int d;
    int r;
    int i;
    int adx;
    int ady;
    int adz;
    int a;
    int dz;
    VECTOR axis;
    MATRIX mat;

    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (ai->laststate == 0x18)
        return;
    VehicleBob(obj);
    if (!g_IsHost) {
        if (obj->flags & 4)
            return;
        ai->place.pos.x += obj->motion[0];
        ai->place.pos.y += obj->motion[1];
        ai->place.pos.z += obj->motion[2];
        obj->pos.x += (ai->place.pos.x - obj->pos.x) >> 4;
        obj->pos.y += (ai->place.pos.y - obj->pos.y) >> 4;
        obj->pos.z += (ai->place.pos.z - obj->pos.z) >> 4;
        obj->roll += (ai->place.angle.z - obj->roll) >> 4;
        obj->yaw += (ai->place.angle.x - obj->yaw) >> 4;
        obj->pitch += (ai->place.angle.y - obj->pitch) >> 4;
        OBJ_FIELD(ai, int, 0x1e0) += (OBJ_FIELD(ai, int, 0x1f8) - OBJ_FIELD(ai, int, 0x1e0)) >> 4;
        OBJ_FIELD(ai, int, 0x1dc) += (OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc)) >> 4;
        adx = abs(obj->motion[0]);
        ady = abs(obj->motion[1]);
        sp = Distance(adx, ady, 0);
        if (sp > 0x1000 && !(g_Frame & 3)) {
            PointEffects(obj, obj->model, "FX00", g_Effect_snowmobilewake);
            PointEffects(obj, obj->model, "FX01", g_Effect_DirtWake);
        }
        if (sp > 0x100) {
            GV(int, 0x178) = g_7c72ac;
            GV(int, 0x18c) += sp * 0x2000;
            if (GV(unsigned int, 0x178) > 0x71c71c0 && GV(int, 0x1a8) <= 0x71c71c0 &&
                abs((int)sp) > 0x1800 && (OBJ_FIELD(obj->def, int, 0x34) & 0x800))
                PlaySoundDelayed((void *)g_Snd_TIRE_SKID, &obj->pos, obj);
            GV(int, 0x1a8) = GV(int, 0x178);
        } else {
            GV(int, 0x178) = 0;
            GV(int, 0x1a8) = 0;
        }
        if (!g_Unknowna0224c || (obj->flags & 4) || !sp)
            return;
        VECTOR pos;

        vol2 = sp * 8;
        vol = sp * 16;
        if (vol > 0xffff)
            vol = 0xffff;
        else if (vol < 0x8000)
            vol = 0x8000;
        // Retail bug: the limit of the second volume is put in the first.
        if (vol2 > 0x10000)
#ifdef DFSRC_MODERN
            vol2 = 0x10000;
#else
            vol = 0x10000;
#endif
        if (vol2 < 0x4000)
            vol2 = 0x4000;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol2, vol, obj->motion);
        return;
    }
    if (ai->laststate == 0x17)
        return;
    if (ai->unknown21c) {
        turn = (ai->unknown20c - obj->yaw + 0x20) >> 6;
        max = OBJ_FIELD(ai->def, int, 200);
        if (turn > max)
            turn = max;
        if (turn < -max)
            turn = -max;
        obj->motion[3] = turn;
    } else
        obj->motion[3] = 0;
    obj->yaw += obj->motion[3];
    sp = (obj->pos.y + obj->pos.x) * 0x4000;
    GV(int, 0x80) += ((int)(sp ^ 0x16968000) >> 15) + (obj->motion[3] >> 3);
    GV(int, 0x7c) += (int)(sp ^ 0x29690000) >> 15;
    PlaceMatrix(&mat, &obj->place);
    if (ai->unknown21c > 0x1000 && !(g_Frame & 3)) {
        PointEffects(obj, obj->model, "FX00", g_Effect_snowmobilewake);
        PointEffects(obj, obj->model, "FX01", g_Effect_DirtWake);
    }
    GV(int, 0x164) = (ai->unknown21c - GV(int, 0x160) + 0x20) >> 6;
    if (GV(int, 0x164) > 0x80)
        GV(int, 0x164) = 0x80;
    GV(int, 0x160) += GV(int, 0x164);
    if (abs(GV(int, 0x160)) < 0x30)
        GV(int, 0x160) = 0;
    if (!GV(int, 0x164))
        GV(int, 0x160) = ai->unknown21c;
    MatrixColumn0(&mat, &axis);
    obj->motion[0] = FixedMul(axis.x, GV(int, 0x160));
    obj->motion[1] = FixedMul(axis.y, GV(int, 0x160));
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    GV(int, 0x18c) += GV(int, 0x160) * 0x2000;
    GV(int, 0x178) = -((obj->motion[3] << 2) + (obj->motion[3] << 3));
    if (GV(unsigned int, 0x178) > 0x71c71c0 && GV(int, 0x1a8) <= 0x71c71c0 &&
        abs(GV(int, 0x160)) > 0x1800 && (OBJ_FIELD(obj->def, int, 0x34) & 0x800))
        PlaySoundDelayed((void *)g_Snd_TIRE_SKID, &obj->pos, obj);
    GV(int, 0x1a8) = GV(int, 0x178);
    if (!((g_Frame + (int)obj) & 3)) {
        SinCos(obj->yaw, &s, &co);
        fx = FixedMul22(0x2c000, s);
        fy = FixedMul22(0x2c000, co);
        by = fy >> 2;
        bx = fx >> 2;
        h1 = HeightAt(obj, fy - bx, by + fx, 0x10000, 0x10000, 0);
        h2 = HeightAt(obj, -(bx + fy), by - fx, 0x10000, 0x10000, 0);
        h3 = HeightAt(obj, bx + fy, fx - by, 0x10000, 0x10000, 0);
        h4 = HeightAt(obj, bx - fy, -(by + fx), 0x10000, 0x10000, 0);
        i = 1;
        low = h1;
        if (h2 < low) {
            i = 2;
            low = h2;
        }
        if (h3 < low) {
            i = 3;
            low = h3;
        }
        if (h4 < low) {
            d = h1 - h2;
            i = 4;
        } else if (i == 1 || i == 2)
            d = h3 - h4;
        else
            d = h1 - h2;
        if (d > 0x50000)
            d = 0x50000;
        else if (d < -0x50000)
            d = -0x50000;
        GV(int, 0x7c) += (d * 0x800 - obj->pitch + 4) >> 2;
        if (i == 1 || i == 3)
            d = h2 - h4;
        else
            d = h1 - h3;
        if (d > 0x14000)
            d = 0x14000;
        else if (d < -0x14000)
            d = -0x14000;
        GV(int, 0x80) += (d * 0x2000 - obj->roll + 4) >> 2;
        if (GV(int, 0x80) < -0x1000000)
            GV(int, 0x80) = -0x1000000;
        if (GV(int, 0x80) > 0x1000000)
            GV(int, 0x80) = 0x1000000;
        if (GV(int, 0x7c) < -0x1000000)
            GV(int, 0x7c) = -0x1000000;
        if (GV(int, 0x7c) > 0x1000000)
            GV(int, 0x7c) = 0x1000000;
        z = h1;
        switch (i) {
        case 1:
            z = (h4 + h3 + h2) / 3;
            break;
        case 2:
            z = (h4 + h3 + h1) / 3;
            break;
        case 3:
            z = (h2 + h4 + h1) / 3;
            break;
        case 4:
            z = (h2 + h3 + h1) / 3;
            break;
        }
        dz = (z - obj->pos.z + 2) >> 2;
        if (dz < -0xa70)
            dz = -0xa70;
        obj->motion[2] += dz;
        if (obj->motion[2] > 0x7d4)
            obj->motion[2] = 0x7d4;
        if (obj->pos.z < z - 0x3000)
            obj->pos.z = z - 0x3000;
        if (obj->pos.z < z && obj->motion[2] < -0x1e00) {
            VEHMSG m;

            obj->pos.z = z;
            m.type = 4;
            m.vehicle = (short)(ai - g_VehAIs);
            m.unknown04 = 0;
            *(int *)&m.unknown08 = 0;
            AddVehMsg(&m);
        }
        SinCos(obj->motion[3] << 4, &s, &co);
        GV(int, 0x160) = FixedMul22(GV(int, 0x160), co);
        SinCos(obj->pitch, &s, &co);
        GV(int, 0x160) = FixedMul22(GV(int, 0x160), co);
    }
    obj->pos.z += obj->motion[2];
    obj->pitch += GV(int, 0x7c);
    obj->roll += GV(int, 0x80);
    if (obj->pitch > 0x28000000)
        obj->pitch = 0x28000000;
    if (obj->pitch < -0x28000000)
        obj->pitch = -0x28000000;
    if (obj->roll > 0x28000000)
        obj->roll = 0x28000000;
    if (obj->roll < -0x28000000)
        obj->roll = -0x28000000;
    obj->motion[2] = (obj->motion[2] * 0xf9 + 0x80) >> 8;
    GV(int, 0x80) = (GV(int, 0x80) >> 8) * 0xf2;
    GV(int, 0x7c) = (GV(int, 0x7c) >> 8) * 0xf2;
    if (!(obj->flags & 4) && !((g_Frame - 2 + (int)obj) & 3) && GV(int, 0x160)) {
        r = obj->radius;
        for (i = 0, o = g_ObjectsB; i < g_NumObjectsB; i++, o++) {
            if (!o->used)
                continue;
            fx = obj->pos.x - o->pos.x;
            d = o->radius + r;
            adx = abs(fx);
            if (adx > d)
                continue;
            fy = obj->pos.y - o->pos.y;
            ady = abs(fy);
            if (ady > d || o == obj || o->carrier == obj || obj->carrier == o)
                continue;
            adz = abs((obj->pos.z - o->pos.z) * 2);
            if (adz > d)
                continue;
            dz = Distance(adx, ady, adz);
            if (dz > d)
                continue;
            a = (int)(atan2((double)fy, (double)fx) * RAD2ANGLE);
            SinCos(o->yaw - a, &s, &co);
            h1 = o->radius >> 1;
            h2 = abs(co);
            SinCos(obj->yaw - a, &s, &co);
            h3 = r >> 1;
            h4 = (o->radius >> 1) + FixedMul22(h2, h1) + h3 + FixedMul22(abs(co), h3);
            if (dz <= h4) {
                dz = (h4 - dz) >> 4;
                SinCos(a, &s, &co);
                obj->pos.x += FixedMul22(co, dz);
                obj->pos.y += FixedMul22(s, dz);
            }
        }
    }
    c = obj->carrier;
    if (c) {
        a = c->yaw - OBJ_FIELD(c, int, 0x60);
        obj->pos.x += c->pos.x - OBJ_FIELD(c, int, 0x54);
        obj->pos.y += c->pos.y - OBJ_FIELD(c, int, 0x58);
        obj->pos.z += c->pos.z - OBJ_FIELD(c, int, 0x5c);
        if (a) {
            fx = obj->pos.x - c->pos.x;
            fy = obj->pos.y - c->pos.y;
            SinCos2(a, &s, &co);
            obj->pos.x = c->pos.x - FixedMul22(s, fy) + FixedMul22(co, fx);
            obj->pos.y = c->pos.y + FixedMul22(co, fy) + FixedMul22(s, fx);
            obj->yaw += a;
        }
    }
    d = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
    if (abs(d) < 0x2108421)
        OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
    else if (d > 0)
        OBJ_FIELD(ai, int, 0x1dc) += 0x2108421;
    else
        OBJ_FIELD(ai, int, 0x1dc) -= 0x2108421;
    if (!g_Unknowna0224c || (obj->flags & 4) || !GV(int, 0x160))
        return;
    VECTOR pos;

    vol = GV(int, 0x160) * 8;
    if (vol > 0xffff)
        vol = 0xffff;
    vol2 = vol * 2;
    if (vol2 > 0xffff)
        vol2 = 0xffff;
    PointAhead(&pos, &obj->place, obj->radius / 2);
    PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol2, obj->motion);
}

// 0x455c30
void Call455050(OBJECT *obj)
{
    GroundVehicleUpdate(obj);
}

// 0x457390: near: register allocation (retail keeps ai in eax, ours in
// edx; early returns, ai in an inner block and a local for the target do not
// change it; in wave 2: ai from a ternary, obj reused for ai). The place
// and the object of the target of a vehicle.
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
            if (g_IsHost && g_Multiplayer) {
                g_ServerMsg.len = BuildCoded(g_ServerMsg.data, 0x400, obj, 1);
                if (g_ServerMsg.len > 0) {
                    g_9e4798 = 0xc;
                    ServerSend(0x12, 1, 0x50, g_ServerMsg.data, g_ServerMsg.len);
                }
            }
        }
    }
}

// Blocks of the AI of a vehicle that its record copies.
struct BLOCK18 {
    int v[6];
};
struct BLOCK20 {
    int v[8];
};
struct BLOCK30 {
    int v[12];
};

extern "C" {
DFINT ObjectNumber(OBJECT *obj);                               // 0x46e270 (mapfile.cpp)
void SaveVehicleAI(char *rec, OBJECT *obj);
}

// 0x4574b0: the AI of the vehicle obj (+0x34) to its record of a saved
// game (the objects as their numbers).
void SaveVehicleAI(char *rec, OBJECT *obj)
{
    char *ai;

    ai = OBJ_FIELD(obj, char *, 0x34);
    OBJ_FIELD(rec, int, 0x1e4) = OBJ_FIELD(ai, int, 0x18);
    OBJ_FIELD(rec, int, 0x1dc) = OBJ_FIELD(ai, int, 0x10);
    OBJ_FIELD(rec, int, 0x1e0) = OBJ_FIELD(ai, int, 0x14);
    OBJ_FIELD(rec, int, 0x1e8) = OBJ_FIELD(ai, int, 0x1c);
    OBJ_FIELD(rec, int, 0x1ec) = OBJ_FIELD(ai, int, 0x20);
    OBJ_FIELD(rec, int, 0x1f0) = OBJ_FIELD(ai, int, 0x24);
    OBJ_FIELD(rec, int, 0x1f4) = OBJ_FIELD(ai, int, 0x28);
    OBJ_FIELD(rec, int, 0x1fc) = OBJ_FIELD(ai, int, 0x30);
    OBJ_FIELD(rec, int, 0x200) = OBJ_FIELD(ai, int, 0x34);
    OBJ_FIELD(rec, BLOCK30, 0x204) = OBJ_FIELD(ai, BLOCK30, 0x38);
    OBJ_FIELD(rec, BLOCK30, 0x234) = OBJ_FIELD(ai, BLOCK30, 0x68);
    OBJ_FIELD(rec, int, 0x270) = OBJ_FIELD(ai, int, 0xa4);
    OBJ_FIELD(rec, int, 0x274) = OBJ_FIELD(ai, int, 0xa8);
    OBJ_FIELD(rec, int, 0x278) = OBJ_FIELD(ai, int, 0xac);
    OBJ_FIELD(rec, int, 0x27c) = OBJ_FIELD(ai, int, 0xb0);
    OBJ_FIELD(rec, int, 0x280) = OBJ_FIELD(ai, int, 0xb4);
    OBJ_FIELD(rec, int, 0x284) = OBJ_FIELD(ai, int, 0xb8);
    OBJ_FIELD(rec, int, 0x288) = OBJ_FIELD(ai, int, 0xbc);
    OBJ_FIELD(rec, int, 0x28c) = OBJ_FIELD(ai, int, 0xc0);
    OBJ_FIELD(rec, int, 0x290) = OBJ_FIELD(ai, int, 0xc4);
    OBJ_FIELD(rec, int, 0x294) = OBJ_FIELD(ai, int, 0xc8);
    OBJ_FIELD(rec, int, 0x298) = OBJ_FIELD(ai, int, 0xcc);
    OBJ_FIELD(rec, int, 0x29c) = OBJ_FIELD(ai, int, 0xd0);
    OBJ_FIELD(rec, int, 0x2a0) = OBJ_FIELD(ai, int, 0xd4);
    OBJ_FIELD(rec, int, 0x378) = OBJ_FIELD(ai, int, 0x1ac);
    OBJ_FIELD(rec, int, 0x37c) = OBJ_FIELD(ai, int, 0x1b0);
    OBJ_FIELD(rec, int, 0x380) = OBJ_FIELD(ai, int, 0x1b4);
    OBJ_FIELD(rec, BLOCK18, 0x39c) = OBJ_FIELD(ai, BLOCK18, 0x1d0);
    OBJ_FIELD(rec, BLOCK18, 0x3b4) = OBJ_FIELD(ai, BLOCK18, 0x1e8);
    OBJ_FIELD(rec, BLOCK18, 0x3cc) = OBJ_FIELD(ai, BLOCK18, 0x200);
    OBJ_FIELD(rec, int, 0x3e4) = OBJ_FIELD(ai, int, 0x218);
    OBJ_FIELD(rec, int, 0x3e8) = OBJ_FIELD(ai, int, 0x21c);
    OBJ_FIELD(rec, int, 0x3ec) = OBJ_FIELD(ai, int, 0x220);
    OBJ_FIELD(rec, int, 0x3f0) = OBJ_FIELD(ai, int, 0x224);
    OBJ_FIELD(rec, int, 0x264) = ObjectNumber(OBJ_FIELD(ai, OBJECT *, 0x98));
    OBJ_FIELD(rec, int, 0x268) = ObjectNumber(OBJ_FIELD(ai, OBJECT *, 0x9c));
    OBJ_FIELD(rec, int, 0x26c) = ObjectNumber(OBJ_FIELD(ai, OBJECT *, 0xa0));
    OBJ_FIELD(rec, int, 0x4e4) = OBJ_FIELD(ai, int, 0x318);
    OBJ_FIELD(rec, char, 0x4e1) = OBJ_FIELD(ai, char, 0x315);
    OBJ_FIELD(rec, int, 0x2a4) = OBJ_FIELD(ai, int, 0xd8);
    OBJ_FIELD(rec, int, 0x2a8) = OBJ_FIELD(ai, int, 0xdc);
    OBJ_FIELD(rec, int, 0x38c) = OBJ_FIELD(ai, int, 0x1c0);
    OBJ_FIELD(rec, int, 0x390) = OBJ_FIELD(ai, int, 0x1c4);
    OBJ_FIELD(rec, int, 0x394) = OBJ_FIELD(ai, int, 0x1c8);
    OBJ_FIELD(rec, int, 0x398) = OBJ_FIELD(ai, int, 0x1cc);
    OBJ_FIELD(rec, BLOCK20, 0x4ec) = *OBJ_FIELD(ai, BLOCK20 *, 8);
    switch (OBJ_FIELD(OBJ_FIELD(ai, char *, 4), int, 0x10)) {
    case 1:
        if (OBJ_FIELD(rec, int, 0x4ec)) {
            OBJ_FIELD(rec, short, 0x506) = OBJ_FIELD(*OBJ_FIELD(ai, char **, 8), short, 2);
            OBJ_FIELD(rec, short, 0x504) = OBJ_FIELD(*OBJ_FIELD(ai, char **, 8), short, 0);
        }
        break;
    }
}

extern "C" {
DFINT ObjectByNumber(DFINT i);                                   // 0x46e2a0 (mapfile.cpp)
void LoadVehicleAI(OBJECT *obj, char *rec);
}

// 0x457740: the AI of the vehicle obj (+0x34) from its record of a saved
// game (SaveVehicleAI; it also reads +0x384 and +0x388, which SaveVehicleAI
// does not write).
void LoadVehicleAI(OBJECT *obj, char *rec)
{
    char *ai;

    ai = OBJ_FIELD(obj, char *, 0x34);
    OBJ_FIELD(ai, int, 0x18) = OBJ_FIELD(rec, int, 0x1e4);
    OBJ_FIELD(ai, int, 0x10) = OBJ_FIELD(rec, int, 0x1dc);
    OBJ_FIELD(ai, int, 0x14) = OBJ_FIELD(rec, int, 0x1e0);
    OBJ_FIELD(ai, int, 0x1c) = OBJ_FIELD(rec, int, 0x1e8);
    OBJ_FIELD(ai, int, 0x20) = OBJ_FIELD(rec, int, 0x1ec);
    OBJ_FIELD(ai, int, 0x24) = OBJ_FIELD(rec, int, 0x1f0);
    OBJ_FIELD(ai, int, 0x28) = OBJ_FIELD(rec, int, 0x1f4);
    OBJ_FIELD(ai, int, 0x30) = OBJ_FIELD(rec, int, 0x1fc);
    OBJ_FIELD(ai, int, 0x34) = OBJ_FIELD(rec, int, 0x200);
    OBJ_FIELD(ai, BLOCK30, 0x38) = OBJ_FIELD(rec, BLOCK30, 0x204);
    OBJ_FIELD(ai, BLOCK30, 0x68) = OBJ_FIELD(rec, BLOCK30, 0x234);
    OBJ_FIELD(ai, OBJECT *, 0x98) = (OBJECT *)ObjectByNumber(OBJ_FIELD(rec, int, 0x264));
    OBJ_FIELD(ai, OBJECT *, 0x9c) = (OBJECT *)ObjectByNumber(OBJ_FIELD(rec, int, 0x268));
    OBJ_FIELD(ai, OBJECT *, 0xa0) = (OBJECT *)ObjectByNumber(OBJ_FIELD(rec, int, 0x26c));
    OBJ_FIELD(ai, int, 0xa4) = OBJ_FIELD(rec, int, 0x270);
    OBJ_FIELD(ai, int, 0xa8) = OBJ_FIELD(rec, int, 0x274);
    OBJ_FIELD(ai, int, 0xac) = OBJ_FIELD(rec, int, 0x278);
    OBJ_FIELD(ai, int, 0xb0) = OBJ_FIELD(rec, int, 0x27c);
    OBJ_FIELD(ai, int, 0xb4) = OBJ_FIELD(rec, int, 0x280);
    OBJ_FIELD(ai, int, 0xb8) = OBJ_FIELD(rec, int, 0x284);
    OBJ_FIELD(ai, int, 0xbc) = OBJ_FIELD(rec, int, 0x288);
    OBJ_FIELD(ai, int, 0xc0) = OBJ_FIELD(rec, int, 0x28c);
    OBJ_FIELD(ai, int, 0xc4) = OBJ_FIELD(rec, int, 0x290);
    OBJ_FIELD(ai, int, 0xc8) = OBJ_FIELD(rec, int, 0x294);
    OBJ_FIELD(ai, int, 0xcc) = OBJ_FIELD(rec, int, 0x298);
    OBJ_FIELD(ai, int, 0xd0) = OBJ_FIELD(rec, int, 0x29c);
    OBJ_FIELD(ai, int, 0xd4) = OBJ_FIELD(rec, int, 0x2a0);
    OBJ_FIELD(ai, int, 0x1ac) = OBJ_FIELD(rec, int, 0x378);
    OBJ_FIELD(ai, int, 0x1b0) = OBJ_FIELD(rec, int, 0x37c);
    OBJ_FIELD(ai, int, 0x1b4) = OBJ_FIELD(rec, int, 0x380);
    OBJ_FIELD(ai, BLOCK18, 0x1d0) = OBJ_FIELD(rec, BLOCK18, 0x39c);
    OBJ_FIELD(ai, BLOCK18, 0x1e8) = OBJ_FIELD(rec, BLOCK18, 0x3b4);
    OBJ_FIELD(ai, BLOCK18, 0x200) = OBJ_FIELD(rec, BLOCK18, 0x3cc);
    OBJ_FIELD(ai, int, 0x218) = OBJ_FIELD(rec, int, 0x3e4);
    OBJ_FIELD(ai, int, 0x21c) = OBJ_FIELD(rec, int, 0x3e8);
    OBJ_FIELD(ai, int, 0x220) = OBJ_FIELD(rec, int, 0x3ec);
    OBJ_FIELD(ai, int, 0x224) = OBJ_FIELD(rec, int, 0x3f0);
    OBJ_FIELD(ai, int, 0x318) = OBJ_FIELD(rec, int, 0x4e4);
    OBJ_FIELD(ai, char, 0x315) = OBJ_FIELD(rec, char, 0x4e1);
    OBJ_FIELD(ai, int, 0xd8) = OBJ_FIELD(rec, int, 0x2a4);
    OBJ_FIELD(ai, int, 0xdc) = OBJ_FIELD(rec, int, 0x2a8);
    OBJ_FIELD(ai, int, 0x1b8) = OBJ_FIELD(rec, int, 0x384);
    OBJ_FIELD(ai, int, 0x1bc) = OBJ_FIELD(rec, int, 0x388);
    OBJ_FIELD(ai, int, 0x1c0) = OBJ_FIELD(rec, int, 0x38c);
    OBJ_FIELD(ai, int, 0x1c4) = OBJ_FIELD(rec, int, 0x390);
    OBJ_FIELD(ai, int, 0x1c8) = OBJ_FIELD(rec, int, 0x394);
    OBJ_FIELD(ai, int, 0x1cc) = OBJ_FIELD(rec, int, 0x398);
    *OBJ_FIELD(ai, BLOCK20 *, 8) = OBJ_FIELD(rec, BLOCK20, 0x4ec);
    switch (OBJ_FIELD(OBJ_FIELD(ai, char *, 4), int, 0x10)) {
    case 1:
        if (OBJ_FIELD(rec, int, 0x4ec)) {
            if (!OBJ_FIELD(rec, short, 0x506))
                *OBJ_FIELD(ai, VEHMODE **, 8) = (VEHMODE *)g_626518 + OBJ_FIELD(rec, unsigned short, 0x504);
            else
                *OBJ_FIELD(ai, VEHMODE **, 8) = (VEHMODE *)g_626540 + OBJ_FIELD(rec, unsigned short, 0x504);
        }
        break;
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

// 0x457e10: turns the pitch of an object to the wanted pitch (at most
// 0x16c16c0 in a step); it stops there. The two stores of the pitch are
// the arms of an if/else with one call of MoveDeathEffects after them:
// this gives retail's registers (obj in edi, the pitch in esi). The call
// written two times (with a return after the first) gives obj in esi.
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
    } else {
        if (d < -0x16c16c0)
            d = -0x16c16c0;
        else if (d > 0x16c16c0)
            d = 0x16c16c0;
        obj->pitch = pitch - d;
    }
    MoveDeathEffects(obj);
}

void NoTarget(OBJECT *obj, int *out);

// DeathShipFire, near: only the scratch registers from the call of BreakVehicle on
// (retail loads b and fn into eax and ecx, ours into edx and eax, and each
// later temporary is one register further). The pointer to the position
// that the second argument of GroundHeight reads gives retail's ebx; the
// divisor of motion[3] is -62. Tried for the scratch registers: the model
// as an if/else and as `if (!model) model = ...` (a direct load into edi),
// the body in `if (model) { }`, r in the variable of the model, a dead
// local for the result of GroundHeight, a PLACE pointer. Retail also has
// the lea of pl after `push edi` (ours before). Tried in wave 5 (no
// change or worse): the four mixes of pl-> and obj->pos. in the arguments
// of GroundHeight, pl assigned in the argument or in a statement, the
// model as MODEL *, the result of GroundHeight in r.
// 0x45aed0: the death of a ship: four effects on the water at its place
// and one at each side (a quarter of its model's +0x60 out), the sound;
// it sinks (fn moves it) and turns.
void DeathShipFire(OBJECT *obj, DFINT fn, int b)
{
    VECTOR *pl = &obj->pos;
    VECTOR p;
    DFINT model;
    int r;

    GroundHeight(obj->pos.x, pl->y);
    model = OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c;
    if (!model)
        return;
    BreakVehicle(obj, fn, b);
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), (PLACE *)pl, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), (PLACE *)pl, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), (PLACE *)pl);
    }
    p.x = pl->x;
    p.y = obj->pos.y;
    p.z = g_Sky.water;
    SpawnEffect(obj, 0, &p, g_e91df0);
    SpawnEffect(obj, 0, &p, g_e91de0);
    SpawnEffect(obj, 0, &p, g_e91df4);
    SpawnEffect(obj, 0, &p, g_e91e20);
    r = ((MODEL *)model)->unknown60 << 1 >> 3;
    p.x = r;
    p.y = 0;
    p.z = 0;
    TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), &p, &p);
    p.z = g_Sky.water;
    SpawnEffect(obj, 0, &p, g_e91de0);
    p.x = -r;
    p.y = 0;
    p.z = 0;
    TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), &p, &p);
    p.z = g_Sky.water;
    SpawnEffect(obj, 0, &p, g_e91de0);
    PlaySoundDelayed(g_a020a0, pl, obj);
    obj->func224 = (OBJFN)fn;
    OBJ_FIELD(obj, int, 0x228) = 0;
    obj->motion[3] = RandomRange(1.5f, 2.5f) / -62;
    obj->motion[5] = -RandomRange(35.0f, 65.0f);
    obj->motion[2] = 0;
}

// The scale of the hole of a blast.
static inline float BlastScale(OBJECT *obj)
{
    if (obj->def && OBJ_FIELD(obj->def, float, 0x158) != 0.0f)
        return OBJ_FIELD(obj->def, float, 0x158);
    return OBJ_FIELD(obj, int, 0x274) * (1.0f / 65536.0f);
}

// A part of a model (0x80 bytes): its offset is at +0x34.
struct HULLPART { char pad00[0x34]; VECTOR offset; char pad40[0x40]; };
struct LIGHTCOLOR { DWORD c; };
typedef void (*ADDHOLEFN)(void *list, VECTOR *pos, OBJECT *obj, int a, int b, int c, int d, float scale);
typedef int (*ADDLIGHTFN)(VECTOR *pos, int radius, LIGHTCOLOR color, int mode, int time);

// The hole of the blast: its scale is OBJDEF +0x158, or +0x274 of the
// object. The colour of the light is a structure passed by value (retail:
// mov $0xffffc080,%ecx; push %ecx).
// 0x45b790: a vehicle breaks: a light and (in a replay) a hole; each part
// of its model (but the first) becomes debris (by the chance of its hull
// type, OBJDEF +0xcd) that flies away; the vehicle jumps.
// near (1563 / 1556 bytes), four places are left. 1: retail loads the
// radius between the loads of pos.x and pos.y (tried: each place of the
// rad statement, << 1, rad <<= 1). 2: the scale: retail copies def +0x158
// with integer moves to the slot, ours has flds and one merged fstps
// (tried: a ternary, an inline function, a union, volatile, an int copy,
// a dead use of &scale, the call in each branch). 3: NormalizeVec(iv,
// iv): retail pushes the addresses (ecx, edx) before the stores of iv
// (tried: a local for obj->info). 4: the offset of the part: retail has
// 0x34(%eax,%ecx,1), add %ecx,%eax, 0x38(%eax); ours reads h->part again
// (tried: a pointer to the part, a local index, a structure copy).
void BreakVehicle(OBJECT *obj, DFINT a, int b)
{
    char *m;
    int i, j;
    unsigned int mask;
    DEBRISDEF *t;
    DEBRIS *h;
    int x, y, s2;
    float f;
    float dir[3];
    float sv[3];
    float iv[3];
    VECTOR c;
    VECTOR lp;
    VECTOR hp;
    float scale;
    LIGHTCOLOR color;
    int light;
    int chance;
    float up;
    int k;
    HULLPART *part;
    int rad;

    *(PLACE *)&obj->aim = obj->place;
    if (OBJ_FIELD(obj, char, 0x285))
        ClearMineField(obj);
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
    m = OBJ_FIELD(obj, char *, 0x30) ? OBJ_FIELD(obj, char *, 0x30) : OBJ_FIELD(obj, char *, 0x2c);
    if (!m || (obj->flags & 8))
        return;
    lp.x = obj->pos.x;
    rad = OBJ_FIELD(m, int, 0x60) * 2;
    lp.y = obj->pos.y;
    lp.z = obj->pos.z;
    color.c = 0xffffc080;
    light = ((ADDLIGHTFN)AddLight)(&lp, rad, color, 2, 0x1f);
    SetLightFlags(light, 0x200, 0);
    if (g_IsHost) {
        hp.x = OBJ_FIELD(obj, int, 0x268) + obj->pos.x;
        hp.y = OBJ_FIELD(obj, int, 0x26c) + obj->pos.y;
        hp.z = OBJ_FIELD(obj, int, 0x270) + obj->pos.z;
        ((ADDHOLEFN)AddHole)(g_a0534c, &hp, obj, 0, 0, 0, 0, BlastScale(obj));
    }
    if (obj->info) {
        iv[0] = OBJ_FIELD(obj->info, int, 0xd8) * (1.0f / 65536.0f);
        iv[1] = OBJ_FIELD(obj->info, int, 0xdc) * (1.0f / 65536.0f);
        iv[2] = OBJ_FIELD(obj->info, int, 0xe0) * (1.0f / 65536.0f);
        NormalizeVec(iv, iv);
    } else {
        iv[0] = 0.0f;
        iv[1] = 0.0f;
        iv[2] = 0.0f;
    }
    y = obj->vel.y;
    x = obj->vel.x;
    s2 = y * y + x * x;
    f = (float)sqrt((float)s2) * (1.0f / 65536.0f);
    if (fabs(f) > 0.1f) {
        sv[0] = x * (1.0f / 65536.0f);
        sv[2] = 0.0f;
        sv[1] = y * (1.0f / 65536.0f);
        NormalizeVec(sv, sv);
        sv[0] = sv[0] * 2 * f;
        sv[1] = sv[1] * 2 * f;
    } else {
        sv[0] = 0.0f;
        sv[1] = 0.0f;
        sv[2] = 0.0f;
    }
    mask = 0;
    for (i = 1; i < OBJ_FIELD(OBJ_FIELD(m, char *, 0x90), int, 0x10); i++) {
        if (i > 16)
            k = OBJ_FIELD(obj->def, unsigned char, 0xdd);
        else
            k = OBJ_FIELD(obj->def, unsigned char, 0xcd + i);
        t = GetHullType(k);
        chance = *(int *)&t->chance;
        if (chance != 0x3f800000 && !((float)RandomD() <= t->chance * 65536.0f))
            continue;
        h = NewHull();
        h->def = t;
        mask |= 1 << i;
        h->unknown00 = OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c;
        h->radius = OBJ_FIELD(m, int, 0x60);
        h->fn = UpdateDebris;
        *(PLACE *)&h->pos = obj->place;
        h->unknown80 = 1;
        h->part = i;
        h->scale = OBJ_FIELD(obj->def, float, 0x188) != 0.0f ? OBJ_FIELD(obj->def, float, 0x188) : 1.0f;
        dir[0] = (RandomC() - 0x8000) * (1.0f / 65536.0f) + sv[0];
        dir[1] = (RandomC() - 0x8000) * (1.0f / 65536.0f) + sv[1];
        dir[2] = 0.0f;
        NormalizeVec(dir, dir);
        dir[0] = iv[0] * t->spread + dir[0];
        dir[1] = iv[1] * t->spread + dir[1];
        NormalizeVec(dir, dir);
        dir[2] = RandomC() * (1.0f / 65536.0f);
        h->unknown28 = RandomRange(t->spinmin, t->spinmax);
        h->unknown2c = RandomRange(t->spinmin, t->spinmax);
        h->vel.x = (int)(dir[0] * t->speed * 65536.0f);
        h->vel.y = (int)(dir[1] * t->speed * 65536.0f);
        up = t->speed * 1.25f;
        h->vel.z = (int)(up * dir[2] * 65536.0f);
        if (!(b & 1) && t->effect)
            h->effect = SpawnEffect(0, 0, &obj->pos, *t->effect);
        if (h->effect)
            SetEffectCallback(h->effect, (DFINT)NoTarget, (WEAPON *)&h->effect);
        h->bounces = rand() % t->bounces + 1;
        if (h->bounces < (t->bounces >> 3))
            h->bounces = t->bounces >> 3;
        h->flags = t->flags;
        h->unknown76 = h->bounces;
        if (!h->bounces)
            h->unknown76 = 1;
        for (j = 0; j < OBJ_FIELD(OBJ_FIELD(m, char *, 0x90), int, 0x10); j++)
            if (j != i)
                h->hidden |= 1 << j;
        part = OBJ_FIELD(OBJ_FIELD(m, char *, 0x84), HULLPART *, 0x4c);
        c.x = part[h->part].offset.x;
        c.y = part[h->part].offset.y;
        c.z = part[h->part].offset.z;
        TransformDir(&OBJ_FIELD(obj, MATRIX, 0x88), &c, &c);
        h->pos.x += c.x;
        h->pos.y += c.y;
        h->pos.z += c.z;
        AddHole(g_a0534c, &h->pos, obj, 0, 0, 0, 0, 0x3f800000);
    }
    OBJ_FIELD(obj, int, 0x228) = 0;
    obj->partmask = 0;
    OBJ_FIELD(obj, int, 0x224) = a;
    OBJ_FIELD(obj, char, 0x125) = 1;
    if (OBJ_FIELD(obj->def, int, 0x38) != 2)
        obj->vel.z += (RandomC() >> 4) + 0x1000;
    else
        obj->vel.z += -0x3f36;
    obj->partmask = mask;
}

// 0x45bdb0: the effects of a destroyed object start (b bit 0: none, only
// the sound is kept off): its death sound, the effects at the user points
// Dead (or at the object), Fire and Other of its model with the marks KZ;
// each effect clears its slot when it ends (NoTarget).
void StartDeathEffects(OBJECT *obj, int b)
{
    MODEL *model;
    EFFECT **e;
    int i;

    model = (MODEL *)(OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c);
    b &= 1;
    if (!b && OBJ_FIELD(obj->def, void *, 0x754))
        PlaySoundDelayed(OBJ_FIELD(obj->def, void *, 0x754), &obj->pos, obj);
    memset(&OBJ_FIELD(obj, EFFECT *, 0x18c), 0, 4 * sizeof(EFFECT *));
    memset(&OBJ_FIELD(obj, EFFECT *, 0x19c), 0, 4 * sizeof(EFFECT *));
    memset(&OBJ_FIELD(obj, EFFECT *, 0x1ac), 0, 4 * sizeof(EFFECT *));
    memset(&OBJ_FIELD(obj, EFFECT *, 0x1bc), 0, 4 * sizeof(EFFECT *));
    if (b || !model)
        return;
    if (*((char *)obj->def + 0x2c4)) {
        if (obj->effect) {
            StopEffect(obj->effect);
            obj->effect = 0;
        }
        if (!SpawnPointEffectsN(obj, model, "Dead", (char *)obj->def + 0x2c4, &OBJ_FIELD(obj, EFFECT *, 0x1ac), 4))
            OBJ_FIELD(obj, EFFECT *, 0x1ac) = SpawnNamedEffect(0, 0, obj->pos.x, obj->pos.y, obj->pos.z, (char *)obj->def + 0x2c4);
        for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x1ac); i < 4; i++, e++)
            if (*e)
                SetEffectCallback(*e, (DFINT)NoTarget, (WEAPON *)e);
        AddPointHoles(g_a0534c, obj, model, "KZ", 0, 0, 0, 0);
    }
    if (*((char *)obj->def + 0x2e4)) {
        SpawnPointEffectsN(obj, model, "Fire", (char *)obj->def + 0x2e4, &OBJ_FIELD(obj, EFFECT *, 0x19c), 4);
        for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x19c); i < 4; i++, e++)
            if (*e)
                SetEffectCallback(*e, (DFINT)NoTarget, (WEAPON *)e);
    }
    if (*((char *)obj->def + 0x304)) {
        SpawnPointEffectsN(obj, model, "Other", (char *)obj->def + 0x304, &OBJ_FIELD(obj, EFFECT *, 0x1bc), 4);
        for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x1bc); i < 4; i++, e++)
            if (*e)
                SetEffectCallback(*e, (DFINT)NoTarget, (WEAPON *)e);
    }
}

// 0x45b420: the effects of a destroyed object follow the user points of
// its model: DEAD (+0x1ac), FIRE (+0x19c: with random sparks, started
// again out of the water) and OTHER (+0x1bc); under the water they stop.
void MoveDeathEffects(OBJECT *obj)
{
    VECTOR pos;
    MODEL *model;
    EFFECT **e;
    int i;

    model = (MODEL *)(OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c);
    if (!model)
        return;
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x1ac); i < 4; i++, e++) {
        if (ModelPoint(obj, model, "DEAD", &pos, i) && *e) {
            MoveParticle(*e, &pos, 0);
            if (pos.z < g_Sky.water) {
                StopEffect(*e);
                *e = 0;
            }
        }
    }
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x19c); i < 4; i++, e++) {
        if (!ModelPoint(obj, model, "FIRE", &pos, i))
            continue;
        if (RandomD() < 16 && pos.z >= g_Sky.water) {
            SpawnEffect(0, 0, &pos, g_e91e80);
            PlaySoundDelayed(g_a0209c, &obj->pos, obj);
        }
        if (*e) {
            MoveParticle(*e, &pos, 0);
            if (pos.z < g_Sky.water) {
                StopEffect(*e);
                *e = 0;
                SpawnEffect(0, 0, &pos, g_e91e7c);
            }
        } else if (pos.z >= g_Sky.water && *((char *)obj->def + 0x2e4))
            *e = SpawnNamedEffect(0, 0, pos.x, pos.y, pos.z, (char *)obj->def + 0x2e4);
    }
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x1bc); i < 4; i++, e++) {
        if (ModelPoint(obj, model, "OTHER", &pos, i) && *e) {
            MoveParticle(*e, &pos, 0);
            if (pos.z < g_Sky.water) {
                StopEffect(*e);
                *e = 0;
            }
        }
    }
}

// 0x457ea0: the move of a destroyed object that falls (OBJECT+0x224):
// it slows down in the water, else it turns and falls faster; on the
// ground it stops and turns to the pitch of the ground (TurnPitch).
// The splash where it enters the water uses p, which is never set (a
// retail bug). The else block changes motion[2] first: then VC6 loads
// it once at the start, as retail does.
void FallMove(OBJECT *obj, int event, int arg)
{
    VECTOR p;
    int pitch;
    int roll;
    int h;

    if (obj->pos.z < g_Sky.water) {
        if (obj->pos.z - obj->motion[2] >= g_Sky.water) {
            obj->motion[2] = -1;
            obj->motion[5] = 0;
            obj->motion[4] = 0;
#ifdef DFSRC_MODERN
            // the splash at the object, on the water (RETAIL_BUGS.md)
            p.x = obj->pos.x;
            p.y = obj->pos.y;
            p.z = g_Sky.water;
#endif
            SpawnEffect(0, 0, &p, g_e91e2c);
            PlaySoundDelayed(g_a020a4, &obj->pos, obj);
        }
        obj->motion[0] >>= 1;
        obj->motion[1] >>= 1;
        obj->motion[2] <<= 1;
        if (obj->motion[2] < -0x800)
            obj->motion[2] = -0x800;
    } else {
        obj->motion[2] -= 0x14e;
        obj->roll += obj->motion[5];
        obj->pitch += obj->motion[4];
    }
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    obj->pos.z += obj->motion[2];
    MoveDeathEffects(obj);
    h = GroundTilt(obj, &pitch, &roll, 1);
    if (obj->pos.z > g_Sky.water && obj->pos.z < h) {
        obj->func224 = (OBJFN)TurnPitch;
        obj->pos.z = h - 0x8000;
        obj->motion[4] = pitch;
        SpawnEffect(0, 0, &obj->pos, g_e91e70);
        MapCrater(obj->pos.x, obj->pos.y, 7);
        if (g_IsHost) {
            AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
            AddHole(g_KzMItemBlast, &obj->pos, obj, 0, 0, 0, 0, 0);
        }
        PlaySoundDelayed(g_a020a0, &obj->pos, obj);
    }
    obj->flags &= ~0x80000;
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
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
    if (g_IsHost) {
        AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
        AddHole(g_KzMItemBlast, &obj->pos, obj, 0, 0, 0, 0, 0);
    }
    BreakVehicle(obj, 0, b);
    StartDeathEffects(obj, b);
    if (!fall) {
        if (!(b & 1)) {
            if (obj->pos.z > g_Sky.water) {
                SpawnEffect(0, 0, &obj->pos, g_e91e70);
                PlaySoundDelayed(g_a020ac, &obj->pos, obj);
            } else {
                p.x = obj->pos.x;
                p.y = obj->pos.y;
                p.z = g_Sky.water;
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
        obj->func224 = FallMove;
    }
    obj->flags |= 0xc;
    OBJ_FIELD(obj, int, 0x80) = RandomRange(0.45f, 0.65f);
    obj->motion[4] = -RandomRange(0.15f, 0.35f);
}

extern int g_Unknowna0224c;                                  // 0xa0224c
extern "C" {
int AddRenderItem(DFINT a, int b, int c, int d);               // 0x526070 (render.cpp)
void MoveRenderItem(int id, DFINT a, MATRIX *m, int radius, int d); // 0x5260f0 (render.cpp)
void PointAhead(VECTOR *out, PLACE *place, DFINT dist);        // 0x560340 (fixmath.cpp)
int Unknown44d360(OBJECT *obj, int a);                       // 0x44d360
DFINT SpinRotor(OBJECT *obj, OBJECT *ctl, int key, int draw);
}
extern "C" void PlayDialogSound(OBJECT *obj, DFINT sound, VECTOR *pos, int, int, int, int, int *handle); // 0x4bd9b0 (C++, as objtype.cpp)

// 0x458240: the rotor of a helicopter (+0x18c its speed, +0x190 its
// angle, +0x1d4 its acceleration, chosen at random once). It slows down
// while the key of ctl+0x10 is key, else it speeds up to 0xcccccc0; draw:
// its matrix and the render item of ctl+8 (+0x1c). In a network game it
// returns 0 while it is not at full speed.
DFINT SpinRotor(OBJECT *obj, OBJECT *ctl, int key, int draw)
{
    VECTOR pos;
    int r;
    int n;

    if (!obj || !ctl)
        return 1;
    if (!OBJ_FIELD(obj, int, 0x1d4)) {
        r = rand() % 100;
        if (r <= 33)
            OBJ_FIELD(obj, int, 0x1d4) = 0x2d82d;
        else
            OBJ_FIELD(obj, int, 0x1d4) = r <= 66 ? 0x27d26 : 0x22221;
    }
    if (ctl->pos.z == key) {
        if (OBJ_FIELD(obj, int, 0x18c)) {
            OBJ_FIELD(obj, int, 0x18c) -= 0xb60b;
            if (OBJ_FIELD(obj, int, 0x18c) < 0)
                OBJ_FIELD(obj, int, 0x18c) = 0;
        }
    } else {
        OBJ_FIELD(obj, int, 0x18c) += OBJ_FIELD(obj, int, 0x1d4);
        if (OBJ_FIELD(obj, int, 0x18c) > 0xcccccc0)
            OBJ_FIELD(obj, int, 0x18c) = 0xcccccc0;
    }
    OBJ_FIELD(obj, int, 0x190) += OBJ_FIELD(obj, int, 0x18c);
    if (draw) {
        if (!(obj->flags & 0x80000)) {
            if (obj->unknown12c)
                PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
            else if (obj->def && obj->def->unknown184)
                PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
            else
                PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
        }
        n = OBJ_FIELD(obj, int, 0x18c) / 0xccc;
        if (!OBJ_FIELD(ctl->pos.x, short, 0x1c))
            OBJ_FIELD(ctl->pos.x, short, 0x1c) = AddRenderItem((DFINT)obj, 0xc0000, 0xf0000, n);
        if (OBJ_FIELD(ctl->pos.x, short, 0x1c))
            MoveRenderItem(OBJ_FIELD(ctl->pos.x, unsigned short, 0x1c), (DFINT)obj, &OBJ_FIELD(obj, MATRIX, 0x88), 0x1e0000, n);
    }
    if (g_Unknowna0224c && OBJ_FIELD(obj, unsigned int, 0x18c) > 0x28f5c27) {
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, 0x10000, 0xffff, obj->motion);
    }
    if (g_IsHost && OBJ_FIELD(obj, unsigned int, 0x18c) < 0xcccccc0) {
        obj->pos.z = Unknown44d360(obj, 0);
        return 0;
    }
    return 1;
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
    g_b5bbdc = (obj->doormask >> 16) & 0xffff;
    g_b5bbe0 = ((unsigned int)obj->weapondef >> 16) > 0x10000 ? 0x10000 : ((unsigned int)obj->weapondef >> 16);
    ObjectLight(obj);
}

// 0x459090: the light of a vehicle with a turret. The limit is a
// conditional expression without a local: a local for the value gets eax
// and moves obj to ecx (retail has obj in eax).
void TurretLight(OBJECT *obj)
{
    g_b5bba8 = (obj->unknown190 >> 16) & 0xffff;
    g_b5bbac = (obj->unknown190 >> 16) & 0xffff;
    g_b5bbdc = (obj->doormask >> 16) & 0xffff;
    g_b5bbe0 = ((unsigned int)obj->weapondef >> 16) > 0x10000 ? 0x10000 : ((unsigned int)obj->weapondef >> 16);
    ObjectLight(obj);
}

// 0x459460
void NoTarget(OBJECT *obj, int *out)
{
    *out = 0;
}

// 0x459470: moves a piece of debris (it slows down in the water).
// UpdateDebris calls it: not inlined.
#pragma auto_inline(off)
void MoveDebris(DEBRIS *d)
{
    if (d->pos.z < g_Sky.water) {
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
#pragma auto_inline(on)

// The length of a vector (16.16): the sum of the 64-bit squares.
inline int VecLength(int x, int y, int z)
{
#ifdef DFSRC_NOASM
    z = dfsrc_isqrt(dfsrc_dot3_shr(x, x, y, y, z, z, 16, 0));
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
        mov z, eax
        fild z
        fsqrt
        fistp z
    }
#endif
    return z;
}

// 0x4594e0: the update of a piece of debris: it moves; in the water it
// stops at the ground; on the ground it bounces (with an effect, and a
// sound when it is fast) until it has no bounces left, then it stops (and
// is cleared, or stays when the flag 1 is set). In the air its trail
// follows it.
// near: one register choice. Retail keeps h in ebx and def only in the
// home slot of d (0x8(%ebp)), which it loads again before each use; ours
// keeps def in ebx and h in the home slot. All other code agrees: one more
// real read of h in the first or the second branch (a test: "if (h ==
// 0x12345) return;") gives retail's choice, thus the two locals have
// almost the same priority. Wave 6 corrected the source: the length
// helper has the parameters (x, y, z) (retail copies z, y, x as
// arguments), there is no "pos" local (it was not initialised; VC6 makes
// esi = &d->pos by itself), and the end is "if (!(flags & 1)) { memset;
// return; }". Tried without effect on the choice: the order and the
// names of the locals, initialisers, "h += 0x400" as a statement, "h +
// 0x400" at each use, a dead use of h, the first test as "if (!d->def)"
// or in an assignment, the body in "if (def) { }", early returns between
// the branches, inline helpers for the bounce, the effects and the
// sounds, def in the parameter variable.
void UpdateDebris(DEBRIS *d)
{
    int h;
    VECTOR p;
    DEBRISDEF *def;

    def = d->def;
    if (!def)
        return;
    MoveDebris(d);
    h = GroundHeight(d->pos.x, d->pos.y);
    h += 0x400;
    if (d->pos.z < g_Sky.water) {
        if (d->pos.z - d->vel.z > g_Sky.water) {
            if (d->effect) {
                StopEffect(d->effect);
                d->effect = 0;
            }
            p.x = d->pos.x;
            p.y = d->pos.y;
            p.z = g_Sky.water;
            if (def->splashfx)
                SpawnEffect(0, 0, &p, *def->splashfx);
            if (def->splashsnd && *def->splashsnd)
                PlaySoundDelayed(*def->splashsnd, &p, 0);
        }
        if (d->pos.z <= h)
            memset(d, 0, sizeof(DEBRIS));
    } else if (d->pos.z < h) {
        if (d->bounces > 0) {
            d->bounces--;
            d->unknown28 >>= 1;
            d->unknown2c >>= 1;
            d->vel.x = (int)(d->vel.x * 0.95f);
            d->vel.y = (int)(d->vel.y * 0.95f);
            d->vel.z = -(int)(d->vel.z * d->def->bounce);
            d->pos.z = h;
            if (def->bouncefx)
                SpawnEffect(0, 0, &d->pos, *def->bouncefx);
            if (VecLength(d->vel.x, d->vel.y, d->vel.z) > 0x50 && def->bouncesnd && *def->bouncesnd)
                PlaySoundDelayed(*def->bouncesnd, &d->pos, 0);
        } else {
            if (d->effect) {
                StopEffect(d->effect);
                d->effect = 0;
            }
            MapCrater(d->pos.x, d->pos.y, 7);
            if (def->landsnd && *def->landsnd)
                PlaySoundDelayed(*def->landsnd, &d->pos, 0);
            if (def->landfx)
                SpawnEffect(0, 0, &d->pos, *def->landfx);
            if (!(d->flags & 1)) {
                memset(d, 0, sizeof(DEBRIS));
                return;
            }
            d->unknown28 = 0;
            d->unknown2c = 0;
            d->vel.x = 0;
            d->vel.y = 0;
            d->vel.z = 0;
            d->fn = 0;
        }
    } else if (d->effect)
        MoveParticle(d->effect, &d->pos, 0);
}

extern void *g_a02080;                                       // 0xa02080, a sound
extern void *g_a02088;                                       // 0xa02088, a sound
extern "C" {
int DropHeight(VECTOR *pos, OBJECT *obj, int *out, int c);  // 0x472290
void VehFallObject(OBJECT *obj);
}

// 0x459760: a destroyed object falls (it slows down in the water), with
// a splash where it enters the water; on the ground (less the height of
// its model) it stops. The place of the stop is the old place +0x54: the
// new place is always the moved one.
void VehFallObject(OBJECT *obj)
{
    MODEL *model;
    int hit;
    int h;
    VECTOR to;

    model = OBJ_FIELD(obj, MODEL *, 0x30) ? OBJ_FIELD(obj, MODEL *, 0x30) : (MODEL *)obj->unknown2c;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (obj->pos.z < g_Sky.water) {
        obj->motion[2] = -0x1000;
        obj->motion[0] >>= 1;
        obj->motion[1] >>= 1;
    } else
        obj->motion[2] -= 0x14e;
    {
        VECTOR p;

        p = obj->pos;
        p.z += obj->radius;
        h = DropHeight(&p, obj, &hit, obj->flags & 0x10);
    }
    if (model)
        h -= abs(OBJ_FIELD(OBJ_FIELD(model->mesh, char *, 0x4c), int, 0x50));
    to.x = obj->motion[0] + obj->pos.x;
    to.y = obj->motion[1] + obj->pos.y;
    to.z = obj->motion[2] + obj->pos.z;
    MoveDeathEffects(obj);
    if (to.z < g_Sky.water && obj->pos.z > g_Sky.water) {
        VECTOR p;

        p.x = to.x;
        p.y = to.y;
        p.z = g_Sky.water;
        SpawnEffect(0, 0, &p, g_e91e2c);
        PlaySoundDelayed(g_a02080, &p, obj);
    }
    if (to.z <= h) {
        StopObjectMove(obj);
        obj->func224 = 0;
        OBJ_FIELD(obj, int, 0x228) = 0;
        obj->pos.z = h;
        OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
        if (!hit)
            MapCrater(obj->pos.x, obj->pos.y, 7);
        PlaySoundDelayed(g_a02088, &obj->pos, obj);
        if (g_IsHost)
            AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
    }
    obj->pos = to;
    obj->flags &= ~0x80000;
}

extern int g_e91e74;                                         // 0xe91e74, an effect
extern "C" void VehSinkObject(OBJECT *obj);

// 0x459920: a destroyed boat sinks: it slows down (0.97 of its speed in
// each frame); stopped, it goes down with the effects "DEAD" (+0x18c) on
// the water, to the ground (or 0x19 below it in deep water, where it is
// finished).
// near (541 / 533 bytes). Wave 5: the sums use obj->motion[] directly, the
// deep branch comes first. Left: the choice of the model. Retail has a
// store in each arm (je B; mov eax,0x8(%ebp); jmp J; B: mov 0x2c,edx; mov
// edx,0x8(%ebp); J: mov 0x8(%ebp),eax; test). The ?: and the if/else here
// give "jne J; mov 0x2c,eax; J: test eax; mov eax,0x8(%ebp)", which is the
// form that retail has in ShipSinkObject, where the same ?: gives the form
// with two stores. The registers after it follow (retail has the water
// difference in ecx, ours in edx). The order of the declarations does not
// change it.
void VehSinkObject(OBJECT *obj)
{
    int deep;
    int h;
    EFFECT **e;
    int i;
    VECTOR v;
    MODEL *model;

    h = GroundHeight(obj->pos.x, obj->pos.y);
    deep = 0;
    if (g_Sky.water - h > 0xa0000)
        deep = 1;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    model = OBJ_FIELD(obj, MODEL *, 0x30) ? OBJ_FIELD(obj, MODEL *, 0x30) : (MODEL *)obj->unknown2c;
    if (!model)
        return;
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    obj->pos.z += obj->motion[2];
    obj->motion[0] = (int)(obj->motion[0] * 0.97f);
    if (abs(obj->motion[0]) < 8)
        obj->motion[0] = 0;
    obj->motion[1] = (int)(obj->motion[1] * 0.97f);
    if (abs(obj->motion[1]) < 8)
        obj->motion[1] = 0;
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
    MoveDeathEffects(obj);
    if (obj->motion[0] || obj->motion[1])
        return;
    obj->motion[2] -= 10;
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x18c); i < 4; i++, e++) {
        if (ModelPoint(obj, model, "DEAD", &v, i)) {
            if (!e[8] && v.z < g_Sky.water && !*e)
                *e = SpawnEffect(0, 0, &v, g_e91e74);
            if (*e) {
                v.z = g_Sky.water;
                MoveParticle(*e, &v, 0);
            }
        }
    }
    if (deep) {
        if (obj->pos.z < h - 0x190000) {
            OBJ_FIELD(obj, int, 0x244) = 0;
            StopObjectMove(obj);
            FinishObject(obj);
        }
    } else if (obj->pos.z < h) {
        OBJ_FIELD(obj, int, 0x244) = 0;
        obj->pos.z = h;
        StopObjectMove(obj);
    }
}

extern int g_Effect_Type6Bubs;                               // 0xe91e78 (ptlfiles.cpp)
extern int g_Effect_ShipSmoke;                               // 0xe91e48 (ptlfiles.cpp)
extern int g_Effect_Boatexp_Lastbubm;                        // 0xe91de8 (ptlfiles.cpp)
extern DFINT g_Snd_SHIP_FIREALARM;                             // 0xa020b0 (dbf.cpp)
extern DFINT g_Snd_SHIP_GNRLALARM;                             // 0xa020b4
extern DFINT g_Snd_SHIP_HORN;                                  // 0xa020b8
extern DFINT g_Snd_SHSM_GONE;                                  // 0xa020e0 (dbf.cpp)
extern DFINT g_Snd_SHSM_HEEL;                                  // 0xa020e4
extern DFINT g_Snd_SHSM_WATERFLOW;                             // 0xa020e8
extern DFINT g_Snd_SHSM_CREAK;                                 // 0xa020ec
extern DFINT g_Snd_SHSM_GURGLE;                                // 0xa020f0
extern DFINT g_Snd_SHSM_CRUSH;                                 // 0xa020f4
extern DFINT g_Snd_SHSM_WATERSUCK;                             // 0xa020f8
extern "C" {
void AddHullSound(int min, int max, DFINT sound, OBJECT *owner); // 0x4f3860 (hull.cpp)
void RemoveHullSound(OBJECT *owner, DFINT sound);              // 0x4f3900 (hull.cpp)
void FinishObject(OBJECT *obj);                              // 0x4a8230 (server.cpp)

// near: one instruction (3 bytes) is left. Retail chooses the model in ecx
// (mov 0x30; test; jne L; mov 0x2c; L: test ecx; mov ecx,0x8(%ebp); je):
// one store to the home slot after the join, and the jne goes to the second
// test. Ours stores the model after each load and its jne goes past the
// second test. Tried: the ?: expression (also in an inline function with
// two returns, and with int operands): it gives the form of VehSinkObject
// (a store in each arm, then a load); a temporary (MODEL * or int) that is
// copied to model, an inline function with one return, a test of the field
// in place of the local, "if (model) { ... }" around the body: no change.
// Proved in wave 5: "deep = 0;" comes before the copy of the place (the
// zero register then starts after the sums), the sums use obj->motion[]
// directly, the heel tests are if / else-if with the body two times.
// 0x459b40: a destroyed ship sinks: it slows down (0.995 of its speed in
// each frame); stopped, it heels (OBJECT+0x80: to that roll) or, in deep
// water, it tips up and goes down with the sounds of its hull, the
// bubbles "DEAD" (+0x18c) on the water, to the ground (or 0x19 below it in
// deep water, where it is finished).
void ShipSinkObject(OBJECT *obj)
{
    int h;
    MODEL *model;
    int deep;
    int roll;
    int r;
    int i;
    EFFECT **e;
    VECTOR v;

    h = GroundHeight(obj->pos.x, obj->pos.y);
    deep = 0;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    model = OBJ_FIELD(obj, MODEL *, 0x30);
    if (!model)
        model = (MODEL *)obj->unknown2c;
    if (!model)
        return;
    if (g_Sky.water - h > 0xa0000)
        deep = 1;
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    obj->pos.z += obj->motion[2];
    obj->motion[0] = (int)(obj->motion[0] * 0.995f);
    if (abs(obj->motion[0]) < 8)
        obj->motion[0] = 0;
    obj->motion[1] = (int)(obj->motion[1] * 0.995f);
    if (abs(obj->motion[1]) < 8)
        obj->motion[1] = 0;
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
    MoveDeathEffects(obj);
    if (obj->motion[0] || obj->motion[1])
        return;
    if (OBJ_FIELD(obj, int, 0x80)) {
        if (!(OBJ_FIELD(obj, int, 0x244) & 1)) {
            OBJ_FIELD(obj, int, 0x244) |= 1;
            AddHullSound(2, 3, g_Snd_SHSM_WATERFLOW, obj);
            AddHullSound(5, 8, g_Snd_SHSM_CREAK, obj);
            AddHullSound(3, 6, g_Snd_SHSM_GURGLE, obj);
        }
        r = OBJ_FIELD(obj, int, 0x78);
        obj->roll += r;
        roll = obj->roll;
        if (r < 0) {
            if (roll < OBJ_FIELD(obj, int, 0x80)) {
                OBJ_FIELD(obj, int, 0x80) = 0;
                OBJ_FIELD(obj, int, 0x244) = 0;
                RemoveHullSounds(obj);
            }
        } else if (r > 0 && roll > OBJ_FIELD(obj, int, 0x80)) {
            OBJ_FIELD(obj, int, 0x80) = 0;
            OBJ_FIELD(obj, int, 0x244) = 0;
            RemoveHullSounds(obj);
        }
    } else {
        if (!(OBJ_FIELD(obj, int, 0x244) & 1)) {
            OBJ_FIELD(obj, int, 0x244) |= 1;
            AddHullSound(2, 3, g_Snd_SHSM_WATERFLOW, obj);
            AddHullSound(2, 4, g_Snd_SHSM_GURGLE, obj);
            AddHullSound(3, 6, g_Snd_SHSM_CRUSH, obj);
            AddHullSound(3, 6, g_Snd_SHSM_CREAK, obj);
        }
        if (deep) {
            if (obj->pitch < 0x40000000) {
                r = OBJ_FIELD(obj, int, 0x78);
                if (r < 0) {
                    if ((unsigned int)obj->roll > 0x80000000)
                        obj->roll += (r >> 1) + (r >> 2);
                } else if ((unsigned int)obj->roll < 0x80000000)
                    obj->roll += (r >> 1) + (r >> 2);
                if (!(OBJ_FIELD(obj, int, 0x244) & 2)) {
                    OBJ_FIELD(obj, int, 0x244) |= 2;
                    PlaySoundDelayed((void *)g_Snd_SHSM_HEEL, &obj->pos, obj);
                }
                obj->pitch += OBJ_FIELD(obj, int, 0x7c);
                OBJ_FIELD(obj, int, 0x7c) += 0x400;
            }
            if (obj->pitch > 0x10000000) {
                v.x = obj->pos.x;
                v.y = obj->pos.y;
                v.z = g_Sky.water;
                RemoveHullSound(obj, g_Snd_SHSM_CRUSH);
                RemoveHullSound(obj, g_Snd_SHSM_CREAK);
                if (!(OBJ_FIELD(obj, int, 0x244) & 4)) {
                    OBJ_FIELD(obj, int, 0x244) |= 4;
                    AddHullSound(2, 4, g_Snd_SHSM_CRUSH, obj);
                    AddHullSound(2, 4, g_Snd_SHSM_WATERSUCK, obj);
                }
                obj->motion[2] -= 10;
            }
        } else
            obj->motion[2] -= 10;
    }
    for (i = 0, e = &OBJ_FIELD(obj, EFFECT *, 0x18c); i < 4; i++, e++) {
        if (ModelPoint(obj, model, "DEAD", &v, i)) {
            if (!e[8] && v.z < g_Sky.water && !*e)
                *e = SpawnEffect(0, 0, &v, g_Effect_Type6Bubs);
            if (*e) {
                v.z = g_Sky.water;
                MoveParticle(*e, &v, 0);
            }
        }
    }
    if (OBJ_FIELD(model, int, 0x60) + obj->pos.z < g_Sky.water
        && OBJ_FIELD(model, int, 0x60) - obj->motion[2] + obj->pos.z >= g_Sky.water) {
        PlaySoundDelayed((void *)g_Snd_SHSM_GONE, &obj->pos, obj);
        OBJ_FIELD(obj, int, 0x244) = 0;
        RemoveHullSounds(obj);
    }
    if (deep) {
        if (!(OBJ_FIELD(obj, int, 0x244) & 0x10)) {
            OBJ_FIELD(obj, int, 0x244) |= 0x10;
            PlaySoundDelayed((void *)g_Snd_SHSM_HEEL, &obj->pos, obj);
        }
        if (obj->pos.z < h - 0x190000) {
            StopObjectMove(obj);
            OBJ_FIELD(obj, int, 0x244) = 0;
            FinishObject(obj);
        }
    } else if (obj->pos.z < h) {
        OBJ_FIELD(obj, int, 0x244) = 0;
        obj->pos.z = h;
        StopObjectMove(obj);
    }
}

extern "C++" DFINT g_Snd_SHIP_GONE;                                  // 0xa020bc (dbf.cpp)
extern "C++" DFINT g_Snd_SHIP_HEEL;                                  // 0xa020c0
extern "C++" DFINT g_Snd_SHIP_WATERFLOW;                             // 0xa020c4
extern "C++" DFINT g_Snd_SHIP_CREAK;                                 // 0xa020c8
extern "C++" DFINT g_Snd_SHIP_GURGLE;                                // 0xa020cc
extern "C++" DFINT g_Snd_SHIP_CRUSH;                                 // 0xa020d0
extern "C++" DFINT g_Snd_SHIP_WATERSUCK;                             // 0xa020d4
extern "C++" DFINT g_Snd_FLAME_ON;                                   // 0xa020d8
extern "C++" DFINT g_Snd_FLAME_OFF;                                  // 0xa020dc
extern "C++" int g_Effect_Boatexp_Bub2m;                           // 0xe91dd8 (ptlfiles.cpp)

// The smoke of point i of a burning ship (OBJECT+0x1e0: of point 1).
#define SMOKE(i) ((&OBJ_FIELD(obj, EFFECT *, 0x1dc))[i])
// ShipBurnSink, near (2272 / 2263 bytes). Wave 5 made the frame (four vectors: v, p,
// the hole, and one for each block), the order of the branches and the
// loop as retail. Left: 1. the choice of the model: retail has "mov 0x30;
// test; jne L; mov 0x2c; L: xor esi,esi; cmp esi,eax; mov eax,0x8(%ebp)"
// (one store after the join); the ?: here gives a store in each arm and a
// load, the if form a store after each load (see ShipSinkObject). 2. From
// there retail has the zero in esi and &obj->pos, then e, in edi; ours has
// them the other way round (most of the differences). 3. Retail keeps the
// address of the count of the parts in eax over the loop (mov 0x10(%eax),
// %ecx; add $0x10,%eax at the test; mov (%eax),%edx at the top of the
// body); "i < *(cnt = &count)" makes the address first and keeps the value.
// 0x459f90: a destroyed ship burns and sinks (as ShipSinkObject, 0x459b40):
// the alarms, fire and smoke on its parts (+0x1e0) above the water and an
// oil fire on the water, the heel or (in deep water) it tips up and goes
// down with the sounds of its hull and the bubbles, to the ground (or
// below it in deep water, where it is finished).
void ShipBurnSink(OBJECT *obj)
{
    int h;
    PLACE *save;
    int deep;
    int s;
    char *model;
    char *part;
    int i, off, n;
    int *cnt;
    EFFECT **e;
    int r, roll;
    unsigned int u, m;
    int t;
    VECTOR v;
    VECTOR p;
    VECTOR hole;

    h = GroundHeight(obj->pos.x, obj->pos.y);
    save = &OBJ_FIELD(obj, PLACE, 0x54);
    deep = 0;
    *save = obj->place;
    MoveDeathEffects(obj);
    model = OBJ_FIELD(obj, char *, 0x30) ? OBJ_FIELD(obj, char *, 0x30) : (char *)obj->unknown2c;
    if (!model)
        return;
    if (g_Frame - OBJ_FIELD(obj, int, 0x150) > 0x1f0 && !(OBJ_FIELD(obj, int, 0x244) & 1)) {
        OBJ_FIELD(obj, int, 0x244) |= 1;
        AddHullSound(4, 4, g_Snd_SHIP_GNRLALARM, obj);
        AddHullSound(1, 1, g_Snd_SHIP_FIREALARM, obj);
    }
    if (g_Sky.water - h > 0x140000)
        deep = 1;
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    obj->pos.z += obj->motion[2];
    obj->motion[0] = (int)(obj->motion[0] * 0.995f);
    if (abs(obj->motion[0]) < 8)
        obj->motion[0] = 0;
    obj->motion[1] = (int)(obj->motion[1] * 0.995f);
    if (abs(obj->motion[1]) < 8)
        obj->motion[1] = 0;
    s = obj->unknown12c;
    if (s)
        PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, s);
    else if (obj->def && (s = obj->def->unknown184) != 0)
        PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, s);
    else
        PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    off = 0x80;
    e = &OBJ_FIELD(obj, EFFECT *, 0x1e0);
    for (i = 1; i < *(cnt = &OBJ_FIELD(OBJ_FIELD(model, char *, 0x90), int, 0x10)); i++, off += 0x80, e++) {
        if (off > 0x400)
            break;
        n = i + *cnt;
        part = OBJ_FIELD(OBJ_FIELD(model, char *, 0x84), char *, 0x4c) + off;
        v.x = OBJ_FIELD(part, int, 0x34);
        v.y = OBJ_FIELD(part, int, 0x38);
        v.z = OBJ_FIELD(part, int, 0x3c) - OBJ_FIELD(part, int, 0x64);
        TransformDir(&OBJ_FIELD(obj, MATRIX, 0x88), &v, &v);
        if (*e) {
            p.x = obj->pos.x + v.x;
            p.y = v.y + obj->pos.y;
            p.z = v.z + obj->pos.z;
            MoveParticle(*e, &p, 0);
        }
        if (v.z + obj->pos.z > g_Sky.water) {
            if (off < 0x200) {
                if (!(rand() % 20000)) {
                    PlaySoundDelayed(g_a020a0, &obj->pos, 0);
                    SpawnNamedEffect(0, 0, obj->pos.x + v.x, v.y + obj->pos.y, v.z + obj->pos.z,
                                     "Effect_FireballOnly");
                    if (g_IsHost) {
                        hole.x = obj->pos.x + v.x;
                        hole.y = v.y + obj->pos.y;
                        hole.z = v.z + obj->pos.z;
                        AddHole(g_a0534c, &hole, 0, 0, 0, 0, 0, 0x40a00000);
                    }
                }
            }
            if (off >= 0x200 && !(obj->hitmask & (1 << n)))
                continue;
            if (!(g_Frame & 0x3f)) {
                if (*e) {
                    StopEffect(*e);
                    *e = 0;
                } else
                    PlaySoundDelayed((void *)g_Snd_FLAME_ON, &obj->pos, obj);
                VECTOR q;

                q.x = obj->pos.x + v.x;
                q.y = v.y + obj->pos.y;
                q.z = v.z + obj->pos.z;
                *e = SpawnEffect(obj, 0, &q, g_Effect_ShipSmoke);
                if (*e)
                    SetEffectCallback(*e, (DFINT)NoTarget, (WEAPON *)e);
            }
        } else if (*e) {
            PlaySoundDelayed((void *)g_Snd_FLAME_OFF, &obj->pos, obj);
            StopEffect(*e);
            *e = 0;
            if (!OBJ_FIELD(obj, int, 0x200) && obj->pitch > 0x7000000 && (g_Frame & 1)) {
                OBJ_FIELD(obj, int, 0x200) = 1;
                if (rand() % 4 > 0) {
                    SpawnNamedEffect(0, 0, obj->pos.x + v.x, v.y + obj->pos.y, g_Sky.water,
                                     "Effect_BoatExp_OilFire");
                    PlaySoundDelayed((void *)g_Snd_FLAME_ON, &obj->pos, obj);
                }
            }
        }
    }
    if (obj->motion[0] || obj->motion[1])
        return;
    if (!OBJ_FIELD(obj, int, 0x80) || obj->pos.z + 0x10000 < g_Sky.water) {
        RemoveHullSound(obj, g_Snd_SHIP_FIREALARM);
        RemoveHullSound(obj, g_Snd_SHIP_GNRLALARM);
        RemoveHullSound(obj, g_Snd_SHIP_HORN);
    }
    u = OBJ_FIELD(obj, unsigned int, 0x244);
    if (OBJ_FIELD(obj, int, 0x80)) {
        if ((u & 1) && !(u & 2)) {
            OBJ_FIELD(obj, int, 0x244) = u | 2;
            AddHullSound(0xc, 0x12, g_Snd_SHIP_HORN, obj);
        }
        if (!(OBJ_FIELD(obj, int, 0x244) & 4)) {
            OBJ_FIELD(obj, int, 0x244) |= 4;
            AddHullSound(2, 3, g_Snd_SHIP_WATERFLOW, obj);
        }
        if (!(OBJ_FIELD(obj, int, 0x244) & 8)) {
            OBJ_FIELD(obj, int, 0x244) |= 8;
            AddHullSound(5, 8, g_Snd_SHIP_CREAK, obj);
        }
        if (!(OBJ_FIELD(obj, int, 0x244) & 0x10)) {
            OBJ_FIELD(obj, int, 0x244) |= 0x10;
            AddHullSound(3, 6, g_Snd_SHIP_GURGLE, obj);
        }
        r = OBJ_FIELD(obj, int, 0x78);
        obj->roll += r;
        roll = obj->roll;
        obj->motion[2]--;
        if (r < 0) {
            if (roll < OBJ_FIELD(obj, int, 0x80)) {
                OBJ_FIELD(obj, int, 0x80) = 0;
                OBJ_FIELD(obj, int, 0x244) = 0;
                RemoveHullSounds(obj);
            }
        } else if (r > 0 && roll > OBJ_FIELD(obj, int, 0x80)) {
            OBJ_FIELD(obj, int, 0x80) = 0;
            OBJ_FIELD(obj, int, 0x244) = 0;
            RemoveHullSounds(obj);
        }
    } else {
        if (!(u & 2)) {
            OBJ_FIELD(obj, int, 0x244) = u | 2;
            AddHullSound(2, 3, g_Snd_SHIP_WATERFLOW, obj);
        }
        if (!(OBJ_FIELD(obj, int, 0x244) & 4)) {
            OBJ_FIELD(obj, int, 0x244) |= 4;
            AddHullSound(2, 4, g_Snd_SHIP_GURGLE, obj);
        }
        if (!(OBJ_FIELD(obj, int, 0x244) & 0x20)) {
            OBJ_FIELD(obj, int, 0x244) |= 0x20;
            AddHullSound(3, 6, g_Snd_SHIP_CRUSH, obj);
            AddHullSound(3, 6, g_Snd_SHIP_CREAK, obj);
        }
        if (deep) {
            if (!(OBJ_FIELD(obj, int, 0x244) & 8)) {
                OBJ_FIELD(obj, int, 0x244) |= 8;
                PlaySoundDelayed((void *)g_Snd_SHIP_HEEL, &obj->pos, obj);
            }
            if (obj->pitch < 0x40000000) {
                r = OBJ_FIELD(obj, int, 0x78);
                u = (unsigned int)obj->roll;
                if (r < 0) {
                    if (u > 0x80000000)
                        obj->roll = (r >> 1) + u + (r >> 2);
                } else if (u < 0x80000000)
                    obj->roll = (r >> 1) + u + (r >> 2);
                if (!(OBJ_FIELD(obj, int, 0x244) & 0x10)) {
                    OBJ_FIELD(obj, int, 0x244) |= 0x10;
                    PlaySoundDelayed((void *)g_Snd_SHIP_HEEL, &obj->pos, obj);
                }
                obj->pitch += OBJ_FIELD(obj, int, 0x7c);
                OBJ_FIELD(obj, int, 0x7c) += 0x400;
            }
            if (obj->pitch > 0x10000000) {
                if (OBJ_FIELD(obj, int, 0x244) & 0x20) {
                    OBJ_FIELD(obj, int, 0x244) &= ~0x20;
                    RemoveHullSound(obj, g_Snd_SHIP_CRUSH);
                    RemoveHullSound(obj, g_Snd_SHIP_CREAK);
                }
                if (!(OBJ_FIELD(obj, int, 0x244) & 0x80)) {
                    OBJ_FIELD(obj, int, 0x244) |= 0x80;
                    AddHullSound(2, 4, g_Snd_SHIP_CRUSH, obj);
                }
                if (!(OBJ_FIELD(obj, int, 0x244) & 0x40)) {
                    OBJ_FIELD(obj, int, 0x244) |= 0x40;
                    AddHullSound(2, 4, g_Snd_SHIP_WATERSUCK, obj);
                }
                obj->motion[2] -= 5;
                t = g_Frame - OBJ_FIELD(obj, int, 0x150);
                m = 7;
                if (t > 0x7c)
                    m = 0x10;
                if (t > 0x3e)
                    m = 0x20;
                if ((g_Frame & m) == m) {
                    VECTOR q;

                    q.x = obj->pos.x;
                    q.y = obj->pos.y;
                    q.z = g_Sky.water;
                    SpawnEffect(0, 0, &q, g_Effect_Boatexp_Bub2m);
                }
                if ((g_Frame & 7) == 7) {
                    VECTOR q;

                    q.x = obj->pos.x;
                    q.y = obj->pos.y;
                    q.z = g_Sky.water;
                    SpawnEffect(0, 0, &q, g_e91de0);
                }
            }
        } else
            obj->motion[2] -= 5;
    }
    if (obj->pos.z + OBJ_FIELD(model, int, 0x60) < g_Sky.water
        && obj->pos.z - obj->motion[2] + OBJ_FIELD(model, int, 0x60) >= g_Sky.water) {
        PlaySoundDelayed((void *)g_Snd_SHIP_GONE, &obj->pos, obj);
        OBJ_FIELD(obj, int, 0x244) = 0;
        RemoveHullSounds(obj);
    }
    if (deep) {
        if (obj->pos.z + OBJ_FIELD(model, int, 0x60) < h) {
            VECTOR q;

            q.x = obj->pos.x;
            q.y = obj->pos.y;
            q.z = g_Sky.water;
            SpawnEffect(0, 0, &q, g_Effect_Boatexp_Lastbubm);
            OBJ_FIELD(obj, int, 0x244) = 0;
            RemoveHullSounds(obj);
            if (g_IsHost)
                FinishObject(obj);
        }
    } else if (obj->pos.z < h) {
        VECTOR q;

        q.x = obj->pos.x;
        q.y = obj->pos.y;
        q.z = g_Sky.water;
        SpawnEffect(0, 0, &q, g_Effect_Boatexp_Lastbubm);
        OBJ_FIELD(obj, int, 0x244) = 0;
        RemoveHullSounds(obj);
        OBJ_FIELD(obj, int, 0x224) = 0;
        OBJ_FIELD(obj, int, 0x228) = 0;
        obj->pos.z = h;
        *save = obj->place;
    }
}

// 0x45a870: a destroyed ship burns: it slows down (0.995 of its speed in
// each frame), its alarms sound, the points 1..7 of its model (above the
// water) smoke, with fireballs at the first three; stopped, it heels to the
// roll OBJECT+0x80 with its horn, then it stops with a last bubble.
void ShipBurnObject(OBJECT *obj)
{
    int i, bit;
    MODEL *model;
    char *pt;
    int r, roll;
    VECTOR v;
    VECTOR hole;

    GroundHeight(obj->pos.x, obj->pos.y);
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    model = OBJ_FIELD(obj, MODEL *, 0x30) ? OBJ_FIELD(obj, MODEL *, 0x30) : (MODEL *)obj->unknown2c;
    if (!model)
        return;
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    obj->pos.z += obj->motion[2];
    obj->motion[0] = (int)(obj->motion[0] * 0.995f);
    if (abs(obj->motion[0]) < 8)
        obj->motion[0] = 0;
    obj->motion[1] = (int)(obj->motion[1] * 0.995f);
    if (abs(obj->motion[1]) < 8)
        obj->motion[1] = 0;
    if (g_Frame - OBJ_FIELD(obj, int, 0x150) > 0x1f0 && !(OBJ_FIELD(obj, int, 0x244) & 1)) {
        OBJ_FIELD(obj, int, 0x244) |= 1;
        AddHullSound(4, 4, g_Snd_SHIP_GNRLALARM, obj);
        AddHullSound(1, 1, g_Snd_SHIP_FIREALARM, obj);
    }
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
    for (i = 1; i < OBJ_FIELD(OBJ_FIELD(model, char *, 0x90), int, 0x10); i++) {
        if (i > 8)
            break;
        bit = OBJ_FIELD(OBJ_FIELD(model, char *, 0x90), int, 0x10) + i;
        pt = OBJ_FIELD(OBJ_FIELD(model, char *, 0x84), char *, 0x4c) + i * 0x80;
        v.x = OBJ_FIELD(pt, int, 0x34);
        v.y = OBJ_FIELD(pt, int, 0x38);
        v.z = OBJ_FIELD(pt, int, 0x3c) - OBJ_FIELD(pt, int, 0x64);
        TransformDir(&OBJ_FIELD(obj, MATRIX, 0x88), &v, &v);
        if (obj->pos.z + v.z > g_Sky.water) {
            if (i < 4 && !(rand() % 20000)) {
                PlaySoundDelayed(g_a020a0, &obj->pos, 0);
                SpawnNamedEffect(0, 0, obj->pos.x + v.x, v.y + obj->pos.y, obj->pos.z + v.z, "Effect_FireballOnly");
                if (g_IsHost) {
                    hole.x = obj->pos.x + v.x;
                    hole.y = v.y + obj->pos.y;
                    hole.z = obj->pos.z + v.z;
                    AddHole(g_a0534c, &hole, 0, 0, 0, 0, 0, 0x40400000);
                }
            }
            if ((i < 4 || (OBJ_FIELD(obj, unsigned int, 0x104) & (1 << bit))) && !(g_Frame & 0x3f)) {
                if (SMOKE(i)) {
                    StopEffect(SMOKE(i));
                    SMOKE(i) = 0;
                }
                VECTOR w;

                w.x = obj->pos.x + v.x;
                w.y = v.y + obj->pos.y;
                w.z = obj->pos.z + v.z;
                SMOKE(i) = SpawnEffect(obj, 0, &w, g_Effect_ShipSmoke);
            } else {
                EFFECT *fx = SMOKE(i);

                if (fx) {
                    OBJ_FIELD(fx, int, 4) = obj->pos.x + v.x;
                    OBJ_FIELD(fx, int, 8) = v.y + obj->pos.y;
                    OBJ_FIELD(fx, int, 0xc) = obj->pos.z + v.z;
                }
            }
        } else if (SMOKE(i)) {
            StopEffect(SMOKE(i));
            SMOKE(i) = 0;
        }
    }
    if (obj->motion[0] || obj->motion[1])
        return;
    if ((g_Frame & 7) == 7) {
        VECTOR w;

        w.x = obj->pos.x;
        w.y = obj->pos.y;
        w.z = g_Sky.water;
        SpawnEffect(0, 0, &w, g_e91de0);
    }
    if (OBJ_FIELD(obj, int, 0x80)) {
        if ((OBJ_FIELD(obj, int, 0x244) & 1) && !(OBJ_FIELD(obj, int, 0x244) & 2)) {
            OBJ_FIELD(obj, int, 0x244) |= 2;
            AddHullSound(0xc, 0x12, g_Snd_SHIP_HORN, obj);
        }
        r = OBJ_FIELD(obj, int, 0x78);
        obj->roll += r;
        roll = obj->roll;
        if (r < 0) {
            if (roll < OBJ_FIELD(obj, int, 0x80))
                OBJ_FIELD(obj, int, 0x80) = 0;
        } else if (r > 0 && roll > OBJ_FIELD(obj, int, 0x80))
            OBJ_FIELD(obj, int, 0x80) = 0;
    } else {
        VECTOR w;

        w.x = obj->pos.x;
        w.y = obj->pos.y;
        w.z = g_Sky.water;
        SpawnEffect(0, 0, &w, g_Effect_Boatexp_Lastbubm);
        OBJ_FIELD(obj, int, 0x224) = 0;
        OBJ_FIELD(obj, int, 0x228) = 0;
        OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
        RemoveHullSounds(obj);
    }
}
}

// 0x45acf0: the death of a boat: it sinks (fn moves it) with a fireball
// on the water.
void DeathFireball(OBJECT *obj, DFINT fn, int b)
{
    VECTOR pos;
    DFINT model;

    model = OBJ_FIELD(obj, int, 0x30);
    if (!model)
        model = obj->unknown2c;
    pos.x = obj->pos.x;
    pos.y = obj->pos.y;
    pos.z = g_Sky.water + 0x4000;
    if (!model)
        return;
    BreakVehicle(obj, fn, b);
    AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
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

extern "C" void DeathSink(OBJECT *obj, DFINT fn, int b);

// 0x45b0c0: the death of a boat: fire and smoke at its place and at both
// sides (half the width of its model to the left and to the right, on the
// water), then it sinks and turns (fn moves it; with a carrier AI that has
// a move function, fn replaces that one).
void DeathSink(OBJECT *obj, DFINT fn, int b)
{
    VECTOR v;
    char *ai;
    DFINT model;
    int w;

    ai = OBJ_FIELD(obj, char *, 0x34);
    GroundHeight(obj->pos.x, obj->pos.y);
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    model = OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c;
    if (!model)
        return;
    BreakVehicle(obj, fn, b);
    AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0x41200000);
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&OBJ_FIELD(obj, MATRIX, 0x88), &obj->place);
    }
    SpawnEffect(obj, 0, &obj->pos, g_e91df4);
    SpawnEffect(obj, 0, &obj->pos, g_e91e20);
    w = OBJ_FIELD(model, int, 0x60) >> 1;
    v.x = w;
    v.y = 0;
    v.z = 0;
    TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), &v, &v);
    v.z = g_Sky.water;
    SpawnEffect(obj, 0, &v, g_e91df0);
    v.z = obj->pos.z + 0xc0000;
    SpawnEffect(obj, 0, &v, g_e91e20);
    v.x = -w;
    v.y = 0;
    v.z = 0;
    TransformPoint(&OBJ_FIELD(obj, MATRIX, 0x88), &v, &v);
    v.z = g_Sky.water;
    SpawnEffect(obj, 0, &v, g_e91df0);
    SpawnEffect(obj, 0, &v, g_e91df4);
    v.z = obj->pos.z + 0x80000;
    SpawnEffect(obj, 0, &v, g_e91e20);
    PlaySoundDelayed(g_a020a0, &obj->pos, obj);
    if (*((char *)obj->def + 0x4f6) && ai) {
        if (OBJ_FIELD(ai, int, 0x234))
            OBJ_FIELD(ai, int, 0x234) = fn;
        else
            obj->func224 = (OBJFN)fn;
    } else
        obj->func224 = (OBJFN)fn;
    OBJ_FIELD(obj, int, 0x228) = 0;
    OBJ_FIELD(obj, int, 0x78) = RandomRange(0.5f, 1.0f) / 62;
    OBJ_FIELD(obj, int, 0x80) = RandomRange(35.0f, 55.0f);
    if (g_Frame & 1) {
        OBJ_FIELD(obj, int, 0x80) = -OBJ_FIELD(obj, int, 0x80);
        OBJ_FIELD(obj, int, 0x78) = -OBJ_FIELD(obj, int, 0x78);
    }
}

// 0x45ae00: the death of a vehicle that falls and turns (fn moves it).
void DeathFall(OBJECT *obj, DFINT fn, int b)
{
    if (!OBJ_FIELD(obj, int, 0x30) && !obj->unknown2c)
        return;
    BreakVehicle(obj, fn, b);
    AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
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
void Explode45b330(OBJECT *obj, DFINT a, int b)
{
    BreakVehicle(obj, a, b);
    AddHole(g_a0534c, &obj->pos, obj, 0, 0, 0, 0, 0);
}

// 0x45b370: near: retail stores the two zeros as constants, VC6 here with
// a zero register (retail also pops the argument of RemoveHullSounds after
// the copy of the place). Tried: volatile stores, i set before the loop; in wave 2:
// float, __int64 and double zeros, memcpy for the copy, the copy and the
// zeros in a static helper; in wave 5: memset of the 8 bytes (a zero
// register also). An object stops moving: the effect of its stop, and its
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

// 0x45bfb0: kills an object with the effect of its kind. The found case
// goes to the last call with a goto: VC6 makes a copy of the call there,
// reads arg from the stack each time and saves esi and edi after the
// first call. With the call written two times, arg is kept in edi and
// the registers are saved at the entry.
void KillObjectBy(OBJECT *obj, int arg)
{
    DEATHFX *d;

    if (obj == 0)
        return;
    if (OBJ_FIELD(obj, char, 0x285))
        ClearMineField(obj);
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    d = g_DeathFx;
    if (obj->def) {
        for (; d->kind; d++) {
            if (d->kind == OBJ_FIELD(obj->def, unsigned char, 0x166)) {
                d->fn(obj, d->arg, arg);
                obj->flags |= d->flags;
                goto done;
            }
        }
        BreakVehicle(obj, 0, arg);
        obj->flags = (obj->flags & ~0x80000) | 0xc;
    }
done:
    StartDeathEffects(obj, arg);
}

// A matrix of floats (world.h).
struct FMATRIX {
    float m[16];
};

// A 3D vector of floats (d3d8types.h's D3DVECTOR).
struct FVECTOR {
    float x, y, z;
};

// The model of a part of an object type with its levels of detail (as
// render1.h's HULLMODEL; GMODEL+0x10 is its count of parts).
struct LODMODEL {
    char unknown00[0x1c];
    int numlods;                                // +0x1c
    char unknown20[0x90 - 0x20];
    char *lods[4];                              // +0x90, GMODEL
};

extern FMATRIX g_DrawMatrices[50];                           // 0x96d208
extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern "C" {
FMATRIX *GetUnknownbe96e0(void);                             // 0x4fd840
void MatrixFromF(MATRIX *m, FMATRIX *from);                  // 0x55d4e0 (fixmath.cpp)
void VecToD3D(FVECTOR *out, VECTOR *v);                      // 0x55d5d0 (fixmath.cpp)
void DrawModels(char *model, FMATRIX *m);                    // 0x4ffb20
}

// 0x458ca0: the draw of the muzzle flash of the weapon that a vehicle has
// chosen (type 0x1132, or 0x1133 for flag 0x1000), at the level lod of
// its model: at the place of the weapon in the matrix of the vehicle.
void DrawVehicleFlash(OBJECT *obj, int lod)
{
    FMATRIX f;
    MATRIX m;
    int *w;
    int i;
    int n;
    LODMODEL *model;
    char *part;
    VECTOR v;
    FVECTOR d;
    int def;

    i = VehicleWeapon2(obj, (int *)&w);
    if (i == -1)
        return;
    if (obj->flags & 0x1000)
        def = FindObjDef(0x1133);
    else
        def = FindObjDef(0x1132);
    model = (LODMODEL *)g_ObjDefs[def].model;
    if (!model || !model->lods)
        return;
    if (lod >= model->numlods)
        lod = model->numlods - 1;
    if (lod < 0)
        return;
    part = model->lods[lod];
    if (!part)
        return;
    {
        FMATRIX *fp = GetUnknownbe96e0();

        f = fp[i];
    }
    MatrixFromF(&m, &f);
    v.x = w[0];
    v.y = w[1];
    v.z = w[2];
    TransformPoint(&m, &v, &v);
    VecToD3D(&d, &v);
    *(FVECTOR *)&f.m[12] = d;
    for (n = 0; n < *(int *)(part + 0x10); n++)
        g_DrawMatrices[n] = f;
    DrawModels(part, g_DrawMatrices);
}

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Time7c72d0 (*(unsigned int *)((char *)&g_Clock + 0x18)) // 0x7c72d0
extern "C" {
void TranslationMatrix(MATRIX *m, int x, int y, int z);      // 0x55ea30 (fixmath.cpp)
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *out);           // 0x55ea70 (fixmath.cpp)
void FPlaceMatrix(FMATRIX *m, PLACE *place);                 // 0x55db60 (fixmath.cpp)
void DrawModels2(char *model, FMATRIX *m);                   // 0x4ffba0
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400 (fixmath.cpp)
void DrawVehicle(char *model, int unused, OBJECT *obj, int lod);
void DrawTurretVehicle(char *model, int unused, OBJECT *obj, int lod);
}

extern "C" {
void DrawRope(OBJECT *obj);                             // 0x44c380 (attach.cpp)
void DrawHelicopter(char *model, int unused, OBJECT *obj, int lod);
}

// Hides the part c of the matrices of the draw (0: none).
#define HIDEPART(c) \
    if ((c) != 0) \
        g_DrawMatrices[c].m[15] = 0.0f;

// 0x457a70: the draw of a helicopter with the model of the level lod: as
// DrawVehicle, with the blinking lights (flags 0x800 and 0x1000), the
// rotors (OBJDEF+0x790..0x797: the parts of the slow and of the fast
// rotors, the doors) by the speed of the rotor (+0x18c).
void DrawHelicopter(char *model, int unused, OBJECT *obj, int lod)
{
    MATRIX m;
    FMATRIX f;
    MATRIX t;
    MATRIX r;
    FMATRIX *mats;
    MODEL *mdl;
    char *part;
    int first;
    int i;
    int w;
    int n;

    VehicleLight(obj);
    if (obj->def && (obj->def->flags & 0x1000))
        DrawRope(obj);
    if (OBJ_FIELD(model, short, 0x3a) && model + 0x20) {
        g_AnimRegs[1] = g_Time7c72d0 / OBJ_FIELD(model, short, 0x3a);
        g_AnimRegs[1] %= OBJ_FIELD(model, short, 0x22);
    }
    if (obj->flags & 0x800) {
        n = g_Frame & 3;
        if (!n)
            n = 1;
        g_AnimRegs[1] = n;
    } else
        g_AnimRegs[1] = 0;
    if (obj->flags & 0x1000) {
        n = g_Frame & 3;
        if (!n)
            n = 1;
        g_AnimRegs[2] = n;
    } else
        g_AnimRegs[2] = 0;
    if (obj->partmask) {
        first = 0;
        for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
            if (!(obj->partmask & (1 << i))) {
                first = i;
                break;
            }
        mdl = (MODEL *)OBJ_FIELD(obj, int, 0x30);
        if (!mdl) {
            mdl = (MODEL *)obj->unknown2c;
            if (!mdl)
                return;
        }
        part = OBJ_FIELD(mdl->mesh, char *, 0x4c) + first * 0x80;
        TranslationMatrix(&t, -OBJ_FIELD(part, int, 0x34), -OBJ_FIELD(part, int, 0x38), -OBJ_FIELD(part, int, 0x3c));
        if (obj->unknown12c)
            PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&m, &obj->place);
        MulMatrix(&m, &t, &r);
        FMatrixFrom(&f, &r);
    } else
        FPlaceMatrix(&f, &obj->place);
    for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
        g_DrawMatrices[i] = f;
    for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
        if (obj->partmask & (1 << i))
            g_DrawMatrices[i].m[15] = 0.0f;
    if (obj->flags & 0x2000)
        HIDEPART(*((char *)obj->def + 0x796))
    if (!OBJ_FIELD(obj, int, 0x18c))
        HIDEPART(*((char *)obj->def + 0x797))
    if (OBJ_FIELD(obj, int, 0x18c) > 0x28f5c27)
        HIDEPART(*((char *)obj->def + 0x790))
    if (OBJ_FIELD(obj, int, 0x18c) < 0x28f5c27)
        HIDEPART(*((char *)obj->def + 0x791))
    if (OBJ_FIELD(obj, int, 0x18c) > 0x28f5c27)
        HIDEPART(*((char *)obj->def + 0x794))
    if (OBJ_FIELD(obj, int, 0x18c) < 0x28f5c27)
        HIDEPART(*((char *)obj->def + 0x795))
    mats = GetUnknownbe96e0();
    w = VehicleWeapon2(obj, 0);
    if (w != -1 && mats)
        mats[w] = g_DrawMatrices[w];
    if (OBJ_FIELD(model, unsigned char, 0x50) & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    DrawVehicleFlash(obj, lod);
    g_AnimRegs[1] = 0;
}

// 0x458e30: the draw of a vehicle with the model of the level lod: the
// frame of its animation, the matrix of its place (from its first part
// that is not gone, when parts are gone), the parts that are gone hidden,
// the matrix of the weapon it has chosen, then its muzzle flash.
void DrawVehicle(char *model, int unused, OBJECT *obj, int lod)
{
    MATRIX m;
    FMATRIX f;
    MATRIX t;
    MATRIX r;
    FMATRIX *mats;
    char *part;
    int first;
    int i;
    int w;

    ObjectLight2(obj);
    if (OBJ_FIELD(model, short, 0x3a) && model + 0x20) {
        g_AnimRegs[1] = g_Time7c72d0 / OBJ_FIELD(model, short, 0x3a);
        g_AnimRegs[1] %= OBJ_FIELD(model, short, 0x22);
    }
    if (obj->partmask) {
        first = 0;
        for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
            if (!(obj->partmask & (1 << i))) {
                first = i;
                break;
            }
        part = OBJ_FIELD(((MODEL *)(OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c))->mesh, char *, 0x4c) + first * 0x80;
        TranslationMatrix(&t, -OBJ_FIELD(part, int, 0x34), -OBJ_FIELD(part, int, 0x38), -OBJ_FIELD(part, int, 0x3c));
        if (obj->unknown12c)
            PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&m, &obj->place);
        MulMatrix(&m, &t, &r);
        FMatrixFrom(&f, &r);
    } else
        FPlaceMatrix(&f, &obj->place);
    for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
        g_DrawMatrices[i] = f;
    for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
        if (obj->partmask & (1 << i))
            g_DrawMatrices[i].m[15] = 0.0f;
    mats = GetUnknownbe96e0();
    w = VehicleWeapon2(obj, 0);
    if (w != -1 && mats) {
        if (w < OBJ_FIELD(model, int, 0x10))
            mats[w] = g_DrawMatrices[w];
        else
            mats[w] = g_DrawMatrices[0];
    }
    if (OBJ_FIELD(model, unsigned char, 0x50) & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    DrawVehicleFlash(obj, lod);
    g_AnimRegs[1] = 0;
}

// 0x459110: the draw of a vehicle with a turret (as DrawVehicle; the
// parts of OBJDEF+0x790..0x797 by its state and the speed of its rotor).
void DrawTurretVehicle(char *model, int unused, OBJECT *obj, int lod)
{
    MATRIX m;
    FMATRIX f;
    MATRIX t;
    MATRIX r;
    FMATRIX *mats;
    char *part;
    int first;
    int i;
    int w;

    TurretLight(obj);
    if (OBJ_FIELD(model, short, 0x3a) && model + 0x20) {
        g_AnimRegs[1] = g_Time7c72d0 / OBJ_FIELD(model, short, 0x3a);
        g_AnimRegs[1] %= OBJ_FIELD(model, short, 0x22);
    }
    if (obj->partmask) {
        first = 0;
        for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
            if (!(obj->partmask & (1 << i))) {
                first = i;
                break;
            }
        part = OBJ_FIELD(((MODEL *)(OBJ_FIELD(obj, int, 0x30) ? OBJ_FIELD(obj, int, 0x30) : obj->unknown2c))->mesh, char *, 0x4c) + first * 0x80;
        TranslationMatrix(&t, -OBJ_FIELD(part, int, 0x34), -OBJ_FIELD(part, int, 0x38), -OBJ_FIELD(part, int, 0x3c));
        if (obj->unknown12c)
            PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(&m, &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(&m, &obj->place);
        MulMatrix(&m, &t, &r);
        FMatrixFrom(&f, &r);
    } else
        FPlaceMatrix(&f, &obj->place);
    for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
        g_DrawMatrices[i] = f;
    for (i = 0; i < OBJ_FIELD(model, int, 0x10); i++)
        if (obj->partmask & (1 << i))
            g_DrawMatrices[i].m[15] = 0.0f;
    if (obj->flags & 0x2000) {
        HIDEPART(*((char *)obj->def + 0x796))
    } else if (!obj->motion[0] && !obj->motion[1] && !obj->motion[2]) {
        HIDEPART(*((char *)obj->def + 0x797))
    }
    if (OBJ_FIELD(obj, int, 0x18c) > 0x28f5c27) {
        HIDEPART(*((char *)obj->def + 0x790))
        HIDEPART(*((char *)obj->def + 0x792))
    }
    if (OBJ_FIELD(obj, int, 0x18c) < 0x28f5c27) {
        HIDEPART(*((char *)obj->def + 0x791))
        HIDEPART(*((char *)obj->def + 0x793))
    }
    mats = GetUnknownbe96e0();
    w = VehicleWeapon2(obj, 0);
    if (w != -1 && mats) {
        if (w < OBJ_FIELD(model, int, 0x10))
            mats[w] = g_DrawMatrices[w];
        else
            mats[w] = g_DrawMatrices[0];
    }
    if (OBJ_FIELD(model, unsigned char, 0x50) & 1)
        DrawModels2(model, g_DrawMatrices);
    else
        DrawModels(model, g_DrawMatrices);
    DrawVehicleFlash(obj, lod);
    g_AnimRegs[1] = 0;
}


// 0x455c50: the riders of a vehicle move with it: each takes the place of
// its seat (and the speed of the vehicle while it lives).
// near: scheduling (retail loads the rider for its test before the store
// of z, and reloads ai before obj at the end of the loop). A struct copy of
// the position and the test the other way do not change it.
// Wave 6: no change from: the order of the declarations (three orders), an
// `if (off)` block in place of `continue`, memcpy for the copy of the
// place, `p->pos = v`, v read field by field, `health < 1`. The stores
// through r->place give other code (333 bytes).
void MoveRiders(OBJECT *obj)
{
    MATRIX m;
    VEHAI *ai;
    int i;
    VECTOR v;
    VECTOR *off;
    OBJECT *r;
    PLACE *p;

    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    if (ai->carryfn)
        ai->carryfn(obj);
    if (!ai->numseats)
        return;
    if (obj->unknown12c)
        PlaceMatrixEx(&m, &obj->place, obj->unknown12c);
    else if (obj->def && OBJ_FIELD(obj->def, int, 0x184))
        PlaceMatrixEx(&m, &obj->place, OBJ_FIELD(obj->def, int, 0x184));
    else
        PlaceMatrix(&m, &obj->place);
    for (i = 0; i < ai->numseats; i++) {
        off = ai->seats[i].offset;
        if (!off)
            continue;
        r = ai->seats[i].obj;
        p = &r->place;
        *p = obj->place;
        v = *off;
        TransformPoint(&m, &v, &v);
        p->pos.x = v.x;
        p->pos.y = v.y;
        p->pos.z = v.z;
        if (r->health <= 0 || (r->flags & 0xc))
            memset(r->motion, 0, sizeof(r->motion));
        else
            memcpy(r->motion, obj->motion, sizeof(r->motion));
    }
}

extern "C" {
extern "C++" void VehicleBob(OBJECT *obj);                                // 0x44c910 (attach.cpp)
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
void MatrixColumn0(MATRIX *m, VECTOR *v);                    // 0x560310 (fixmath.cpp)
void PointEffects(OBJECT *obj, MODEL *model, char *name, int particle); // 0x454eb0 (rockets.cpp)
}
extern int g_Effect_sboatwake;                               // 0xe91dc4 (ptlfiles.cpp)
extern int g_Effect_DebrisSmokes;                            // 0xe91e14 (ptlfiles.cpp)
extern int g_Effect_sboatwakef;                              // 0xe91dc8 (ptlfiles.cpp)

#ifndef RAD2ANGLE
#define RAD2ANGLE 683565275.57643158                // 0x611420, 2^31/pi
#endif

extern "C" {

// 0x455db0: the update of a boat ("cbot"): a client moves it to the place
// from the server; the server drives it: the turn to its heading, the
// thrust (VEHAI+0x21c) on its axis, the drag, the heel in the turns, the
// wakes "FX00" and "FX01", the waves of the water, and the engine sound.
// near: the stack slots and the registers.
void BoatUpdate(OBJECT *obj)
{
    VEHAI *ai;
    int turn, max;
    int vol;
    int a;
    int z;
    int s, c;
    int sp;
    int t;
    float f;
    VECTOR axis;
    MATRIX m;
    VECTOR pos;

    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (OBJ_FIELD(ai->def, int, 0x14) != 1) {
        if (ai->laststate == 0x18)
            return;
        VehicleBob(obj);
        if (ai->laststate == 0x17)
            return;
    } else {
        if (ai->laststate == 0x17 || ai->laststate == 0x18)
            ai->unknown21c = 0;
        VehicleBob(obj);
    }
    if (!g_IsHost) {
        if (obj->flags & 4)
            return;
        ai->place.pos.x += obj->motion[0];
        ai->place.pos.y += obj->motion[1];
        ai->place.pos.z += obj->motion[2];
        obj->pos.x += (ai->place.pos.x - obj->pos.x) >> 4;
        obj->pos.y += (ai->place.pos.y - obj->pos.y) >> 4;
        obj->pos.z += (ai->place.pos.z - obj->pos.z) >> 4;
        obj->roll += (ai->place.angle.z - obj->roll) >> 4;
        obj->yaw += (ai->place.angle.x - obj->yaw) >> 4;
        obj->pitch += (ai->place.angle.y - obj->pitch) >> 4;
        OBJ_FIELD(ai, int, 0x1e0) += (OBJ_FIELD(ai, int, 0x1f8) - OBJ_FIELD(ai, int, 0x1e0)) >> 4;
        OBJ_FIELD(ai, int, 0x1dc) += (OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc)) >> 4;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    } else {
        max = OBJ_FIELD(ai->def, int, 200);
        turn = (ai->unknown20c - obj->yaw + 8) >> 4;
        if (turn > max)
            turn = max;
        if (turn < -max)
            turn = -max;
        OBJ_FIELD(obj, int, 0x80) = 0;
        OBJ_FIELD(obj, int, 0x7c) = 0;
        obj->motion[3] = turn;
        PlaceMatrix(&m, &obj->place);
        MatrixColumn0(&m, &axis);
        obj->motion[0] = ((obj->motion[0] + ((FixedMul(axis.x, ai->unknown21c) + 0x20) >> 6)) * 0xfc + 0x80) >> 8;
        obj->motion[1] = ((((FixedMul(axis.y, ai->unknown21c) + 0x20) >> 6) + obj->motion[1]) * 0xfc + 0x80) >> 8;
        if (!ai->unknown21c) {
            if (abs(obj->motion[0]) < 0x180)
                obj->motion[0] = 0;
            if (abs(obj->motion[1]) < 0x180)
                obj->motion[1] = 0;
        }
        a = (int)(atan2((double)obj->motion[1], (double)obj->motion[0]) * RAD2ANGLE);
        SinCos2(obj->yaw - a, &s, &c);
        sp = Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0);
        if (sp > 0x10000)
            sp = 0x10000;
        obj->roll += FixedMul22(s, sp) * -0x200;
        if (ai->unknown21c > 0x1000 && !(g_Frame & 1))
            PointEffects(obj, obj->model, "FX00", g_Effect_sboatwake);
        if (sp > 0x800 && !(g_Frame & 1))
            PointEffects(obj, obj->model, "FX01", g_Effect_sboatwakef);
        t = FixedMul22(c, sp);
        obj->pitch = t << 11;
        if (t > ai->unknown21c) {
            obj->motion[0] = obj->motion[0] * 0xfc >> 8;
            obj->motion[1] = obj->motion[1] * 0xfc >> 8;
        }
        obj->roll -= (obj->roll + 0x10) >> 5;
        z = GroundHeight(obj->pos.x, obj->pos.y);
        if (z <= g_Sky.water) {
            z = g_Sky.water;
            t = ((obj->pos.y + obj->pos.x) >> 12) + g_Frame * 4;
            f = t * (1.0f / 256.0f);
            obj->pitch += (int)(cos(f * 1.6) * 16777216.0);
            obj->roll += (int)(sin(f * 2.4) * 2293760.0);
            z += -0x400 - (int)(sin(f * 3.1) * -1224.0);
        }
        obj->pos.x += obj->motion[0];
        obj->motion[2] = z - obj->pos.z;
        obj->pos.z += obj->motion[2];
        obj->roll += OBJ_FIELD(obj, int, 0x80);
        obj->pos.y += obj->motion[1];
        obj->pitch += OBJ_FIELD(obj, int, 0x7c);
        obj->yaw += obj->motion[3];
        t = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
        if (abs(t) < 0x2108421)
            OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
        else if (t > 0)
            OBJ_FIELD(ai, int, 0x1dc) += 0x2108421;
        else
            OBJ_FIELD(ai, int, 0x1dc) -= 0x2108421;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    }
}
// 0x456300: the update of a boat with a rotor ("cbbt"), as BoatUpdate
// (0x455db0) with the rotor (0x458240) and other turn, heel and waves:: a client moves it to the place
// from the server; the server drives it: the turn to its heading, the
// thrust (VEHAI+0x21c) on its axis, the drag, the heel in the turns, the
// wakes "FX00" and "FX01", the waves of the water, and the engine sound.
// near: the stack slots and the registers.
void RotorBoatUpdate(OBJECT *obj)
{
    VEHAI *ai;
    int turn, max;
    int vol;
    int a;
    int z;
    int s, c;
    int sp;
    int t;
    float f;
    VECTOR axis;
    MATRIX m;
    VECTOR pos;

    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (OBJ_FIELD(ai->def, int, 0x14) != 1) {
        if (ai->laststate == 0x18)
            return;
        VehicleBob(obj);
        if (ai->laststate == 0x17)
            return;
    } else {
        if (ai->laststate == 0x17 || ai->laststate == 0x18)
            ai->unknown21c = 0;
        VehicleBob(obj);
        SpinRotor(obj, (OBJECT *)ai, 0x17, 0);
    }
    if (!g_IsHost) {
        if (obj->flags & 4)
            return;
        ai->place.pos.x += obj->motion[0];
        ai->place.pos.y += obj->motion[1];
        ai->place.pos.z += obj->motion[2];
        obj->pos.x += (ai->place.pos.x - obj->pos.x) >> 4;
        obj->pos.y += (ai->place.pos.y - obj->pos.y) >> 4;
        obj->pos.z += (ai->place.pos.z - obj->pos.z) >> 4;
        obj->roll += (ai->place.angle.z - obj->roll) >> 4;
        obj->yaw += (ai->place.angle.x - obj->yaw) >> 4;
        obj->pitch += (ai->place.angle.y - obj->pitch) >> 4;
        OBJ_FIELD(ai, int, 0x1e0) += (OBJ_FIELD(ai, int, 0x1f8) - OBJ_FIELD(ai, int, 0x1e0)) >> 4;
        OBJ_FIELD(ai, int, 0x1dc) += (OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc)) >> 4;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    } else {
        max = OBJ_FIELD(ai->def, int, 200);
        turn = (ai->unknown20c - obj->yaw + 0x20) >> 6;
        if (turn > max)
            turn = max;
        if (turn < -max)
            turn = -max;
        OBJ_FIELD(obj, int, 0x80) = 0;
        OBJ_FIELD(obj, int, 0x7c) = 0;
        obj->motion[3] = turn;
        PlaceMatrix(&m, &obj->place);
        MatrixColumn0(&m, &axis);
        obj->motion[0] = ((obj->motion[0] + ((FixedMul(axis.x, ai->unknown21c) + 0x20) >> 6)) * 0xfc + 0x80) >> 8;
        obj->motion[1] = ((((FixedMul(axis.y, ai->unknown21c) + 0x20) >> 6) + obj->motion[1]) * 0xfc + 0x80) >> 8;
        if (!ai->unknown21c) {
            if (abs(obj->motion[0]) < 0x180)
                obj->motion[0] = 0;
            if (abs(obj->motion[1]) < 0x180)
                obj->motion[1] = 0;
        }
        a = (int)(atan2((double)obj->motion[1], (double)obj->motion[0]) * RAD2ANGLE);
        SinCos2(obj->yaw - a, &s, &c);
        sp = Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0);
        if (sp > 0x10000)
            sp = 0x10000;
        obj->roll += FixedMul22(s, sp) * -0x100;
        if (ai->unknown21c > 0x1000 && !(g_Frame & 1))
            PointEffects(obj, obj->model, "FX00", g_Effect_sboatwake);
        if (sp > 0x800 && !(g_Frame & 1))
            PointEffects(obj, obj->model, "FX01", g_Effect_sboatwakef);
        t = FixedMul22(c, sp);
        obj->pitch = t << 8;
        if (t > ai->unknown21c) {
            obj->motion[0] = obj->motion[0] * 0xfc >> 8;
            obj->motion[1] = obj->motion[1] * 0xfc >> 8;
        }
        obj->roll -= (obj->roll + 0x10) >> 5;
        z = GroundHeight(obj->pos.x, obj->pos.y);
        if (z <= g_Sky.water) {
            z = g_Sky.water;
            t = ((obj->pos.y + obj->pos.x) >> 16) + g_Frame;
            f = t * (1.0f / 210.0f);
            obj->pitch += (int)(cos(f * 1.6) * 3276800.0);
            obj->roll += (int)(sin(f * 2.4) * 393216.0);
            z += -0x400 - (int)(sin(f * 3.1) * -1224.0);
        }
        obj->pos.x += obj->motion[0];
        obj->motion[2] = z - obj->pos.z;
        obj->pos.z += obj->motion[2];
        obj->roll += OBJ_FIELD(obj, int, 0x80);
        obj->pos.y += obj->motion[1];
        obj->pitch += OBJ_FIELD(obj, int, 0x7c);
        obj->yaw += obj->motion[3];
        t = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
        if (abs(t) < 0x2108421)
            OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
        else if (t > 0)
            OBJ_FIELD(ai, int, 0x1dc) += 0x2108421;
        else
            OBJ_FIELD(ai, int, 0x1dc) -= 0x2108421;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    }
}
// 0x456860: the update of a jet boat ("cjbt"), as BoatUpdate (0x455db0)
// without heel and with a slower turn:: a client moves it to the place
// from the server; the server drives it: the turn to its heading, the
// thrust (VEHAI+0x21c) on its axis, the drag, the heel in the turns, the
// wakes "FX00" and "FX01", the waves of the water, and the engine sound.
// near: the stack slots and the registers.
void JetBoatUpdate(OBJECT *obj)
{
    VEHAI *ai;
    int turn, max;
    int vol;
    int a;
    int z;
    int s, c;
    int sp;
    int t;
    float f;
    VECTOR axis;
    MATRIX m;
    VECTOR pos;

    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (OBJ_FIELD(ai->def, int, 0x14) != 1) {
        if (ai->laststate == 0x18)
            return;
        VehicleBob(obj);
        if (ai->laststate == 0x17)
            return;
    } else {
        if (ai->laststate == 0x17 || ai->laststate == 0x18)
            ai->unknown21c = 0;
        VehicleBob(obj);
    }
    if (!g_IsHost) {
        if (obj->flags & 4)
            return;
        ai->place.pos.x += obj->motion[0];
        ai->place.pos.y += obj->motion[1];
        ai->place.pos.z += obj->motion[2];
        obj->pos.x += (ai->place.pos.x - obj->pos.x) >> 4;
        obj->pos.y += (ai->place.pos.y - obj->pos.y) >> 4;
        obj->pos.z += (ai->place.pos.z - obj->pos.z) >> 4;
        obj->roll += (ai->place.angle.z - obj->roll) >> 4;
        obj->yaw += (ai->place.angle.x - obj->yaw) >> 4;
        obj->pitch += (ai->place.angle.y - obj->pitch) >> 4;
        OBJ_FIELD(ai, int, 0x1e0) += (OBJ_FIELD(ai, int, 0x1f8) - OBJ_FIELD(ai, int, 0x1e0)) >> 4;
        OBJ_FIELD(ai, int, 0x1dc) += (OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc)) >> 4;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    } else {
        max = OBJ_FIELD(ai->def, int, 200);
        turn = (ai->unknown20c - obj->yaw + 0x20) >> 7;
        if (turn > max)
            turn = max;
        if (turn < -max)
            turn = -max;
        OBJ_FIELD(obj, int, 0x80) = 0;
        OBJ_FIELD(obj, int, 0x7c) = 0;
        obj->motion[3] = turn;
        PlaceMatrix(&m, &obj->place);
        MatrixColumn0(&m, &axis);
        obj->motion[0] = ((obj->motion[0] + ((FixedMul(axis.x, ai->unknown21c) + 0x20) >> 6)) * 0xfc + 0x80) >> 8;
        obj->motion[1] = ((((FixedMul(axis.y, ai->unknown21c) + 0x20) >> 6) + obj->motion[1]) * 0xfc + 0x80) >> 8;
        if (!ai->unknown21c) {
            if (abs(obj->motion[0]) < 0x180)
                obj->motion[0] = 0;
            if (abs(obj->motion[1]) < 0x180)
                obj->motion[1] = 0;
        }
        a = (int)(atan2((double)obj->motion[1], (double)obj->motion[0]) * RAD2ANGLE);
        SinCos2(obj->yaw - a, &s, &c);
        sp = Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0);
        if (sp > 0x10000)
            sp = 0x10000;
        if (ai->unknown21c > 0x1000 && !(g_Frame & 1))
            PointEffects(obj, obj->model, "FX00", g_Effect_sboatwake);
        if (sp > 0x800 && !(g_Frame & 1))
            PointEffects(obj, obj->model, "FX01", g_Effect_sboatwakef);
        if (FixedMul22(c, sp) > ai->unknown21c) {
            obj->motion[0] = obj->motion[0] * 0xfc >> 8;
            obj->motion[1] = obj->motion[1] * 0xfc >> 8;
        }
        obj->roll = 0;
        obj->pitch = 0;
        z = GroundHeight(obj->pos.x, obj->pos.y);
        if (z <= g_Sky.water) {
            z = g_Sky.water;
            t = ((obj->pos.y + obj->pos.x) >> 16) + g_Frame;
            z = g_Sky.water - (int)(sin(t * (1.0f / 210.0f) * 3.1) * -1224.0) - 0x400;
        }
        obj->pos.x += obj->motion[0];
        obj->motion[2] = z - obj->pos.z;
        obj->pos.z += obj->motion[2];
        obj->roll += OBJ_FIELD(obj, int, 0x80);
        obj->pos.y += obj->motion[1];
        obj->pitch += OBJ_FIELD(obj, int, 0x7c);
        obj->yaw += obj->motion[3];
        t = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
        if (abs(t) < 0x2108421)
            OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
        else if (t > 0)
            OBJ_FIELD(ai, int, 0x1dc) += 0x2108421;
        else
            OBJ_FIELD(ai, int, 0x1dc) -= 0x2108421;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    }
}
// 0x456d60: the update of a plane ("cpln"; OBJDEF +0x790: with a rotor), as
// BoatUpdate (0x455db0): a client moves it to the place from the server;
// the server drives it: the turn to its heading, the height above the
// ground (VEHAI +0x208), the thrust (VEHAI+0x21c), the drag, the heel in
// the turns, the push of the static things that it touches (every other
// frame), and the engine sound.
// near: the order of the stores of the drag; retail reads obj again.
void FlyUpdate(OBJECT *obj)
{
    VEHAI *ai;
    OBJECT *r;
    OBJECT *o;
    int turn, max;
    int vol;
    int a;
    int s;
    int sp;
    int t;
    int i, lim, dx, dy, adx, ady, d;
    int g;
    VECTOR pos;

    ai = VEHAI_OF(obj);
    if (!ai)
        return;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (ai->laststate == 0xf)
        return;
    VehicleBob(obj);
    if (obj && OBJ_FIELD(obj->def, char, 0x790)) {
        r = (OBJECT *)SpinRotor(obj, (OBJECT *)ai, 0xe, 0);
    } else {
        if (ai->laststate == 0xe)
            return;
        r = obj;
    }
    if (!g_IsHost) {
        if (obj->flags & 4)
            return;
        ai->place.pos.x += obj->motion[0];
        ai->place.pos.y += obj->motion[1];
        ai->place.pos.z += obj->motion[2];
        obj->pos.x += (ai->place.pos.x - obj->pos.x) >> 4;
        obj->pos.y += (ai->place.pos.y - obj->pos.y) >> 4;
        obj->pos.z += (ai->place.pos.z - obj->pos.z) >> 4;
        obj->roll += (ai->place.angle.z - obj->roll) >> 4;
        obj->yaw += (ai->place.angle.x - obj->yaw) >> 4;
        obj->pitch += (ai->place.angle.y - obj->pitch) >> 4;
        OBJ_FIELD(ai, int, 0x1e0) += (OBJ_FIELD(ai, int, 0x1f8) - OBJ_FIELD(ai, int, 0x1e0)) >> 4;
        OBJ_FIELD(ai, int, 0x1dc) += (OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc)) >> 4;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    } else {
        int c;

        if (!r) {
            obj->pos.z = Unknown44d360(obj, 0);
            return;
        }
        max = OBJ_FIELD(ai->def, int, 0xe0);
        turn = (ai->unknown20c - obj->yaw + 4) >> 3;
        if (turn > max)
            turn = max;
        if (turn < -max)
            turn = -max;
        obj->yaw += turn;
        obj->motion[2] += (ai->ground - obj->pos.z + 0x40) >> 7;
        OBJ_FIELD(obj, unsigned int, 0x7c) = -obj->motion[2] << 5;
        if (OBJ_FIELD(obj, unsigned int, 0x7c) > 0xf2b9d)
            OBJ_FIELD(obj, unsigned int, 0x7c) = 0xf2b9d;
        *(unsigned int *)&obj->pitch += OBJ_FIELD(obj, unsigned int, 0x7c);
        if ((unsigned int)obj->pitch > 0x11c71c60)
            obj->pitch = 0x11c71c60;
        a = (int)(atan2((double)obj->motion[1], (double)obj->motion[0]) * RAD2ANGLE);
        SinCos2(obj->yaw - a, &s, &c);
        sp = Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0);
        if (sp > 0x10000)
            sp = 0x10000;
        obj->roll = FixedMul22(s, sp) * -0x2000;
        t = ai->unknown21c >> 7;
        SinCos2(obj->yaw, &s, &c);
        obj->motion[0] += FixedMul22(c, t);
        obj->pitch -= (obj->pitch + 0x10) >> 5;
        obj->roll -= (obj->roll + 0x10) >> 5;
        obj->motion[0] = (obj->motion[0] * 0xfe + 0x80) >> 8;
        obj->motion[1] = ((FixedMul22(s, t) + obj->motion[1]) * 0xfe + 0x80) >> 8;
        obj->motion[2] = (obj->motion[2] * 0xf0 + 0x80) >> 8;
        if (!ai->unknown21c) {
            if (abs(obj->motion[0]) < 0x180)
                obj->motion[0] = 0;
            if (abs(obj->motion[1]) < 0x180)
                obj->motion[1] = 0;
        }
        if (obj->motion[2] > ai->unknown220)
            obj->motion[2] = ai->unknown220;
        if (obj->motion[2] < -ai->unknown220)
            obj->motion[2] = -ai->unknown220;
        if (!(obj->flags & 4) && (obj->flags & 0x2000) && !((g_Frame - 1 + (int)obj) & 1)
            && abs(obj->motion[0]) + abs(obj->motion[1])) {
            sp = obj->radius;
            o = g_ObjectsB;
            for (i = 0; i < g_NumObjectsB; i++, o++) {
                if (!OBJ_FIELD(o, int, 0) || (o->flags & 4))
                    continue;
                lim = o->radius + sp;
                dx = obj->pos.x - o->pos.x;
                adx = abs(dx);
                if (adx > lim)
                    continue;
                dy = obj->pos.y - o->pos.y;
                ady = abs(dy);
                if (ady > lim || o == obj || OBJ_FIELD(o, OBJECT *, 0x13c) == obj
                    || OBJ_FIELD(obj, OBJECT *, 0x13c) == o)
                    continue;
                d = abs((obj->pos.z - o->pos.z) * 2);
                if (d > lim)
                    continue;
                d = Distance(adx, ady, d);
                if (d > lim)
                    continue;
                t = (lim - d) >> 5;
                SinCos((int)(atan2((double)dy, (double)dx) * RAD2ANGLE), &s, &c);
                obj->motion[0] += FixedMul22(c, t);
                obj->motion[1] += FixedMul22(s, t);
            }
        }
        obj->pos.x += obj->motion[0];
        obj->pos.y += obj->motion[1];
        obj->pos.z += obj->motion[2];
        if (!((g_Frame + 1 + (int)obj) & 7))
            OBJ_FIELD(obj, int, 0x168) = Unknown44d360(obj, 0);
        g = OBJ_FIELD(obj, int, 0x168);
        if (obj->pos.z - 0x50000 < g)
            obj->flags &= ~0x2000;
        else
            obj->flags |= 0x2000;
        if (obj->pos.z <= g) {
            obj->pos.z = g;
            if (obj->motion[2] < 0)
                obj->motion[2] = 0;
        }
        t = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
        if (abs(t) < 0x2108421)
            OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
        else if (t > 0)
            OBJ_FIELD(ai, int, 0x1dc) += 0x2108421;
        else
            OBJ_FIELD(ai, int, 0x1dc) -= 0x2108421;
        if (!g_Unknowna0224c || (obj->flags & 4) || !ai->unknown21c)
            return;
        vol = ai->unknown21c * 0x200;
        if (vol > 0xffff)
            vol = 0xffff;
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x234), &pos, 0, 10, vol + 1, vol, obj->motion);
    }
}

// 0x458470: the update of a helicopter ("CHel"), as FlyUpdate (0x456d60):
// its engine sound, the smoke of a damaged one, the rotor; a client moves
// it to the place from the server; the server flies it: the turn, the
// pitch to the thrust, the roll in the turns, the push of the rotor on
// its axis, a sway by its place, the drag, the push of the soldiers that
// it touches, the height above the ground (OBJECT +0x1d8 bit 0: it is
// high, the blend +0x1dc follows it). A dead (state 15) one stays above
// the ground. near: registers and schedule (3 bytes more).
void HeliUpdate(OBJECT *obj)
{
    VEHAI *ai;
    OBJECT *r;
    OBJECT *o;
    unsigned int t;
    int turn, max;
    int a;
    int s, c;
    int sp, sp2;
    int f, u, fx, fy, q;
    int i, lim, dx, dy, adx, ady, d;
    int g;
    unsigned int w;
    VECTOR pos;

    ai = VEHAI_OF(obj);
    t = g_Frame + obj->pathid * 0x24;
    OBJ_FIELD(obj, PLACE, 0x54) = obj->place;
    if (!ai)
        return;
    if (ai->laststate == 0xf) {
        g = Unknown44d360(obj, 0);
        if (g > obj->pos.z)
            obj->pos.z = g;
        return;
    }
    if (g_Unknowna0224c && OBJ_FIELD(ai, char, 0x315)) {
        PointAhead(&pos, &obj->place, obj->radius / 2);
        PlayDialogSound(obj, OBJ_FIELD(obj->def, int, 0x238), &pos, 1, 10, 0x10000, 0xffff, obj->motion);
    }
    VehicleBob(obj);
    if (!(t & 3) && obj->health == 1)
        SpawnEffect(obj, 0, &obj->pos, g_Effect_DebrisSmokes);
    r = (OBJECT *)SpinRotor(obj, (OBJECT *)ai, 0xe, 1);
    if (!g_IsHost) {
        if (obj->flags & 4)
            return;
        ai->place.pos.x += obj->motion[0];
        ai->place.pos.y += obj->motion[1];
        ai->place.pos.z += obj->motion[2];
        obj->pos.x += (ai->place.pos.x - obj->pos.x) >> 4;
        obj->pos.y += (ai->place.pos.y - obj->pos.y) >> 4;
        obj->pos.z += (ai->place.pos.z - obj->pos.z) >> 4;
        obj->roll += (ai->place.angle.z - obj->roll) >> 4;
        obj->yaw += (ai->place.angle.x - obj->yaw) >> 4;
        obj->pitch += (ai->place.angle.y - obj->pitch) >> 4;
        OBJ_FIELD(ai, int, 0x1e0) += (OBJ_FIELD(ai, int, 0x1f8) - OBJ_FIELD(ai, int, 0x1e0)) >> 4;
        OBJ_FIELD(ai, int, 0x1dc) += (OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc)) >> 4;
        return;
    }
    if (!r) {
        obj->pos.z = Unknown44d360(obj, 0);
        return;
    }
    max = OBJ_FIELD(ai->def, int, 0xe0);
    turn = (ai->unknown20c - obj->yaw + 4) >> 3;
    if (turn > max)
        turn = max;
    if (turn < -max)
        turn = -max;
    obj->yaw += turn;
    obj->pitch += ai->unknown21c * -0x100;
    if (abs(ai->unknown218) < 0x10000)
        obj->roll += ai->unknown218 * -0x800;
    a = (int)(atan2((double)obj->motion[1], (double)obj->motion[0]) * RAD2ANGLE);
    obj->motion[2] += (ai->ground - obj->pos.z + 0x40) >> 7;
    SinCos2(obj->yaw - a, &s, &c);
    sp = Distance(abs(obj->motion[0]), abs(obj->motion[1]), 0);
    sp2 = sp;
    if (sp2 > 0x40000)
        sp2 = 0x40000;
    obj->roll += (FixedMul22(s, sp2) >> 1) * -0x1000;
    if (obj->roll > 0x30000000)
        obj->roll = 0x30000000;
    if (obj->roll < -0x30000000)
        obj->roll = -0x30000000;
    f = FixedMul22(c, sp);
    if (abs(f) > abs(ai->unknown21c))
        obj->pitch += (f - ai->unknown21c) * 0x100;
    if (obj->pitch > 0x28000000)
        obj->pitch = 0x28000000;
    if (obj->pitch < -0x28000000)
        obj->pitch = -0x28000000;
    SinCos2(obj->pitch, &s, &c);
    u = FixedMul22(s, f);
    if (u < 0)
        u >>= 3;
    obj->motion[2] += u >> 2;
    SinCos2(obj->pitch, &s, &c);
    fy = -FixedMul22(s, 0x9c9);
    SinCos2(obj->roll, &s, &c);
    fx = FixedMul22(s, 0x686);
    SinCos2(obj->yaw, &s, &c);
    obj->motion[0] += FixedMul22(s, fx) + FixedMul22(c, fy);
    q = FixedMul22(c, fx);
    w = (obj->pos.y + obj->pos.x) * 0x4000;
    obj->roll += (int)(w ^ 0x16968000) >> 12;
    obj->pitch += (int)(w ^ 0x29694000) >> 12;
    obj->pitch -= (obj->pitch + 0x10) >> 5;
    obj->roll -= (obj->roll + 0x10) >> 5;
    obj->motion[0] = (obj->motion[0] * 0xfe + 0x80) >> 8;
    obj->motion[1] = ((FixedMul22(s, fy) - q + obj->motion[1]) * 0xfe + 0x80) >> 8;
    obj->motion[2] = (obj->motion[2] * 0xf0 + 0x80) >> 8;
    if (!ai->unknown21c) {
        if (abs(obj->motion[0]) < 0x180)
            obj->motion[0] = 0;
        if (abs(obj->motion[1]) < 0x180)
            obj->motion[1] = 0;
    }
    if (obj->motion[2] > ai->unknown220)
        obj->motion[2] = ai->unknown220;
    if (obj->motion[2] < -ai->unknown220)
        obj->motion[2] = -ai->unknown220;
    if (!(obj->flags & 4) && (obj->flags & 0x2000) && !((g_Frame - 1 + (int)obj) & 1)
        && abs(obj->motion[0]) + abs(obj->motion[1])) {
        sp = obj->radius;
        o = g_ObjectsB;
        for (i = 0; i < g_NumObjectsB; i++, o++) {
            if (!OBJ_FIELD(o, int, 0) || (o->flags & 4))
                continue;
            lim = o->radius + sp;
            dx = obj->pos.x - o->pos.x;
            adx = abs(dx);
            if (adx > lim)
                continue;
            dy = obj->pos.y - o->pos.y;
            ady = abs(dy);
            if (ady > lim || o == obj || OBJ_FIELD(o, OBJECT *, 0x13c) == obj
                || OBJ_FIELD(obj, OBJECT *, 0x13c) == o || !o->def || OBJ_FIELD(o->def, int, 0x38) != 1)
                continue;
            d = (obj->pos.z - o->pos.z) * 4;
            if (d > lim)
                continue;
            d = Distance(adx, ady, abs(d));
            if (d > lim)
                continue;
            lim = (lim - d) >> 5;
            SinCos((int)(atan2((double)dy, (double)dx) * RAD2ANGLE), &s, &c);
            obj->motion[0] += FixedMul22(c, lim);
            obj->motion[1] += FixedMul22(s, lim);
        }
    }
    obj->pos.x += obj->motion[0];
    obj->pos.y += obj->motion[1];
    obj->pos.z += obj->motion[2];
    if (!((g_Frame + 1 + (int)obj) & 7))
        OBJ_FIELD(obj, int, 0x168) = Unknown44d360(obj, 0);
    g = OBJ_FIELD(obj, int, 0x168);
    if (obj->pos.z - 0x50000 < g) {
        obj->flags &= ~0x2000;
        OBJ_FIELD(obj, unsigned int, 0x1d8) &= ~1;
    } else {
        obj->flags |= 0x2000;
        OBJ_FIELD(obj, unsigned int, 0x1d8) |= 1;
    }
    if (obj->pos.z <= g) {
        obj->pos.z = g;
        if (obj->motion[2] < 0)
            obj->motion[2] = 0;
    }
    d = OBJ_FIELD(ai, int, 0x1f4) - OBJ_FIELD(ai, int, 0x1dc);
    if (abs(d) < 0x2108421) {
        OBJ_FIELD(ai, PLACE, 0x1d0) = OBJ_FIELD(ai, PLACE, 0x1e8);
    } else {
        if (d < 1)
            turn = -turn;
        OBJ_FIELD(ai, int, 0x1dc) += turn;
    }
    w = OBJ_FIELD(obj, unsigned short, 0x1dc);
    if (!(OBJ_FIELD(obj, unsigned char, 0x1d8) & 1)) {
        if (w && (int)(w -= 0x63e) < 1)
            w = 0;
    } else if (w != 0xffff && (w += 0x63e) > 0xffff) {
        OBJ_FIELD(obj, unsigned short, 0x1dc) = 0xffff;
        return;
    }
    OBJ_FIELD(obj, unsigned short, 0x1dc) = (unsigned short)w;
}

}

extern int g_IsHost;                                         // 0x9f2190

// 0x45b600: the death of a bridge: the marks "KZ" in a network game and a
// shock wave on the water at each user point "DEAD" of its model.
// near: retail loads the count of the points before the three stores to p
// (and puts the jle of the test of the loop after them). The stores in the
// init of the for keep the order; an early return and a do-while load the
// count first, but then the jle comes before the stores. Also tried: i = 0
// before the stores with for (; ...), a local n of the count with a return
// before the loop (much worse).
void DeathBridge(OBJECT *obj, DFINT a, int b)
{
    PARTICLE p;
    VECTOR v;
    MODEL *model;
    USERPOINT *pt;
    int i;

    BreakVehicle(obj, a, b);
    if (OBJ_FIELD(obj, int, 0x30))
        model = (MODEL *)OBJ_FIELD(obj, int, 0x30);
    else
        model = (MODEL *)obj->unknown2c;
    if (!model)
        return;
    if (g_IsHost)
        AddPointHoles(g_a0534c, obj, model, "KZ", 0, 0, 0, 0);
    pt = model->points;
    memset(&p, 0, sizeof(p));
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx((MATRIX *)((char *)obj + 0x88), &obj->place, obj->unknown12c);
        else if (obj->def && OBJ_FIELD(obj->def, int, 0x184))
            PlaceMatrixEx((MATRIX *)((char *)obj + 0x88), &obj->place, OBJ_FIELD(obj->def, int, 0x184));
        else
            PlaceMatrix((MATRIX *)((char *)obj + 0x88), &obj->place);
    }
    p.name = "Effect_ShockWaterBrdg";
    p.type = 2;
    p.target = obj;
    for (i = 0; i < model->numpoints; i++, pt++) {
        if (_stricmp(pt->name, "DEAD"))
            continue;
        v.x = pt->pos.x;
        v.y = pt->pos.y;
        v.z = pt->pos.z;
        TransformPoint((MATRIX *)((char *)obj + 0x88), &v, &p.pos);
        p.pos.z = g_Sky.water;
        v.x = OBJ_FIELD(pt, int, 0x0c);
        v.y = OBJ_FIELD(pt, int, 0x10);
        v.z = OBJ_FIELD(pt, int, 0x14);
        TransformDir((MATRIX *)((char *)obj + 0x88), &v, &p.dir);
        SpawnParticle(&p, 0);
    }
}

extern "C" {
FMATRIX *AnimateParts(MESHSET *set, FMATRIX *mats, int a);  // 0x4fd850
void MatrixToPlace(PLACE *place, MATRIX *m);                    // 0x55e450, the angles of a matrix
void PlaceOnCarrier(OBJECT *obj, OBJECT *carrier);
}

// 0x45c100: an object that another one carries takes the place and the
// roll of its seat (the user point obj+0x144 of the model of the carrier,
// on its part +0x18); it keeps its yaw and its pitch.
void PlaceOnCarrier(OBJECT *obj, OBJECT *carrier)
{
    FMATRIX mats[64];
    MATRIX m;
    VECTOR v;
    MODEL *model;
    USERPOINT *pt;
    MESHSET *set;
    FMATRIX *parts;
    PLACE *place;
    int yaw, pitch;
    int i;

    if (!obj || !carrier)
        return;
    if (obj->flags & 4)
        return;
    model = carrier->model;
    if (!model)
        return;
    if (!OBJ_FIELD(obj, char, 0x144))
        return;
    place = &obj->place;
    pitch = place->angle.y;
    yaw = place->angle.x;
    pt = &model->points[OBJ_FIELD(obj, char, 0x144) - 1];
    if (!(carrier->flags & 0x80000)) {
        if (carrier->unknown12c)
            PlaceMatrixEx(&OBJ_FIELD(carrier, MATRIX, 0x88), &carrier->place, carrier->unknown12c);
        else if (carrier->def && OBJ_FIELD(carrier->def, int, 0x184))
            PlaceMatrixEx(&OBJ_FIELD(carrier, MATRIX, 0x88), &carrier->place, OBJ_FIELD(carrier->def, int, 0x184));
        else
            PlaceMatrix(&OBJ_FIELD(carrier, MATRIX, 0x88), &carrier->place);
    }
    FMatrixFrom(&mats[0], &OBJ_FIELD(carrier, MATRIX, 0x88));
    set = model->set;
    for (i = 1; i < set->numgroups; i++)
        mats[i] = mats[0];
    parts = AnimateParts(set, mats, 0);
    MatrixFromF(&m, &parts[OBJ_FIELD(pt, int, 0x18)]);
    v.x = pt->pos.x;
    v.y = pt->pos.y;
    v.z = pt->pos.z;
    TransformPoint(&m, &v, &v);
    MatrixToPlace(place, &m);
    place->pos = v;
    place->angle.x = yaw;
    place->angle.y = pitch;
}
