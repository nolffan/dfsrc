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
void Unknown434170(void);                                    // 0x434170 (airweapons.cpp)
void Unknown434830(void);                                    // 0x434830 (airweapons.cpp)
void Unknown4338c0(void);                                    // 0x4338c0 (airweapons.cpp)
void Unknown435120(void);                                    // 0x435120 (airweapons.cpp)
void Unknown435a70(void);                                    // 0x435a70 (airweapons.cpp)
void Unknown437100(void);                                    // 0x437100 (helicopter.cpp)
void Unknown44bab0(void);                                    // 0x44bab0 (flares.cpp)
void Unknown455050(void);                                    // 0x455050 (explode.cpp)
void Unknown455db0(void);                                    // 0x455db0 (explode.cpp)
void Unknown456300(void);                                    // 0x456300 (explode.cpp)
void Unknown456860(void);                                    // 0x456860 (explode.cpp)
void Unknown456d60(void);                                    // 0x456d60 (explode.cpp)
void Unknown458470(void);                                    // 0x458470 (explode.cpp)
void Unknown467d70(void);                                    // 0x467d70 (main.cpp)
void Unknown4d22f0(void);                                    // 0x4d22f0 (arty.cpp)
void Unknown4d2a70(void);                                    // 0x4d2a70 (arty.cpp)
void Unknown4d35c0(void);                                    // 0x4d35c0 (arty.cpp)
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
    { 'cmch', MDRAW(Unknown434170), MDRAW(HeliGauges), MMAT(HeliMatrix) },
    { 'chel', MDRAW(DrawHelicopter), MDRAW(VehicleLight), MMAT(GenericMatrices) },
    { 'cveh', MDRAW(DrawVehicle), MDRAW(ObjectLight2), MMAT(GenericMatrices) },
    { 'cpln', MDRAW(DrawTurretVehicle), MDRAW(TurretLight), MMAT(GenericMatrices) },
    { 'tgrp', MDRAW(Unknown467d70), MDRAW(dplay_Nop), MMAT(ObjectMatrices) },
    { 'aicm', MDRAW(Unknown434830), MDRAW(VehicleGauges), MMAT(HeliMatrix) },
};

OBJTYPE g_ObjTypes2[] = {                                    // 0x63b1f0
    { "cmch", { OFN(Unknown4338c0), OFN(Unknown435a70), OFN(HeliAim), OFN(Unknown437100) } },
    { "CHel", { OFN(RocketVehicleEvent), OFN(GunVehicleInit), OFN(VehicleTarget), OFN(Unknown44bab0) } },
    { "tgrp", { OFN(BreakUpdate), OFN(LoadPointModels), 0, 0 } },
    { "rokt", { OFN(MissileInit), OFN(RoktInit), 0, OFN(Unknown4d35c0) } },
    { "stng", { OFN(MissileInit), OFN(StngInit), 0, OFN(Unknown4d35c0) } },
    { "hlfr", { OFN(MissileInit), OFN(RoktInit), 0, OFN(Unknown4d35c0) } },
    { "arty", { OFN(MissileInit), OFN(ArtyInit), 0, OFN(Unknown4d35c0) } },
    { "cveh", { OFN(RocketVehicleEvent2), OFN(RocketVehicleInit), OFN(VehicleTarget), OFN(Unknown44bab0) } },
    { "cbot", { OFN(Call454cd0), OFN(Call454a70), OFN(VehicleTarget), OFN(Unknown44bab0) } },
    { "cpln", { OFN(Call454870), OFN(Call4545a0), OFN(VehicleTarget), OFN(Unknown44bab0) } },
    { "ctrn", { OFN(Call454cd0), OFN(Call454a70), OFN(VehicleTarget), OFN(Unknown44bab0) } },
    { "aflr", { OFN(dplay_Nop), OFN(AflrInit), 0, 0 } },
    { "gflr", { OFN(dplay_Nop), OFN(GflrInit), 0, 0 } },
};

OBJFNS g_ObjFns[] = {                                        // 0x63b328
    { "cmch", OFN(UpdateHeliView), OFN(UpdateHeliView) },
    { "CHel", OFN(Unknown458470), 0 },
    { "rokt", OFN(RoktThink), 0 },
    { "stng", OFN(Unknown4d22f0), 0 },
    { "hlfr", OFN(Unknown4d2a70), 0 },
    { "arty", OFN(ArtyUpdate), 0 },
    { "cveh", OFN(Unknown455050), 0 },
    { "cbot", OFN(Unknown455db0), 0 },
    { "cbbt", OFN(Unknown456300), 0 },
    { "cjbt", OFN(Unknown456860), 0 },
    { "cpln", OFN(Unknown456d60), 0 },
    { "ctrn", OFN(Call455050), 0 },
    { "aflr", OFN(RoundUpdate), 0 },
    { "gflr", OFN(RockInit), 0 },
    { "chld", OFN(dplay_Nop), 0 },
};

extern "C" {
ELEMFNS g_ElemFns[] = {                                      // 0x63b418
    { "pilot", { (void *)Unknown435120, (void *)dplay_Nop, (void *)HeliEye } },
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

// 0x466a50: a line of the health file: the id (+1000000) of a definition
// and its four health values.
// near: retail returns for t == 0 before it saves ebx and edi
// (shrink-wrapping).
int ParseItemHealth(TOKENS *t, int line)
{
    int id;
    short health, a, b, c;
    int i;

    if (t) {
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
    }
    return 0;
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
// near: retail adds -0x400 (add, not sub) and keeps wantyaw in edi.
void Ele1Update(OBJECT *obj, int event, int arg)
{
    int d;

    d = (obj->speed << 10) - 0x400;
    *(PLACE *)&obj->aim = obj->place;
    obj->pos.z += d;
    obj->wantyaw += d;
    obj->motion[2] = d;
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
