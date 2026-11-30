// aiplane.cpp -- the AI of the aircraft ("PLANE": min_speed,
// combat_altitude, patrol_altitude...): the plane definitions (%s.aip),
// the planes of the mission and their flight.
// Reconstructed for dfsrc from dfbhd.exe (0x449870..0x44b6a0).

#include <string.h>
#include "dialog.h"
#include "aiplane.h"

// A position with a constructor (the globals of 0x449870..0x4498a0).
struct PLANEPOS {
    int x, y, z;
    PLANEPOS() {}
    PLANEPOS(int a, int b, int c) { x = a; y = b; z = c; }
};

PLANEPOS g_PlaneInit;
PLANEPOS g_PlaneOffset(-0x12c0000, -0x190000, 0);            // 0x817690
PLANEPOS g_PlaneInit2;

int g_8176d8;                                                // 0x8176d8
int g_8176dc;                                                // 0x8176dc
int g_8176e0;                                                // 0x8176e0
int g_8176e4;                                                // 0x8176e4
int g_8180e8;                                                // 0x8180e8
int g_8180ec;                                                // 0x8180ec
int g_8180f0;                                                // 0x8180f0
int g_8180f4;                                                // 0x8180f4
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

// 0x44b680: the order of two weapons of a plane (by their second field).
int ComparePlaneWeapons(const void *a, const void *b)
{
    return ((int *)a)[1] - ((int *)b)[1];
}
