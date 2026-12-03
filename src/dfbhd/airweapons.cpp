// airweapons.cpp -- the helicopters of the player, part 1: the limits of
// the loadout (the settings of the server or of the player), the default
// loadouts, the update of the view of the player's helicopter, the matrix
// and the eye of a helicopter, the missiles and the flares (AI_STINGER,
// WPN_HYDRA70, WPN_Hellfire, WPN_FLARE, c4ctrl.cfg, .ldo).
// Reconstructed for dfsrc from dfbhd.exe (0x433010..0x435e60). The name
// of the file is ours. The .bss that these functions use is between the
// .bss of helicopter.cpp (0x7f2c90, 0x7f2d20..0x7f2d28): the two files can
// be one object (not proven).

#include <string.h>
#include <stdlib.h>
#include "dialog.h"
#include "vehicle.h"
#include "client.h"
#include "player.h"
#include "gcolor.h"

// The loadout that the player permits (0x71e4f0): not 0, the weapon can
// be used.
struct AIRCONFIG {
    unsigned char gun;                          // +0x00
    unsigned char hellfire;                     // +0x01
    unsigned char hydra;                        // +0x02
    unsigned char stinger;                      // +0x03
    unsigned char wings;                        // +0x04
};

// The loadout bytes of g_ServerInfo (0x71e4f0, SERVERINFO.aircfg of
// client.h).
#define g_AirCfg (g_ServerInfo.aircfg)                       // 0x71e4f0
extern int g_SvrAirCfg[7];                                   // 0x9f22b0, the same from the server
extern int g_SvrHellfire;                                    // 0x9f22b4
extern int g_SvrHydra;                                       // 0x9f22b8
extern int g_SvrStinger;                                     // 0x9f22bc
extern int g_SvrWings;                                       // 0x9f22c0
extern int g_9f212c;                                         // 0x9f212c
extern unsigned int g_FrameCount;                            // 0xa0339c
extern int g_HealSound;                                      // 0xa0201c
extern MATRIX g_PartMatrices[50];                            // 0x96dec8
extern WEAPON g_HeliWeapon;                                  // 0x7f2d28

// The values of c4ctrl.cfg (.data 0x625870..0x6258e4; helicopter.cpp
// reads them: ControlLine 0x435e60) and the tables of the bays and their
// weapons (.data 0x6258e4..0x6259f8), before the literals of this file.
extern "C" {
int g_ComaMaxVertSpeed = 12137;                              // 0x625870
int g_ComaMinVertSpeed = -8091;                              // 0x625874
int g_ComaMaxVertAccel = 334;                                // 0x625878
int g_ComaMaxFwrdAccel = 5548;                               // 0x62587c
int g_ComaMaxForward = 117000;                               // 0x625880
int g_ComaMinForward = -46800;                               // 0x625884
int g_ComaMaxSide = 35100;                                   // 0x625888
int g_ComaMinSide = -46800;                                  // 0x62588c
int g_ComaAltAdjust = 0x20000;                               // 0x625890
int g_ComaAltTime = 31;                                      // 0x625894
int g_ComaLowAlt = 0xf0000;                                  // 0x625898
int g_ComaMedAlt = 0x140000;                                 // 0x62589c
int g_ComaHighAlt = 0x4b0000;                                // 0x6258a0
float g_ComaFDrag = 0.98f;                                   // 0x6258a4
float g_ComaLDrag = 0.96f;                                   // 0x6258a8
int g_RotorSpinUpTime = 7;                                   // 0x6258ac
int g_RotorSpinDnTime = 16;                                  // 0x6258b0
int g_RotorLoops[12] = {                                     // 0x6258b4
    13100, 19650, 39300, 58950, 13100, 52400, 13100, 98250, 39300, 52400, 51090, 65500,
};
// The bays: [0] the part of the model, [1] the point of its mesh (the
// entries 14 and 15: the air strike and the flare).
unsigned char g_BayWeapons[16][2] = {                        // 0x6258e4
    { 10, 27 }, { 11, 24 }, { 10, 28 }, { 11, 25 }, { 10, 29 }, { 11, 26 }, { 12, 31 },
    { 13, 34 }, { 12, 30 }, { 13, 35 }, { 12, 32 }, { 13, 37 }, { 12, 33 }, { 13, 36 },
    { 18, 38 }, { 3, 21 },
};
// The part and the point of the gun (bay 0x10, the entry 16 of
// g_BayWeapons for HeliGunPlace 0x4364f0, which also reads it as one int
// for a bay without rounds) and the count of the entries.
int g_BayWeaponGun = 0x2612;                                 // 0x625904
int g_NumBayWeapons = 17;                                    // 0x625908
}
// 0x62590c..0x625910: a global that is not known.
BAYNAME g_BayNames[14] = {                                   // 0x625910
    { "BAY_L1", 0 },
    { "BAY_L2", 2 },
    { "BAY_L3", 4 },
    { "BAY_R1", 1 },
    { "BAY_R2", 3 },
    { "BAY_R3", 5 },
    { "EFAM_R1", 6 },
    { "EFAM_L2", 7 },
    { "EFAM_R3", 8 },
    { "EFAM_L4", 9 },
    { "EFAM_L1", 10 },
    { "EFAM_R2", 11 },
    { "EFAM_L3", 12 },
    { "EFAM_R4", 13 },
};
WEAPONNAME g_WeaponNames[3] = {                              // 0x625980
    { "WPN_HYDRA70", 3 },
    { "WPN_STINGER", 1 },
    { "WPN_HELLFIRE", 5 },
};
// 0x625998..0x6259a8: 0 (globals that are not known).
extern "C" {
// The count: 10 to 0x6259f8 (which is 9, a global that is not known);
// HeliWeaponOf (0x436dd0) reads entries up to 15.
BAYWEAPON g_BayWeaponDefs[10] = {                            // 0x6259a8
    { 0, 0, 0, 0 }, { 2, 2, 4, 0 }, { 2, 2, 2, 0 }, { 4, 1, 4, 0 }, { 4, 1, 0, 0 },
    { 5, 3, 4, 0 }, { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 },
};
}

// The gauges of the cockpit (0xb5bb8c..).
extern int g_CtrlRegs[256];                                  // 0xb5baf4 (lod.cpp)
#define g_GaugeCollective (g_CtrlRegs[38])                   // 0xb5bb8c
#define g_GaugeB90 (g_CtrlRegs[39])                          // 0xb5bb90
#define g_GaugeB94 (g_CtrlRegs[40])                          // 0xb5bb94
#define g_GaugeB98 (g_CtrlRegs[41])                          // 0xb5bb98
#define g_GaugeB9c (g_CtrlRegs[42])                          // 0xb5bb9c
#define g_GaugeSpeed (g_CtrlRegs[45])                        // 0xb5bba8
#define g_GaugeBac (g_CtrlRegs[46])                          // 0xb5bbac
#define g_GaugeViewX (g_CtrlRegs[47])                        // 0xb5bbb0
#define g_GaugeViewY (g_CtrlRegs[48])                        // 0xb5bbb4
#define g_GaugeBb8 (g_CtrlRegs[49])                          // 0xb5bbb8
#define g_GaugeBbc (g_CtrlRegs[50])                          // 0xb5bbbc
#define g_GaugeBc0 (g_CtrlRegs[51])                          // 0xb5bbc0
#define g_GaugeBc4 (g_CtrlRegs[52])                          // 0xb5bbc4
#define g_GaugeC04 (g_CtrlRegs[68])                          // 0xb5bc04
#define g_GaugeC08 (g_CtrlRegs[69])                          // 0xb5bc08

extern "C" {
void QueueRadio(OBJECT *obj, int sound);                     // 0x4be3f0
void RotateMatrix(MATRIX *m, int x, int y, int z);           // 0x55fe00
void MatrixToPlace(PLACE *place, MATRIX *m);                    // 0x55e450, the angles of a matrix
int SetBay(OBJECT *obj, int weapon, int bay);                // 0x43ae40
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner);    // 0x4c8b80
int HasWingmen(void);                                        // 0x4cf0f0
}

#define OBJ_SHORT(o, off) OBJ_FIELD(o, short, off)
#define OBJ_MATRIX(o) (&OBJ_FIELD(o, MATRIX, 0x88))

extern "C" {

void UpdateHeli(OBJECT *obj);

// 0x433010, 0x433020, 0x433030: the empty initialisers of the object.

// 0x433040: takes from the bays of a helicopter the weapons that the
// settings do not permit.
void LimitLoadout(OBJECT *obj)
{
    HELI *h = HELIOF(obj);
    int gun, hellfire, hydra, stinger, wings;
    int i;

    if (g_Replay) {
        hydra = g_SvrAirCfg[2];
        stinger = g_SvrAirCfg[3];
        gun = g_SvrAirCfg[0];
        hellfire = g_SvrAirCfg[1];
        wings = g_SvrAirCfg[4];
    } else {
        gun = g_AirCfg[0];
        hellfire = g_AirCfg[1];
        hydra = g_AirCfg[2];
        stinger = g_AirCfg[3];
        wings = g_AirCfg[4];
    }
    if (!wings)
        h->flags &= ~HELI_WINGS;
    if (!gun)
        h->rounds = 0;
    else if (g_9f217c == -1)
        h->rounds = 999;
    else
        h->rounds = 500;
    for (i = 0; i < HELI_BAYS; i++) {
        if (!wings && i > 5)
            h->bays[i] = 0;
        switch (h->bays[i] & 0xf) {
        case 6:
            if (!gun)
                h->bays[i] = 0;
            break;
        case 3:
            if (!hellfire)
                h->bays[i] = 0;
            break;
        case 1:
            if (!hydra)
                h->bays[i] = 0;
            break;
        case 5:
            if (!stinger)
                h->bays[i] = 0;
            break;
        case 9:
            break;
        default:
            h->bays[i] = 0;
            break;
        }
    }
}

// 0x433160: puts a permitted weapon into each empty bay.
void FillLoadout(OBJECT *obj)
{
    HELI *h = HELIOF(obj);
    int hellfire, hydra, stinger, wings;
    int i;

    if (g_Replay) {
        hellfire = g_SvrAirCfg[1];
        hydra = g_SvrAirCfg[2];
        stinger = g_SvrAirCfg[3];
        wings = g_SvrAirCfg[4];
    } else {
        hellfire = g_AirCfg[1];
        hydra = g_AirCfg[2];
        stinger = g_AirCfg[3];
        wings = g_AirCfg[4];
    }
    for (i = 0; i < HELI_BAYS; i++) {
        if (!wings && i > 5)
            h->bays[i] = 0;
        else if (!h->bays[i]) {
            if (hydra)
                h->bays[i] = 0x29;
            else if (hellfire)
                h->bays[i] = 0x43;
            else if (stinger)
                h->bays[i] = 0x15;
        }
    }
}

// 0x433210: the update of a helicopter; for the player's, a quarter of
// the turn and of the move of each frame goes to the matrix of the view.
void UpdateHeliView(OBJECT *obj)
{
    if (!(g_FrameCount & 3))
        UpdateHeli(obj);
    HELI *h = HELIOF(obj);
    if (g_PlayerState.player != obj)
        return;
    h->viewx += (h->viewdx + 2) >> 2;
    h->viewy += (h->viewdy + 2) >> 2;
    OBJ_MATRIX(obj)->m[3] += (obj->aim.x + 2) >> 2;
    OBJ_MATRIX(obj)->m[7] += (obj->aim.y + 2) >> 2;
    OBJ_MATRIX(obj)->m[11] += (obj->aim.z + 2) >> 2;
    RotateMatrix(OBJ_MATRIX(obj), (obj->motion[3] + 2) >> 2, (obj->motion[4] + 2) >> 2,
                 (obj->motion[5] + 2) >> 2);
    MatrixToPlace(&obj->place, OBJ_MATRIX(obj));
    obj->flags |= 0x80000;
    UpdateListener();
}

// 0x433d60: the matrices of the parts of a helicopter (the model's
// matrix function): all are the matrix of the object.
MATRIX *HeliMatrix(MESH *mesh, OBJECT *obj, int flags)
{
    int i;

    if (obj->flags & 0x80000)
        g_PartMatrices[0] = *OBJ_MATRIX(obj);
    else if (obj->unknown12c)
        PlaceMatrixEx(&g_PartMatrices[0], &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(&g_PartMatrices[0], &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(&g_PartMatrices[0], &obj->place);
    g_PartMatrices[0].m[15] = 0;
    for (i = 1; i < mesh->numparts; i++)
        g_PartMatrices[i] = g_PartMatrices[0];
    return g_PartMatrices;
}

// 0x433e10: the place of the eye of a helicopter (the first point of its
// model; with the 0x9f212c flags 1 and 4, the second one).
void HeliEye(OBJECT *obj, PLACE *place)
{
    MODEL *model;
    MESH *mesh;
    MATRIX m;
    VECTOR v;
    int x, y;

    if (!obj->def)
        return;
    model = (MODEL *)OBJ_FIELD(obj->def, MODEL *, 0x100);
    if (!model) {
        model = obj->model;
        if (!model)
            return;
    }
    mesh = model->mesh;
    m = *OBJ_MATRIX(obj);
    y = OBJ_SHORT(obj, 0x1c2) << 16;
    x = OBJ_SHORT(obj, 0x1c0) << 16;
    if ((g_9f212c & 1) && (g_9f212c & 4)) {
        v.x = OBJ_FIELD(mesh, int *, 0x54)[6];
        v.y = OBJ_FIELD(mesh, int *, 0x54)[7];
        v.z = OBJ_FIELD(mesh, int *, 0x54)[8];
    } else {
        v.x = OBJ_FIELD(mesh, int *, 0x54)[9];
        v.y = OBJ_FIELD(mesh, int *, 0x54)[10];
        v.z = OBJ_FIELD(mesh, int *, 0x54)[11];
    }
    TransformPoint(&m, &v, &v);
    if (!(HELIOF(obj)->flags & 0x4000) && (g_9f212c & 1)) {
        x = 0;
        y = 0;
    }
    RotateMatrix(&m, x, y, 0);
    MatrixToPlace(place, &m);
    place->pos = v;
}

// 0x433f10: heals a helicopter (the sound when its health grew).
void HealHeli(OBJECT *obj)
{
    HELI *h = HELIOF(obj);
    int health = obj->health;

    HealObject(obj);
    h->unknown62 = 0;
    if (health < obj->health)
        QueueRadio(obj, g_HealSound);
}

// 0x433f50: a default loadout (2: Hellfires, 3: Stingers, 4: Hydras,
// other: a mix).
void DefaultLoadout(OBJECT *obj, int kind)
{
    HELI *h = HELIOF(obj);
    int i;

    if (g_9f217c == -1)
        h->rounds = 999;
    else
        h->rounds = 500;
    h->unknown67 = (char)200;
    switch (kind) {
    case 2:
        h->flags |= HELI_WINGS;
        for (i = 0; i < HELI_BAYS; i++)
            SetBay(obj, 3, i);
        break;
    case 3:
        h->flags |= HELI_WINGS;
        for (i = 0; i < HELI_BAYS; i++)
            SetBay(obj, 5, i);
        break;
    case 4:
        h->flags |= HELI_WINGS;
        for (i = 0; i < HELI_BAYS; i++)
            SetBay(obj, 1, i);
        break;
    default:
        h->flags |= HELI_WINGS;
        for (i = 0; i < 6; i++)
            SetBay(obj, 3, i);
        SetBay(obj, 5, 6);
        SetBay(obj, 5, 7);
        SetBay(obj, 1, 8);
        SetBay(obj, 1, 9);
        SetBay(obj, 5, 10);
        SetBay(obj, 5, 11);
        SetBay(obj, 1, 12);
        SetBay(obj, 1, 13);
        break;
    }
}

// 0x434070: the gauges of the cockpit of a helicopter.
void HeliGauges(OBJECT *obj)
{
    HELI *h = HELIOF(obj);
    int c;
    unsigned short x;

    c = obj->motion[3] >> 8;
    if (c < -0x7fff)
        c = -0x7fff;
    else if (c > 0x7fff)
        c = 0x7fff;
    c += 0x8000;
    if (!(h->flags & 0x10000))
        c = 0x8000;
    g_GaugeCollective = c;
    g_GaugeB90 = h->gauges[0];
    g_GaugeB94 = h->gauges[1];
    g_GaugeB98 = h->gauges[2];
    g_GaugeB9c = h->gauges[3];
    g_GaugeSpeed = h->unknown08 >> 16;
    g_GaugeViewX = h->viewx;
    g_GaugeViewY = h->viewy;
    g_GaugeBb8 = h->unknown3c;
    g_GaugeBbc = h->unknown3e;
    g_GaugeBc0 = h->unknown40;
    x = h->unknown42;
    if (x < 0x7fff && x > 0x57c)
        x = 0x57c;
    g_GaugeBc4 = x;
}

// 0x434750: the gauges of the cockpit of a vehicle that has an AI.
void VehicleGauges(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);
    unsigned short x;

    if (ai) {
        g_GaugeBc0 = -OBJ_FIELD(ai, int, 0x1dc) >> 16;
        g_GaugeC04 = OBJ_FIELD(ai, int, 0x1c8);
        g_GaugeC08 = OBJ_FIELD(ai, int, 0x1cc);
        x = OBJ_FIELD(ai, unsigned int, 0x1e0) >> 16;
        if (x < 0x7fff && x > 0x57c)
            x = 0x57c;
        g_GaugeBc4 = x;
    }
    x = 0xffff - OBJ_FIELD(obj, unsigned short, 0x1dc);
    g_GaugeSpeed = (obj->unknown190 >> 16) & 0xffff;
    g_GaugeBac = (obj->unknown190 >> 16) & 0xffff;
    g_GaugeB94 = x;
    g_GaugeB90 = x;
    g_GaugeB98 = x;
    g_GaugeCollective = 0x8000;
    g_GaugeB9c = 0xffff;
    g_GaugeViewX = 0;
    g_GaugeViewY = 0;
    g_GaugeBb8 = 0;
    g_GaugeBbc = 0;
}

// 0x434d60: the next weapon of a helicopter (dir > 0) or the one before:
// 1 Stinger, 3 Hydra, 5 Hellfire, 6 and 8 the gun, 7 the artillery (8:
// the player has a team).
void NextHeliWeapon(OBJECT *obj, int dir)
{
    WEAPONDEF *def;
    int n;
    int w;
    int x;

    if (!dir || !obj)
        return;
    switch (OBJ_SHORT(obj, 0xf4)) {
    case 3:
        n = dir > 0 ? 1 : 6;
        break;
    case 1:
        n = dir > 0 ? 5 : 3;
        break;
    case 5:
        n = dir > 0 ? 7 : 1;
        break;
    case 7:
        if (dir > 0)
            n = HasWingmen() ? 8 : 6;
        else
            n = 5;
        break;
    case 8:
        n = dir > 0 ? 6 : 5;
        break;
    default:
        if (dir > 0)
            n = 3;
        else
            n = HasWingmen() ? 8 : 7;
        break;
    }
    switch (n) {
    case 6:
    case 8:
        w = FindWeaponIndex("WPN_20MM");
        break;
    case 3:
        w = FindWeaponIndex("WPN_HYDRA70");
        break;
    case 1:
        w = FindWeaponIndex("WPN_Stinger");
        break;
    case 5:
        w = FindWeaponIndex("WPN_HELLFIRE");
        break;
    case 7:
        w = FindWeaponIndex("WPN_ARTY");
        break;
    }
    if (w == -1)
        w = FindWeaponIndex("WPN_20MM");
    OBJ_SHORT(obj, 0xf4) = n;
    obj->weapondef = w;
    if (obj == g_PlayerState.player) {
        def = WeaponDef(w);
        if (def) {
            SetWeapon(&g_HeliWeapon, def, obj);
            OBJ_FIELD(obj, WEAPON *, 0xdc) = &g_HeliWeapon;
        } else
            OBJ_FIELD(obj, WEAPON *, 0xdc) = 0;
    }
    if (!obj->info->target) {
        def = WeaponDef(obj->weapondef);
        x = OBJ_SHORT(obj, 0x1c0) << 16;
        if (x > OBJ_FIELD(def, int, 0xb4))
            x = OBJ_FIELD(def, int, 0xb4);
        if (x < OBJ_FIELD(def, int, 0xb8))
            x = OBJ_FIELD(def, int, 0xb8);
        OBJ_SHORT(obj, 0x1cc) = x >> 16;
        x = OBJ_SHORT(obj, 0x1c2) << 16;
        if (x > OBJ_FIELD(def, int, 0xac))
            x = OBJ_FIELD(def, int, 0xac);
        if (x < OBJ_FIELD(def, int, 0xb0))
            x = OBJ_FIELD(def, int, 0xb0);
        OBJ_SHORT(obj, 0x1ce) = x >> 16;
    }
}

// 0x434f80: the weapon of the player's helicopter from a key (2..6).
void SelectHeliWeapon(int key, int a)
{
    OBJECT *obj = g_PlayerState.player;
    WEAPONDEF *def;
    int n;
    int w;
    int x;

    switch (key) {
    case 2:
        w = FindWeaponIndex("WPN_HYDRA70");
        n = 3;
        break;
    case 3:
        w = FindWeaponIndex("WPN_Stinger");
        n = 1;
        break;
    case 4:
        w = FindWeaponIndex("WPN_Hellfire");
        n = 5;
        break;
    case 5:
        w = FindWeaponIndex("WPN_ARTY");
        n = 7;
        break;
    case 6:
        w = FindWeaponIndex("WPN_20MM");
        n = 8;
        break;
    default:
        w = FindWeaponIndex("WPN_20MM");
        n = 6;
        break;
    }
    if (w == -1)
        w = FindWeaponIndex("WPN_20MM");
    OBJ_SHORT(obj, 0xf4) = n;
    obj->weapondef = w;
    if (obj == g_PlayerState.player) {
        def = WeaponDef(w);
        if (def) {
            SetWeapon(&g_HeliWeapon, def, obj);
            OBJ_FIELD(obj, WEAPON *, 0xdc) = &g_HeliWeapon;
        } else
            OBJ_FIELD(obj, WEAPON *, 0xdc) = 0;
    }
    if (obj->info && !obj->info->target) {
        def = WeaponDef(obj->weapondef);
        if (def) {
            x = OBJ_SHORT(obj, 0x1c0) << 16;
            if (x > OBJ_FIELD(def, int, 0xb4))
                x = OBJ_FIELD(def, int, 0xb4);
            if (x < OBJ_FIELD(def, int, 0xb8))
                x = OBJ_FIELD(def, int, 0xb8);
            OBJ_SHORT(obj, 0x1cc) = x >> 16;
            x = OBJ_SHORT(obj, 0x1c2) << 16;
            if (x > OBJ_FIELD(def, int, 0xac))
                x = OBJ_FIELD(def, int, 0xac);
            if (x < OBJ_FIELD(def, int, 0xb0))
                x = OBJ_FIELD(def, int, 0xb0);
            OBJ_SHORT(obj, 0x1ce) = x >> 16;
        } else {
            OBJ_SHORT(obj, 0x1cc) = 0;
            OBJ_SHORT(obj, 0x1ce) = 0;
        }
    }
}

void Unknown415740(OBJECT *obj);                             // 0x415740 (items.cpp)
void CountAliveGroups(void);                                 // 0x416a10 (items.cpp)
int BuildObjState(char *buf, int size, OBJECT *obj, int a);  // 0x422e70
int LoadoutLine(void *line);                                 // 0x43af10 (helicopter.cpp)
extern "C++" void FarpRearmPlayer(OBJECT *obj);              // 0x4492e0 (farp.cpp)
void PlaySoundAt(int sound, VECTOR *pos, OBJECT *src, int volume); // 0x4be770 (dbf.cpp)
int ParseFile(char *file, void *fn, int magic);              // 0x4c6230
int AddShadow(OBJECT *obj, int kind);                        // 0x534c20
int AddLight(VECTOR *pos, int radius, GColor color, int mode, int time); // 0x50ca40
void SetLightIntensity(int id, float v);                     // 0x50cbf0
void HealObject(OBJECT *obj);                                // 0x441b30
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0
void PlaceMatrix(MATRIX *m, PLACE *place);                   // 0x55eee0
void PlaceMatrixEx(MATRIX *m, PLACE *place, int scale);      // 0x55f260
extern "C++" int g_Frame;                                    // 0x9f374c
extern "C++" int g_817648;                                   // 0x817648 (farp.cpp)
extern "C++" int g_9f210c;                                   // 0x9f210c (mnumain.cpp)
extern "C++" int g_Snd_ENG_CMNCH_STRT;                       // 0xa02004 (dbf.cpp)
extern int g_TerrainE9191c;                                  // 0xe9191c (tiles.cpp)
extern "C++" WEAPON g_HeliFlare;                             // 0x7f2c98 (helicopter.cpp)
extern short g_87238c;                                       // 0x87238c (pilot.cpp's .bss; not defined yet)
extern int g_a34384;                                         // 0xa34384: the volume of the engine (not defined yet)
extern short g_96c770;                                       // 0x96c770 (player.cpp's .bss; not defined yet)
extern struct MAPHEADER g_MapHeader;                         // 0x715698 (items.cpp)
#define g_MapLoadout ((char *)&g_MapHeader + 0x74)           // 0x71570c, the loadout of the map
#define PLAYER_INT(off) (*(int *)((char *)&g_PlayerState + (off)))

// near: retail sets its zero register (edi) before the first store.
// 0x435a70: starts a helicopter: its flags, its gear and doors down and
// closed, the loadout (the .ldo file of the map for the player's), the
// rearm at a FARP, its matrix, the engine sound, its shadow and light, the
// gun and the flares; a client tells the server.
void HeliInit(OBJECT *obj)
{
    char name[20];
    WEAPONDEF *def;

    Unknown415740(obj);
    HELIOF(obj)->flags = 0x4381f;
    HELIOF(obj)->unknown04 = 0;
    g_87238c = 0;
    obj->group = 1;
    CountAliveGroups();
    obj->pitch = 0;
    obj->state = 0;
    obj->rank = 0;
    HELIOF(obj)->unknown26 = 0;
    obj->anim = g_Frame;
    HELIOF(obj)->unknown67 = (char)200;
    if (g_9f210c)
        HELIOF(obj)->flags |= 0x2000;
    else
        HELIOF(obj)->flags &= ~0x2000;
    HELIOF(obj)->gauges[0] = 0xffff;
    HELIOF(obj)->gauges[1] = 0xffff;
    HELIOF(obj)->gauges[2] = 0xffff;
    HELIOF(obj)->gauges[3] = 0xffff;
    if (obj == g_PlayerState.player && !g_817648) {
        if (*g_MapLoadout) {
            strcpy(name, g_MapLoadout);
            strcat(name, ".ldo");
            if (ParseFile(name, LoadoutLine, 0x2a5a8ead))
                DefaultLoadout(obj, 0);
        } else
            DefaultLoadout(obj, 0);
    }
    LimitLoadout(obj);
    FarpRearmPlayer(obj);
    LimitLoadout(obj);
    if (obj == g_PlayerState.player && !g_Replay && g_Multiplayer && g_9f2194) {
        if ((g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 2)) > 0)
            NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
    }
    obj->aim.x = 0;
    obj->aim.y = 0;
    obj->aim.z = 0;
    obj->motion[0] = 0;
    obj->motion[1] = 0;
    obj->motion[2] = 0;
    obj->motion[3] = 0;
    obj->motion[4] = 0;
    obj->motion[5] = 0;
    if (obj->unknown12c)
        PlaceMatrixEx(OBJ_MATRIX(obj), &obj->place, obj->unknown12c);
    else if (obj->def && obj->def->unknown184)
        PlaceMatrixEx(OBJ_MATRIX(obj), &obj->place, obj->def->unknown184);
    else
        PlaceMatrix(OBJ_MATRIX(obj), &obj->place);
    obj->flags |= 0x80000;
    if (g_PlayerState.player != obj) {
        OBJ_FIELD(obj, int, 0x1f4) = obj->pos.x = OBJ_MATRIX(obj)->m[3];
        OBJ_FIELD(obj, int, 0x1f8) = obj->pos.y = OBJ_MATRIX(obj)->m[7];
        OBJ_FIELD(obj, int, 0x1fc) = obj->pos.z = OBJ_MATRIX(obj)->m[11];
    }
    if (g_PlayerState.player == obj) {
        PLAYER_INT(0x190) = 0;
        PLAYER_INT(0x1a0) = 0;
        PLAYER_INT(0x1a8) = 0;
        PLAYER_INT(0x1ac) = 0;
        PlaySoundAt(g_Snd_ENG_CMNCH_STRT, &obj->pos, obj, g_a34384);
        if (!obj->unknown15a)
            obj->unknown15a = AddShadow(obj, 1);
    }
    if (!OBJ_FIELD(obj, unsigned short, 0x158) && g_TerrainE9191c)
        SetLightIntensity(OBJ_FIELD(obj, unsigned short, 0x158) = AddLight(&obj->pos, 0x80000, GColor(0xffc0c0c0), 1, -1), 0);
    OBJ_FIELD(obj, short, 0xf4) = 6;
    obj->weapondef = FindWeaponIndex("WPN_20MM");
    if (g_PlayerState.player == obj) {
        def = WeaponDef(FindWeaponIndex("WPN_FLARE"));
        if (def) {
            SetWeapon(&g_HeliFlare, def, obj);
            g_PlayerState.unknown0c = (int)&g_HeliFlare;
        }
        g_96c770 = 0;
        def = WeaponDef(obj->weapondef);
        if (def)
            SetWeapon(&g_HeliWeapon, def, obj);
    }
    HealObject(obj);
    HELIOF(obj)->unknown62 = 0;
    if (g_Multiplayer && !g_Replay && g_9f2194 && obj == g_PlayerState.player) {
        if ((g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 3)) > 0)
            NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
    }
    QueueRadio(obj, -1);
}

}
