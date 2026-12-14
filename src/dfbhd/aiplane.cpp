// aiplane.cpp -- the AI of the aircraft ("PLANE": min_speed,
// combat_altitude, patrol_altitude...): the plane definitions (%s.aip),
// the planes of the mission and their flight.
// Reconstructed for dfsrc from dfbhd.exe (0x449870..0x44b6a0).

#include "dfint.h"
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
int g_6262dc = 0;                                            // 0x6262dc

// The states of the AI by name ("default_state"), to STATE_END_OF_LIST.
struct PLANESTATE {
    char *name;
    int value;
};

PLANESTATE g_PlaneStates[] = {                               // 0x6262e0
    { "NULL", 0 },
    { "HELO_LAND", 6 },
    { "HELO_FOLLOWWP", 7 },
    { "HELO_COMBAT", 8 },
    { "HELO_HUNT", 9 },
    { "HELO_EVADE", 10 },
    { "HELO_FORMATION", 11 },
    { "HELO_RETURNTOBASE", 12 },
    { "HELO_DYING", 13 },
    { "HELO_PRETTY", 14 },
    { "HELO_DEAD", 15 },
    { "HELO_WINGMAN", 16 },
    { "GROUND_FOLLOWWP", 17 },
    { "GROUND_COMBAT", 18 },
    { "GROUND_EVADE", 19 },
    { "GROUND_FORMATION", 20 },
    { "GROUND_RETURNTOBASE", 21 },
    { "GROUND_DYING", 22 },
    { "GROUND_PRETTY", 23 },
    { "GROUND_DEAD", 24 },
    { "STATE_END_OF_LIST", -1 },
};

extern "C" {
void dplay_Nop(void);                                        // 0x5382e0 (one copy of many empty functions)
void Nop44dbe0(void);                                        // 0x44dbe0 (one copy of many empty functions)
void VehicleFollowLink(OBJECT *obj);                         // 0x450070 (attach.cpp)
void Unknown450630(void);                                    // 0x450630 (attach.cpp)
void VehHunt(void);                                          // 0x4539d0 (guns.cpp)
void TerrainRay(void);                                       // 0x543320 (tiles.cpp)
}
// attach.cpp
void VehicleTakeOff(OBJECT *obj);                            // 0x44e2c0
void VehicleLand(OBJECT *obj);                               // 0x44e3a0
int VehicleCommand(OBJECT *obj, int *msg);                   // 0x44e420
void VehicleHitTurn(OBJECT *obj);                            // 0x44e4a0
void PlaneUpdate(OBJECT *obj);                               // 0x44e810
void PlaneCombat(OBJECT *obj);                               // 0x44ea90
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
void VehCombat(OBJECT *obj);                                 // 0x4523c0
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
    { VS_ENTER(PlaneHit), VS_UPDATE(PlaneCombat), VS_LEAVE(ClearAI218b), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(VehicleHitTurn), VS_UPDATE(PlaneUpdate), VS_LEAVE(ClearAI218), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(VehicleMode10), VS_UPDATE(Call450630), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450960) },
    { VS_ENTER(dplay_Nop), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(Nop44dbe0) },
    { VS_ENTER(VehicleHit), VS_UPDATE(VehicleFall), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450c20) },
    { VS_ENTER(VehicleMode40), VS_UPDATE(VehicleDead), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450dd0) },
    { VS_ENTER(VehicleDestroyed), VS_UPDATE(dplay_Nop), VS_LEAVE(dplay_Nop), VS_MSG(TerrainRay) },
    { VS_ENTER(VehicleMode10c), VS_UPDATE(VehicleFollowLink), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand450870) },
    { VS_ENTER(SetAIMode10), VS_UPDATE(VehHunt), VS_LEAVE(dplay_Nop), VS_MSG(VehicleCommand453c90) },
    { VS_ENTER(VehicleHit1), VS_UPDATE(VehCombat), VS_LEAVE(ClearAI314), VS_MSG(VehicleCommand453c90) },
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
DFINT g_8180f0;                                                // 0x8180f0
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

extern "C" int FindAmmoDef(char *name);                      // 0x40f520 (ammodef.cpp)

// A field of the plane definition that is parsed.
#define PLANEDEF(type, off) (*(type *)(g_PlaneDef + (off)))
#define DEG2ANGLE 11930464.0                    // 2^32 / 360
#define FRAMES 62.5                             // the frames of a second
#define PERCENT 655.36                          // 65536 / 100
#define KMH 4.4444444444444444e-06              // 1 / 225000
#define CLIMB 0.016                             // 1 / 62.5

// The flags of a weapon (primary_flags, secondary_flags) at off.
#define PLANE_WEAPONFLAGS(off)                                          \
    {                                                                   \
        int i;                                                          \
        for (i = 1; i < tokens->count; i++) {                           \
            if (!_stricmp(tokens->token[i], "WEAPON_SLOW"))             \
                PLANEDEF(int, off) |= 2;                                \
            else if (!_stricmp(tokens->token[i], "WEAPON_TURRET"))      \
                PLANEDEF(int, off) |= 1;                                \
            else if (!_stricmp(tokens->token[i], "WEAPON_FAST"))        \
                PLANEDEF(int, off) |= 4;                                \
            else if (!_stricmp(tokens->token[i], "WEAPON_PITCHLOCKED")) \
                PLANEDEF(int, off) |= 8;                                \
            else if (!_stricmp(tokens->token[i], "WEAPON_PITCHLOCKED_MINUS45")) \
                PLANEDEF(int, off) |= 0x10;                             \
        }                                                               \
    }

// The flags of the evasion at off.
#define PLANE_EVADEFLAGS(off)                                           \
    {                                                                   \
        int i;                                                          \
        for (i = 1; i < tokens->count; i++) {                           \
            if (!_stricmp(tokens->token[i], "FOLLOW_WP"))               \
                PLANEDEF(int, off) |= 1;                                \
            else if (!_stricmp(tokens->token[i], "NO_ACTION"))          \
                PLANEDEF(int, off) |= 2;                                \
            else if (!_stricmp(tokens->token[i], "FLEE"))               \
                PLANEDEF(int, off) |= 4;                                \
            else if (!_stricmp(tokens->token[i], "NO_CAP"))             \
                PLANEDEF(int, off) |= 8;                                \
            else if (!_stricmp(tokens->token[i], "COUNTER"))            \
                PLANEDEF(int, off) |= 0x10;                             \
        }                                                               \
    }

// The flags of the combat at off.
#define PLANE_COMBATFLAGS(off)                                          \
    {                                                                   \
        int i;                                                          \
        for (i = 1; i < tokens->count; i++) {                           \
            if (!_stricmp(tokens->token[i], "FOLLOW_WP"))               \
                PLANEDEF(int, off) |= 1;                                \
            else if (!_stricmp(tokens->token[i], "NO_ACTION"))          \
                PLANEDEF(int, off) |= 2;                                \
            else if (!_stricmp(tokens->token[i], "FLEE"))               \
                PLANEDEF(int, off) |= 4;                                \
            else if (!_stricmp(tokens->token[i], "NO_CAP"))             \
                PLANEDEF(int, off) |= 8;                                \
            else if (!_stricmp(tokens->token[i], "COUNTER"))            \
                PLANEDEF(int, off) |= 0x10;                             \
            else if (!_stricmp(tokens->token[i], "ATEAM"))              \
                PLANEDEF(int, off) |= 0x20;                             \
            else if (!_stricmp(tokens->token[i], "ATEAM_LOCK"))         \
                PLANEDEF(int, off) |= 0x40;                             \
            else if (!_stricmp(tokens->token[i], "RC_FIRE"))            \
                PLANEDEF(int, off) |= 0x80;                             \
        }                                                               \
    }

// 0x449900: one line of a plane definition (%s.aip) into g_PlaneDef: its
// type (HELO, GROUND, ORGANIC), then the values of a ground vehicle (2)
// or of a helicopter (1): the ranks, the default state, the views, the
// priorities, the two weapons, the chase, patrol and combat values, the
// alert and the flags of the evasion and of the combat. The angles are
// in degrees, the times in seconds (62.5 frames), the speeds in km/h.
// The parentheses around the products are necessary: without them VC6
// folds the constants (1000.0, KMH, 65536.0) into one, and retail does
// each multiply apart.
// near: 6 bytes short. Retail pushes ebx after the test of tokens: its
// first return has its own exit (pop edi; xor eax,eax; pop esi; pop ebp;
// ret), ours jumps to the exit at the end of the function and thus
// pushes ebx first; all the exits then pop in another order. Tried: the
// type block and the switch as if/else with one return, a goto to the
// last return (both 7156 bytes).
int ParsePlane(TOKENS *tokens, int line)
{
    if (!tokens)
        return 0;
    if (!_stricmp(tokens->token[0], "type")) {
        if (!_stricmp(tokens->token[1], "HELO"))
            PLANEDEF(int, 0x10) = 1;
        else if (!_stricmp(tokens->token[1], "GROUND"))
            PLANEDEF(int, 0x10) = 2;
        else if (!_stricmp(tokens->token[1], "ORGANIC"))
            PLANEDEF(int, 0x10) = 3;
        return 0;
    }
    switch (PLANEDEF(int, 0x10)) {
    case 2:
        if (!_stricmp(tokens->token[0], "rank"))
            PLANEDEF(int, 0x3c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "default_state")) {
            char *v = tokens->token[1];
            PLANESTATE *st;
            for (st = g_PlaneStates; st->value != -1; st++) {
                if (!_stricmp(v, st->name)) {
                    PLANEDEF(int, 0x18) = st->value;
                    return 0;
                }
            }
            PLANEDEF(int, 0x18) = 0;
        } else if (!_stricmp(tokens->token[0], "view_fov"))
            PLANEDEF(int, 0x40) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "view_dist"))
            PLANEDEF(int, 0x44) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "radar_fov"))
            PLANEDEF(int, 0x48) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "radar_dist"))
            PLANEDEF(int, 0x4c) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "priority_air"))
            PLANEDEF(int, 0x50) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "priority_ground"))
            PLANEDEF(int, 0x54) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "priority_organics"))
            PLANEDEF(int, 0x58) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "priority_decorations"))
            PLANEDEF(int, 0x5c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "react_time"))
            PLANEDEF(int, 0x68) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "aim_skill")) {
            PLANEDEF(int, 0x1c) = atoi(tokens->token[1]);
            if (PLANEDEF(int, 0x1c) > 4)
                PLANEDEF(int, 0x1c) = 4;
        } else if (!_stricmp(tokens->token[0], "check_six_rate"))
            PLANEDEF(int, 0x6c) = (int)(atof(tokens->token[1]) * PERCENT);
        else if (!_stricmp(tokens->token[0], "target_eval_rate"))
            PLANEDEF(int, 0x70) = (int)(atof(tokens->token[1]) * PERCENT);
        else if (!_stricmp(tokens->token[0], "tether_dist") || !_stricmp(tokens->token[0], "tether_dist"))
            PLANEDEF(int, 0x74) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "primary_weap"))
            PLANEDEF(int, 0x78) = FindAmmoDef(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "primary_ammo"))
            PLANEDEF(int, 0x7c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "primary_rate"))
            PLANEDEF(int, 0x80) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "primary_fov"))
            PLANEDEF(int, 0x84) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "primary_range"))
            PLANEDEF(int, 0x88) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "primary_facing"))
            PLANEDEF(int, 0x90) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "primary_pitch"))
            PLANEDEF(int, 0x94) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "primary_flags"))
            PLANE_WEAPONFLAGS(0x8c)
        else if (!_stricmp(tokens->token[0], "secondary_weap"))
            PLANEDEF(int, 0x98) = FindAmmoDef(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "secondary_ammo"))
            PLANEDEF(int, 0x9c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "secondary_rate"))
            PLANEDEF(int, 0xa0) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "secondary_fov"))
            PLANEDEF(int, 0xa4) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "secondary_range"))
            PLANEDEF(int, 0xa8) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "secondary_facing"))
            PLANEDEF(int, 0xb0) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "secondary_pitch"))
            PLANEDEF(int, 0xb4) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "secondary_flags"))
            PLANE_WEAPONFLAGS(0xac)
        else if (!_stricmp(tokens->token[0], "min_chase_dist"))
            PLANEDEF(int, 0xb8) = (int)(atof(tokens->token[1]) * 65536.0);
        else if (!_stricmp(tokens->token[0], "max_chase_dist"))
            PLANEDEF(int, 0xbc) = (int)(atof(tokens->token[1]) * 65536.0);
        else if (!_stricmp(tokens->token[0], "patrol_speed"))
            PLANEDEF(int, 0xc0) = (int)(((atof(tokens->token[1]) * 1000.0) * KMH) * 65536.0);
        else if (!_stricmp(tokens->token[0], "combat_speed"))
            PLANEDEF(int, 0xc4) = (int)(((atof(tokens->token[1]) * 1000.0) * KMH) * 65536.0);
        else if (!_stricmp(tokens->token[0], "drive_skill")) {
            PLANEDEF(int, 0x20) = atoi(tokens->token[1]);
            if (PLANEDEF(int, 0x20) > 4)
                PLANEDEF(int, 0x20) = 4;
        } else if (!_stricmp(tokens->token[0], "flight_skill")) {
            PLANEDEF(int, 0x20) = atoi(tokens->token[1]);
            if (PLANEDEF(int, 0x20) > 4)
                PLANEDEF(int, 0x20) = 4;
        } else if (!_stricmp(tokens->token[0], "turn_rate"))
            PLANEDEF(int, 0xc8) = atoi(tokens->token[1]) * 0xb60b60 / 62;
        else if (!_stricmp(tokens->token[0], "accel_time"))
            PLANEDEF(int, 0xcc) = atoi(tokens->token[1]) * 62;
        else if (!_stricmp(tokens->token[0], "radio_distance"))
            PLANEDEF(int, 0xd0) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "radio_delay"))
            PLANEDEF(int, 0xd4) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "subtype")) {
            if (!_stricmp(tokens->token[1], "STD"))
                PLANEDEF(int, 0x14) = 0;
            else if (!_stricmp(tokens->token[1], "BOAT"))
                PLANEDEF(int, 0x14) = 1;
            else if (!_stricmp(tokens->token[1], "TRAIN"))
                PLANEDEF(int, 0x14) = 3;
        } else if (!_stricmp(tokens->token[0], "alert")) {
            if (!_stricmp(tokens->token[1], "GREEN"))
                PLANEDEF(int, 0x24) = 0;
            else if (!_stricmp(tokens->token[1], "YELLOW"))
                PLANEDEF(int, 0x24) = 1;
            else if (!_stricmp(tokens->token[1], "RED"))
                PLANEDEF(int, 0x24) = 2;
        } else if (!_stricmp(tokens->token[0], "EVADE_FLAGS"))
            PLANE_EVADEFLAGS(0x60)
        else if (!_stricmp(tokens->token[0], "COMBAT_FLAGS"))
            PLANE_COMBATFLAGS(0x64)
        break;
    case 1:
        if (!_stricmp(tokens->token[0], "rank"))
            PLANEDEF(int, 0x3c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "default_state")) {
            char *v = tokens->token[1];
            PLANESTATE *st;
            for (st = g_PlaneStates; st->value != -1; st++) {
                if (!_stricmp(v, st->name)) {
                    PLANEDEF(int, 0x18) = st->value;
                    return 0;
                }
            }
            PLANEDEF(int, 0x18) = 0;
        } else if (!_stricmp(tokens->token[0], "view_fov"))
            PLANEDEF(int, 0x40) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "view_dist"))
            PLANEDEF(int, 0x44) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "radar_fov"))
            PLANEDEF(int, 0x48) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "radar_dist"))
            PLANEDEF(int, 0x4c) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "priority_air"))
            PLANEDEF(int, 0x50) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "priority_ground"))
            PLANEDEF(int, 0x54) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "priority_organics"))
            PLANEDEF(int, 0x58) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "priority_decorations"))
            PLANEDEF(int, 0x5c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "react_time"))
            PLANEDEF(int, 0x68) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "aim_skill")) {
            PLANEDEF(int, 0x1c) = atoi(tokens->token[1]);
            if (PLANEDEF(int, 0x1c) > 4)
                PLANEDEF(int, 0x1c) = 4;
        } else if (!_stricmp(tokens->token[0], "check_six_rate"))
            PLANEDEF(int, 0x6c) = (int)(atof(tokens->token[1]) * PERCENT);
        else if (!_stricmp(tokens->token[0], "target_eval_rate"))
            PLANEDEF(int, 0x70) = (int)(atof(tokens->token[1]) * PERCENT);
        else if (!_stricmp(tokens->token[0], "tether_dist") || !_stricmp(tokens->token[0], "tether_dist"))
            PLANEDEF(int, 0x74) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "primary_weap"))
            PLANEDEF(int, 0x78) = FindAmmoDef(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "primary_ammo"))
            PLANEDEF(int, 0x7c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "primary_rate"))
            PLANEDEF(int, 0x80) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "primary_fov"))
            PLANEDEF(int, 0x84) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "primary_range"))
            PLANEDEF(int, 0x88) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "primary_facing"))
            PLANEDEF(int, 0x90) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "primary_pitch"))
            PLANEDEF(int, 0x94) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "primary_flags"))
            PLANE_WEAPONFLAGS(0x8c)
        else if (!_stricmp(tokens->token[0], "secondary_weap"))
            PLANEDEF(int, 0x98) = FindAmmoDef(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "secondary_ammo"))
            PLANEDEF(int, 0x9c) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "secondary_rate"))
            PLANEDEF(int, 0xa0) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "secondary_fov"))
            PLANEDEF(int, 0xa4) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "secondary_range"))
            PLANEDEF(int, 0xa8) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "secondary_facing"))
            PLANEDEF(int, 0xb0) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "secondary_pitch"))
            PLANEDEF(int, 0xb4) = (int)(atof(tokens->token[1]) * DEG2ANGLE);
        else if (!_stricmp(tokens->token[0], "secondary_flags"))
            PLANE_WEAPONFLAGS(0xac)
        else if (!_stricmp(tokens->token[0], "min_chase_dist"))
            PLANEDEF(int, 0xb8) = (int)(atof(tokens->token[1]) * 65536.0);
        else if (!_stricmp(tokens->token[0], "max_chase_dist"))
            PLANEDEF(int, 0xbc) = (int)(atof(tokens->token[1]) * 65536.0);
        else if (!_stricmp(tokens->token[0], "hunt_flags")) {
            int i;
            PLANEDEF(int, 0xc0) = 0;
            for (i = 1; i < tokens->count; i++) {
                if (!_stricmp(tokens->token[i], "MAINTAIN_SPEED"))
                    PLANEDEF(int, 0xc0) |= 1;
            }
        } else if (!_stricmp(tokens->token[0], "hunt_limit"))
            PLANEDEF(int, 0xc4) = (int)(atof(tokens->token[1]) * FRAMES);
        else if (!_stricmp(tokens->token[0], "patrol_climb"))
            PLANEDEF(int, 0xd0) = (int)((atof(tokens->token[1]) * CLIMB) * 65536.0);
        else if (!_stricmp(tokens->token[0], "patrol_speed"))
            PLANEDEF(int, 0xc8) = (int)(((atof(tokens->token[1]) * 1000.0) * KMH) * 65536.0);
        else if (!_stricmp(tokens->token[0], "patrol_altitude"))
            PLANEDEF(int, 0xcc) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "combat_climb"))
            PLANEDEF(int, 0xdc) = (int)((atof(tokens->token[1]) * CLIMB) * 65536.0);
        else if (!_stricmp(tokens->token[0], "combat_speed"))
            PLANEDEF(int, 0xd4) = (int)(((atof(tokens->token[1]) * 1000.0) * KMH) * 65536.0);
        else if (!_stricmp(tokens->token[0], "combat_altitude"))
            PLANEDEF(int, 0xd8) = atoi(tokens->token[1]) << 16;
        else if (!_stricmp(tokens->token[0], "flight_skill") || !_stricmp(tokens->token[0], "drive_skill")) {
            PLANEDEF(int, 0x20) = atoi(tokens->token[1]);
            if (PLANEDEF(int, 0x20) > 4)
                PLANEDEF(int, 0x20) = 4;
        } else if (!_stricmp(tokens->token[0], "turn_rate"))
            PLANEDEF(int, 0xe0) = atoi(tokens->token[1]) * 0xb60b60 / 62;
        else if (!_stricmp(tokens->token[0], "accel_time"))
            PLANEDEF(int, 0xe4) = atoi(tokens->token[1]) * 62;
        else if (!_stricmp(tokens->token[0], "use_waypoint_z"))
            PLANEDEF(int, 0x38) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "min_agl"))
            PLANEDEF(int, 0xe8) = (int)(atof(tokens->token[1]) * 65536.0);
        else if (!_stricmp(tokens->token[0], "min_speed"))
            PLANEDEF(int, 0xec) = (int)(((atof(tokens->token[1]) * 1000.0) * KMH) * 65536.0);
        else if (!_stricmp(tokens->token[0], "radio_distance"))
            PLANEDEF(int, 0xf0) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "radio_delay"))
            PLANEDEF(int, 0xf4) = atoi(tokens->token[1]);
        else if (!_stricmp(tokens->token[0], "subtype")) {
            if (!_stricmp(tokens->token[1], "STD"))
                PLANEDEF(int, 0x14) = 0;
            else if (!_stricmp(tokens->token[1], "PLANE"))
                PLANEDEF(int, 0x14) = 2;
        } else if (!_stricmp(tokens->token[0], "alert")) {
            if (!_stricmp(tokens->token[1], "GREEN"))
                PLANEDEF(int, 0x24) = 0;
            else if (!_stricmp(tokens->token[1], "YELLOW"))
                PLANEDEF(int, 0x24) = 1;
            else if (!_stricmp(tokens->token[1], "RED"))
                PLANEDEF(int, 0x24) = 2;
        } else if (!_stricmp(tokens->token[0], "EVADE_FLAGS"))
            PLANE_EVADEFLAGS(0x60)
        else if (!_stricmp(tokens->token[0], "COMBAT_FLAGS"))
            PLANE_COMBATFLAGS(0x64)
        break;
    }
    return 0;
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
