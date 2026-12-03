// aiplane.cpp -- the AI of the aircraft ("PLANE": min_speed,
// combat_altitude, patrol_altitude...): the plane definitions (%s.aip),
// the planes of the mission and their flight.
// Reconstructed for dfsrc from dfbhd.exe (0x449870..0x44b6a0).

#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "aiplane.h"
#include "tokfile.h"

// A position with a constructor (the globals of 0x449870..0x4498a0).
struct PLANEPOS {
    int x, y, z;
    PLANEPOS() {}
    PLANEPOS(int a, int b, int c) { x = a; y = b; z = c; }
};

PLANEPOS g_PlaneInit;

// The .data of this file (0x6262d8..0x626570, before its literals): the
// turn of the next plane, the states of the AI of the vehicles and the
// two tables of the modes (attach.cpp, explode.cpp, flares.cpp,
// guns.cpp use them). 0x6262dc..0x626388 are globals that are not known.
int g_6262d8 = -1;                                           // 0x6262d8, the turn of the next plane

extern "C" {
void dplay_Nop(void);                                        // 0x5382e0 (one copy of many empty functions)
void Nop44dbe0(void);                                        // 0x44dbe0 (one copy of many empty functions)
void Unknown44ea90(void);                                    // 0x44ea90 (attach.cpp)
void VehicleFollowLink(OBJECT *obj);                         // 0x450070 (attach.cpp)
void Unknown450630(void);                                    // 0x450630 (attach.cpp)
void Unknown4523c0(void);                                    // 0x4523c0 (guns.cpp)
void VehHunt(void);                                          // 0x4539d0 (guns.cpp)
void TerrainRay(void);                                       // 0x543320 (tiles.cpp)
}
// attach.cpp
void VehicleTakeOff(OBJECT *obj);                            // 0x44e2c0
void VehicleLand(OBJECT *obj);                               // 0x44e3a0
int VehicleCommand(OBJECT *obj, int *msg);                   // 0x44e420
void VehicleHitTurn(OBJECT *obj);                            // 0x44e4a0
void PlaneUpdate(OBJECT *obj);                               // 0x44e810
void ClearAI218(OBJECT *obj);                                // 0x44e9b0
void ClearAI218b(OBJECT *obj);                               // 0x44e9d0
void PlaneHit(OBJECT *obj);                                  // 0x44e9f0
void VehicleMode10c(OBJECT *obj);                            // 0x450050
void VehicleMode10d(OBJECT *obj);                            // 0x450610
int VehicleCommand450870(OBJECT *obj, int *msg);             // 0x450870
void VehicleMode10(OBJECT *obj);                             // 0x450910
void Call450630(OBJECT *obj);                                // 0x450940
int VehicleCommand450960(OBJECT *obj, int *msg);             // 0x450960
// guns.cpp
void VehicleHit(OBJECT *obj);                                // 0x450a00
void VehicleFall(OBJECT *obj);                               // 0x450b40
int VehicleCommand450c20(OBJECT *obj, int *msg);             // 0x450c20
void VehicleDestroyed(OBJECT *obj);                          // 0x450c50
void VehicleMode40(OBJECT *obj);                             // 0x450d20
void VehicleDead(OBJECT *obj);                               // 0x450d50
int VehicleCommand450dd0(OBJECT *obj, int *msg);             // 0x450dd0
int VehAttack2(OBJECT *obj);                                 // 0x450e20
int VehAttack(OBJECT *obj);                                  // 0x451290
int VehMode4515d0(OBJECT *obj);                              // 0x4515d0
int VehMode451650(OBJECT *obj);                              // 0x451650
int VehMode451790(OBJECT *obj);                              // 0x451790
int VehMode451810(OBJECT *obj);                              // 0x451810
int VehMode4519a0(OBJECT *obj);                              // 0x4519a0
void HeliHit(OBJECT *obj);                                   // 0x451fe0
void HeliTurn(OBJECT *obj);                                  // 0x4521c0
void VehicleHit1(OBJECT *obj);                               // 0x452350
void ClearAI314(OBJECT *obj);                                // 0x4523a0
void SetAIMode10(OBJECT *obj);                               // 0x4539b0
int VehicleCommand453c90(OBJECT *obj, int *msg);             // 0x453c90
void VehicleMode10b(OBJECT *obj);                            // 0x453d30
void Call4539d0(OBJECT *obj);                                // 0x453d60
int VehicleCommand453d80(OBJECT *obj, int *msg);             // 0x453d80
void VehicleSink(OBJECT *obj);                               // 0x453e20
void VehicleStopped(OBJECT *obj);                            // 0x453f90
int VehicleCommand454040(OBJECT *obj, int *msg);             // 0x454040
void VehicleKilled(OBJECT *obj);                             // 0x454070
void VehicleMode40b(OBJECT *obj);                            // 0x454120
void VehicleFloat(OBJECT *obj);                              // 0x454150
int VehicleCommand454240(OBJECT *obj, int *msg);             // 0x454240

#define VS_ENTER(f) ((void (*)(OBJECT *))(f))
#define VS_UPDATE(f) ((void (*)(OBJECT *))(f))
#define VS_LEAVE(f) ((void (*)(OBJECT *))(f))
#define VS_MSG(f) ((void (*)(OBJECT *, VEHMSG *))(f))
#define VM_FN(f) ((int (*)(OBJECT *))(f))

VEHSTATE g_VehStates[25] = {                                 // 0x626388
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(VehicleTakeOff), VS_UPDATE(VehicleLand), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand) },
    { VS_ENTER(VehicleMode10d), VS_UPDATE(Unknown450630), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(PlaneHit), VS_UPDATE(Unknown44ea90), VS_LEAVE(ClearAI218b), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(VehicleHitTurn), VS_UPDATE(PlaneUpdate), VS_LEAVE(ClearAI218), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(VehicleMode10), VS_UPDATE(Call450630), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450960) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(VehicleHit), VS_UPDATE(VehicleFall), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450c20) },
    { VS_ENTER(VehicleMode40), VS_UPDATE(VehicleDead), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450dd0) },
    { VS_ENTER(VehicleDestroyed), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(TerrainRay) },
    { VS_ENTER(VehicleMode10c), VS_UPDATE(VehicleFollowLink), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(SetAIMode10), VS_UPDATE(VehHunt), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand453c90) },
    { VS_ENTER(VehicleHit1), VS_UPDATE(Unknown4523c0), VS_LEAVE(ClearAI314), VS_MSG(VehicleCommand453c90) },
    { VS_ENTER(HeliHit), VS_UPDATE(HeliTurn), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand453c90) },
    { VS_ENTER(VehicleMode10b), VS_UPDATE(Call4539d0), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand453d80) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(VehicleSink), VS_UPDATE(VehicleStopped), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand454040) },
    { VS_ENTER(VehicleMode40b), VS_UPDATE(VehicleFloat), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand454240) },
    { VS_ENTER(VehicleKilled), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(TerrainRay) },
};

VEHMODE g_626518[5] = {                                      // 0x626518, the modes of the vehicles
    { 0x0, VM_FN(VehMode4515d0) },
    { 0x1, VM_FN(VehMode451650) },
    { 0x2, VM_FN(VehMode451790) },
    { 0x3, VM_FN(VehMode451810) },
    { 0x4, VM_FN(VehMode4519a0) },
};
VEHMODE g_626540[6] = {                                      // 0x626540
    { 0x10000, VM_FN(VehAttack2) },
    { 0x10001, VM_FN(Nop44dbe0) },
    { 0x10002, VM_FN(Nop44dbe0) },
    { 0x10003, VM_FN(Nop44dbe0) },
    { 0x10004, VM_FN(Nop44dbe0) },
    { 0x10005, VM_FN(VehAttack) },
};

PLANEPOS g_PlaneOffset(-0x12c0000, -0x190000, 0);            // 0x817690
PLANEPOS g_PlaneInit2;

char g_8176a0[0x38];                                         // 0x8176a0, the link of the lead vehicle (rockets.cpp)
int g_8176d8;                                                // 0x8176d8
int g_8176dc;                                                // 0x8176dc
int g_8176e0;                                                // 0x8176e0
int g_8176e4;                                                // 0x8176e4
int g_8180e8;                                                // 0x8180e8
int g_8180ec;                                                // 0x8180ec
int g_8180f0;                                                // 0x8180f0
int g_8180f4;                                                // 0x8180f4
char *g_PlaneDef;                                            // 0x8180f8, the definition that is parsed
int g_8180fc;                                                // 0x8180fc
VEHDATA g_VehData;                                           // 0x818100
int g_858d08;                                                // 0x858d08
int g_FlareAmmo;                                             // 0x858d0c, "FLARE"
int g_GroundFlareAmmo;                                       // 0x858d10, "GROUND_FLARE"

// 0x4498b0: clears the planes.
void ClearPlanes(void)
{
    memset(&g_VehData, 0, sizeof(g_VehData));
    g_FlareAmmo = 0;
    g_GroundFlareAmmo = 0;
    g_8180f0 = 0;
    g_858d08 = 0;
    g_8176e4 = 0;
    g_8176e0 = 0;
    g_8180e8 = 0;
    g_8176dc = 0;
    g_8180f4 = 0;
    g_8180ec = 0;
    g_8176d8 = 0;
    g_8180fc = 0;
}

// 0x44b500: the plane definition name (it is parsed when it is new); 0
// when there are 128 definitions.
char *LoadPlaneDef(char *name)
{
    int w[4][2];
    int i;

    for (i = 0; i < g_VehData.numplanedefs; i++) {
        if (!_stricmp(g_VehData.planedefs[i], name))
            return g_VehData.planedefs[i];
    }
    if (g_VehData.numplanedefs >= 0x80)
        return 0;
    g_PlaneDef = g_VehData.planedefs[g_VehData.numplanedefs++];
    memset(g_PlaneDef, 0, 0xf8);
    strcpy(g_PlaneDef, name);
    *(int *)(g_PlaneDef + 0x18) = 0;
    ParseFile(name, ParsePlane, 0x2a5a8ead);
    memset(w, 0, sizeof(w));
    for (i = 0; i < 4; i++) {
        w[i][0] = i;
        if (*(int *)(g_PlaneDef + 0x10) == 1) {
            switch (i) {
            case 0:
                w[i][1] = *(int *)(g_PlaneDef + 0x50);
                break;
            case 1:
                w[i][1] = *(int *)(g_PlaneDef + 0x54);
                break;
            case 2:
                w[i][1] = *(int *)(g_PlaneDef + 0x58);
                break;
            case 3:
                w[i][1] = *(int *)(g_PlaneDef + 0x5c);
                break;
            }
        } else if (*(int *)(g_PlaneDef + 0x10) == 2) {
            switch (i) {
            case 0:
                w[i][1] = *(int *)(g_PlaneDef + 0x50);
                break;
            case 1:
                w[i][1] = *(int *)(g_PlaneDef + 0x54);
                break;
            case 2:
                w[i][1] = *(int *)(g_PlaneDef + 0x58);
                break;
            case 3:
                w[i][1] = *(int *)(g_PlaneDef + 0x5c);
                break;
            }
        }
    }
    qsort(w, 4, 8, ComparePlaneWeapons);
    for (i = 0; i < 4; i++)
        ((int *)(g_PlaneDef + 0x28))[i] = w[3 - i][0];
    return g_PlaneDef;
}

// 0x44b680: the order of two weapons of a plane (by their second field).
int ComparePlaneWeapons(const void *a, const void *b)
{
    return ((int *)a)[1] - ((int *)b)[1];
}
