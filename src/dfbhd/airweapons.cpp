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
#include "playertail.h"
#include "gcolor.h"
#include "game.h"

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

    if (g_IsHost) {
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

    if (g_IsHost) {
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

}
extern "C++" {
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0 (server.cpp)
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)
// g_TargetKind: a field of g_PlayerState (player.h)
extern int g_Unknowna0224c;                                  // 0xa0224c (dbf.cpp)
extern int g_Snd_GS_20MMTAIL;                                // 0xa02008 (dbf.cpp)
extern short g_RotorVol, g_RotorVol2, g_RotorVol3, g_RotorVol4; // 0x7f2c90, 0x7f2d10, 0x7f2d12, 0x7f2d8c (helicopter.cpp)
extern int g_RotorPitch, g_RotorPitch2, g_RotorPitch3, g_RotorPitch4; // 0x7f2d20, 0x7f2d1c, 0x7f2d18, 0x7f2d88
extern int g_RotorSpeed;                                     // 0x7f2d24

extern PLACE g_HeliEyePlace;                                 // 0x7f2cf8 (helicopter.cpp)
extern WEAPON g_HeliFlare;                                   // 0x7f2c98 (helicopter.cpp)
extern FFSTATE g_FFState;                                    // 0x817658 (farp.cpp)
extern int g_Frame;                                          // 0x9f374c
extern PATH g_Paths[];                                       // 0x70fff0 (items.cpp)
extern OBJECT *g_PathObjects;                                // 0x71590c (items.cpp)
void ClearFarp(void);                                        // 0x449410 (farp.cpp)
void FarpCheckPlayer(OBJECT *obj);                           // 0x448b90 (farp.cpp)
int FarpRefuel(OBJECT *obj);                                 // 0x447af0 (farp.cpp)
void FarpPlayer(OBJECT *obj);                                // 0x447c10 (farp.cpp)
}
extern "C" {
void HeliCrash(OBJECT *obj);                                 // 0x43b310 (helicopter.cpp)
void HeliRanges(OBJECT *obj);                                // 0x43b200 (helicopter.cpp)
void MoveHeliParts(OBJECT *obj);                             // 0x437d30 (helicopter.cpp)
void FlyHeli(OBJECT *obj);                             // 0x438150 (helicopter.cpp): the flight of the player's helicopter
int AddRenderItem(int a, int b, int c, int d);               // 0x526070 (render.cpp)
void MoveRenderItem(int id, int a, MATRIX *m, int radius, int d); // 0x5260f0 (render.cpp)
void FixInterp(int *out, int x, int x0, int x1, int y0, int y1); // 0x4be950 (dbf.cpp)
void PlaySoundDelayed(int sound, VECTOR *pos, OBJECT *src);  // 0x4be660 (dbf.cpp)
void MoveLight(int id, VECTOR *pos);                         // 0x50cd30 (lights.cpp)
void SetLightIntensity(int id, float v);                     // 0x50cbf0 (lights.cpp)
extern int g_TerrainE9191c;                                  // 0xe9191c (tiles.cpp)
#define g_a34384 (*(int *)((char *)&g_Options + 0x1cc)) // g_Options+0x1cc; 0xa34384: the volume of the engine
struct OPTIONS;
extern "C++" OPTIONS g_Options;
#define g_a3437c (*(int *)((char *)&g_Options + 0x1c4)) // g_Options+0x1c4; 0xa3437c: the volume of the rotor
// The sound of the dialog channels (dbf.cpp's PlayDialog 0x4bda00).
struct DLGSOUND {
    int unknown00;                              // +0x00, the object
    int sound;                                  // +0x04
    int unknown08;                              // +0x08, its position
    int unknown0c;                              // +0x0c, its move
    int channel;                                // +0x10
    int unknown14;                              // +0x14
    int volume;                                 // +0x18
    short unknown1c;                            // +0x1c
};
void PlayDialog(DLGSOUND *sound);                            // 0x4bda00 (dbf.cpp)
PLACE *HeliAimPoint(OBJECT *obj, int keep, int a);           // 0x43a960 (helicopter.cpp)
int FarpDistance(OBJECT *obj);                               // 0x448bc0 (farp.cpp)
int HeightAt(OBJECT *obj, int a, int b, int c, int d, int e); // 0x47fd80 (bms.cpp)
EVENT *GetEvent(void);                                       // 0x494110 (glass.cpp)
int BuildCoded(char *buf, int size, OBJECT *obj, int a);     // 0x49e130 (server.cpp)
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0 (server.cpp)
void PlayDialogSound(OBJECT *obj, int sound, VECTOR *pos, int a, int b, int c, int d, int *handle); // 0x4bd9b0 (dbf.cpp)
int ScanTarget(SCAN *scan, OBJECT *obj, void *bearing);      // 0x4c3480 (scan.cpp)
int Fire(WEAPON *w);                                         // 0x4c8e30 (weapon.cpp)
void PathNodeReached(int who, int path, int node);           // 0x444960 (triggers.cpp)
void PathNodeScript(unsigned int id, int path, int node);    // 0x444990 (triggers.cpp)
void SetTrigBit444a20(int a, int b);                         // 0x444a20 (triggers.cpp)
void SetTrigBit444ab0(unsigned int a, int b);                // 0x444ab0 (triggers.cpp)
void SetTrigBit444b40(int b, unsigned int a);                // 0x444b40 (triggers.cpp)
void SetTrigBit444bf0(unsigned int a, unsigned int b);       // 0x444bf0 (triggers.cpp)
int BuildObjState(char *buf, int size, OBJECT *obj, int a);  // 0x422e70
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0

// The flares of the player's helicopter (the fields 0x96c430..0x96c43c of
// g_PlayerState): the volume of their sound, the sound, the frame of the
// last pair and the frame of the first.
#define g_FlareVolume PLAYERSTATE_INT(0x1a0)                 // 0x96c430
#define g_FlareSound PLAYERSTATE_INT(0x1a4)                  // 0x96c434
#define g_FlareLast PLAYERSTATE_INT(0x1a8)                   // 0x96c438
#define g_FlareFirst PLAYERSTATE_INT(0x1ac)                  // 0x96c43c
#define PLAYERSTATE_INT(off) (*(int *)((char *)&g_PlayerState + (off)))
#define INFO_INT(i, off) (*(int *)((char *)(i) + (off)))

// A field of the helicopter part of an object (HELI is OBJECT+0x18c; the
// server place at +0x68 and the server angles from +0x74 are after the
// members that vehicle.h has).
#define HELI_FIELD(h, type, off) (*(type *)((char *)(h) + (off)))

// 0x433300: the update of a helicopter: for the player's its flight
// (0x438150), its parts and its render item; for the others the move to
// the place from the server, the parts, the rotor sounds and the sound of
// the gun; then the light of the helicopter, and the next update of the
// player's.
// near (410 instructions in retail, 412 in ours). The move to the place
// from the server is retail's: the server place is read through `h`, the
// motion and the place through `obj` (two bases: VC6 reads the motion
// again after each store). Retail reads g_RotorVol as 32 bits and masks it
// (`mov 0x7f2c90,%edi; and $0xffff,%edi`), thus the cast. Left: 1. retail
// puts the rpm with its maximum in a new register (0x43367a `cmp
// $0xffff,%edi; mov $0xffff,%eax; jg; mov %edi,%eax`; ours `cmp; jle; mov
// $0xffff,%edi`), and then has the three volumes in edi, eax, ecx (ours
// edx, edi, eax). Tried: `?:` into the same local, into a new int or
// unsigned short local, in the expression, in an inline function, a dead
// later use of rpm. 2. The scratch registers of the `else if` chain of
// g_RotorLoops are exchanged (0x4335e3 `mov g_RotorLoops[2],%eax`, ours
// %ecx) and those of the DLGSOUND stores after it. 3. `lea 0x6c(%esi),
// %ecx` is one instruction earlier in retail.
void UpdateHeli(OBJECT *obj)
{
    HELI *h = HELIOF(obj);
    unsigned int speed;
    int rpm;
    int vol;
    int v;
    int loops;
    DLGSOUND s;
    VECTOR pos;

    HeliRanges(obj);
    if (g_PlayerState.player == obj) {
        QueueRadio(obj, 0);
        FlyHeli(obj);
        MoveHeliParts(obj);
        speed = h->unknown04 / 0x11c7;
        if (!h->sound)
            h->sound = AddRenderItem((int)obj, 0xc0000, 0xf0000, speed);
        MoveRenderItem(h->sound, (int)obj, OBJ_MATRIX(obj), 0x1e0000, speed);
        g_FFState.unknown18 = speed;
    } else {
        if (!(obj->flags & 4)) {
            HELI_FIELD(h, VECTOR, 0x68).x += obj->motion[0];
            HELI_FIELD(h, VECTOR, 0x68).y += obj->motion[1];
            HELI_FIELD(h, VECTOR, 0x68).z += obj->motion[2];
            HELI_FIELD(h, VECTOR, 0x54).x += obj->motion[0];
            HELI_FIELD(h, VECTOR, 0x54).y += obj->motion[1];
            HELI_FIELD(h, VECTOR, 0x54).z += obj->motion[2];
            obj->pos.x += (HELI_FIELD(h, VECTOR, 0x68).x - obj->pos.x) >> 4;
            obj->pos.y += (HELI_FIELD(h, VECTOR, 0x68).y - obj->pos.y) >> 4;
            obj->pos.z += (HELI_FIELD(h, VECTOR, 0x68).z - obj->pos.z) >> 4;
            obj->roll += (OBJ_FIELD(obj, int, 0x208) - obj->roll) >> 4;
            obj->yaw += (OBJ_FIELD(obj, int, 0x200) - obj->yaw) >> 4;
            obj->pitch += (OBJ_FIELD(obj, int, 0x204) - obj->pitch) >> 4;
            if (obj->unknown12c)
                PlaceMatrixEx(OBJ_MATRIX(obj), &obj->place, obj->unknown12c);
            else if (obj->def && obj->def->unknown184)
                PlaceMatrixEx(OBJ_MATRIX(obj), &obj->place, obj->def->unknown184);
            else
                PlaceMatrix(OBJ_MATRIX(obj), &obj->place);
            obj->flags |= 0x80000;
        }
        MoveHeliParts(obj);
        if (obj->flags & 0x800)
            h->unknown66 = 10;
        if (g_Unknowna0224c && !(obj->flags & 2)) {
            rpm = ((h->unknown26 * 0x28f5c + 0x80) >> 8) - 0x800;
            s.unknown08 = (int)&obj->pos;
            g_RotorSpeed = h->unknown04 / 0x11c7;
            s.unknown00 = (int)obj;
            s.unknown14 = 0xf;
            s.unknown0c = (int)obj->motion;
            loops = h->flags & 0x10;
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
            if (loops) {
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
                vol = (((rpm > 0xffff ? 0xffff : rpm) & 0xffff) * g_a3437c + 0x80) >> 8;
                g_RotorVol = ((*(int *)&g_RotorVol & 0xffff) * g_a3437c + 0x80) >> 8;
                g_RotorVol4 = ((v & 0xffff) * g_a3437c + 0x80) >> 8;
                if (OBJ_FIELD(obj->def, int, 0x240)) {
                    s.channel = 3;
                    s.sound = OBJ_FIELD(obj->def, int, 0x240);
                    s.volume = g_RotorPitch3;
                    s.unknown1c = g_RotorVol4;
                    PlayDialog(&s);
                }
                if (obj->def->ambient) {
                    s.channel = 0;
                    s.sound = obj->def->ambient;
                    s.volume = g_RotorSpeed;
                    s.unknown1c = vol;
                    PlayDialog(&s);
                }
            } else {
                if (rpm > 0xffff)
                    rpm = 0xffff;
                if (obj->def->ambient) {
                    s.channel = 0;
                    s.sound = obj->def->ambient;
                    s.volume = g_RotorSpeed;
                    s.unknown1c = ((rpm & 0xffff) * g_a34384 + 0x80) >> 8;
                    PlayDialog(&s);
                }
            }
            if (h->unknown66 && OBJ_FIELD(obj->def, int, 0x24c)) {
                s.unknown14 = h->unknown66;
                s.channel = 6;
                s.sound = OBJ_FIELD(obj->def, int, 0x24c);
                s.volume = 0x10000;
                s.unknown1c = (short)0xffff;
                PlayDialog(&s);
            }
        }
        if (h->unknown66 && !--h->unknown66)
            PlaySoundDelayed(g_Snd_GS_20MMTAIL, &obj->pos, obj);
    }
    if (OBJ_FIELD(obj, unsigned short, 0x158) && g_TerrainE9191c) {
        if (obj->flags & 2)
            SetLightIntensity(OBJ_FIELD(obj, unsigned short, 0x158), 0);
        else if (obj->flags & 4)
            SetLightIntensity(OBJ_FIELD(obj, unsigned short, 0x158), 0);
        else {
            v = OBJ_FIELD(obj, unsigned short, 0x1b8);
            SetLightIntensity(OBJ_FIELD(obj, unsigned short, 0x158), v * (1.0f / 65536.0f));
            pos = obj->pos;
            pos.z -= 0x24000;
            MoveLight(OBJ_FIELD(obj, unsigned short, 0x158), &pos);
        }
    }
    if (g_PlayerState.player == obj) {
        g_PlayerState.player->delay--;
        if (g_PlayerState.player->delay <= 0)
            g_PlayerState.player->func22c(g_PlayerState.player, 0, 0);
    }
}

// The target of a helicopter: the locked one, else the one of the sensors
// (the part of helicopter.cpp's HeliAim that HeliEvent has inline).
static __inline void HeliAimTarget(OBJECT *obj, OBJECT **target)
{
    if (obj) {
        if (target) {
            if ((*target = obj->info->target) == 0)
                *target = OBJ_FIELD(obj, OBJECT *, 0x1ac);
        }
    }
}

// 0x4338c0: the function of the events of a helicopter: the crash (4),
// the force feedback of a hit (1); then for the player's helicopter of a
// client its update: the FARP, the flares, the lock of the target, the
// triggers of the target and of the nodes of its path.
// near (2 bytes less): 1. retail has `je; jne` after the load of the
// locked target (ours has only the jne). Tried in HeliAimTarget: the store
// and a separate test, an early return, a local for the value, the whole
// HeliAim as the inline function. 2. the place of two instructions of the
// abs before HeightAt (`xor %edx,%eax` and the store are one push sooner
// in retail). Tried: a local for the value or for the result, the store
// of delay first. The stores of scan have retail's order now.
void HeliEvent(OBJECT *obj, int event)
{
    EVENT *e;
    OBJECT *t;
    OBJECT *node;
    unsigned int dx, dz, r, d;
    int path;
    int i;
    int frames;
    SCAN scan;

    if (event == 4) {
        HeliCrash(obj);
        if (obj == g_PlayerState.player)
            ClearFarp();
    } else if (event == 1) {
        if (obj == g_PlayerState.player) {
            e = GetEvent();
            g_FFState.spring = 0xff;
            g_FFState.angle = OBJ_FIELD(e, int, 0xc);
            g_FFState.rotor = OBJ_FIELD(e, int, 0x30) << 6;
        }
        return;
    }
    if (!g_9f2194 || obj != g_PlayerState.player)
        return;
    obj->delay = 8;
    if (!obj->def || !OBJ_FIELD(obj->def, int, 0xbc))
        return;
    OBJ_FIELD(obj, int, 0x1a8) = abs(OBJ_FIELD(OBJ_FIELD(OBJ_FIELD(obj->def, char *, 0xbc), char *, 0x84), int, 0x28));
    obj->delay = 8;
    HeightAt(obj, 0, 0, 0, 0x10000, 0);
    if (!(obj->flags & 4)) {
        if (!(HELIOF(obj)->flags & 0x10) && (HELIOF(obj)->flags & 0x10000) && (HELIOF(obj)->flags & 8)
            && obj->motion[0] < 0x10000 && obj->motion[1] < 0x10000 && obj->motion[2] < 0x10000)
            FarpCheckPlayer(obj);
        if ((HELIOF(obj)->flags & 0x10000) && (HELIOF(obj)->flags & 8)
            && obj->motion[0] < 0x10000 && obj->motion[1] < 0x10000 && obj->motion[2] < 0x10000
            && !(HELIOF(obj)->flags & 0x40000) && FarpDistance(obj) < 0x1800) {
            FarpRefuel(obj);
            HELIOF(obj)->flags |= 0x40000;
        }
    }
    if (!(HELIOF(obj)->flags & 0x10000) && (HELIOF(obj)->flags & 0x40000)) {
        HELIOF(obj)->flags &= ~0x40000;
        FarpPlayer(obj);
    }
    if (g_FlareVolume) {
        PlayDialogSound(obj, g_FlareSound, &obj->pos, 0xfe, g_FlareVolume, 0x1c000, 0xffff, 0);
        g_FlareVolume -= obj->delay;
        if (g_FlareVolume < 0)
            g_FlareVolume = 0;
        if (g_Frame - g_FlareLast > 12) {
            g_FlareLast = g_Frame;
            if (!g_FlareFirst)
                g_FlareFirst = g_Frame;
            if (g_Frame - g_FlareFirst < 0x5d) {
                Fire(&g_HeliFlare);
                Fire(&g_HeliFlare);
            }
        }
    } else
        g_FlareFirst = 0;
    if (obj->info->target) {
        HeliAimPoint(g_PlayerState.player, 1, 1);
        scan.range2 = 0x7d00000;
        scan.self = g_PlayerState.player;
        scan.place = &g_HeliEyePlace;
        scan.fov2 = 0x238e38c0;
        scan.range1 = 0x7d00000;
        scan.fov1 = 0x238e38c0;
        scan.range10 = 0xc80000;
        scan.fov4 = 0x238e38c0;
        scan.side = g_PlayerState.player->side;
        scan.kind = g_TargetKind;
        scan.flags = 0xf7;
        if (!ScanTarget(&scan, obj->info->target, 0)) {
            obj->info->target = 0;
            INFO_INT(obj->info, 0x38) &= ~1;
            if (g_Multiplayer) {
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
    }
    // The target: the locked one, else the one of the sensors.
    HeliAimTarget(obj, &t);
    if (t) {
        SetTrigBit444a20(obj->group, t->group);
        SetTrigBit444ab0(obj->pathid, t->group);
        SetTrigBit444b40(obj->group, t->pathid);
        SetTrigBit444bf0(obj->pathid, t->pathid);
    }
    path = obj->info->path;
    if (path && (obj->side == 1 || obj->side == 2)) {
        for (i = 0; i < g_Paths[path].count; i++) {
            node = &g_PathObjects[g_Paths[path].nodes[i]];
            dx = abs(node->pos.x - obj->pos.x);
            dz = abs(node->pos.y - obj->pos.y);
            r = node->size;
            if (dx <= r && dz <= r) {
                if (dx > dz)
                    d = (dz >> 1) + dx;
                else
                    d = (dx >> 1) + dz;
                if (d <= r) {
                    PathNodeReached(obj->group, path, i);
                    PathNodeScript(obj->pathid, obj->info->path, i);
                }
            }
            path = obj->info->path;
        }
    }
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

// A matrix of floats (Direct3D), for the draw of the models.
struct FMATRIX {
    float m[16];
};

extern "C" {
void FMatrixFrom(FMATRIX *m, MATRIX *from);                  // 0x55d400 (fixmath.cpp)
void DrawModels(void *model, FMATRIX *m);                    // 0x4ffb20
FMATRIX *AnimateParts(void *set, FMATRIX *mats, int a);      // 0x4fd850 (mdtcache.cpp)
void FTransformPoint(FMATRIX *m, VECTOR *in, VECTOR *out);   // 0x55e1a0 (fixmath.cpp)
int CinemaCameraOn(void);                                    // 0x4ef0b0 (cinema.cpp)
void DrawHelicopter(void *model, int unused, OBJECT *obj, int lod); // 0x457a70 (explode.cpp)
}
extern "C++" FMATRIX g_DrawMatrices[50];                     // 0x96d208 (effects.cpp)
extern int g_AnimRegs[16];                                   // 0xbe8b70 (mdtcache.cpp)
#define g_b5bba8 (g_CtrlRegs[45])                            // 0xb5bba8
extern "C++" OBJDEF *g_ObjDefs;                              // 0x87a7c8 (itemdefs.cpp)
extern "C++" struct AMMODEF *g_AmmoDefs;                           // 0x683ee8 (ammodef.cpp)
// The name of an ammunition definition (ammodef.h: 0xcc bytes, the name
// at +0xa0).
#define AMMONAME(i) ((char *)g_AmmoDefs + (i) * 0xcc + 0xa0)

// near: 21 bytes short; a zero register (the stores of 0 to g_AnimRegs).
// 0x434170: the draw of a helicopter (the model's draw function): the
// parts that its state shows (the gear, the doors, the rotors, the bays
// and the inner bays), for the player's own view only the cockpit; then
// the weapons in the bays (Hellfire, Hydra and Stinger models) at the
// points of their parts.
void DrawHeli(void *model, int unused, OBJECT *obj, int lod)
{
    HELI *h = HELIOF(obj);
    int draw;
    unsigned int flags;
    int i;
    unsigned char *bay;
    int b;
    int count;
    int id;
    int id2;
    int animated;
    int part;
    int pt;
    int k;
    void *set;
    MESH *mesh;
    FMATRIX *mats;
    int d;
    char *gm;
    int l;
    void *lm;
    VECTOR v;
    VECTOR out;
    FMATRIX f;
    FMATRIX parts[64];

    if (obj->flags & 4) {
        DrawHelicopter(model, unused, obj, lod);
        return;
    }
    flags = HELIOF(obj)->flags;
    memset(g_DrawMatrices, 0, sizeof(g_DrawMatrices));
    FMatrixFrom(&f, &OBJF(obj, MATRIX, 0x88));
    HeliGauges(obj);
    draw = 1;
    if (g_PlayerState.player == obj && !CinemaCameraOn() && !g_CamMode) {
        if (!obj->def || !OBJF(obj->def, char *, 0x100))
            return;
        model = OBJF(OBJF(obj->def, char *, 0x100), void *, 0x90);
        draw = 0;
        if (g_9f212c & 1) {
            g_DrawMatrices[0] = f;
            if (HELIOF(obj)->unknown04 > 0x8e38e30)
                g_DrawMatrices[2] = f;
            else
                g_DrawMatrices[1] = f;
        }
    } else {
        g_DrawMatrices[0] = f;
        g_DrawMatrices[1] = f;
        g_DrawMatrices[2] = f;
        g_DrawMatrices[18] = f;
        g_DrawMatrices[19] = f;
        if (flags & 0x40) {
            g_DrawMatrices[12] = f;
            g_DrawMatrices[13] = f;
        }
        if (HELIOF(obj)->unknown04 > 0x5ed0975)
            g_DrawMatrices[15] = f;
        if (HELIOF(obj)->unknown04 < 0xbda12ea)
            g_DrawMatrices[14] = f;
        if (HELIOF(obj)->unknown04 > 0x5ed0975)
            g_DrawMatrices[17] = f;
        if (HELIOF(obj)->unknown04 < 0xbda12ea)
            g_DrawMatrices[16] = f;
        g_DrawMatrices[4] = f;
        g_DrawMatrices[5] = f;
        g_DrawMatrices[7] = f;
        g_DrawMatrices[9] = f;
        if (HELIOF(obj)->gauges[0] && (flags & 1))
            g_DrawMatrices[3] = f;
        if (HELIOF(obj)->gauges[0] && (flags & 4))
            g_DrawMatrices[6] = f;
        if (HELIOF(obj)->gauges[0] && (flags & 2))
            g_DrawMatrices[8] = f;
        if (flags & 0x800) {
            g_DrawMatrices[10] = f;
            g_DrawMatrices[11] = f;
        }
    }
    if (obj->flags & 0x800) {
        k = g_Frame & 3;
        if (!k)
            k = 1;
        g_AnimRegs[1] = k;
    } else
        g_AnimRegs[1] = 0;
    if ((g_9f212c & 1) | draw)
        DrawModels(model, g_DrawMatrices);
    if (draw) {
        animated = 0;
        i = 0;
        if (!(flags & 0x800) || HELIOF(obj)->gauges[3] == 0xffff)
            i = 6;
        for (; i < 14; i++) {
            bay = &g_BayWeapons[i][1];
            if (!(HELIOF(obj)->flags & 0x40) && bay >= &g_BayWeapons[6][1] && bay <= &g_BayWeapons[9][1])
                continue;
            if (!(HELIOF(obj)->flags & 0x40) && bay >= &g_BayWeapons[10][1] && bay <= &g_BayWeapons[13][1])
                continue;
            b = HELIOF(obj)->bays[i];
            count = (b & 0xff) >> 4;
            if (!(char)b)
                continue;
            id = 0;
            id2 = 0;
            switch (b & 0xf) {
            case 1:
                id = 0x1197;
                id2 = 0x1198;
                break;
            case 3:
                id = 0x1195;
                id2 = 0x1196;
                break;
            case 5:
                id2 = 0x1194;
                break;
            }
            if (!obj->model)
                return;
            set = OBJF(obj->model, void *, 0x90);
            mesh = obj->model->mesh;
            if (!animated) {
                FMatrixFrom(&parts[0], &OBJF(obj, MATRIX, 0x88));
                for (k = 1; k < OBJF(set, int, 0x10); k++)
                    parts[k] = parts[0];
                mats = AnimateParts(set, parts, 0);
                animated = 1;
            }
            part = 0;
            pt = 0;
            if (i < g_NumBayWeapons) {
                pt = bay[0];
                part = bay[-1];
            }
            v.x = OBJF(mesh, VECTOR *, 0x54)[pt].y;
            v.y = OBJF(mesh, VECTOR *, 0x54)[pt].z;
            v.z = OBJF(mesh, VECTOR *, 0x54)[pt].x;
            f = mats[part];
            FTransformPoint(&f, &v, &out);
            memset(g_DrawMatrices, 0, sizeof(g_DrawMatrices));
            f.m[12] = out.x * (1.0f / 65536.0f);
            f.m[13] = out.y * (1.0f / 65536.0f);
            f.m[14] = out.z * (1.0f / 65536.0f);
            if ((id == 0) & count)
                id = id2;
            if (!id)
                continue;
            d = FindObjDef(id);
            if (d) {
                gm = (char *)OBJDEFAT(d)->model;
                l = lod;
                if (l >= OBJF(gm, int, 0x1c))
                    l = OBJF(gm, int, 0x1c) - 1;
                lm = OBJF(gm, void **, 0x90)[l];
                g_DrawMatrices[0] = f;
                if (((id == 0x1197) | (id == 0x1195)) && count && count + 1 > 1) {
                    for (k = 1; k < count + 1; k++)
                        g_DrawMatrices[k] = g_DrawMatrices[k - 1];
                }
                DrawModels(lm, g_DrawMatrices);
            }
            g_AnimRegs[1] = 0;
        }
    }
    g_b5bba8 = 0;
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

// near: 11 bytes short (the registers of the loop over the bays).
// RETAIL BUG: kind has no value when the weapon is not AI_STINGER (retail
// keeps it in the slot of the parameter model: docs/RETAIL_BUGS.md).
// 0x434830: the draw of a helicopter that an AI flies: all its parts (the
// gear and the doors by the state of the AI), then the weapons in the
// bays: two Stingers in each bay when its weapon is AI_STINGER.
void DrawAIHeli(void *model, int unused, OBJECT *obj, int lod)
{
    int kind;
    int i;
    unsigned char *bay;
    int b;
    int count;
    int id;
    int id2;
    int animated;
    int part;
    int pt;
    int k;
    void *set;
    MESH *mesh;
    FMATRIX *mats;
    char *gm;
    int l;
    void *lm;
    unsigned char bays[14];
    VECTOR v;
    VECTOR out;
    FMATRIX f;
    FMATRIX parts[64];

    if (obj->flags & 4) {
        DrawHelicopter(model, unused, obj, lod);
        return;
    }
    if (!(obj->flags & 0x80000)) {
        if (obj->unknown12c)
            PlaceMatrixEx(OBJ_MATRIX(obj), &obj->place, obj->unknown12c);
        else if (obj->def && obj->def->unknown184)
            PlaceMatrixEx(OBJ_MATRIX(obj), &obj->place, obj->def->unknown184);
        else
            PlaceMatrix(OBJ_MATRIX(obj), &obj->place);
    }
    memset(g_DrawMatrices, 0, sizeof(g_DrawMatrices));
    FMatrixFrom(&f, OBJ_MATRIX(obj));
    VehicleGauges(obj);
    g_DrawMatrices[0] = f;
    g_DrawMatrices[1] = f;
    g_DrawMatrices[2] = f;
    g_DrawMatrices[18] = f;
    g_DrawMatrices[19] = f;
    g_DrawMatrices[12] = f;
    g_DrawMatrices[13] = f;
    if (OBJ_FIELD(obj, int, 0x18c) > 0x5ed0975)
        g_DrawMatrices[15] = f;
    if (OBJ_FIELD(obj, int, 0x18c) < 0xbda12ea)
        g_DrawMatrices[14] = f;
    if (OBJ_FIELD(obj, int, 0x18c) > 0x5ed0975)
        g_DrawMatrices[17] = f;
    if (OBJ_FIELD(obj, int, 0x18c) < 0xbda12ea)
        g_DrawMatrices[16] = f;
    g_DrawMatrices[4] = f;
    g_DrawMatrices[5] = f;
    g_DrawMatrices[7] = f;
    g_DrawMatrices[9] = f;
    if (!OBJ_SHORT(obj, 0x1dc)) {
        g_DrawMatrices[3] = f;
        if (!OBJ_SHORT(obj, 0x1dc)) {
            g_DrawMatrices[6] = f;
            if (!OBJ_SHORT(obj, 0x1dc))
                g_DrawMatrices[8] = f;
        }
    }
    g_DrawMatrices[10] = f;
    g_DrawMatrices[11] = f;
    if (obj->flags & 0x800) {
        k = g_Frame & 3;
        if (!k)
            k = 1;
        g_AnimRegs[1] = k;
    } else
        g_AnimRegs[1] = 0;
    DrawModels(model, g_DrawMatrices);
    animated = 0;
#ifdef DFSRC_MODERN
    // another weapon: no weapons in the bays (retail: kind and the bays
    // are not set: RETAIL_BUGS.md)
    kind = 0;
    memset(bays, 0, sizeof(bays));
#endif
    if (!_stricmp(AMMONAME(OBJ_FIELD(OBJ_FIELD(OBJ_FIELD(obj, char *, 0x34), char *, 4), int, 0x78)),
                  "AI_STINGER"))
        kind = 1;
    for (i = 0; i < 14; i++)
        if (kind == 1)
            bays[i] = 0x21;
    for (i = 0, bay = &g_BayWeapons[0][1]; bay < &g_BayWeapons[14][1]; i++, bay += 2) {
        b = bays[i];
        count = (b & 0xff) >> 4;
        if (!(char)b)
            continue;
        id = 0;
        id2 = 0;
        switch (b & 0xf) {
        case 1:
            id = 0x1197;
            id2 = 0x1198;
            break;
        case 3:
            id = 0x1195;
            id2 = 0x1196;
            break;
        case 5:
            id2 = 0x1194;
            break;
        }
        if (!obj->model)
            return;
        mesh = obj->model->mesh;
        set = OBJ_FIELD(obj->model, void *, 0x90);
        if (!animated) {
            FMatrixFrom(&parts[0], OBJ_MATRIX(obj));
            for (k = 1; k < OBJ_FIELD(set, int, 0x10); k++)
                parts[k] = parts[0];
            mats = AnimateParts(set, parts, 0);
            animated = 1;
        }
        part = 0;
        pt = 0;
        if (i < g_NumBayWeapons) {
            part = bay[-1];
            pt = bay[0];
        }
        v.x = OBJ_FIELD(mesh, VECTOR *, 0x54)[pt].y;
        v.y = OBJ_FIELD(mesh, VECTOR *, 0x54)[pt].z;
        v.z = OBJ_FIELD(mesh, VECTOR *, 0x54)[pt].x;
        f = mats[part];
        FTransformPoint(&f, &v, &out);
        memset(g_DrawMatrices, 0, sizeof(g_DrawMatrices));
        f.m[12] = out.x * (1.0f / 65536.0f);
        f.m[13] = out.y * (1.0f / 65536.0f);
        f.m[14] = out.z * (1.0f / 65536.0f);
        if ((id == 0) & count)
            id = id2;
        if (!id)
            continue;
        gm = (char *)OBJDEFAT(FindObjDef(id))->model;
        l = lod;
        if (l >= OBJ_FIELD(gm, int, 0x1c))
            l = OBJ_FIELD(gm, int, 0x1c) - 1;
        lm = OBJ_FIELD(gm, void **, 0x90)[l];
        g_DrawMatrices[0] = f;
        if (((id == 0x1197) | (id == 0x1195)) && count && count + 1 > 1) {
            for (k = 1; k < count + 1; k++)
                g_DrawMatrices[k] = g_DrawMatrices[k - 1];
        }
        DrawModels(lm, g_DrawMatrices);
        g_AnimRegs[1] = 0;
    }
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

void SetupObject(OBJECT *obj);                             // 0x415740 (items.cpp)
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
#define g_87238c (*(short *)((char *)&g_CmdAxes + 0x8))      // 0x87238c
struct PLAYERSTATE;
extern "C++" PLAYERSTATE g_PlayerState;
#define g_96c770 (*(short *)((char *)&g_PlayerState + 0x4e0)) // g_PlayerState+0x4e0; 0x96c770
extern struct MAPHEADER g_MapHeader;                         // 0x715698 (items.cpp)
#define g_MapLoadout ((char *)&g_MapHeader + 0x74)           // 0x71570c, the loadout of the map
#define PLAYER_INT(off) (*(int *)((char *)&g_PlayerState + (off)))

// The keys and the axes of the controls (overlay.cpp's .bss, not defined
// yet).
extern "C++" int g_872360;                                         // 0x872360, the keys
extern "C++" int g_872364;                                         // 0x872364
extern "C++" int g_ControlKeys;                                    // 0x87236c
extern "C++" short g_CmdAxes[8];                             // (its file)
#define g_872384 (*(short *)((char *)&g_CmdAxes))            // 0x872384
#define g_872386 (*(short *)((char *)&g_CmdAxes + 0x2))      // 0x872386
#define g_872388 (*(short *)((char *)&g_CmdAxes + 0x4))      // 0x872388
#define g_87238a (*(short *)((char *)&g_CmdAxes + 0x6))      // 0x87238a
#define g_87238e (*(short *)((char *)&g_CmdAxes + 0xa))      // 0x87238e
#define g_872390 (*(short *)((char *)&g_CmdAxes + 0xc))      // 0x872390
#define g_872392 (*(short *)((char *)&g_CmdAxes + 0xe))      // 0x872392
extern "C++" int g_Unknown9f2124;                                  // 0x9f2124 (hud.cpp)
extern "C++" int g_DebugFlags;                               // 0x9f3718
extern "C++" int g_9f2170;                                         // 0x9f2170
extern "C" {
int GetState4(void);                                         // 0x425830 (clientovr.cpp)
void SetHudItems(int bit);                                   // 0x50ae50
void SetStrikesLeft(int unused, int n);                      // 0x4ab690
int OpenWingmanMenu(OBJECT *obj);                            // 0x4ceb60 (wingman.cpp)
void HeliNextTarget(OBJECT *obj);                            // 0x43aa70 (helicopter.cpp)
void ClearKills(OBJECT *obj);                                // 0x43ac90 (helicopter.cpp)
int ControlLine(struct TOKENS *tokens, int line);            // 0x435e60 (helicopter.cpp)
int ParseTextFile(char *file, int (*fn)(struct TOKENS *tokens, int line)); // 0x4c63f0
void Report(char *text, int color, int time);                // 0x462eb0
char *MenuText(char *section, char *key);                    // 0x4b4e50 (gameloop.cpp)
}

// near: the registers and the order of the blocks.
// 0x435120: a command of the player's helicopter (the keys and the axes of
// the controls; a is the value of an axis, b of the other axes, d the
// direction of the wheel). Returns 1 when it uses the command.
extern "C" int HeliKey(int cmd, int a, int b, int c, int d)
{
    OBJECT *obj = g_PlayerState.player;
    int r = 0;
    int *f = &OBJF(obj, int, 0x18c);
    int fl;

    switch (cmd) {
    case 0x1b:
        if (++g_Unknown9f2124 > 3)
            g_Unknown9f2124 = 0;
        SetHudItems(g_Unknown9f2124);
        r = 1;
        break;
    case 0x78:
        DefaultLoadout(obj, a);
        LimitLoadout(g_PlayerState.player);
        r = 1;
        break;
    case 0x79:
        g_DebugFlags ^= 0x100;
        if (g_DebugFlags & 0x100)
            Report(MenuText("Misc", "STRMISC26"), -1, 0x3a2);
        r = 1;
        break;
    case 0x7a:
        obj->health = 0x4000;
        r = 1;
        break;
    case 0x7b:
        g_DebugFlags ^= 0x800;
        r = 1;
        break;
    case 0x7c:
        SetStrikesLeft(1, 8);
        r = 1;
        break;
    case 0x95:
        if (!GetState4())
            Fire(&g_HeliWeapon);
        r = 1;
        break;
    case 0x11:
        g_9f212c ^= 2;
        r = 1;
        break;
    case 0x99:
        if (!GetState4()) {
            g_872360 |= 0x200;
            g_ControlKeys |= 0x2000;
        }
        r = 1;
        break;
    case 0xfc:
        if (GetState4()) {
            if (*f & 0x10000)
                g_872364 |= 0x10;
        } else if (*f & 0x10000)
            g_872364 |= 0x10;
        r = 1;
        break;
    case 0xfb:
        if (!GetState4() && !(*f & 0x10000))
            g_872364 |= 0x20;
        r = 1;
        break;
    case 0xc9:
    case 0xca:
    case 0xcb:
    case 0xcc:
    case 0xcd:
        SelectHeliWeapon(cmd - 0xc8, 1);
        g_ControlKeys |= 1 << (cmd - 0xb9);
        r = 1;
        break;
    case 0xce:
        if (HasWingmen()) {
            SelectHeliWeapon(cmd - 0xc8, 1);
            g_ControlKeys |= 1 << (cmd - 0xb9);
        }
        break;
    case 0xcf:
        if (HasWingmen()) {
            OpenWingmanMenu(g_PlayerState.player);
            g_ControlKeys |= 1 << (cmd - 0xb9);
        }
        r = 1;
        break;
    case 0xd3:
        if (d)
            NextHeliWeapon(obj, -1);
        else
            NextHeliWeapon(obj, 1);
        r = 1;
        break;
    case 0xaf:
        g_872392 = -a;
        r = 1;
        break;
    case 0xa5:
        g_872390 = -a;
        r = 1;
        break;
    case 0xa4:
        g_872390 = a;
        r = 1;
        break;
    case 0xe8:
        g_TargetKind = g_TargetKind == 4 ? 6 : 4;
        r = 1;
        break;
    case 0xe9:
        g_9f2170 ^= 1;
        r = 1;
        break;
    case 0xe6:
        HeliNextTarget(obj);
        g_ControlKeys |= 0x20000000;
        r = 1;
        break;
    case 0xe7:
        ClearKills(obj);
        r = 1;
        break;
    case 0xfd:
        if (!GetState4()) {
            fl = *f;
            if (!(fl & 0x10000) || !(fl & 8))
                g_872364 |= 0x40;
        }
        r = 1;
        break;
    case 0x111:
        if (!GetState4())
            Fire(&g_HeliFlare);
        r = 1;
        break;
    case 0x10e:
        g_872360 |= 0x10;
        r = 1;
        break;
    case 0x10f:
        if (!GetState4()) {
            g_87238c -= 0x80;
            if (g_87238c < -0x3ff)
                g_87238c = -0x3ff;
            g_872360 |= 0x100;
            g_87238a = g_87238c;
            if (!(*f & 0x10))
                g_872364 |= 0x10;
        }
        r = 1;
        break;
    case 0x110:
        if (!GetState4()) {
            g_87238c += 0x80;
            if (g_87238c > 0x3ff)
                g_87238c = 0x3ff;
            g_87238a = g_87238c;
            g_872360 |= 0x100;
        }
        r = 1;
        break;
    case 0x101:
        if (!GetState4()) {
            g_872360 |= 0xb;
            g_ControlKeys |= 0x8000;
        }
        r = 1;
        break;
    case 0x102:
        if (!GetState4()) {
            g_872360 |= 0xc;
            g_ControlKeys |= 0x4000;
            if (!(*f & 0x10))
                g_872364 |= 0x10;
        }
        r = 1;
        break;
    case 0xfe:
        if (!GetState4()) {
            g_872360 |= 0xd;
            g_ControlKeys |= 0x400;
            if (!(*f & 0x10))
                g_872364 |= 0x10;
        }
        r = 1;
        break;
    case 0xff:
        if (!GetState4()) {
            g_872360 |= 0xe;
            g_ControlKeys |= 0x800;
            if (!(*f & 0x10))
                g_872364 |= 0x10;
        }
        r = 1;
        break;
    case 0x100:
        if (!GetState4()) {
            g_872360 |= 0xf;
            g_ControlKeys |= 0x1000;
            if (!(*f & 0x10))
                g_872364 |= 0x10;
        }
        r = 1;
        break;
    case 0x112:
        if (!GetState4())
            g_872364 |= 0x80;
        r = 1;
        break;
    case 0x12b:
        ParseTextFile("c4ctrl.cfg", ControlLine);
        r = 1;
        break;
    case 0x103:
        if (!GetState4())
            g_872384 = b;
        r = 1;
        break;
    case 0x104:
        if (!GetState4())
            g_872384 = -b;
        r = 1;
        break;
    case 0x106:
        if (!GetState4())
            g_872388 = b;
        r = 1;
        break;
    case 0x105:
        if (!GetState4())
            g_872388 = -b;
        r = 1;
        break;
    case 0x107:
        if (!GetState4())
            g_87238e = b;
        r = 1;
        break;
    case 0x108:
        if (!GetState4())
            g_87238e = -b;
        r = 1;
        break;
    case 0x109:
        if (!GetState4() && g_872384 == r)
            g_872384 = a;
        r = 1;
        break;
    case 0x10c:
        if (!GetState4()) {
            g_872360 |= 0x100;
            g_87238a = a;
            g_87238c = r;
        }
        r = 1;
        break;
    case 0x10d:
        if (!GetState4()) {
            g_872360 |= 0x40;
            g_872388 = a;
        }
        r = 1;
        break;
    case 0x10b:
        if (!GetState4()) {
            r = 1;
            g_87238e = -a;
        }
        break;
    case 0x10a:
        if (!GetState4()) {
            g_872360 |= 0x40;
            g_872386 = a;
        }
        r = 1;
        break;
    }
    return r;
}

// near: retail sets its zero register (edi) before the first store (of
// flags); ours sets it after that store. With the store of 0 to unknown04
// first, ours sets edi first, but then the order of the two stores is
// wrong. The other orders of the three first stores do not give it.
// 0x435a70: starts a helicopter: its flags, its gear and doors down and
// closed, the loadout (the .ldo file of the map for the player's), the
// rearm at a FARP, its matrix, the engine sound, its shadow and light, the
// gun and the flares; a client tells the server.
void HeliInit(OBJECT *obj)
{
    char name[20];
    WEAPONDEF *def;

    SetupObject(obj);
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
    if (obj == g_PlayerState.player && !g_IsHost && g_Multiplayer && g_9f2194) {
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
    if (g_Multiplayer && !g_IsHost && g_9f2194 && obj == g_PlayerState.player) {
        if ((g_Msg.len = BuildObjState(g_Msg.data, 0x400, g_PlayerState.player, 3)) > 0)
            NetSend(10, 1, -1, g_Msg.data, g_Msg.len);
    }
    QueueRadio(obj, -1);
}

}
