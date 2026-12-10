// itemdefs.cpp -- the definitions of the objects (items.def, the *.nsi
// files of the mods, the health of the items, their names), the start of
// an object from its definition, and the lists of the AI.
// Reconstructed for dfsrc from dfbhd.exe (0x464350..0x467640).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "nlib.h"
#include "tokfile.h"
#include "ainode.h"
#include "items.h"
#include "world.h"
#include "objtype.h"
#include "action.h"
#include "pilot.h"

extern int g_Mods;                                           // 0x95baf8
extern int g_9f2194;                                         // 0x9f2194
extern int g_95b7dc;                                         // 0x95b7dc
extern int g_95b7e0;                                         // 0x95b7e0

extern "C" {
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
int ParseTextFile(char *file, PARSEFN fn);                   // 0x4c63f0
void Error(char *message);                                   // 0x4c5ee0
void TouchObject(OBJECT *obj);                               // 0x441a80
void ListInit(LIST *list, int size);
void ListFree(LIST *list);
LINK *ListAdd(LIST *list);
int ListCount(LIST *list);
}

OBJDEF *g_ObjDefs;                                           // 0x87a7c8
int g_NumObjDefs;                                            // 0x87a7cc
int g_MaxObjDefs;                                            // 0x87a7d0 (the next global is at 0x87a7d8)
DOOR g_Doors[0x9600];                                        // 0x87a7d8
int g_NumDoors;                                              // 0x95b7d8
int g_95b7dc;                                                // 0x95b7dc
int g_95b7e0;                                                // 0x95b7e0

// The tables of the functions of the game (.data 0x63b190..0x63b4f8,
// after the literals of this file and before those of main.cpp): the
// models of the items (effects.cpp), the object types (objtype.cpp),
// the update functions of the map objects (mapfile.cpp), the menu
// elements (pilot.cpp) and the weapon actions (action.cpp). Each table
// is followed by its count. The functions that have no name yet are
// UnknownXXXXXX.
extern "C" {
void DrawHeli(void);                                    // 0x434170 (airweapons.cpp)
void DrawAIHeli(void);                                    // 0x434830 (airweapons.cpp)
void HeliEvent(void);                                    // 0x4338c0 (airweapons.cpp)
void HeliKey(void);                                    // 0x435120 (airweapons.cpp)
void HeliInit(void);                                    // 0x435a70 (airweapons.cpp)
void HeliIO(void);                                    // 0x437100 (helicopter.cpp)
int VehicleIO(struct OBJIO *io);                             // 0x44bab0 (flares.cpp)
void GroundVehicleUpdate(void);                                    // 0x455050 (explode.cpp)
void BoatUpdate(void);                                    // 0x455db0 (explode.cpp)
void RotorBoatUpdate(void);                                    // 0x456300 (explode.cpp)
void JetBoatUpdate(void);                                    // 0x456860 (explode.cpp)
void FlyUpdate(OBJECT *obj);                               // 0x456d60 (explode.cpp)
void HeliUpdate(OBJECT *obj);                                // 0x458470 (explode.cpp)
void DrawSway(GMODEL *model, int unused, OBJECT *obj);       // 0x467d70 (main.cpp)
extern "C++" void StngUpdate(OBJECT *obj, int event, int arg);                                    // 0x4d22f0 (arty.cpp)
extern "C++" void HlfrUpdate(OBJECT *obj, int event, int arg);                                    // 0x4d2a70 (arty.cpp)
void RoktIO(void);                                    // 0x4d35c0 (arty.cpp)
void Nop44dbe0(void);                                        // 0x44dbe0
void dplay_Nop(void);                                        // 0x5382e0 (one copy of many empty functions)
void HeliGauges(void);                                       // 0x434070
void HeliMatrix(void);                                       // 0x433d60
void VehicleGauges(void);                                    // 0x434750
void UpdateHeliView(void);                                   // 0x433210
void HeliEye(void);                                          // 0x433e10
void HeliAim(void);                                          // 0x436d80
void HeliFire(void);                                         // 0x436aa0
void HeliFireFlare(void);                                    // 0x436c20
void RocketVehicleEvent(void);                               // 0x454870
void GunVehicleInit(void);                                   // 0x4545a0
void RocketVehicleEvent2(void);                              // 0x454cd0
void RocketVehicleInit(void);                                // 0x454a70
void DrawHelicopter(void);                                   // 0x457a70
void DrawVehicle(void);                                      // 0x458e30
void DrawTurretVehicle(void);                                // 0x459110
void BreakUpdate(void);                                      // 0x468260
void LoadPointModels(void);                                  // 0x468380
void ObjectMatrices(void);                                   // 0x4681c0
void GenericMatrices(void);                                  // 0x48cef0
void PickupAction(void);                                     // 0x48b5f0
void RespawnAction(void);                                    // 0x48b890
void IdleAction(void);                                       // 0x4c96e0
void EmptyIdleAction(void);                                  // 0x4c97e0
void FireAction(void);                                       // 0x4c98f0
void RecoilAction(void);                                     // 0x4c9b20
void ReloadAction(void);                                     // 0x4c9d70
void EmptyAction(void);                                      // 0x4c9f90
void SwitchToAction(void);                                   // 0x4c9fe0
void SwitchFromAction(void);                                 // 0x4ca0c0
void SwitchRankAction(void);                                 // 0x4ca230
void RoundUpdate(void);                                      // 0x4d2020
}
void VehicleLight(OBJECT *obj);                              // 0x457a00 (explode.cpp)
void ObjectLight2(OBJECT *obj);                              // 0x458de0 (explode.cpp)
void TurretLight(OBJECT *obj);                               // 0x459090 (explode.cpp)
void VehicleTarget(OBJECT *obj, int a, PLACE *place, OBJECT **target); // 0x457390 (explode.cpp)
void Call4545a0(OBJECT *obj);                                // 0x454580 (guns.cpp)
void Call454870(OBJECT *obj, int event, int arg);            // 0x454850 (rockets.cpp)
void Call454a70(OBJECT *obj);                                // 0x454a50 (rockets.cpp)
void Call454cd0(OBJECT *obj, int event, int arg);            // 0x454cb0 (rockets.cpp)
void Call455050(OBJECT *obj);                                // 0x455c30 (explode.cpp)
void AflrInit(OBJECT *obj, int event, int arg);              // 0x4cf140 (projectile.cpp)
void GflrInit(OBJECT *obj, int event, int arg);              // 0x4d1fb0 (projectile.cpp)
void RockInit(OBJECT *obj, int event, int arg);              // 0x4d21c0 (projectile.cpp)
void RoktInit(OBJECT *obj, int event, int arg);              // 0x4d21e0 (projectile.cpp)
void ArtyInit(OBJECT *obj, int event, int arg);              // 0x4d2200 (arty.cpp)
void MissileInit(OBJECT *obj, int event, int arg);           // 0x4d2270 (arty.cpp)
void RoktThink(OBJECT *obj, int event, int arg);             // 0x4d2290 (arty.cpp)
void StngInit(OBJECT *obj, int event, int arg);              // 0x4d22b0 (arty.cpp)
void ArtyUpdate(OBJECT *obj, int event, int arg);            // 0x4d30d0 (arty.cpp)
int DefaultAction(ACTION *action, WEAPON *weapon, OBJECT *target, VECTOR *pos); // 0x401100 (action.cpp)

#define MDRAW(f) ((MODELDRAWFN)(f))
#define MMAT(f) ((MODELMATRIXFN2)(f))
#define OFN(f) ((OBJFN)(f))
#define AFN(f) ((ACTIONHANDLER)(f))

MODELFNS g_ItemModelFns[] = {                                // 0x63b190
    { 'cmch', MDRAW(DrawHeli), MDRAW(HeliGauges), MMAT(HeliMatrix) },
    { 'chel', MDRAW(DrawHelicopter), MDRAW(VehicleLight), MMAT(GenericMatrices) },
    { 'cveh', MDRAW(DrawVehicle), MDRAW(ObjectLight2), MMAT(GenericMatrices) },
    { 'cpln', MDRAW(DrawTurretVehicle), MDRAW(TurretLight), MMAT(GenericMatrices) },
    { 'tgrp', MDRAW(DrawSway), MDRAW(dplay_Nop), MMAT(ObjectMatrices) },
    { 'aicm', MDRAW(DrawAIHeli), MDRAW(VehicleGauges), MMAT(HeliMatrix) },
};

OBJTYPE g_ObjTypes2[] = {                                    // 0x63b1f0
    { "cmch", { OFN(HeliEvent), OFN(HeliInit), OFN(HeliAim), OFN(HeliIO) } },
    { "CHel", { OFN(RocketVehicleEvent), OFN(GunVehicleInit), OFN(VehicleTarget), OFN(VehicleIO) } },
    { "tgrp", { OFN(BreakUpdate), OFN(LoadPointModels), 0, 0 } },
    { "rokt", { OFN(MissileInit), OFN(RoktInit), 0, OFN(RoktIO) } },
    { "stng", { OFN(MissileInit), OFN(StngInit), 0, OFN(RoktIO) } },
    { "hlfr", { OFN(MissileInit), OFN(RoktInit), 0, OFN(RoktIO) } },
    { "arty", { OFN(MissileInit), OFN(ArtyInit), 0, OFN(RoktIO) } },
    { "cveh", { OFN(RocketVehicleEvent2), OFN(RocketVehicleInit), OFN(VehicleTarget), OFN(VehicleIO) } },
    { "cbot", { OFN(Call454cd0), OFN(Call454a70), OFN(VehicleTarget), OFN(VehicleIO) } },
    { "cpln", { OFN(Call454870), OFN(Call4545a0), OFN(VehicleTarget), OFN(VehicleIO) } },
    { "ctrn", { OFN(Call454cd0), OFN(Call454a70), OFN(VehicleTarget), OFN(VehicleIO) } },
    { "aflr", { OFN(dplay_Nop), OFN(AflrInit), 0, 0 } },
    { "gflr", { OFN(dplay_Nop), OFN(GflrInit), 0, 0 } },
};

OBJFNS g_ObjFns[] = {                                        // 0x63b328
    { "cmch", OFN(UpdateHeliView), OFN(UpdateHeliView) },
    { "CHel", OFN(HeliUpdate), 0 },
    { "rokt", OFN(RoktThink), 0 },
    { "stng", OFN(StngUpdate), 0 },
    { "hlfr", OFN(HlfrUpdate), 0 },
    { "arty", OFN(ArtyUpdate), 0 },
    { "cveh", OFN(GroundVehicleUpdate), 0 },
    { "cbot", OFN(BoatUpdate), 0 },
    { "cbbt", OFN(RotorBoatUpdate), 0 },
    { "cjbt", OFN(JetBoatUpdate), 0 },
    { "cpln", OFN(FlyUpdate), 0 },
    { "ctrn", OFN(Call455050), 0 },
    { "aflr", OFN(RoundUpdate), 0 },
    { "gflr", OFN(RockInit), 0 },
    { "chld", OFN(dplay_Nop), 0 },
};

extern "C" {
ELEMFNS g_ElemFns[] = {                                      // 0x63b418
    { "pilot", { (void *)HeliKey, (void *)dplay_Nop, (void *)HeliEye } },
};
}

ACTIONFUNC g_ActionFuncs[] = {                               // 0x63b430
    { "null", AFN(DefaultAction), 0 },
    { "wpn_std_null", AFN(Nop44dbe0), 0 },
    { "wpn_std_idle", AFN(IdleAction), 0 },
    { "wpn_std_emptyidle", AFN(EmptyIdleAction), 0 },
    { "wpn_std_fire", AFN(FireAction), 0 },
    { "wpn_std_recoil", AFN(RecoilAction), 0 },
    { "wpn_std_reload", AFN(ReloadAction), 0 },
    { "wpn_std_empty", AFN(EmptyAction), 0 },
    { "wpn_std_switchto", AFN(SwitchToAction), 0 },
    { "wpn_std_switchfrom", AFN(SwitchFromAction), 0 },
    { "wpn_std_switchrank", AFN(SwitchRankAction), 0 },
    { "cmch_fire", AFN(HeliFire), 0 },
    { "cmch_fireflare", AFN(HeliFireFlare), 0 },
    { "powerup_pickup", AFN(PickupAction), 0 },
    { "powerup_respawn", AFN(RespawnAction), 0 },
};

int g_NumItemModelFns = sizeof(g_ItemModelFns) / sizeof(g_ItemModelFns[0]); // 0x63b4e4
int g_NumObjTypes2 = sizeof(g_ObjTypes2) / sizeof(g_ObjTypes2[0]);         // 0x63b4e8
int g_NumObjFns = sizeof(g_ObjFns) / sizeof(g_ObjFns[0]);                  // 0x63b4ec
extern "C" {
int g_NumElemFns = sizeof(g_ElemFns) / sizeof(g_ElemFns[0]);               // 0x63b4f0
}
int g_NumActionFuncs = sizeof(g_ActionFuncs) / sizeof(g_ActionFuncs[0]);   // 0x63b4f4

// ParseItemDef (0x464350): the functions and the globals of other files.
extern "C" {
int IsComanche(char *name);                                  // 0x467640 (main.cpp)
int FindHullType(char *name);                                // 0x4f3800 (hull.cpp)
}
// The effects of the debris of the foliage (ptlfiles.cpp).
extern int g_Effect_pover_bana;                              // 0xe91d94
extern int g_Effect_pover_cact;                              // 0xe91d98
extern int g_Effect_pover_cbls;                              // 0xe91d9c
extern int g_Effect_pover_mrsh;                              // 0xe91da0
extern int g_Effect_pover_palm;                              // 0xe91da4
extern int g_Effect_pover_pine;                              // 0xe91da8
extern int g_Effect_pover_scrb;                              // 0xe91dac
extern int g_Effect_pover_spin;                              // 0xe91db0

// The fields of the definition that the parser fills (g_95b7dc is the
// index of the definition).
#define PDEF ((char *)&defs[g_95b7dc])
#define PINT(o) (*(int *)(PDEF + (o)))
#define PSHORT(o) (*(short *)(PDEF + (o)))
#define PCHAR(o) (*(char *)(PDEF + (o)))
#define PFLOAT(o) (*(float *)(PDEF + (o)))
#define PSTR(o) (PDEF + (o))

// A free death effect of a definition (5 of 0x38 bytes at +0x3a4: a
// flag, the effect name +0x01, the sound name +0x21, the time +0x34).
static char *NewDeathFx(char *def)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (!def[0x3a4 + i * 0x38]) {
            def[0x3a4 + i * 0x38] = 1;
            return def + 0x3a4 + i * 0x38;
        }
    }
    return 0;
}

// 0x464350: a line of items.def (or of a *.nsi file): "begin" starts a
// definition, "end" ends it; the other keywords set its fields. 1 when
// the keyword is not known.
// near: the begin block (retail keeps the index in edi and on the
// stack), and the places of the tails that VC6 shares (the strcpy tail of
// "graphic", the 62.0 product of "husk_swap_at", the store of "powerup").
// Wave 4: "max_angle" has two products in retail (1/360, then
// 4294967295.0): VC6 makes one constant of `x * c1 * c2`, thus the
// source has a local between them (done; 30 bytes are left, 9945 of
// 9975). The nearcheck IMM finding (2 for 6) is alignment noise.
// Retail bug: the name of a new definition goes to the old array when the
// array moves (RETAIL_BUGS.md).
int ParseItemDef(TOKENS *t, int line)
{
    OBJDEF *defs = g_ObjDefs;
    char msg[0x40];
    OBJDEF *old;
    char *name, *s, *fx;
    char **p;
    int n, i, k;
    char c;

    if (!t)
        return 0;
    if (!_stricmp(t->token[0], "end")) {
        g_95b7e0 = 0;
        return 0;
    }
    if (!IsComanche(t->token[0]) && !_stricmp(t->token[0], "begin")) {
        n = g_NumObjDefs++;
        g_95b7e0 = 1;
        if (g_NumObjDefs >= g_MaxObjDefs) {
            old = g_ObjDefs;
            g_MaxObjDefs += 50;
            g_ObjDefs = (OBJDEF *)fmem_Realloc(g_ObjDefs, g_MaxObjDefs * sizeof(OBJDEF), 0x10);
            sprintf(msg, "Items: item memory expanded, allocated %i, used %i", g_MaxObjDefs, g_NumObjDefs);
            Error(msg);
            if (old != g_ObjDefs)
                ErrorBox(g_hWnd, "check items.def pre-allocation", "Warning! (ok to continue)", 1);
        }
        memset(&g_ObjDefs[n], 0, sizeof(OBJDEF));
        g_95b7dc = n;
        if (g_95b7e0) {
            name = t->token[1];
            if (strlen(name) >= 0x1e)
                name[0x1e] = 0;
            strcpy(PSTR(0), t->token[1]);
        }
        return 0;
    }
    if (!g_95b7e0)
        return 0;
    if (!_stricmp(t->token[0], "id")) {
        PINT(0x30) = atoi(t->token[1]) - 100000;
        return 0;
    }
    if (!_stricmp(t->token[0], "sid")) {
        strncpy(PSTR(0x20), t->token[1], 8);
        return 0;
    }
    if (!_stricmp(t->token[0], "graphic")) {
        strcpy(PSTR(0x3c), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "graphicenemy")) {
        strcpy(PSTR(0x6c), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "default_aip")) {
        PINT(0x34) |= 0x100000;
        return 0;
    }
    if (!_stricmp(t->token[0], "textid")) {
        strcpy(PSTR(0x364), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "unit_type")) {
        PCHAR(0x166) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "destroy_timing")) {
        PINT(0x170) = (int)(atof(t->token[1]) * 62.0);
        PINT(0x174) = (int)(atof(t->token[2]) * 62.0);
        PINT(0x178) = (int)(atof(t->token[3]) * 62.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "debris_scale")) {
        PFLOAT(0x188) = atof(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "rotor_parts")) {
        PCHAR(0x790) = atoi(t->token[1]);
        PCHAR(0x791) = atoi(t->token[2]);
        PCHAR(0x794) = atoi(t->token[3]);
        PCHAR(0x795) = atoi(t->token[4]);
        return 0;
    }
    if (!_stricmp(t->token[0], "aux_parts")) {
        PCHAR(0x796) = atoi(t->token[1]);
        PCHAR(0x797) = atoi(t->token[2]);
        PCHAR(0x792) = atoi(t->token[3]);
        PCHAR(0x793) = atoi(t->token[4]);
        return 0;
    }
    if (!_stricmp(t->token[0], "sqb_rate")) {
        PINT(0x790) = (int)(62.0 / atof(t->token[1]));
        return 0;
    }
    if (!_stricmp(t->token[0], "sqb_distance")) {
        PINT(0x794) = (int)(atof(t->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "sqb_error")) {
        PINT(0x798) = (int)(atof(t->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "husk")) {
        strcpy(PSTR(0x4c), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "huskfinal")) {
        strcpy(PSTR(0x5c), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "husk_swap_at_sec")) {
        PFLOAT(0x16c) = atof(t->token[1]) * 62.0;
        if (PFLOAT(0x16c) == 0.0f)
            PFLOAT(0x16c) = 1.0f;
        return 0;
    }
    if (!_stricmp(t->token[0], "husk_swap_at")) {
        if (PFLOAT(0x16c) == 0.0f)
            PFLOAT(0x168) = atoi(t->token[1]) * 0.01f;
        else
            PFLOAT(0x168) = atof(t->token[1]) * 62.0;
        return 0;
    }
    if (!_stricmp(t->token[0], "husk_sub_parts")) {
        PCHAR(0xcc) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "husk_sub_part_types")) {
        n = 0;
        for (p = &t->token[1]; *p && n < 16; p++) {
            s = strstr(*p, "_");
            if (s) {
                *s = 0;
                k = atoi(*p) - 1;
                if (k >= 0 && k < 16) {
                    n++;
                    PCHAR(0xcd + k) = FindHullType(s + 1);
                }
            }
        }
        return 0;
    }
    if (!_stricmp(t->token[0], "deathfx")) {
        fx = NewDeathFx(PDEF);
        if (fx) {
            strcpy(fx + 0x21, t->token[2]);
            strcpy(fx + 1, t->token[1]);
            *(float *)(fx + 0x34) = atoi(t->token[3]) * 0.01f;
        }
        return 0;
    }
    if (!_stricmp(t->token[0], "ups_pfx")) {
        strcpy(PSTR(0x4bd), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "shadow")) {
        strcpy(PSTR(0x7c), t->token[1]);
        PFLOAT(0xe8) = atof(t->token[2]);
        PFLOAT(0xec) = atof(t->token[3]);
        PFLOAT(0xf0) = atof(t->token[4]);
        PFLOAT(0xf4) = atof(t->token[5]);
        return 0;
    }
    if (!_stricmp(t->token[0], "huskshadow")) {
        strcpy(PSTR(0x8c), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "anim_def")) {
        strcpy(PSTR(0x9c), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "virtualdisplay")) {
        strcpy(PSTR(0xac), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "ai_function")) {
        strcpy(PSTR(0x104), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "render_function")) {
        strcpy(PSTR(0x110), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "move_function")) {
        strcpy(PSTR(0x124), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "disk_function")) {
        strcpy(PSTR(0x134), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "input_function")) {
        strcpy(PSTR(0x140), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "powerupdef")) {
        strcpy(PSTR(0x790), t->token[1]);
        PINT(0x34) |= 2;
        return 0;
    }
    if (!_stricmp(t->token[0], "basetime")) {
        PINT(0x790) = (int)(atof(t->token[1]) * 62.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "addtime")) {
        PINT(0x794) = (int)(atof(t->token[1]) * 62.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "scale")) {
        PINT(0x184) = (int)(atof(t->token[1]) * 65536.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "num_doors")) {
        c = atoi(t->token[1]);
        if (c < 0)
            c = 0;
        else if (c > 30)
            c = 30;
        PCHAR(0x790) = c;
        PINT(0x34) |= 0x80;
        return 0;
    }
    if (!_stricmp(t->token[0], "first_door")) {
        c = atoi(t->token[1]) - 1;
        if (c < 0)
            c = 0;
        else if (c > 30)
            c = 30;
        PCHAR(0x791) = c;
        PINT(0x34) |= 0x80;
        return 0;
    }
    if (!_stricmp(t->token[0], "door_type")) {
        PINT(0x798) = 0;
        for (i = 1; i < t->count && i <= 30; i++) {
            if (atoi(t->token[i]))
                PINT(0x798) |= 1 << i;
        }
        return 0;
    }
    if (!_stricmp(t->token[0], "door_dir")) {
        PINT(0x794) = 0;
        for (i = 1; i < t->count && i <= 30; i++) {
            if (atoi(t->token[i]))
                PINT(0x794) |= 1 << i;
        }
        return 0;
    }
    if (!_stricmp(t->token[0], "open_rate")) {
        PINT(0x79c) = (int)(65536.0 / (atof(t->token[1]) * 62.0));
        return 0;
    }
    if (!_stricmp(t->token[0], "max_angle")) {
        double turns = atof(t->token[1]) * (1.0 / 360.0);

        PINT(0x7a0) = (int)(turns * 4294967295.0);
        return 0;
    }
    if (!_stricmp(t->token[0], "phrase_set")) {
        PINT(0x790) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "clipsize")) {
        PINT(0x798) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "deathtime")) {
        PINT(0x794) = atoi(t->token[1]) * 62;
        if (!PINT(0x794))
            PINT(0x794) = 0x1f0;
        PINT(0x794) += 62;
        return 0;
    }
    if (!_stricmp(t->token[0], "interrupt_sound_id")) {
        strcpy(PSTR(0x5c9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "interrupt_sound_id2")) {
        strcpy(PSTR(0x5e1), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "hp")) {
        PSHORT(0x15c) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "kz")) {
        PFLOAT(0x158) = atof(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "score")) {
        PSHORT(0x164) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "armor")) {
        PSHORT(0x160) = atoi(t->token[1]);
        PSHORT(0x162) = atoi(t->token[1]);
        if (t->count > 2)
            PSHORT(0x160) = atoi(t->token[2]);
        return 0;
    }
    if (!_stricmp(t->token[0], "mana")) {
        PSHORT(0x15e) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "reverb")) {
        PSHORT(0x17c) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "music")) {
        PSHORT(0x17e) = atoi(t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "type")) {
        if (!_stricmp(t->token[1], "person")) {
            PINT(0x38) = 3;
            return 0;
        }
        if (!_stricmp(t->token[1], "vehicle")) {
            PINT(0x38) = 1;
            return 0;
        }
        if (!_stricmp(t->token[1], "building")) {
            PINT(0x38) = 5;
            return 0;
        }
        if (!_stricmp(t->token[1], "decoration") || !_stricmp(t->token[1], "foliage")) {
            PINT(0x38) = 2;
            return 0;
        }
        if (!_stricmp(t->token[1], "powerup")) {
            PINT(0x38) = 6;
            return 0;
        }
        if (!_stricmp(t->token[1], "marker")) {
            PINT(0x38) = 4;
            return 0;
        }
        if (!_stricmp(t->token[1], "object")) {
            PINT(0x38) = 6;
            return 0;
        }
        if (!_stricmp(t->token[1], "effect"))
            PINT(0x38) = 8;
        return 0;
    }
    if (!_stricmp(t->token[0], "foliagedebris")) {
        if (!_stricmp(t->token[1], "cactdeb")) {
            PINT(0x290) = g_Effect_pover_cact;
            return 0;
        }
        if (!_stricmp(t->token[1], "palmdeb")) {
            PINT(0x290) = g_Effect_pover_palm;
            return 0;
        }
        if (!_stricmp(t->token[1], "scrbdeb")) {
            PINT(0x290) = g_Effect_pover_scrb;
            return 0;
        }
        if (!_stricmp(t->token[1], "banadeb")) {
            PINT(0x290) = g_Effect_pover_bana;
            return 0;
        }
        if (!_stricmp(t->token[1], "pinedeb")) {
            PINT(0x290) = g_Effect_pover_pine;
            return 0;
        }
        if (!_stricmp(t->token[1], "cblsdeb")) {
            PINT(0x290) = g_Effect_pover_cbls;
            return 0;
        }
        if (!_stricmp(t->token[1], "spindeb")) {
            PINT(0x290) = g_Effect_pover_spin;
            return 0;
        }
        if (!_stricmp(t->token[1], "mrshdeb"))
            PINT(0x290) = g_Effect_pover_mrsh;
        return 0;
    }
    if (!_stricmp(t->token[0], "attrib:")) {
        for (i = 1; i < t->count; i++) {
            p = &t->token[i];
            if (!_stricmp(*p, "Good"))
                continue;
            if (!_stricmp(*p, "Evil"))
                continue;
            if (!_stricmp(*p, "Aidata")) {
                PINT(0x34) |= 0x100000;
                continue;
            }
            if (!_stricmp(*p, "NoScar")) {
                PINT(0x34) |= 0x10000000;
                continue;
            }
            if (!_stricmp(*p, "Movecb")) {
                PINT(0x34) |= 0x1;
                continue;
            }
            if (!_stricmp(*p, "Powerup")) {
                PINT(0x34) |= 0x2;
                continue;
            }
            if (!_stricmp(*p, "NoMoveShoot")) {
                PINT(0x34) |= 0x4;
                continue;
            }
            if (!_stricmp(*p, "NoTool")) {
                PINT(0x34) |= 0x8;
                continue;
            }
            if (!_stricmp(*p, "Snap")) {
                PINT(0x34) |= 0x10;
                continue;
            }
            if (!_stricmp(*p, "PFoil")) {
                PINT(0x34) |= 0x200000;
                continue;
            }
            if (!_stricmp(*p, "Train"))
                continue;
            if (!_stricmp(*p, "S&D")) {
                PINT(0x34) |= 0x8000;
                continue;
            }
            if (!_stricmp(*p, "NoCTool"))
                continue;
            if (!_stricmp(*p, "4Team")) {
                PINT(0x34) |= 0x10000;
                continue;
            }
            if (!_stricmp(*p, "EWeap")) {
                PINT(0x34) |= 0x20;
                continue;
            }
            if (!_stricmp(*p, "PlayerControl")) {
                PINT(0x34) |= 0x40;
                continue;
            }
            if (!_stricmp(*p, "NoTarget")) {
                PINT(0x34) |= 0x100;
                continue;
            }
            if (!_stricmp(*p, "NoWeapon")) {
                PINT(0x34) |= 0x1000000;
                continue;
            }
            if (!_stricmp(*p, "Landable")) {
                PINT(0x34) |= 0x200;
                continue;
            }
            if (!_stricmp(*p, "LeaveCorpse")) {
                PINT(0x34) |= 0x400000;
                continue;
            }
            if (!_stricmp(*p, "NoDie")) {
                PINT(0x34) |= 0x40000000;
                continue;
            }
            if (!_stricmp(*p, "FastRope")) {
                PINT(0x34) |= 0x1000;
                continue;
            }
            if (!_stricmp(*p, "NoDismember")) {
                PINT(0x34) |= 0x800000;
                continue;
            }
            if (!_stricmp(*p, "Tire")) {
                PINT(0x34) |= 0x800;
                continue;
            }
            if (!_stricmp(*p, "Easy")) {
                PINT(0x34) |= 0x4000;
                continue;
            }
            if (!_stricmp(*p, "Missile")) {
                PINT(0x34) |= 0x400;
                continue;
            }
            if (!_stricmp(*p, "Reflect")) {
                PINT(0x34) |= 0x2000000;
                continue;
            }
            if (!_stricmp(*p, "NoShadow")) {
                PINT(0x34) |= 0x4000000;
                continue;
            }
            if (!_stricmp(*p, "Armory")) {
                PINT(0x34) |= 0x80000;
                continue;
            }
            if (!_stricmp(*p, "SpawnPoint")) {
                PINT(0x34) |= 0x40000;
                continue;
            }
            if (!_stricmp(*p, "ChangeTeam")) {
                PINT(0x34) |= 0x20000;
                continue;
            }
            if (!_stricmp(*p, "Takeable")) {
                PINT(0x34) |= 0x2000;
                continue;
            }
            if (!_stricmp(*p, "Concave")) {
                PINT(0x34) |= 0x8000000;
                continue;
            }
            if (!_stricmp(*p, "NoHud")) {
                PINT(0x34) |= 0x20000000;
                continue;
            }
            if (!_stricmp(*p, "Door")) {
                PINT(0x34) |= 0x80;
                if (!PCHAR(0x790))
                    PCHAR(0x790) = 1;
                continue;
            }
            if (!_stricmp(*p, "Parent"))
                PCHAR(0x4f6) = 1;
        }
        return 0;
    }
    if (!_stricmp(t->token[0], "soundloop")) {
        for (i = 0; i < 7; i++) {
            if (!PCHAR(0x18c + i * 0x18)) {
                strcpy(PSTR(0x18c + i * 0x18), t->token[1]);
                return 0;
            }
        }
        return 0;
    }
    if (!_stricmp(t->token[0], "addeweap")) {
        for (k = 0; k < 4; k++) {
            if (!PCHAR(0x250 + k * 11))
                break;
        }
        strcpy(PSTR(0x250 + k * 11), t->token[1]);
        PINT(0x27c + k * 4) = atoi(t->token[2]) - 100000;
        return 0;
    }
    if (!_stricmp(t->token[0], "heatsig")) {
        PSHORT(0x156) = (short)((atoi(t->token[1]) << 16) >> 16);
        return 0;
    }
    if (!_stricmp(t->token[0], "radarsig")) {
        PSHORT(0x154) = (short)((atoi(t->token[1]) << 16) >> 16);
        return 0;
    }
    if (!_stricmp(t->token[0], "particlefx")) {
        strcpy(PSTR(0x294), t->token[1]);
        strcpy(PSTR(0x2b4), t->token[2]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSNightDead")) {
        strcpy(PSTR(0x5f9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSFallDead")) {
        strcpy(PSTR(0x611), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSFallAlive")) {
        strcpy(PSTR(0x629), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSLFootGND")) {
        strcpy(PSTR(0x641), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSRFootGND")) {
        strcpy(PSTR(0x659), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSLFootOBJ")) {
        strcpy(PSTR(0x671), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSRFootOBJ")) {
        strcpy(PSTR(0x689), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSFootWater")) {
        strcpy(PSTR(0x6a1), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSAudio1")) {
        strcpy(PSTR(0x6b9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSAudio2")) {
        strcpy(PSTR(0x6d1), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSAudio3")) {
        strcpy(PSTR(0x6e9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSAudio4")) {
        strcpy(PSTR(0x701), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSAudio5")) {
        strcpy(PSTR(0x719), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "SSAudio6")) {
        strcpy(PSTR(0x731), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "particledeath")) {
        strcpy(PSTR(0x2c4), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "particlefinale")) {
        strcpy(PSTR(0x324), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "particlefire")) {
        strcpy(PSTR(0x2e4), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "particleother")) {
        strcpy(PSTR(0x304), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "particlespawn")) {
        strcpy(PSTR(0x344), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "sounddeath")) {
        strcpy(PSTR(0x384), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "primary_weapon")) {
        strcpy(PSTR(0x4f9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "ammo_closeattack")) {
        strcpy(PSTR(0x519), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "ammo_marker3")) {
        strcpy(PSTR(0x539), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "ammo_easyrocket")) {
        strcpy(PSTR(0x559), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "ammo_advancedrocket")) {
        strcpy(PSTR(0x579), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "launchups_closeattack")) {
        strcpy(PSTR(0x599), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "launchups_rocket")) {
        strcpy(PSTR(0x5a9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "launchups_marker3")) {
        strcpy(PSTR(0x5b9), t->token[1]);
        return 0;
    }
    if (!_stricmp(t->token[0], "random_size"))
        return 0;
    if (!_stricmp(t->token[0], "max_attack_dist"))
        return 0;
    if (!_stricmp(t->token[0], "max_engagement_dist"))
        return 0;
    if (!_stricmp(t->token[0], "min_engagement_dist"))
        return 0;
    if (!_stricmp(t->token[0], "fire_timer"))
        return 0;
    return 1;
}

// 0x466a50: a line of the health file: the id (+1000000) of a definition
// and its four health values.
// Retail returns for t == 0 before it saves ebx and edi: the code after
// the test is an inline function.
static inline int SetItemHealth(TOKENS *t)
{
    int id;
    short health, a, b, c;
    int i;

    if ((id = atoi(t->token[0])) != 0) {
        id -= 1000000;
        health = atoi(t->token[1]);
        a = atoi(t->token[2]);
        b = atoi(t->token[3]);
        c = atoi(t->token[4]);
        for (i = 0; i < g_NumObjDefs; i++) {
            if (g_ObjDefs[i].kind == id) {
                g_ObjDefs[i].maxhealth = health;
                DEFSHORT(&g_ObjDefs[i], 0x162) = a;
                DEFSHORT(&g_ObjDefs[i], 0x160) = b;
                DEFSHORT(&g_ObjDefs[i], 0x164) = c;
                return 0;
            }
        }
    }
    return 0;
}

int ParseItemHealth(TOKENS *t, int line)
{
    if (!t)
        return 0;
    return SetItemHealth(t);
}

// 0x466b40
void LoadItemHealth(char *file, int magic)
{
    ParseFile(file, ParseItemHealth, magic);
}

// 0x466b60: reads the definitions: the *.nsi files of the mods, then
// items.def.
int LoadItemDefs(char *file, int magic)
{
    WIN32_FIND_DATA fd;
    char name[0x100];
    HANDLE h;

    g_NumObjDefs = 0;
    g_MaxObjDefs = 1000;
    if (g_Mods) {
        g_ObjDefs = (OBJDEF *)fmem_AllocNamed(1000 * sizeof(OBJDEF), 0x10, 0, "Item Defs");
        if (g_Mods && (h = FindFirstFile("*.nsi", &fd)) != INVALID_HANDLE_VALUE) {
            do {
                g_95b7dc = 0;
                g_95b7e0 = 0;
                strcpy(name, fd.cFileName);
                ParseTextFile(name, ParseItemDef);
            } while (FindNextFile(h, &fd));
            FindClose(h);
        }
    } else {
        g_ObjDefs = (OBJDEF *)fmem_AllocNamed(1000 * sizeof(OBJDEF), 0x10, 0, "Item Defs");
    }
    g_95b7dc = 0;
    g_95b7e0 = 0;
    ParseFile(file, ParseItemDef, magic);
    return 1;
}

// 0x466c70: the definition of this name, -1 if there is none.
int FindObjDefName(char *name)
{
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        if (!_stricmp(name, (char *)&g_ObjDefs[i]))
            return i;
    }
    return -1;
}

// 0x466cc0: the definition of this id, 0 if there is none.
int FindObjDef(int id)
{
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        if (g_ObjDefs[i].kind == id)
            return i;
    }
    return 0;
}

// 0x466cf0: forgets the models of the definitions.
void ClearDefModels(void)
{
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        g_ObjDefs[i].model = 0;
        DEFINT(&g_ObjDefs[i], 0xc0) = 0;
        DEFINT(&g_ObjDefs[i], 0xc4) = 0;
        DEFINT(&g_ObjDefs[i], 0xf8) = 0;
    }
}

// 0x466d50: the names of the definitions from the text resource.
void LoadItemNames(TEXTRES *res)
{
    TEXTENTRY *e;
    char key[0x20];
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        sprintf(key, "STR_ITM%04i", g_ObjDefs[i].kind);
        e = text_Find(res, "Item Names", key);
        if (e && *(char **)e)
            strcpy((char *)&g_ObjDefs[i], *(char **)e);
    }
}

// 0x466df0
int NewDoor(void)
{
    int n = g_NumDoors;

    if (g_NumDoors < 0x9600) {
        g_NumDoors++;
        return n;
    }
    return -1;
}

// 0x466e10: a new definition (the array grows by 50).
OBJDEF *NewObjDef(void)
{
    char msg[0x40];
    OBJDEF *old;
    int i;

    i = g_NumObjDefs++;
    if (g_NumObjDefs >= g_MaxObjDefs) {
        old = g_ObjDefs;
        g_MaxObjDefs += 50;
        g_ObjDefs = (OBJDEF *)fmem_Realloc(g_ObjDefs, g_MaxObjDefs * sizeof(OBJDEF), 0x10);
        sprintf(msg, "Items: item memory expanded, allocated %i, used %i", g_MaxObjDefs, g_NumObjDefs);
        Error(msg);
        if (old != g_ObjDefs)
            ErrorBox(g_hWnd, "check items.def pre-allocation", "Warning! (ok to continue)", 1);
    }
    memset(&g_ObjDefs[i], 0, sizeof(OBJDEF));
    return &g_ObjDefs[i];
}

// 0x466ee0: an object from its definition (OBJECT.used is its index).
void InitObject(OBJECT *obj)
{
    OBJDEF *def;
    void (*fn)(OBJECT *obj);

    if (obj->used && obj->used < g_NumObjDefs) {
        def = &g_ObjDefs[obj->used];
        obj->def = def;
        obj->func22c = (OBJFN)DEFINT(def, 0x10c);
        obj->func224 = (OBJFN)DEFINT(def, 0x12c);
        obj->model = def->model;
        obj->unknown2c = DEFINT(def, 0xc0);
        *(int *)((char *)obj + 0x30) = DEFINT(def, 0xc4);
        *(int *)((char *)obj + 0x154) = DEFINT(def, 0x170);
        obj->health = def->maxhealth;
        *(short *)((char *)obj + 0xe4) = DEFSHORT(def, 0x15e);
        TouchObject(obj);
        fn = (void (*)(OBJECT *))DEFINT(def, 0x11c);
        if (fn && fn != InitObject)
            fn(obj);
    }
}

// 0x466fa0: the sounds of the definitions from their names.
void LoadDefSounds(void)
{
    OBJDEF *def;
    char *name;
    int *id;
    int i;
    int j;

    for (i = 0; i < g_NumObjDefs; i++) {
        def = &g_ObjDefs[i];
        id = (int *)((char *)def + 0x234);
        name = (char *)def + 0x18c;
        for (j = 7; j; j--) {
            if (*name)
                *id = (int)FindSoundSet(name, g_SoundBank);
            id++;
            name += 0x18;
        }
        name = (char *)def + 0x5c9;
        if (*name)
            DEFINT(def, 0x74c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x5e1;
        if (*name)
            DEFINT(def, 0x750) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x384;
        if (*name)
            DEFINT(def, 0x754) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x5f9;
        if (*name)
            DEFINT(def, 0x758) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x611;
        if (*name)
            DEFINT(def, 0x75c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x629;
        if (*name)
            DEFINT(def, 0x760) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x641;
        if (*name)
            DEFINT(def, 0x764) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x659;
        if (*name)
            DEFINT(def, 0x768) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x671;
        if (*name)
            DEFINT(def, 0x76c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x689;
        if (*name)
            DEFINT(def, 0x770) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6a1;
        if (*name)
            DEFINT(def, 0x774) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6b9;
        if (*name)
            DEFINT(def, 0x778) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6d1;
        if (*name)
            DEFINT(def, 0x77c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6e9;
        if (*name)
            DEFINT(def, 0x780) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x701;
        if (*name)
            DEFINT(def, 0x784) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x719;
        if (*name)
            DEFINT(def, 0x788) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x731;
        if (*name)
            DEFINT(def, 0x78c) = (int)FindSoundSet(name, g_SoundBank);
    }
}

// 0x467290: a sum of the fields of the definitions (a check that the
// clients have the same items.def), from a.
#define DEFFLOAT(def, offset) (*(float *)((char *)(def) + (offset)))
#define DEFUSHORT(def, offset) (*(unsigned short *)((char *)(def) + (offset)))
extern "C" int Unknown467290(int a)
{
    OBJDEF *def;
    int sum = a;
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        def = &g_ObjDefs[i];
        sum += *((unsigned char *)def + 0x166) + ((int)DEFFLOAT(def, 0x188) +
             DEFUSHORT(def, 0x154) +
             DEFUSHORT(def, 0x156) +
             (int)DEFFLOAT(def, 0x158) +
             DEFSHORT(def, 0x15c) +
             DEFINT(def, 0x731) +
             DEFINT(def, 0x719) +
             DEFINT(def, 0x701) +
             DEFINT(def, 0x6e9) +
             DEFINT(def, 0x6d1) +
             DEFINT(def, 0x6b9) +
             DEFINT(def, 0x6a1) +
             DEFINT(def, 0x689) +
             DEFINT(def, 0x671) +
             DEFINT(def, 0x659) +
             DEFINT(def, 0x641) +
             DEFINT(def, 0x629) +
             DEFINT(def, 0x611) +
             DEFINT(def, 0x5f9) +
             DEFINT(def, 0x4f9) +
             DEFINT(def, 0x384) +
             DEFINT(def, 0x344) +
             DEFINT(def, 0x324) +
             DEFINT(def, 0x304) +
             DEFINT(def, 0x2e4) +
             DEFINT(def, 0x0) +
             DEFINT(def, 0x2c4) +
             DEFINT(def, 0x20) +
             DEFINT(def, 0x30) +
             DEFINT(def, 0x34) +
             DEFINT(def, 0x294) +
             DEFINT(def, 0x3c) +
             DEFINT(def, 0x290) +
             DEFINT(def, 0x4c) +
             DEFINT(def, 0x5c) +
             DEFINT(def, 0x6c) +
             DEFINT(def, 0x7c) +
             DEFINT(def, 0x8c) +
             DEFINT(def, 0x9c) +
             DEFINT(def, 0xac) +
             DEFINT(def, 0x104) +
             DEFINT(def, 0x110) +
             DEFINT(def, 0x124) +
             DEFINT(def, 0x134) +
             DEFINT(def, 0x140) +
             DEFINT(def, 0x184) +
             DEFINT(def, 0x180));
    }
    return sum;
}

// 0x467440: the update of an "ele0" object.
void Ele0Update(OBJECT *obj, int event, int arg)
{
    if (!g_Replay)
        obj->delay = 15;
    else
        obj->delay = 62;
}

// 0x467470: the update of an elevator ("ele1"): it moves by its speed
// and plays its sound when it starts.
// near (205 of 205 bytes): retail keeps wantyaw in edi and pos.z in esi;
// ours the other way. The "add -0x400" comes from "-=" on the field
// motion[2]. Tried: the order and the operand order of the two adds, a
// local for wantyaw or pos.z, five names for d. Wave 3: locals for the
// two sums and for the tests (204 bytes: no copy to eax), a local for one
// sum (205 or 206, the same registers), a pointer to one field (200).
// Wave 5 (all 205 with the same two registers, or larger): the sum of
// pos.z in a local that also holds the 1 of speed, the tests on a local or
// on d, the copy of the place in each position and as a memcpy, one
// expression for motion[2], pointers to the two fields (196).
void Ele1Update(OBJECT *obj, int event, int arg)
{
    int d;

    d = obj->speed << 10;
    *(PLACE *)&obj->aim = obj->place;
    obj->motion[2] = d;
    obj->motion[2] -= 0x400;
    d = obj->motion[2];
    obj->pos.z += d;
    obj->wantyaw += d;
    obj->speed = 1;
    if (obj->wantyaw > 0)
        obj->speed = 0;
    if (obj->carrier && obj->carrier->carrier == obj) {
        obj->speed = 2;
        if (obj->wantyaw >= 0x80000)
            obj->speed = 1;
    }
    if (obj->speed != obj->lasty) {
        obj->lasty = obj->speed;
        if (obj->speed == 1)
            PlaySoundDelayed((void *)obj->def->sound, &obj->pos, obj);
        if (g_9f2194)
            ObjectAmbient(obj, 0, 0x10000);
    }
}

// 0x467540
void ListInit(LIST *list, int size)
{
    memset(list, 0, sizeof(LIST));
    list->size = size;
}

// 0x467560
void ListFree(LIST *list)
{
    LINK *next;

    while (list->head) {
        next = list->head->next;
        operator delete(list->head);
        list->head = next;
    }
    list->tail = 0;
    while (list->free) {
        next = list->free->next;
        operator delete(list->free);
        list->free = next;
    }
}

// 0x4675b0: a new link (from the free list) at the end of the list.
LINK *ListAdd(LIST *list)
{
    LINK *tail;
    LINK *l;

    tail = list->tail;
    if (list->free) {
        l = list->free;
        list->free = l->next;
    } else {
        l = (LINK *)operator new(list->size);
    }
    memset(l, 0, list->size);
    if (!tail) {
        list->head = l;
        list->tail = l;
        return l;
    }
    l->prev = tail;
    tail->next = l;
    list->tail = l;
    return l;
}

// 0x467620
int ListCount(LIST *list)
{
    LINK *l;
    int n;

    n = 0;
    for (l = list->head; l; l = l->next)
        n++;
    return n;
}
