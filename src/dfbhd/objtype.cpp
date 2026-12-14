// objtype.cpp -- the types of object: the table that gives each type of
// object (by its 4-letter tag in the map) its update ("think") function and
// three more functions, and the update functions of the types that this
// object defines (buildings, cranes, a locomotive, the organisation units,
// the player, barrels, charges, smoke, sounds, trees, seagulls, "peng"
// objects, search lights, flags, doors, towers, targets...).
// Reconstructed for dfsrc from dfbhd.exe (0x401fd0..0x406690); the second
// object of the link.

#include "dfint.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "objtype.h"
#include "sky.h"
#include "player.h"

extern "C" int __cdecl rand(void);

// The world and its objects.
extern OBJECT *g_Objects;                                    // 0x715900
extern OBJECT *g_ObjectsB;                                   // 0x715904 (1200 entries)
extern OBJECT *g_Objects2;                                   // 0x715908
extern OBJECT *g_PathObjects;                                // 0x71590c
extern int g_NumObjects;                                     // 0x683f10
extern int g_NumObjects2;                                    // 0x683f14
// The ammunition definitions (ammodef.cpp), seen as hit definitions.
struct AMMODEF;
extern AMMODEF *g_AmmoDefs;                                  // 0x683ee8
#define g_HitDefs (*(HITDEF **)&g_AmmoDefs)
extern PATH g_Paths[];                                       // 0x70fff0
#include "blk_items.h"
extern DOOR g_Doors[];                                       // 0x87a7d8
extern OBJTYPE g_ObjTypes2[];                                // 0x63b1f0 (itemdefs.cpp)
extern int g_NumObjTypes2;                                   // 0x63b4e8
extern int g_IsHost;                                         // 0x9f2190, 0: only set the delays
extern int g_9f2194;                                         // 0x9f2194
extern int g_FlagReturn;                                     // 0x9f21e4
extern int g_DebugFlags;                                     // 0x9f3718 (bit 0x800)
extern int g_Frame;                                          // 0x9f374c
struct AMMODEF;
extern AMMODEF *g_KzBite;                                    // 0xa11488 (weapon.cpp)
extern AMMODEF *g_KzOrganicBlast;                            // 0xa0534c (weapon.cpp)
#define g_DestroyList1 ((void *)g_KzOrganicBlast)
extern AMMODEF *g_KzMItemBlast;                              // 0xa11490 (weapon.cpp)
extern int g_EffectPengDive;                                 // 0xa021d4
extern int g_EffectPengSurface;                              // 0xa021d8
extern int g_a021dc;                                         // 0xa021dc
extern int g_unka021f8;                                      // 0xa021f8
extern int g_SoundSetSgulDie;                                // 0xa021fc
extern int g_SoundSetSgulCall;                               // 0xa02200
extern int g_SoundSetPengDie;                                // 0xa02204
extern int g_EffectTable;                                    // 0xe91d6c
extern int g_e91d74;                                         // 0xe91d74
extern int g_SmokeEffect;                                    // 0xe91db4
extern int g_TreeEffect1;                                    // 0xe91db8
extern int g_TreeEffect2;                                    // 0xe91dbc

// Functions of other objects.
extern "C" void SetGroupState2(int group);                                    // 0x416df0
extern "C" int LineOfSight(OBJECT *from, VECTOR *frompos, OBJECT *to, VECTOR *topos); // 0x41a270
extern "C" void SendUseDoor(OBJECT *obj, int door);                   // 0x426510
extern "C" void SendControl(OBJECT *obj, OBJECT *attach, int kind);       // 0x430de0
extern "C" void LeaveControl(OBJECT *obj, OBJECT *attach, int kind);  // 0x430ee0
extern "C" OBJECT *SpawnObject(OBJECT *tmpl);                           // 0x43c930
extern "C" void AddMarker(int x, int y, int z, int r, int a, int b, int c, int d); // 0x43d1b0
extern "C" void DropObject(OBJECT *obj);                                // 0x43d420
int ChooseAnim(OBJECT *obj, int kind, int side, int flags);  // 0x43dc00
extern "C" void RemoveObject(OBJECT *obj);                              // 0x43e2d0
extern "C" void ReturnFlag(OBJECT *obj);                                // 0x43e3d0
extern "C" void PathNodeReached(int who, int path, int node); // 0x444960 (triggers.cpp)
extern "C" void PathNodeScript(int id, int path, int node);             // 0x444990
extern "C" void SetTrigBit4449c0(int a, int b);                               // 0x4449c0
extern "C" void SetTrigBit444a50(int a, int b);                               // 0x444a50
extern "C" void SetTrigBit444ae0(int a, int b);                               // 0x444ae0
extern "C" void SetTrigBit444b70(int a, int b);                               // 0x444b70
void KillObjectBy(OBJECT *obj, int arg);                     // 0x45bfb0
extern "C" void Report(char *text, unsigned int color, int time);  // 0x462eb0
void CraneFall(OBJECT *obj, int event, int arg);             // 0x46c5b0
void PartUpdate(OBJECT *obj);                                // 0x46c780 (terrain.cpp)
void HitImpulse(OBJECT *obj, char flag, unsigned char kind, POINT3 pos, OBJECT *src); // 0x4755b0 (bms.cpp)
// retail's calls below pass three ints
typedef void (*HITIMPULSE_INT)(OBJECT *obj, int a, int b, POINT3 pos, int c);
extern "C" void SoldierHit(OBJECT *obj, HITDEF *def, DFINT a);             // 0x4758c0
extern "C" void AddHole(void *list, VECTOR *pos, OBJECT *obj, int a, int b, int c, int d, int e); // 0x492c50
extern "C" EVENT *GetEvent(void);                                       // 0x494110
extern "C" void ExplodeAt(DFINT type, PLACE *place, int size); // 0x4a1f30 (server.cpp)
extern "C" void ServerEffect(VECTOR *pos, int effect, DFINT unknown);    // 0x4a3330
extern "C" void Destroyed(OBJECT *obj, int kind);                       // 0x4a58e0
extern "C" void PlayerKilledPlayer(OBJECT *source, OBJECT *obj, DFINT a, int b);       // 0x4a60a0
extern "C" void KillInBox(int x0, int y0, int z0, int x1, int y1, int z1); // 0x4a6860
extern "C" void ServerTextPlace(DFINT a, VECTOR *pos);                         // 0x4a8000
extern "C" void FinishObject(OBJECT *obj);                              // 0x4a8230
extern "C" void ServerObjectKilled(DFINT type, OBJECT *obj);                   // 0x4aa710
extern "C" void ServerSmoke(DFINT type, VECTOR *pos);                         // 0x4aa810
extern "C" void ServerDoorEvent(OBJECT *obj);                               // 0x4afc90
extern "C" void ServerDoorState(OBJECT *obj, int door);                  // 0x4afea0
extern "C" char *MenuText(char *section, char *key);                   // 0x4b4e50
extern "C" void PlayDialogSound(OBJECT *obj, DFINT sound, VECTOR *pos, int, int, int, int, int *handle); // 0x4bd9b0
extern "C" int PlaySound3(DFINT soundset, VECTOR *pos, OBJECT *obj);    // 0x4be5d0
extern "C" void PlaySoundDelayed(DFINT sound, VECTOR *pos, OBJECT *obj);         // 0x4be660
extern "C" void ObjectAmbient(OBJECT *obj, int channel, int volume); // 0x4beba0 (dbf.cpp)
extern "C" int RayHit0(OBJECT *obj, VECTOR *from, VECTOR *to);        // 0x4c3cb0
extern "C" int GroundHeight(int x, int y);                              // 0x5409a0
extern "C" void MapMarkPoint(int x, int y, int a, int b);               // 0x543300
extern "C" void MapUpdateBox(VECTOR *lo, VECTOR *hi);                   // 0x543520
extern "C" EFFECT *SpawnParticle(PARTICLE *particle, int flags);        // 0x55bf40
extern "C" void SpawnEffect(OBJECT *owner, EFFECTPARAMS *params, VECTOR *pos, int effect); // 0x55c0e0
extern "C" void SpawnNamedEffect(DFINT a, int b, int x, int y, int z, char *name); // 0x55c130
extern "C" int FindParticle(char *name);                                  // 0x55cb30
extern "C" void StopEffect(EFFECT *effect);                  // 0x55d190
extern "C" void StopNamedEffects(OBJECT *obj, char *name);                      // 0x55d1b0
extern "C" int Distance(int adx, int ady, int adz);                     // 0x55e6a0
extern "C" void SinCos(int angle, int *sin, int *cos);                  // 0x55e750
extern "C" int RandomB(void);                                           // 0x55e780, a second generator
extern "C" int Random(void);                                            // 0x55e820
extern "C" void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
extern "C" void PlaceMatrixEx(MATRIX *m, PLACE *place, int a);          // 0x55f260
extern "C" void TransformPoint(MATRIX *m, VECTOR *in, VECTOR *out);     // 0x560160
extern "C" void TransformDir(MATRIX *m, VECTOR *in, VECTOR *out);       // 0x560240

// The functions of this object.
void SetObjectDelay(OBJECT *obj, int delay);
int TargetVector(OBJECT *obj, int *angle, int *dist, int *speed, int *unknown);
void NullUpdate(OBJECT *obj);
void BuildingUpdate(OBJECT *obj);
void BombUpdate(OBJECT *obj);
void FlagUpdate(OBJECT *obj);
void GenericUpdate(OBJECT *obj, int event, int arg);
void GeneralUpdate(OBJECT *obj, int event);
void General2Update(OBJECT *obj, int event);
void LocoUpdate(OBJECT *obj, int event);
void OrgUpdate(OBJECT *obj, int event);
void PlayerUpdate(OBJECT *obj, int event);
void BarrelUpdate(OBJECT *obj, int event);
void ChargeUpdate(OBJECT *obj, int event);
void SmokeUpdate(OBJECT *obj, int event);
void EnvSoundUpdate(OBJECT *obj, int event);
void TreeUpdate(OBJECT *obj, int event);
void Bld2Update(OBJECT *obj, int msg);
void CraneUpdate(OBJECT *obj, int msg);
void BreakPart(OBJECT *obj, int part, PLACE *hit);
void TowerUpdate(OBJECT *obj, int event);
void TargetUpdate(OBJECT *obj, int event, int arg);
void DoorUpdate(OBJECT *obj, int event, int arg);
void SgulUpdate(OBJECT *obj);
void PengUpdate(OBJECT *obj, int event);
OBJECT *FindTarget(OBJECT *obj, int *score);
OBJECT *FindTargetLow(OBJECT *obj, int *score);
void SlgtThink(OBJECT *obj);
void PrnhThink(OBJECT *obj);
void GenericInit(OBJECT *obj);

// Functions of other objects in the table.
extern "C" void SoldierStart(OBJECT *obj, int event, int arg);               // 0x4809f0
extern "C" void TargetPlace(OBJECT *obj, int event, int arg);            // 0x480410
extern "C" void OrgFn4(OBJECT *obj, int event, int arg);             // 0x481330
extern "C" void PlayerInit(OBJECT *obj, int event, int arg);             // 0x480eb0
extern "C" void PlyrFn4(OBJECT *obj, int event, int arg);            // 0x482e10
void EwepUpdate(OBJECT *obj, int event, int arg);            // 0x4d41f0
void EwepInit(OBJECT *obj, int event, int arg);              // 0x4d40c0
void EwepFn3(OBJECT *obj, int event, int arg);               // 0x5382e0
extern "C" void SlgtFn4(OBJECT *obj, int event, int arg);               // 0x482820
extern "C" void Ele0Update(OBJECT *obj, int event, int arg);            // 0x467440
extern "C" void SgulFn4(OBJECT *obj, int event, int arg);               // 0x481fd0
extern "C" void PrnhFn4(OBJECT *obj, int event, int arg);               // 0x482470
extern "C" void PengFn4(OBJECT *obj, int event, int arg);               // 0x482a90
void SquibUpdate(OBJECT *obj, int event, int arg);           // 0x43fb40
extern "C" void SquibInit(OBJECT *obj, int event, int arg);             // 0x43fac0
void NadeInit(OBJECT *obj, int event, int arg);              // 0x4cf260
void SchlUpdate(OBJECT *obj, int event, int arg);            // 0x4d0290
void SchlInit(OBJECT *obj, int event, int arg);              // 0x4cf2a0
void ClymUpdate(OBJECT *obj, int event, int arg);            // 0x4d0440
void ClymInit(OBJECT *obj, int event, int arg);              // 0x4cf280
void LndmUpdate(OBJECT *obj, int event, int arg);            // 0x4d5030
void LndmInit(OBJECT *obj, int event, int arg);              // 0x4d4e00
struct OBJIO;
int LndmFn4(OBJIO *io);                                      // 0x4d5420 (landmine.cpp)

#define F(f) ((OBJFN)(f))

// 0x61f4b0
OBJTYPE g_ObjTypes[] = {
    { "null",   { F(NullUpdate), 0, 0, 0 } },
    { "bld2",   { F(Bld2Update), 0, 0, 0 } },
    { "cran",   { F(CraneUpdate), 0, 0, 0 } },
    { "loco",   { F(LocoUpdate), 0, 0, 0 } },
    { "org0",   { F(OrgUpdate), SoldierStart, TargetPlace, OrgFn4 } },
    { "org1",   { F(OrgUpdate), SoldierStart, TargetPlace, OrgFn4 } },
    { "plyr",   { F(PlayerUpdate), PlayerInit, TargetPlace, PlyrFn4 } },
    { "brrl",   { F(BarrelUpdate), 0, 0, 0 } },
    { "schg",   { F(ChargeUpdate), 0, 0, 0 } },
    { "ibom",   { F(BombUpdate), 0, 0, 0 } },
    { "smok",   { F(SmokeUpdate), 0, 0, 0 } },
    { "envs",   { F(EnvSoundUpdate), 0, 0, 0 } },
    { "ewep",   { EwepUpdate, EwepInit, EwepFn3, OrgFn4 } },
    { "slgt",   { F(SlgtThink), 0, 0, SlgtFn4 } },
    { "tree",   { F(TreeUpdate), 0, 0, 0 } },
    { "ele0",   { Ele0Update, 0, 0, OrgFn4 } },
    { "sgul",   { F(SgulUpdate), 0, 0, SgulFn4 } },
    { "prnh",   { F(PrnhThink), 0, 0, PrnhFn4 } },
    { "gnrc",   { F(GenericUpdate), F(GenericInit), 0, 0 } },
    { "gnrl",   { F(GeneralUpdate), F(GenericInit), 0, 0 } },
    { "gnl2",   { F(General2Update), F(GenericInit), 0, 0 } },
    { "bldg",   { F(BuildingUpdate), 0, 0, 0 } },
    { "peng",   { F(PengUpdate), 0, 0, PengFn4 } },
    { "flag",   { F(FlagUpdate), 0, 0, OrgFn4 } },
    { "door",   { F(DoorUpdate), 0, 0, 0 } },
    { "towr",   { F(TowerUpdate), 0, 0, 0 } },
    { "target", { F(TargetUpdate), 0, 0, 0 } },
    { "squib",  { SquibUpdate, SquibInit, 0, 0 } },
    { "nade",   { 0, NadeInit, 0, 0 } },
    { "schl",   { SchlUpdate, SchlInit, 0, 0 } },
    { "clym",   { ClymUpdate, ClymInit, 0, 0 } },
    { "lndm",   { LndmUpdate, LndmInit, 0, (void (*)(OBJECT *, int, int))LndmFn4 } },
};
int g_NumObjTypes = sizeof(g_ObjTypes) / sizeof(g_ObjTypes[0]);  // 0x61f7b0

// 0x401fd0
void SetObjectDelay(OBJECT *obj, int delay)
{
    obj->delay = delay;
    obj->info->unknown40 += delay;
    obj->info->lockcount += delay;
    obj->info->unknown54 += delay;
    obj->info->time += delay;
    obj->info->unknown138 -= delay;
    if (obj->info->unknown138 < 0)
        obj->info->unknown138 = 0;
    obj->info->unknown8c -= delay;
    if (obj->info->unknown8c < 0)
        obj->info->unknown8c = 0;
    if (obj->info->flags & 0x80) {
        obj->info->unknown48 += ((delay >> 1) + delay) >> 1;
        obj->info->unknown44 = 0;
    } else {
        obj->info->unknown48 = 0;
        obj->info->unknown44 += delay;
    }
}

// 0x402070
int TargetVector(OBJECT *obj, int *angle, int *dist, int *speed, int *unknown)
{
    OBJINFO *info = obj->info;
    OBJECT *node;
    OBJECT *target;
    int dx, dy, dz;
    int ax, ay;

    if (info->mode == 1) {
        if (info->path && g_Paths[info->path].count) {
            node = &g_PathObjects[g_Paths[info->path].nodes[info->node]];
            dx = node->pos.x - obj->pos.x;
            dy = node->pos.y - obj->pos.y;
            ay = abs(dy);
            ax = abs(dx);
            if (ax > ay)
                *dist = (ay >> 1) + ax;
            else
                *dist = (ax >> 1) + ay;
            *angle = (int)(atan2((double)dy, (double)dx) * 683565275.57643158);
            *speed = node->speed04;
            *unknown = node->angle.x;
            return 1;
        }
    } else if (info->mode == 2) {
    } else if (info->mode == 3) {
        target = info->goal;
        if (target && target->pathid == info->node) {
            dx = target->pos.x - obj->pos.x;
            dy = target->pos.y - obj->pos.y;
            dz = target->pos.z - obj->pos.z;
            *dist = Distance(abs(dx), abs(dy), abs(dz));
            *angle = (int)(atan2((double)dy, (double)dx) * 683565275.57643158);
            *speed = 0x100000;
            return 1;
        }
    } else if (info->mode == 5) {
        target = info->goal;
        dx = target->pos.x - obj->pos.x;
        dy = target->pos.y - obj->pos.y;
        dz = target->pos.z - obj->pos.z;
        *dist = Distance(abs(dx), abs(dy), abs(dz));
        *angle = (int)(atan2((double)dy, (double)dx) * 683565275.57643158);
        *speed = 0x10000;
        return 1;
    } else if (info->mode == 6) {
        *dist = 0;
        *speed = 0x10000;
        return 1;
    } else if (info->mode == 7) {
        target = info->goal;
        dx = target->pos.x - obj->pos.x;
        dy = target->pos.y - obj->pos.y;
        dz = target->pos.z - obj->pos.z;
        *dist = Distance(abs(dx), abs(dy), abs(dz));
        *angle = (int)(atan2((double)dy, (double)dx) * 683565275.57643158);
        *speed = 0x10000;
        return 1;
    }
    return 0;
}

// 0x402300 ("null")
void NullUpdate(OBJECT *obj)
{
    obj->delay = 0x1000000;
}

// 0x402320 ("bldg")
void BuildingUpdate(OBJECT *obj)
{
    int r, h;

    if (!g_IsHost) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x400;
        return;
    }
    if (obj->health > 0)
        return;
    RemoveObject(obj);
    r = obj->model->radius;
    h = obj->model->height;
    KillInBox(obj->pos.x - r, obj->pos.y - r, obj->pos.z - h,
               obj->pos.x + r, obj->pos.y + r, obj->pos.z + h);
    obj->flags |= 0xc;
    obj->delay = 0x400;
}

// 0x4023b0 ("ibom")
void BombUpdate(OBJECT *obj)
{
    if (!g_IsHost) {
        obj->delay = 0x1000000;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x1000000;
        return;
    }
    if (obj->health < 1) {
        RemoveObject(obj);
        ServerSmoke(0, &obj->pos);
        obj->flags |= 4;
        obj->delay = 0x1000000;
#ifdef DFSRC_MODERN
        return;     // retail sets the delay to 0x20 after it (RETAIL_BUGS.md)
#endif
    }
    obj->delay = 0x20;
}

// 0x402430 ("flag")
void FlagUpdate(OBJECT *obj)
{
    int home = 0;
    int still;
    int hx, hy;
    int dx, dy;
    int i;

    if (!g_IsHost) {
        obj->delay = 0x1000000;
        return;
    }
    hx = obj->info->home.x;
    hy = obj->info->home.y;
    dx = obj->pos.x - hx;
    dy = obj->pos.y - hy;
    if (Distance(abs(dx), abs(dy), 0) < 0x20000
        && abs(obj->pos.z - obj->info->home.z) < 0x20000)
        home = 1;
    still = 0;
    if (obj->pos.x == obj->lastx && obj->pos.y == obj->lasty && !home)
        still = 1;
    if ((obj->carrier && !home && (!obj->carrier->def || obj->carrier->def->category == 1)) || still)
        obj->timer--;
    else if (g_FlagReturn >= 5)
        obj->timer = g_FlagReturn;
    else
        obj->timer = 0xd2;
    if (obj->timer <= 0) {
        for (i = 0; i < g_NumObjects; i++)
            if (g_Objects[i].holder == obj)
                DropObject(&g_Objects[i]);
        ReturnFlag(obj);
        ServerDoorEvent(obj);
    }
    obj->lastx = obj->pos.x;
    obj->lasty = obj->pos.y;
    obj->delay = 0x3e;
}

// 0x402580 ("gnrc")
void GenericUpdate(OBJECT *obj, int event, int arg)
{
    int by;

    if (!g_IsHost) {
        if (event == 4) {
            RemoveObject(obj);
            KillObjectBy(obj, arg);
            RemoveObject(obj);
            obj->flags |= 0xc;
            obj->delay = 0x400;
        }
        return;
    }
    if (obj->flags & 8) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        by = GetEvent()->kind;
        KillObjectBy(obj, arg);
        RemoveObject(obj);
        Destroyed(obj, by);
        obj->flags |= 8;
        obj->delay = 0x20;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 4;
        obj->delay = 4;
        obj->deathtime = g_Frame;
        ServerObjectKilled(obj->explosion, obj);
        return;
    }
    obj->delay = 0x3e0;
}

static void DeathEffects(OBJECT *obj)
{
    if (obj->def->deathsound)
        PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
    if (obj->def->effect[0])
        SpawnNamedEffect(0, 0, obj->pos.x, obj->pos.y, obj->pos.z, obj->def->effect);
}

// 0x402680 ("gnrl")
void GeneralUpdate(OBJECT *obj, int event)
{
    if (obj->flags & 8) {
        obj->delay = 0x3e0;
        return;
    }
    if (!g_IsHost) {
        if (event == 4) {
            obj->flags |= 0xc;
            if (!obj->deathtime)
                obj->deathtime = g_Frame;
            obj->delay = 0x3e0;
            RemoveObject(obj);
            DeathEffects(obj);
        }
        return;
    }
    if (obj->flags & 4) {
        Destroyed(obj, GetEvent()->kind);
        obj->flags |= 8;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
        obj->delay = 0x1f;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->delay = 0x20;
        obj->deathtime = g_Frame;
        ServerObjectKilled(obj->explosion, obj);
        DeathEffects(obj);
        return;
    }
    obj->delay = 0x744;
}

// 0x4027d0 ("gnl2")
void General2Update(OBJECT *obj, int event)
{
    EVENT *by;
    PLACE place;

    if (!g_IsHost) {
        if (event == 4) {
            RemoveObject(obj);
            obj->flags |= 0xc;
            if (!obj->deathtime)
                obj->deathtime = g_Frame;
            obj->delay = 0x400;
            DeathEffects(obj);
        }
        if (obj->flags & 4) {
            obj->delay = 0x400;
            return;
        }
        if (obj->def->ambient) {
            PlayDialogSound(obj, obj->def->ambient, &obj->pos, 0, 10, 0x10000, 0xffff, obj->motion);
            obj->delay = 0x10;
        }
        return;
    }
    if (obj->flags & 8) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        by = GetEvent();
        place = obj->place;
        place.pos.z += 0x10000;
        ExplodeAt(obj->explosion, &place, 0x3c);
        Destroyed(obj, by->kind);
        obj->flags |= 8;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
        obj->delay = 0x20;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 4;
        obj->delay = 0x20;
        obj->deathtime = g_Frame;
        ServerObjectKilled(obj->explosion, obj);
        DeathEffects(obj);
        return;
    }
    if (obj->def->ambient) {
        PlayDialogSound(obj, obj->def->ambient, &obj->pos, 0, 10, 0x10000, 0xffff, obj->motion);
        obj->delay = 0x10;
        return;
    }
    obj->delay = 0x780;
}

// The kind of hit that an attached object gets.
inline int AttachKind(OBJECT *attach, int event)
{
    if (attach->def) {
        if (attach->def->flags & 0x20)
            return 2;
        if (attach->def->flags & 0x40)
            return 1;
    }
    return event;
}

// Tell the attached object about the hit.
inline void NotifyAttach(OBJECT *obj, int event)
{
    OBJECT *attach = obj->attached;
    int kind = AttachKind(attach, event);

    if (g_IsHost && !g_9f2194)
        LeaveControl(obj, attach, kind);
    else
        SendControl(obj, attach, kind);
}

// 0x402a30 ("loco"): a locomotive that follows its path.
void LocoUpdate(OBJECT *obj, int event)
{
    OBJINFO *info = obj->info;
    int speed = 0x100000;
    int dist = 0x100000;
    int unknown;
    int angle;
    PLACE place;

    if (!g_IsHost) {
        if (g_9f2194)
            ObjectAmbient(obj, 0, obj->unknown50);
        obj->delay = 0x10;
        return;
    }
    if (obj->flags & 4) {
        RemoveObject(obj);
        obj->delay = 0x400;
        obj->flags |= 8;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 4;
        obj->unknown16c = 0;
        place = obj->place;
        place.pos.z += 0x10000;
        ExplodeAt(obj->explosion, &place, 0x3c);
        obj->delay = 0x10;
        return;
    }
    if (info->mode) {
        if (!TargetVector(obj, &angle, &dist, &speed, &unknown))
            info->mode = 0;
        if (info->mode && (dist <= speed || dist < abs(obj->speed) * 2)) {
            PathNodeReached(obj->group, info->path, info->node);
            PathNodeScript(obj->pathid, info->path, info->node);
            if (++info->node >= g_Paths[info->path].count)
                obj->info->node = 0;
            if (!info->node && (g_Paths[info->path].flags & 1)) {
                obj->info->mode = 0;
                obj->info->path = 0;
                obj->delay = 0x10;
                return;
            }
            TargetVector(obj, &angle, &dist, &speed, &unknown);
        }
    }
    if (!obj->unknown16c && g_Groups[obj->group].active && g_9f2194)
        ServerTextPlace(g_unka021f8, &obj->pos);
    obj->unknown16c = g_Groups[obj->group].active;
    obj->delay = 0x40;
    if (g_9f2194)
        ObjectAmbient(obj, 0, obj->unknown50);
}

// 0x402ca0 ("org0", "org1")
void OrgUpdate(OBJECT *obj, int event)
{
    EVENT *hit;
    OBJECT *source;
    HITDEF *def;
    int particle;
    int side;
    PARTICLE p;

    switch (event) {
    case 1:
        hit = GetEvent();
        source = hit->source;
        if (!(obj->flags & 1)) {
            obj->info->unknown108 = 2;
            SetGroupState2(obj->group);
        } else {
            PlayerKilledPlayer(source, obj, obj->explosion, source->unknown15e);
        }
        if (!source)
            return;
        def = &g_HitDefs[source->unknown16c];
        particle = def->particle;
        side = (unsigned)((int)(atan2((double)source->vel.y, (double)source->vel.x) * RAD2ANGLE)
                          - obj->angle.x - 0x60000002) >> 30;
        obj->anim = ChooseAnim(obj, hit->kind, side, 1);
        ((HITIMPULSE_INT)HitImpulse)(obj, def->unknownc8, def->unknownc9, source->pos, source->unknown134);
        if (particle) {
            memset(&p, 0, sizeof(p));
            if (obj->effect) {
                if (obj->effect->owner == obj)
                    StopEffect(obj->effect);
                obj->effect = 0;
            }
            p.particle = particle;
            p.pos = obj->pos;
            p.type = 1;
            p.target = obj;
            p.dir.x = 0;
            p.dir.y = 0;
            p.dir.z = -0x8000;
            p.unknown08 = 0;
            obj->effect = SpawnParticle(&p, 0);
        }
        if (hit->kind < 5 && !(obj->flags & 4)) {
            if (side == 0)
                obj->spin = 0x5b05b00;
            else if (side == 2)
                obj->spin = -0x5b05b00;
        }
        SoldierHit(obj, def, source->unknown134);
        if (g_IsHost && !(obj->flags & 1) && hit->kind > 0
            && !(obj->def->flags & 0x800000) && obj->health <= 0
            && obj->health <= obj->def->maxhealth >> 1 && !(obj->flags & 4)) {
            int bits = 1 << hit->kind;
            OBJECT *body;

            switch (hit->kind) {
            case 1:  bits |= 0x1e67c; break;
            case 2:  bits |= 0x1e678; break;
            case 3:  bits |= 0x1e670; break;
            case 4:  bits |= 0x1e668; break;
            case 5:  bits |= 0x10200; break;
            case 9:  bits |= 0x10000; break;
            case 6:  bits |= 0x8400; break;
            case 10: bits |= 0x8000; break;
            case 7:  bits |= 0x20800; break;
            case 11: bits |= 0x20000; break;
            case 8:  bits |= 0x41000; break;
            case 12: bits |= 0x40000; break;
            case 13: bits |= 0x4000; break;
            }
            bits &= ~obj->hitmask;
            obj->hitmask |= bits;
            body = SpawnObject(obj);
            body->hitmask = ~bits;
            body->health = 0;
            body->effect = 0;
            body->unknown15a = 0;
            body->pathid = 0;
            body->vel.x += source->vel.x >> 8;
            body->vel.y += source->vel.y >> 8;
        }
        if (particle)
            obj->anim = 0xf2;
        return;
    case 4:
        obj->health = 0;
        hit = GetEvent();
        source = hit->source;
        if (source) {
            side = (unsigned)((int)(atan2((double)source->vel.y, (double)source->vel.x) * RAD2ANGLE)
                              - obj->angle.x - 0x60000002) >> 30;
            obj->anim = ChooseAnim(obj, hit->kind, side, 1);
            obj->flags |= 0x400;
        }
        return;
    default:
        obj->delay = 0x3e;
        return;
    }
}

// 0x403080 ("plyr")
// near: ship does not propagate event == 4 into AttachKind (0x403401 reads
// the parameter), ours keeps 0 in edi after 0x403420, and ours compiles
// "pathmode == 1 ? 1 : 2" as setne/inc where ship branches (0x403598).
void PlayerUpdate(OBJECT *obj, int event)
{
    EVENT *hit;
    OBJECT *source;
    HITDEF *def;
    int particle;
    int side;
    PARTICLE p;
    int i;
    OBJECT *node;
    unsigned int dx, dy;

    if (obj->flags & 4)
        return;
    if (event == 1) {
        hit = GetEvent();
        source = hit->source;
        if (!(obj->flags & 1)) {
            obj->info->unknown108 = 2;
            SetGroupState2(obj->group);
        } else if (source) {
            PlayerKilledPlayer(source, obj, obj->explosion, source->unknown15e);
        } else {
            PlayerKilledPlayer(0, obj, obj->explosion, 0);
        }
        if (source) {
            def = &g_HitDefs[source->unknown16c];
            particle = def->particle;
            side = (unsigned)((int)(atan2((double)source->vel.y, (double)source->vel.x) * RAD2ANGLE)
                              - obj->angle.x - 0x60000002) >> 30;
            obj->anim = ChooseAnim(obj, hit->kind, side, 1);
            ((HITIMPULSE_INT)HitImpulse)(obj, def->unknownc8, def->unknownc9, source->pos, source->unknown134);
            if (particle) {
                memset(&p, 0, sizeof(p));
                if (obj->effect) {
                    if (obj->effect->owner == obj)
                        StopEffect(obj->effect);
                    obj->effect = 0;
                }
                p.particle = particle;
                p.pos = obj->pos;
                p.type = 1;
                p.target = obj;
                p.dir.x = 0;
                p.dir.y = 0;
                p.dir.z = -0x8000;
                p.unknown08 = 0;
                obj->effect = SpawnParticle(&p, 0);
            }
            if (hit->kind < 5 && !(obj->flags & 4)) {
                if (side == 0)
                    obj->spin = 0x5b05b00;
                else if (side == 2)
                    obj->spin = -0x5b05b00;
            }
            SoldierHit(obj, def, source->unknown134);
            if (g_IsHost && !(obj->flags & 1) && hit->kind > 0
                && !(obj->def->flags & 0x800000) && obj->health <= 0
                && obj->health <= obj->def->maxhealth >> 1 && !(obj->flags & 4)) {
                int bits = 1 << hit->kind;
                OBJECT *body;

                switch (hit->kind) {
                case 1:  bits |= 0x1e67c; break;
                case 2:  bits |= 0x1e678; break;
                case 3:  bits |= 0x1e670; break;
                case 4:  bits |= 0x1e668; break;
                case 5:  bits |= 0x10200; break;
                case 9:  bits |= 0x10000; break;
                case 6:  bits |= 0x8400; break;
                case 10: bits |= 0x8000; break;
                case 7:  bits |= 0x20800; break;
                case 11: bits |= 0x20000; break;
                case 8:  bits |= 0x41000; break;
                case 12: bits |= 0x40000; break;
                case 13: bits |= 0x4000; break;
                }
                bits &= ~obj->hitmask;
                obj->hitmask |= bits;
                body = SpawnObject(obj);
                body->hitmask = ~bits;
                body->health = 0;
                body->effect = 0;
                body->unknown15a = 0;
                body->pathid = 0;
                body->vel.x += source->vel.x >> 8;
                body->vel.y += source->vel.y >> 8;
            }
            if (particle)
                obj->anim = 0xf2;
        }
    } else if (event == 4) {
        if (obj->def->deathsound)
            PlaySound3(obj->def->deathsound, &obj->pos, obj);
        if (g_IsHost && obj->attached)
            NotifyAttach(obj, event);
    }
    if (obj->health <= 0) {
        if (!obj->anim)
            obj->anim = ChooseAnim(obj, 0, 0, 1);
        obj->flags |= 0x200;
        obj->unknown164 = obj->anim;
        obj->speed = 0;
        if (obj->attached)
            NotifyAttach(obj, event);
    }
    if (event != 4 && event != 1 && event != 3 && event != 5)
        obj->flags &= 0xedfe7eff;
    if (!g_IsHost)
        SetObjectDelay(obj, 0x40);
    if (obj->info->path && (obj->side == 1 || obj->side == 2)) {
        for (i = 0; i < g_Paths[obj->info->path].count; i++) {
            node = &g_PathObjects[g_Paths[obj->info->path].nodes[i]];
            dx = abs(node->pos.x - obj->pos.x);
            dy = abs(node->pos.y - obj->pos.y);
            if (dx <= node->size && dy <= node->size
                && (dx > dy ? dx + (dy >> 1) : dy + (dx >> 1)) <= node->size) {
                PathNodeReached(obj->side == 1 ? 1 : 2, obj->info->path, i);
                PathNodeScript(obj->pathid, obj->info->path, i);
            }
        }
    }
    SetObjectDelay(obj, 0x40);
}

// 0x403640 ("brrl"): a barrel; it explodes when it is destroyed.
void BarrelUpdate(OBJECT *obj, int event)
{
    PLACE place;

    if (!g_IsHost)
        return;
    if (obj->flags & 4) {
        place = obj->place;
        ExplodeAt(0, &place, 10);
        FinishObject(obj);
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 4;
        obj->delay = 10;
        return;
    }
    obj->delay = 0x780;
}

// 0x4036c0 ("schg")
void ChargeUpdate(OBJECT *obj, int event)
{
    if (!g_IsHost) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x400;
        FinishObject(obj);
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        ServerSmoke(obj->explosion, &obj->pos);
        obj->flags |= 4;
        obj->delay = 2;
        return;
    }
    obj->delay = 0x400;
}

// 0x403750 ("smok")
void SmokeUpdate(OBJECT *obj, int event)
{
    if (!g_IsHost) {
        if (event == 4) {
            RemoveObject(obj);
            SpawnEffect(0, 0, &obj->pos, g_SmokeEffect);
            obj->flags |= 0xc;
            obj->delay = 0x400;
        }
        return;
    }
    if (obj->flags & 8) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        EVENT *hit = GetEvent();

        SpawnEffect(0, 0, &obj->pos, g_SmokeEffect);
        Destroyed(obj, hit->kind);
        obj->flags |= 8;
        obj->delay = 0x20;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 4;
        obj->delay = 0x20;
        return;
    }
    obj->delay = 0x780;
}

// 0x403830 ("envs"): an environment sound, played again after a random delay.
void EnvSoundUpdate(OBJECT *obj, int event)
{
    if (obj->def && !event) {
#ifdef DFSRC_MODERN
        if (obj->def->sound)    // retail plays a sound of 0 (RETAIL_BUGS.md)
#endif
        PlaySoundDelayed(obj->def->sound, &obj->pos, obj);
        obj->delay = obj->def->delay + FixedMul(Random(), obj->def->delayrandom);
    }
}

static void FellTree(OBJECT *obj);

// 0x403890 ("tree")
void TreeUpdate(OBJECT *obj, int event)
{
    int delay = 0x3e0;

    if (!event) {
        if (obj->def->sound) {
            PlaySoundDelayed(obj->def->sound, &obj->pos, obj);
            obj->delay = ((Random() >> 14) + 5) * 62;
        } else {
            obj->delay = delay;
        }
    }
    if (obj->flags & 4) {
        obj->delay = delay;
        return;
    }
    if (!g_IsHost) {
        if (event == 4)
            FellTree(obj);
        return;
    }
    if (obj->flags & 8) {
        Destroyed(obj, GetEvent()->kind);
        obj->delay = delay;
        return;
    }
    if (obj->health <= 0) {
        Destroyed(obj, GetEvent()->kind);
        FellTree(obj);
        obj->delay = delay;
    }
}

void TreeDebris(OBJECT *obj, int group);

// 0x403960: the tree falls; debris from all its mesh groups.
static void FellTree(OBJECT *obj)
{
    MESHSET *set = obj->def->model->set;
    int i;
    VECTOR lo, hi;

    for (i = 0; i < set->numgroups; i++)
        TreeDebris(obj, i);
    RemoveObject(obj);
    obj->flags |= 0xc;
    if (!obj->deathtime)
        obj->deathtime = g_Frame;
    obj->delay = 0x3e0;
    lo.x = obj->pos.x - obj->size * 2;
    lo.y = obj->pos.y - obj->size * 2;
    lo.z = obj->pos.z - obj->size;
    hi.x = obj->pos.x + obj->size * 2;
    hi.y = obj->pos.y + obj->size * 2;
    hi.z = obj->pos.z + obj->size;
    MapUpdateBox(&lo, &hi);
}

// 0x403a20 (not static: VC6 inlines it into FellTree when it is static): an effect at the centre of some of the faces of one mesh
// group of the model of the tree.
void TreeDebris(OBJECT *obj, int group)
{
    MODEL *render = obj->def->model;
    MODELMATRIXFN matrix = render->matrix;
    MESH *mesh = render->mesh;
    MATRIX *m = matrix(mesh, obj, 0);
    int step = (mesh->density << 8) / 150;
    MESHPART *g = &mesh->parts[group];
    int acc;
    int i;
    MESHFACE *face;
    int dy;
    VECTOR c;
    EFFECTPARAMS params;

    for (acc = 0; (acc >> 8) < g->numfaces; acc += step) {
        i = acc >> 8;
        face = &g->faces[i];
        c.x = (g->verts[g->faces[i].v[0]].x + g->verts[g->faces[i].v[1]].x + g->verts[g->faces[i].v[2]].x) / 3 << 8;
        c.y = (g->verts[g->faces[i].v[0]].y + g->verts[g->faces[i].v[1]].y + g->verts[g->faces[i].v[2]].y) / 3 << 8;
        c.z = (g->verts[g->faces[i].v[0]].z + g->verts[g->faces[i].v[1]].z + g->verts[g->faces[i].v[2]].z) / 3 << 8;
        TransformPoint(m, &c, &c);
        if (obj->aim.x | obj->aim.y | obj->aim.z) {
            int dx = c.x - obj->aim.x;
            int adx = abs(dx);
            int ady, len;

            dy = c.y - obj->aim.y;
            ady = abs(dy);
            if (adx > ady)
                len = adx + ady / 16 * 5;
            else
                len = ady + adx / 16 * 5;
            params.yaw = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
            params.pitch = (int)(atan2((double)(c.z - obj->aim.z), (double)len) * RAD2ANGLE);
        } else {
            params.yaw = (int)(atan2((double)(c.y - obj->pos.y), (double)(c.x - obj->pos.x)) * RAD2ANGLE);
            params.pitch = 0x2cffffd3;
        }
        params.dir.x = 0;
        params.dir.y = 0;
        params.dir.z = 0;
        if (face->kind == 0x11)
            SpawnEffect(obj, &params, &c, g_TreeEffect1);
        else
            SpawnEffect(0, &params, &c, g_TreeEffect2);
    }
}

// Update the map in a box around <obj>.
static void UpdateArea(OBJECT *obj)
{
    VECTOR lo, hi;

    lo.x = obj->pos.x - obj->radius * 2;
    lo.y = obj->pos.y - obj->radius * 2;
    lo.z = obj->pos.z - obj->radius;
    hi.x = obj->pos.x + obj->radius * 2;
    hi.y = obj->pos.y + obj->radius * 2;
    hi.z = obj->pos.z + obj->radius;
    MapUpdateBox(&lo, &hi);
}

// Give <o> the speed <speed> along the x axis of <m>.
static void Launch(OBJECT *o, MATRIX *m, int speed)
{
    VECTOR d;

    d.x = speed;
    d.y = 0;
    d.z = 0;
    TransformDir(m, &d, &d);
    o->vel = d;
}

// 0x403c90: the update of a building that collapses. Message 4 destroys it.
void Bld2Update(OBJECT *obj, int msg)
{
    MODEL *model;
    MESH *mesh;
    MATRIX m;
    VECTOR v, out;
    int fx, minx, miny, maxx, maxy, nx, ny, stepx, stepy, i;

    model = obj->model;
    if (!model)
        return;
    mesh = model->mesh;
    if (!mesh)
        return;
    if (msg == 4) {
        if (obj->def->deathsound)
            PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->health = 0;
        obj->deathtime = g_Frame;
        if (obj->def->deadname[0])
            StopNamedEffects(obj, obj->def->deadname);
    } else if (msg == 0 && !(obj->flags & 0xc) && obj->health > 0) {
        PlaySoundDelayed(obj->def->sound, &obj->pos, obj);
        obj->delay = ((Random() >> 14) + 5) * 64;
        return;
    }
    PlaceMatrix(&m, &obj->place);
    if ((obj->flags & 4) && obj->collapse < 0x40) {
        minx = mesh->minx;
        miny = mesh->miny;
        maxx = mesh->maxx;
        maxy = mesh->maxy;
        if (obj->collapse == 0 && obj->def->effect[0]
            && (fx = FindParticle(obj->def->effect)) != 0) {
            nx = (maxx - minx) / 0x60000;
            if (nx < 2)
                nx = 2;
            stepx = (maxx - minx) / nx;
            ny = (maxy - miny) / 0x60000;
            if (ny < 2)
                ny = 2;
            stepy = (maxy - miny) / ny;
            v.x = minx;
            v.y = miny;
            v.z = 0;
            for (i = nx; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.x += stepx;
            }
            v.x = maxx;
            v.y = miny;
            for (i = ny; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.y += stepy;
            }
            v.x = maxx;
            v.y = maxy;
            for (i = nx; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.x -= stepx;
            }
            v.x = minx;
            v.y = maxy;
            for (i = ny; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.y -= stepy;
            }
        }
        if (obj->collapse >= 8 && !obj->deathtime) {
            obj->deathtime = g_Frame;
            UpdateArea(obj);
            MapMarkPoint(obj->pos.x, obj->pos.y, 7, model->unknown60);
        }
        if (obj->collapse == 0)
            AddMarker(obj->pos.x, obj->pos.y, obj->pos.z, 500, 0, 0, 0, 0);
        obj->collapse++;
        obj->delay = 8;
        return;
    }
    if (obj->flags & 4) {
        obj->flags |= 8;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
        obj->delay = 0x40;
        return;
    }
    if (!g_IsHost)
        return;
    if (obj->health <= 0) {
    if (obj->def->deathsound)
        PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
    AddHole(g_DestroyList1, &obj->pos, obj, 0, 0, 0, 0, 0);
    AddHole(g_KzMItemBlast, &obj->pos, obj, 0, 0, 0, 0, 0);
    RemoveObject(obj);
    Destroyed(obj, 0);
    ServerObjectKilled(obj->explosion, obj);
    obj->flags |= 0xc;
    if (!obj->deathtime)
        obj->deathtime = g_Frame;
    obj->delay = 0x10;
    obj->collapse = 0;
    if (obj->def->deadname[0])
        StopNamedEffects(obj, obj->def->deadname);
    } else
        obj->delay = 0x780;
}

// 0x404150: the update of a crane. A "scrane" and a "scrane2" at the same
// x/y are linked as partners; when the "scrane" is destroyed, its partner
// falls.
void CraneUpdate(OBJECT *obj, int msg)
{
    MODEL *model, *om;
    MESH *mesh;
    OBJECT *o;
    MATRIX m;
    VECTOR v, out;
    int fx, minx, miny, maxx, maxy, nx, ny, stepx, stepy, i;

    model = obj->model;
    if (!model)
        return;
    mesh = model->mesh;
    if (!mesh)
        return;
    if (!obj->partner) {
        if (!_stricmp(model->name, "scrane")) {
            for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++)
                if (o->model && o->pos.x == obj->pos.x && o->pos.y == obj->pos.y
                    && !_stricmp(o->model->name, "scrane2"))
                    goto link;
        } else if (!_stricmp(model->name, "scrane2")) {
            for (i = 0, o = g_Objects2; i < g_NumObjects2; i++, o++) {
                om = o->model;
#ifdef DFSRC_MODERN
                if (om && o->pos.x == obj->pos.x && o->pos.y == obj->pos.y
                    && !_stricmp(om->name, "scrane"))   // retail: no test of om
#else
                if (o->pos.x == obj->pos.x && o->pos.y == obj->pos.y
                    && !_stricmp(om->name, "scrane"))
#endif
                    goto link;
            }
        }
        goto linked;
link:
        obj->partner = o;
        o->partner = obj;
    }
linked:
    if (msg == 4) {
        if (obj->def->deathsound)
            PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->health = 0;
        obj->deathtime = g_Frame;
        if (!_stricmp(model->name, "scrane") && obj->partner)
            obj->partner->func224 = CraneFall;
    } else if (msg == 0 && !(obj->flags & 0xc) && obj->health > 0) {
        PlaySoundDelayed(obj->def->sound, &obj->pos, obj);
        obj->delay = ((Random() >> 14) + 5) * 62;
        return;
    }
    PlaceMatrix(&m, &obj->place);
    if ((obj->flags & 4) && obj->collapse < 0x40) {
        minx = mesh->minx;
        miny = mesh->miny;
        maxx = mesh->maxx;
        maxy = mesh->maxy;
        if (obj->collapse == 0 && obj->def->effect[0]
            && (fx = FindParticle(obj->def->effect)) != 0) {
            nx = (maxx - minx) / 0x60000;
            if (nx < 2)
                nx = 2;
            stepx = (maxx - minx) / nx;
            ny = (maxy - miny) / 0x60000;
            if (ny < 2)
                ny = 2;
            stepy = (maxy - miny) / ny;
            v.x = minx;
            v.y = miny;
            v.z = 0;
            for (i = nx; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.x += stepx;
            }
            v.x = maxx;
            v.y = miny;
            for (i = ny; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.y += stepy;
            }
            v.x = maxx;
            v.y = maxy;
            for (i = nx; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.x -= stepx;
            }
            v.x = minx;
            v.y = maxy;
            for (i = ny; i; i--) {
                TransformPoint(&m, &v, &out);
                SpawnEffect(0, 0, &out, fx);
                v.y -= stepy;
            }
        }
        if (obj->collapse >= 8 && !obj->deathtime) {
            obj->deathtime = g_Frame;
            UpdateArea(obj);
            MapMarkPoint(obj->pos.x, obj->pos.y, 0, model->unknown60);
        }
        if (obj->collapse == 0)
            AddMarker(obj->pos.x, obj->pos.y, obj->pos.z, 500, 0, 0, 0, 0);
        obj->collapse++;
        obj->delay = 8;
        return;
    }
    if (obj->flags & 4) {
        obj->flags |= 8;
        if (!obj->deathtime)
            obj->deathtime = g_Frame;
        obj->delay = 0x40;
        return;
    }
    if (!g_IsHost)
        return;
    if (obj->health <= 0) {
    if (obj->def->deathsound)
        PlaySoundDelayed(obj->def->deathsound, &obj->pos, obj);
    AddHole(g_DestroyList1, &obj->pos, obj, 0, 0, 0, 0, 0);
    AddHole(g_KzMItemBlast, &obj->pos, obj, 0, 0, 0, 0, 0);
    RemoveObject(obj);
    Destroyed(obj, 0);
    ServerObjectKilled(obj->explosion, obj);
    obj->flags |= 0xc;
    if (!obj->deathtime)
        obj->deathtime = g_Frame;
    obj->delay = 0x10;
    obj->collapse = 0;
    if (!_stricmp(model->name, "scrane") && obj->partner)
        obj->partner->func224 = CraneFall;
    } else
        obj->delay = 0x780;
}

// 0x404720: break part <part> off <obj>: spawn it as a new object that
// flies away from the hit <pose>, with an "Effect_FlashPop".
void BreakPart(OBJECT *obj, int part, PLACE *hit)
{
    MODEL *model;
    OBJDEF *def;
    MESHPART *parts;
    OBJECT *o;
    int i, left, kick;
    OBJECT tmpl;
    MATRIX hm, m;
    VECTOR v;

    model = obj->model;
    if (!model)
        return;
    def = obj->def;
    memset(&tmpl, 0, sizeof(tmpl));
    tmpl.used = obj->used;
    tmpl.unknown2c = obj->unknown2c;
    tmpl.def = def;
    tmpl.model = model;
    tmpl.unknown12c = obj->unknown12c;
    tmpl.func22c = (OBJFN)NullUpdate;
    tmpl.func224 = (void (*)(OBJECT *, int, int))PartUpdate;
    tmpl.health = 0x14;
    tmpl.flags = 0xc;
    parts = model->mesh->parts + part;
    v.x = parts->center.x;
    v.y = parts->center.y;
    v.z = parts->center.z;
    if (tmpl.unknown12c)
        PlaceMatrixEx(&m, &obj->place, tmpl.unknown12c);
    else if (def && def->unknown184)
        PlaceMatrixEx(&m, &obj->place, def->unknown184);
    else
        PlaceMatrix(&m, &obj->place);
    TransformPoint(&m, &v, &v);
    tmpl.place = obj->place;
    tmpl.pos = v;
    SpawnNamedEffect(0, 0, v.x, v.y, v.z, "Effect_FlashPop");
    o = SpawnObject(&tmpl);
    if (!o)
        return;
    o->partmask = obj->partmask;
    o->part = part;
    for (i = 0; i < part; i++)
        o->partmask |= 1 << i;
    left = obj->def->numparts;
    for (i = 0; i < obj->def->numparts; i++)
        if ((o->partmask & (1 << i)) && left)
            left--;
    kick = 0;
    switch (left) {
    case 1:
        o->unknown1e0 = 0xb60b600;
        kick = 2;
        break;
    case 2:
        o->unknown1e0 = 0x16c16c0;
        kick = 1;
        break;
    default:
        o->unknown1e0 = 0x1000000;
        break;
    }
    hit->angle.x += (rand() % 20 - 10) * 0xb60b60;
    PlaceMatrix(&hm, hit);
    if (kick)
        Launch(o, &hm, 1 << (kick + 16));
    else
        Launch(o, &hm, 0x10000);
    if (rand() & 1)
        o->unknown1da = (char)0xf0;
    o->flags |= 0x10000;
    def = obj->def;
    for (i = part; i < def->numparts; i++)
        obj->partmask |= 1 << i;
    UpdateArea(obj);
}

// 0x404a60: a tower. Hits damage its parts; when all the parts above the
// first are destroyed, the tower falls.
void TowerUpdate(OBJECT *obj, int event)
{
    EVENT *ev;
    int part;
    int i;

    if (!g_IsHost && event == 1) {
        ev = GetEvent();
        part = ev->part;
#ifdef DFSRC_MODERN
        // the test of the other branch (retail has none here)
        if (part > 0 && part <= obj->def->numparts && part < (int)sizeof(obj->damage)) {
#else
        if (part > 0) {
#endif
            unsigned char d = obj->damage[part] += ev->damage;
            if (d > 14) {
                BreakPart(obj, part, &ev->place);
                obj->flags |= 8;
            }
        }
        obj->delay = 0x20;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x400;
        return;
    }
    if (event == 1) {
        ev = GetEvent();
        part = ev->part;
        if (part > obj->def->numparts) {
            obj->delay = 0x20;
            return;
        }
        if (part > 0) {
            obj->damage[part] += ev->damage;
            if (obj->damage[part] > 14) {
                BreakPart(obj, part, &ev->place);
                obj->flags |= 8;
            }
        }
    }
    for (i = obj->def->numparts - 1; i > 0; i--)
        if (obj->damage[i] < 14)
            break;
    if (i == 0) {
        Destroyed(obj, -1);
        obj->flags |= 4;
        obj->delay = 0x400;
        obj->health = 0;
    } else {
        obj->delay = 0x20;
        obj->health = 100;
        obj->flags &= ~4;
    }
#ifdef DFSRC_MODERN
    if (obj->def && obj->def->sound && event == 0) {    // def first
#else
    if (obj->def->sound && obj->def && event == 0) {
#endif
        PlaySoundDelayed(obj->def->sound, &obj->pos, obj);
        obj->delay = obj->def->delay + FixedMul(Random(), obj->def->delayrandom);
    }
}

void DoorUpdate(OBJECT *obj, int event, int arg);

// 0x404bf0: a target. A hit on a closed door of the target opens it.
void TargetUpdate(OBJECT *obj, int event, int arg)
{
    if (event == 1) {
        EVENT *ev = GetEvent();
        if (ev->part > 0 && ev->part < 31 && !g_Doors[obj->firstdoor + ev->part - 1].state) {
            obj->doormask = 1 << (ev->part - (unsigned char)obj->def->firstnode);
            DoorUpdate(obj, 6, arg);
        }
    } else
        DoorUpdate(obj, event, arg);
}

// 0x404c70: 1 when the first door of the object is open.
int DoorIsOpen(OBJECT *obj)
{
    if (obj->def->numdoors && g_Doors[obj->firstdoor].state == 2)
        return 1;
    return 0;
}

// The sound of a door that moves: at the node of the graphic of the door,
// or at the object.
static void DoorSound(OBJECT *obj, int n, int sound)
{
    MODEL *g;
    MESHPART *node;
    VECTOR pos;
    MATRIX matrix;
    if (n < 0)
        n = 0;
    g = obj->def->model;
    if (g && g->mesh && g->mesh->numparts > n) {
        node = &g->mesh->parts[n];
        if (node) {
            PlaceMatrix(&matrix, &obj->place);
            pos.x = node->center.x;
            pos.y = node->center.y;
            pos.z = node->center.z;
            TransformPoint(&matrix, &pos, &pos);
            PlaySoundDelayed(sound, &pos, obj);
            return;
        }
    }
    PlaySoundDelayed(sound, &obj->pos, obj);
}

// 0x404cb0: a door. Event 6 toggles the doors of obj->doormask, event 7
// opens all the doors, event 8 closes all the doors.
// near (472 of 472 bytes): retail's jump table is the cases 0, 1, 2, 3 at
// the code of this order 0, 2, 1, 3 (with goto). Retail puts the code of
// the cases 1 and 3 (and of the open) after the code that follows the
// switch, and the test of case 2 jumps out (je) where ours jumps to the
// close (jne). The node address: retail computes it in eax, then moves
// it to edi. Tried: the cases 0, 2, 3, 1; fall-through cases 1, 2, 3, 0.
void DoorUpdate(OBJECT *obj, int event, int arg)
{
    int dir;
    int first;
    int count;
    int mask;
    DFINT sound;
    int i;

    dir = 0;
    if (event == 7)
        dir = 1;
    else if (event == 8)
        dir = -1;
    if (dir || event == 6) {
        count = obj->def->numdoors;
        first = obj->def->firstnode;
        if (dir)
            mask = -1;
        else
            mask = obj->doormask;
        for (i = 0; i < count; i++) {
            sound = 0;
            if (mask & (1 << i)) {
                DOOR *door = &g_Doors[obj->firstdoor + i];
                switch (door->state) {
                case 0:
                    if (dir == -1)
                        break;
                    goto open;
                case 2:
                    if (dir == 1)
                        break;
                close:
                    door->state = 3;
                    sound = obj->def->sound2;
                    break;
                case 1:
                    if (dir != -1)
                        break;
                    goto close;
                case 3:
                    if (dir != 1)
                        break;
                open:
                    door->state = 1;
                    sound = obj->def->sound;
                    break;
                }
                if (g_IsHost)
                    ServerDoorState(obj, i);
                else
                    SendUseDoor(obj, i);
                if (sound)
                    DoorSound(obj, i + first, sound);
            }
        }
    }
    obj->delay = 0x780;
}

// The first object of g_ObjectsB that is in use, not dead, and of the
// group and the kind of obj: the leader of a flock.
static OBJECT *FindLeader(OBJECT *obj)
{
    OBJECT *o;
    int i;

    for (i = 0, o = g_ObjectsB; i < 1200; i++, o++)
        if (o->used && !(o->flags & 4) && o->group == obj->group
            && o->def->kind == obj->def->kind)
            return o;
    return 0;
}

// 0x404ea0: a seagull. The first seagull of a flock flies in a circle; the
// others fly in a V behind it.
void SgulUpdate(OBJECT *obj)
{
    OBJECT *o;
    OBJECT *leader;
    int rank;
    int i;
    int half;
    int side;
    int dx, dy, dz;
    int dist;
    int diff;
    int d;
    int sin, cos;

    if (!g_IsHost) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x400;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->wantspeed = 0;
        obj->state = 0;
        PlaySound3(g_SoundSetSgulDie, &obj->pos, obj);
        return;
    }
    rank = -1;
    obj->turning = 0;
    for (i = 0, o = g_ObjectsB; i < 1200; i++, o++) {
        if (o->used && !(o->flags & 4) && o->group == obj->group
            && o->def->kind == obj->def->kind) {
            rank++;
            if (o == obj)
                break;
        }
    }
    obj->rank = rank;
    if (rank == 0) {
        obj->wantspeed = 0x30000;
        obj->counter = 0x400000;
        obj->wantyaw += 0x1000000;
        if ((Random() & 0xf) == 0)
            PlaySound3(g_SoundSetSgulCall, &obj->pos, obj);
    } else {
        leader = FindLeader(obj);
        obj->counter = leader->counter;
        dz = leader->pos.z - obj->pos.z;
        dx = leader->vel.x * 16 - obj->pos.x + leader->pos.x;
        dy = leader->vel.y * 16 - obj->pos.y + leader->pos.y;
        half = (rank + 1) >> 1;
        side = half;
        if (rank & 1)
            side = -side;
        dx += (leader->vel.y * side - leader->vel.x * half) * 64;
        dy += -(leader->vel.y * half + leader->vel.x * side) * 64;
        dist = Distance(abs(dx), abs(dy), abs(dz));
        if (dist < 0x30000) {
            obj->wantyaw = leader->yaw;
            obj->wantspeed = leader->speed - (leader->speed >> 6);
        } else {
            obj->wantspeed = dist * 4;
            if (obj->wantspeed > 0x60000)
                obj->wantspeed = 0x60000;
            diff = -obj->yaw - (int)(-atan2((double)dy, (double)dx) * RAD2ANGLE);
            if (abs(diff) > 0x40000000) {
                obj->turning = 1;
                if (dist < obj->wantspeed * 4) {
                    diff = leader->yaw - obj->yaw;
                    obj->wantspeed >>= 1;
                }
                if (dist < obj->wantspeed * 4) {
                    diff = leader->yaw - obj->yaw;
                    obj->wantspeed >>= 1;
                }
                if (dist < 0x60000) {
                    diff = leader->yaw - obj->yaw;
                    obj->wantspeed = 0x6000;
                }
            }
            obj->wantyaw = obj->yaw + diff;
        }
    }
    if (obj->speed != obj->wantspeed) {
        d = obj->wantspeed - obj->speed;
        if (abs(d) < 0x8000)
            obj->speed = obj->wantspeed;
        else if (d > 0)
            obj->speed += 0x8000;
        else
            obj->speed -= 0x8000;
    }
    SinCos(obj->yaw, &sin, &cos);
    obj->vel.x = FixedMul22(obj->speed, cos) >> 6;
    obj->vel.y = FixedMul22(obj->speed, sin) >> 6;
    obj->delay = 0x10;
}

// near: (1) retail keeps ((Random() & 0x7fff) + 0x3c000) << 14 as
// add 0x3c000; shl 14, our VC6 folds it to sub 0x4000; shl 14; (2) the
// two branches of the step (state 2 or not) load obj->speed in each branch
// and keep dx in ebx; ours hoists the load, so the registers of the end
// of the function differ (ours is 999 of 1015 bytes); (3) retail keeps
// info in a frame slot (-0x18) for the last statement, ours reads
// obj->info again. Tried for (1): `* 0x4000`, unsigned operands, the cast
// of the sum to unsigned, `- 0x4000 + 0x40000`, a mask 0x3ffff, a local
// for the sum (all fold or change more). Tried for (3): info->time (info
// goes to ebx and the zero to edi), a second local for info (no change);
// only a volatile local gives the slot.
// 0x405220: a "peng" object: it follows its path, dives into the water
// and comes up again.
void PengUpdate(OBJECT *obj, int event)
{
    OBJINFO *info;
    int angle;
    int dist;
    int speed;
    int unknown;
    int sin, cos;
    int dx, dy;
    int ground;

    obj->delay = 8;
    info = obj->info;
    if (!g_IsHost) {
        if (event == 4) {
            RemoveObject(obj);
            PlaySound3(g_SoundSetPengDie, &obj->pos, obj);
            obj->flags |= 0xc;
        }
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x400;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        PlaySound3(g_SoundSetPengDie, &obj->pos, obj);
        obj->wantspeed = 0;
        obj->flags |= 0xc;
        return;
    }
    if (info->mode) {
        if (!TargetVector(obj, &angle, &dist, &speed, &unknown))
            info->mode = 0;
    }
    if (info->mode) {
        if (dist <= speed || dist < abs(obj->speed) * 2) {
            PathNodeReached(obj->group, info->path, info->node);
            PathNodeScript(obj->pathid, info->path, info->node);
            if (++info->node >= g_Paths[info->path].count)
                obj->info->node = 0;
            if (info->node == 0 && (g_Paths[info->path].flags & 1)) {
                obj->info->mode = 0;
                obj->info->path = 0;
                goto move;
            }
            TargetVector(obj, &angle, &dist, &speed, &unknown);
        }
        if (obj->state == 2 && dist > 0x60000) {
            if ((Random() & 0x1c) == 0x1c) {
                angle += ((Random() & 0x7fff) + 0x3c000) << 14;
                if (angle != obj->yaw)
                    obj->wantyaw = angle;
            }
        } else if (angle != obj->yaw)
            obj->wantyaw = angle;
        obj->wantspeed = 0x8000;
    } else
        obj->wantspeed = 0;
move:
    SinCos(obj->yaw, &sin, &cos);
    if (obj->state == 2) {
        dx = FixedMul22(obj->speed, cos) * 3 >> 1;
        dy = FixedMul22(obj->speed, sin) * 3 >> 1;
    } else {
        dx = FixedMul22(obj->speed, cos) * 2;
        dy = FixedMul22(obj->speed, sin) * 2;
    }
    ground = GroundHeight(obj->pos.x + dx, obj->pos.y + dy);
    if (obj->state == 0) {
        if (ground < g_Sky.water) {
            obj->state = 1;
            obj->counter = 0x1000;
        }
    } else if (obj->state == 1) {
        if (GroundHeight(obj->pos.x, obj->pos.y) < g_Sky.water - 0x4000
            && obj->pos.z <= g_Sky.water - 0x1000) {
            ServerEffect(&obj->pos, g_EffectTable, g_EffectPengDive);
            obj->state = 2;
            obj->pitch = 0xc8000000;
        }
    } else if (obj->state == 2) {
        if (ground > g_Sky.water) {
            ServerEffect(&obj->pos, g_EffectTable, g_EffectPengSurface);
            obj->state = 3;
            obj->counter = 0x1c00;
        }
    } else if (obj->state == 3) {
        ground = GroundHeight(obj->pos.x, obj->pos.y);
        if (obj->counter <= 0 && obj->pos.z <= ground + 0x1000) {
            obj->state = 4;
            obj->pitch = 0xc4000000;
        }
    } else if (obj->state == 4) {
        if (obj->pitch >= 0)
            obj->state = 0;
        if (ground < g_Sky.water) {
            obj->state = 1;
            obj->counter = 0x1000;
        }
    }
    obj->info->time += obj->delay;
}

// near: retail stores FixedMul(scale, w) in the stack slot of w (-0x1c),
// ours in the slot of scale (-0x4); 2 instructions. Tried: w = FixedMul
// (the frame becomes 4 bytes smaller), a nested FixedMul or a new local
// for the product (the product goes to -0x1c, but scale then moves to the
// slot of dz, -0x10), other locals for the product, the order of the
// declarations, a ternary for scale, scale in the block.
// Wave 6: retail's product is in the slot of w and is the first operand
// of the second FixedMul (`w = FixedMul(scale, w); s = FixedMul(w, t)` in
// meaning). With the product in a new local p, in s, in dist or in h,
// all instructions agree but the slot of scale (ours -0x10, the slot of
// dz; retail -0x4, the slot of the fild temporary of dx). No change to
// that slot from: the place of the declarations of p, scale and w, a
// nested FixedMul, an inline function or a ternary for the division.
// 0x405620: the best target of obj: an object of another side in front of
// obj (within 16/256 of a turn in yaw and pitch, nearer than 1000) that obj
// can see. The score falls with the distance and the angle. *score gets
// the best score.
// Tried in the m7 round, without result: nine other names for scale, with
// and without w = FixedMul(scale, w).
OBJECT *FindTarget(OBJECT *obj, int *score)
{
    OBJECT *o;
    OBJECT *best;
    int bestscore;
    int i;
    int dx, dy, dz;
    unsigned int a;
    int w;
    int dist;
    int scale;
    int h;
    int s;
    int t;

    best = 0;
    bestscore = 0;
    for (i = 0, o = g_Objects; i < 256; i++, o++) {
        if (!o->used || o->side == obj->side || !o->side || (o->flags & 4))
            continue;
        if (o == g_PlayerState.player && (g_DebugFlags & 0x800))
            continue;
        dx = o->pos.x - obj->pos.x;
        dy = o->pos.y - obj->pos.y;
        dz = o->pos.z - obj->pos.z;
        a = (unsigned int)((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->yaw) >> 24;
        if (a >= 0x80)
            a = 0x100 - a;
        if (a > 16)
            continue;
        w = (0x100000 - (a << 16)) >> 4;
        h = ISqrt((dx >> 16) * (dx >> 16) + (dy >> 16) * (dy >> 16));
        a = (unsigned int)((int)(atan2((double)dz, (double)(h << 16)) * RAD2ANGLE) - obj->pitch) >> 24;
        if (a >= 0x80)
            a = 0x100 - a;
        if (a > 16)
            continue;
        dist = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
        if (dist <= 0x640000 && dist == 0)
            scale = 0x640000;
        else
            scale = 0x640000 / dist;
        if (dist >= 1000)
            continue;
        s = LineOfSight(obj, &obj->pos, o, &o->pos);
        if (s <= 0 || s > 2)
            continue;
        t = (o->flags & 0x4000) ? 0x60000 : 0x10000;
        scale = FixedMul(scale, w);
        s = FixedMul(scale, t);
        if (!(o->flags & 1))
            s <<= 1;
        if (s > bestscore) {
            bestscore = s;
            best = o;
        }
    }
    s = FixedMul(bestscore, obj->info->chance);
    if (!obj->info->unknown108)
        *score = s >> 2;
    else
        *score = s;
    return best;
}

// 0x405850: as FindTarget, for an object that looks for objects below the
// water level + 1 within its field of view (obj->info->fov), nearer than
// 100.
OBJECT *FindTargetLow(OBJECT *obj, int *score)
{
    OBJECT *o;
    OBJECT *best;
    int bestscore;
    unsigned int fov;
    int i;
    int dx, dy, dz;
    unsigned int a;
    unsigned int w;
    int dist;
    int scale;
    int s;
    int t;

    best = 0;
    bestscore = 0;
    fov = (obj->info->fov | 0x200) >> 9;
    for (i = 0, o = g_Objects; i < 256; i++, o++) {
        if (!o->used || !o->side)
            continue;
        if (o == g_PlayerState.player && (g_DebugFlags & 0x800))
            continue;
        if (o->pos.z > g_Sky.water + 0x10000)
            continue;
        dx = o->pos.x - obj->pos.x;
        dy = o->pos.y - obj->pos.y;
        dz = o->pos.z - obj->pos.z;
        a = (unsigned int)((int)(atan2((double)dy, (double)dx) * RAD2ANGLE) - obj->yaw) >> 24;
        if (a >= 0x80)
            a = 0x100 - a;
        if (a > fov)
            continue;
        w = ((a * 0xffff + fov) << 16) / fov;
        dist = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
        if (dist <= 0x640000 && dist == 0)
            scale = 0x640000;
        else
            scale = 0x640000 / dist;
        if (dist >= 100)
            continue;
        obj->pos.z += 0x10000;
        s = LineOfSight(obj, &obj->pos, o, &o->pos);
        obj->pos.z -= 0x10000;
        if (s <= 0 || s > 3)
            continue;
        t = (o->flags & 0x20000) ? 0x60000 : 0x100;
        scale = FixedMul(scale, w);
        s = FixedMul(scale, t);
        if (s > bestscore) {
            bestscore = s;
            best = o;
        }
    }
    s = FixedMul(bestscore, obj->info->chance);
    if (!obj->info->unknown108)
        *score = s >> 2;
    else
        *score = s;
    return best;
}

// 0x405a40: the update of a search light. It sweeps, or it follows a target.
void SlgtThink(OBJECT *obj)
{
    OBJINFO *info = obj->info;
    OBJECT *target = info->target;
    OBJECT *found;
    int dx, dy, dz, hdist;
    int yaw, pitch, d;
    int range;
    PLACE place;

    if (!g_IsHost) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        obj->delay = 0x400;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        place = *(PLACE *)&obj->pos;
        obj->flags |= 0xc;
        obj->wantyaw = obj->yaw;
        place.pos.z += 0x10000;
        ExplodeAt(obj->explosion, &place, 0);
        memset(obj->motion, 0, sizeof(obj->motion));
        return;
    }
    if (obj->unknown18c == 0) {
        obj->unknown18c = obj->yaw | 1;
        obj->unknown190 = obj->pitch;
        obj->unknown194 = 0x20000000;
        obj->wantyaw = obj->unknown18c + 0x20000000;
        obj->state = obj->pitch;
    }
    if (target && --info->lockcount > 0) {
        if (info->flags & 0x40)
            info->target = NULL;
        else
            goto track;
    }
    found = FindTarget(obj, &range);
    if (found) {
        // RETAIL BUG: the result of FixedMul is not used; info->chance has no effect.
        FixedMul(range, info->chance);
        if (range > Random()) {
            SetTrigBit4449c0(obj->group, found->group);
            SetTrigBit444a50(obj->pathid, found->group);
            SetTrigBit444ae0(obj->group, found->pathid);
            SetTrigBit444b70(obj->pathid, found->pathid);
            info->target = found;
            info->flags &= ~0x40;
            info->lockcount = 8;
            obj->delay = 0x10;
            return;
        }
    } else {
        info->target = NULL;
    }
    obj->delay = 0x10;
    return;

track:
    if (target->flags & 4)
        info->flags |= 0x40;
    info->aim.x = target->pos.x;
    info->aim.y = target->pos.y;
    info->aim.z = target->pos.z;
    dx = info->aim.x - obj->pos.x;
    dy = info->aim.y - obj->pos.y;
    dz = info->aim.z - obj->pos.z;
    hdist = ISqrt((dx >> 16) * (dx >> 16) + (dy >> 16) * (dy >> 16)) << 16;
    yaw = (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE);
    d = -obj->unknown18c - yaw;
    d += ((RandomB() & 0xffff) - 0x8000) << 6;
    if (d > 0x20000000)
        d = 0x20000000;
    else if (d < -0x20000000)
        d = -0x20000000;
    obj->wantyaw = d + obj->unknown18c;
    pitch = (int)(atan2((double)dz, (double)hdist) * -RAD2ANGLE);
    d = -obj->unknown190 - pitch;
    d += ((RandomB() & 0xffff) - 0x8000) << 6;
    if (d > 0x8000000)
        d = 0x8000000;
    else if (d < -0x8000000)
        d = -0x8000000;
    obj->state = obj->unknown190 + d;
    obj->delay = 0x20;
}

// 0x405d30: moves the height of the object to the band low..low+band.
void KeepHeight(OBJECT *obj, int low, int band, int fast)
{
    int d;
    int ground = GroundHeight(obj->pos.x, obj->pos.y);
    obj->unknown194 = obj->pos.z - ground;
    if (obj->pos.z < low)
        d = low - obj->pos.z;
    else if (obj->pos.z > low + band)
        d = low - obj->pos.z + band;
    else
        d = 0;
    obj->unknown190 = 0;
    if (d < 0) {
        if (obj->unknown18c > -0x100)
            obj->unknown190 = -0x40;
    } else if (d > 0) {
        if (obj->unknown18c < 0x100)
            obj->unknown190 = 0x40;
    } else if (obj->unknown18c > 0) {
        obj->unknown190 = -0x20;
    } else if (obj->unknown18c < 0) {
        obj->unknown190 = 0x20;
    }
    if (!fast)
        obj->unknown190 >>= 3;
}

// 0x405de0: turns to the target, attacks it when it is near.
void PrnhAttack(OBJECT *obj)
{
    OBJINFO *info = obj->info;
    OBJECT *target = info->target;
    int seen;
    int dx, dy, dz;
    int dist;
    int yaw;
    int z, top;

    if (!target)
        return;
    if (info->time > 0x174) {
        info->time = 0;
        obj->pos.z += 0x10000;
        seen = LineOfSight(obj, &obj->pos, target, &target->pos);
        obj->pos.z -= 0x10000;
        if (seen >= 1) {
            SetTrigBit4449c0(obj->group, target->group);
            SetTrigBit444a50(obj->pathid, target->group);
            SetTrigBit444ae0(obj->group, target->pathid);
            SetTrigBit444b70(obj->pathid, target->pathid);
            info->flags |= 0x80;
            seen = 1;
        } else {
            info->flags &= ~0x80;
            seen = 0;
        }
    } else {
        seen = (info->flags >> 7) & 1;
    }
    if (seen) {
        if (target->flags & 4)
            info->flags |= 0x40;
        info->aim.x = target->pos.x;
        info->aim.y = target->pos.y;
        info->aim.z = target->pos.z;
    }
    dx = info->aim.x - obj->pos.x;
    dy = info->aim.y - obj->pos.y;
    dz = info->aim.z - obj->pos.z;
    dist = Distance(abs(dx), abs(dy), abs(dz));
    yaw = (int)(atan2((double)dy, (double)dx) * RAD2ANGLE);
    obj->wantyaw = yaw;
    if (dist < 0x40000 && abs(yaw - obj->yaw) < 0x40000000 && obj->state < 0x70)
        obj->state += 0x20;
    if (info->flags & 4)
        obj->wantyaw -= 0x11000000;
    else
        obj->wantyaw += 0x11000000;
    if (dist < 0xc000) {
        if (info->firedelay <= 0) {
            VECTOR mid;

            mid.x = (obj->pos.x + target->pos.x) >> 1;
            mid.y = (target->pos.y + obj->pos.y) >> 1;
            mid.z = (target->pos.z + obj->pos.z) >> 1;
            if ((Random() & 7) == 0) {
                AddHole(g_KzBite, &mid, obj, 0, 0, 0, 0, 0);
                info->firedelay = 0xf8;
            }
            ServerEffect(&mid, g_e91d74, g_a021dc);
        }
        obj->speed = -0x40000;
    }
    top = g_Sky.water - 0x8000;
    z = target->pos.z;
    if (z > top)
        z = top;
    KeepHeight(obj, z, 0x4000, 1);
}

// 0x406020: the update of a prnh. It attacks a target, or it follows its path.
void PrnhThink(OBJECT *obj)
{
    OBJINFO *info = obj->info;
    OBJECT *target = info->target;
    int range;
    int angle, dist, speed, unknown;

    obj->delay = 8;
    if (!g_IsHost) {
        obj->delay = 0x400;
        return;
    }
    if (obj->flags & 4) {
        KeepHeight(obj, g_Sky.water - 0x100, 0x100, 0);
        obj->delay = 0x10;
        return;
    }
    if (obj->health <= 0) {
        RemoveObject(obj);
        obj->flags |= 0xc;
        obj->wantspeed = 0;
        return;
    }
    if (info->target) {
        if (info->target->flags & 0x20000)
            goto done;
        info->target = NULL;
    }
    if (!(info->flags & 1) && (target = FindTargetLow(obj, &range)) != NULL
        // RETAIL BUG: as in SlgtThink, the result of FixedMul is not used.
        && (FixedMul(range, info->chance), range > Random())) {
        SetTrigBit4449c0(obj->group, target->group);
        SetTrigBit444a50(obj->pathid, target->group);
        SetTrigBit444ae0(obj->group, target->pathid);
        SetTrigBit444b70(obj->pathid, target->pathid);
        info->target = target;
        info->flags &= ~0x40;
        info->firedelay = (Random() & 0x3f) + 0x20;
        info->aim.x = target->pos.x;
        info->aim.y = target->pos.y;
        info->aim.z = target->pos.z;
    } else {
        if (info->mode) {
            if (!TargetVector(obj, &angle, &dist, &speed, &unknown))
                info->mode = 0;
            if (info->mode) {
                if (dist <= speed || dist < abs(obj->speed) * 2) {
                    PathNodeReached(obj->group, info->path, info->node);
                    PathNodeScript(obj->pathid, info->path, info->node);
                    if (++info->node >= g_Paths[info->path].count)
                        obj->info->node = 0;
                    if (info->node == 0 && (g_Paths[info->path].flags & 1)) {
                        obj->info->mode = 0;
                        obj->info->path = 0;
                        goto done;
                    }
                    TargetVector(obj, &angle, &dist, &speed, &unknown);
                }
                if (angle != obj->yaw)
                    obj->wantyaw = angle;
                obj->wantspeed = 0x10000;
                if ((Random() & 0x1f) == 0)
                    obj->state = 0x100;
                goto done;
            }
        }
        obj->wantspeed = 0;
    }
done:
    if (target) {
        PrnhAttack(obj);
        info->time += obj->delay;
        if (info->firedelay > 0)
            info->firedelay -= obj->delay;
    } else {
        KeepHeight(obj, g_Sky.water - 0x8000, 0x4000, 1);
        info->time += obj->delay;
    }
}

// near: retail loads pos x, z, y and copies z before it subtracts 0xa0000 (load order only)
// 0x406340: the second function of the gnrc, gnrl and gnl2 types. It finds
// what is below the object (to 10 units down), one time.
// Tried in the m7 round, without result: struct copies of pos, to = from,
// the stores of to before from, a pointer to pos, to.z -= 0xa0000, a dead
// use of the values. Tried in wave 2: locals x, z, y in retail's load
// order (the loads are then retail's) with `tz = z; tz -= 0xa0000` or
// `to.z = z; to.z -= 0xa0000` before `from.z = z`: VC6 stores z first
// and subtracts in place (add or lea), it makes no copy.
void GenericInit(OBJECT *obj)
{
    VECTOR from, to;

    if (obj->unknown13c == 0) {
        from.x = obj->pos.x;
        from.y = obj->pos.y;
        from.z = obj->pos.z;
        to.x = obj->pos.x;
        to.y = obj->pos.y;
        to.z = obj->pos.z - 0xa0000;
        obj->unknown13c = RayHit0(obj, &from, &to);
    }
}

// 0x4063a0: finds the object type of a tag and copies its functions.
void SetObjectType(char *tag, OBJCLASS *def)
{
    OBJTYPE *t;
    int n;

    for (t = g_ObjTypes2, n = g_NumObjTypes2; n > 0; t++, n--) {
        if (!_stricmp(t->tag, tag)) {
            def->think = t->fn[0];
            def->fn1 = t->fn[1];
            def->fn2 = t->fn[2];
            def->fn3 = t->fn[3];
            return;
        }
    }
    for (t = g_ObjTypes, n = g_NumObjTypes; n > 0; t++, n--) {
        if (!_stricmp(t->tag, tag)) {
            def->think = t->fn[0];
            def->fn1 = t->fn[1];
            def->fn2 = t->fn[2];
            def->fn3 = t->fn[3];
            return;
        }
    }
    def->think = g_ObjTypes[0].fn[0];
    def->fn1 = g_ObjTypes[0].fn[1];
    def->fn2 = g_ObjTypes[0].fn[2];
    def->fn3 = g_ObjTypes[0].fn[3];
}

// 0x406460: returns the node of a path that is nearest to the object.
int NearestPathNode(OBJECT *obj, int path)
{
    int best = 0x7fffffff;
    int bestnode = 0;
    int i;
    int dx, dy, dz, d;
    OBJECT *node;

    if (!obj->info)
        return 0;
    for (i = 0; i < g_Paths[path].count; i++) {
        node = &g_PathObjects[g_Paths[path].nodes[i]];
        dx = (obj->pos.x - node->pos.x) >> 16;
        dy = (obj->pos.y - node->pos.y) >> 16;
        dz = (obj->pos.z - node->pos.z) >> 16;
        d = dx * dx + dy * dy + dz * dz;
        if (d <= best) {
            bestnode = i;
            best = d;
        }
    }
    return bestnode;
}

// 0x406530: gives a team order (0 none, 1 HPHF, 2 HPCM, 3 HP) to a team mate.
void SetTeamOrder(OBJECT *obj, int order)
{
    if (obj && obj->def && obj->def->category == 3 && !(obj->flags & 1)
        && obj->side == 1 && obj->info && obj->info->order != order
#ifdef DFSRC_MODERN
        && (unsigned)order <= 3     // retail stores an order out of range
#endif
        ) {
        obj->info->order = order;
        switch (order) {
        case 0:
            Report(MenuText("Misc", "STRMISC34"), 0xff00ff00, 0x3a2);
            strcpy(obj->info->text, MenuText("TeamOrders", "L_NONE"));
            break;
        case 1:
            Report(MenuText("Misc", "STRMISC35"), 0xff00ff00, 0x3a2);
            strcpy(obj->info->text, MenuText("TeamOrders", "L_HPHF"));
            break;
        case 2:
            Report(MenuText("Misc", "STRMISC36"), 0xff00ff00, 0x3a2);
            strcpy(obj->info->text, MenuText("TeamOrders", "L_HPCM"));
            break;
        case 3:
            Report(MenuText("Misc", "STRMISC37"), 0xff00ff00, 0x3a2);
            strcpy(obj->info->text, MenuText("TeamOrders", "L_HP"));
            break;
        }
    }
}

