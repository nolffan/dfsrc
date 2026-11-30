// polytrnmp.cpp -- the maps of the polygon terrain: the height map, the
// sectors of the map, the tile data of a multiplayer map (c4mapicn.pcx),
// the settings polytrn_*.
// Reconstructed for dfsrc from dfbhd.exe (0x53fa40..0x542300).

#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "terrain.h"

// A sector of the map (0x0c bytes).
struct SECTOR {
    int x;                                      // +0x00, the corner (16.16)
    int y;                                      // +0x04, the corner (16.16, negated)
    int unknown08;
};

extern "C" {
int InSector(int x, int y, int r);
int TileFlagsAt(int x, int y);
int GroundZ(int x, int y);
}

extern unsigned short *g_HeightMap;                          // 0xe722d0
extern int g_NumSectors;                                     // 0xe722cc
extern SECTOR *g_Sectors;                                    // 0xe6f300
extern unsigned char *g_TileFlags;                           // 0xe71010
extern int g_TileFlagsShift;                                 // 0xe6f2f8
extern int g_TileFlagsPitch;                                 // 0xe722b0
extern int g_BlockX0;                                        // 0xe7521c
extern int g_BlockY0;                                        // 0xe730d8
extern int g_BlockXMask;                                     // 0xe71014
extern int g_BlockYMask;                                     // 0xe75a20
extern int g_Blocks[256];                                    // 0xe75a24

// 0x540650: the circle (x, y, r) touches a sector (0x100000 square).
// near: retail loads the sector pointer inside the loop.
int InSector(int x, int y, int r)
{
    int i;
    SECTOR *s;

    for (i = 0, s = g_Sectors; i < g_NumSectors; i++, s++) {
        if (s->x <= x + r && -s->y <= y + r && s->x + 0x100000 >= x - r
            && -s->y + 0x100000 >= y - r)
            return 1;
    }
    return 0;
}

// 0x5408b0
int TileFlagsAt(int x, int y)
{
    int shift;

    if (!g_TileFlags)
        return 0;
    shift = 10 - g_TileFlagsShift;
    return g_TileFlags[((((-y) >> 16) & 0x3ff) >> shift) * g_TileFlagsPitch
        + (((x >> 16) & 0x3ff) >> shift)];
}

// 0x540900: the height of the ground at (x, y) (16.16).
// near: registers and the order of the first loads.
int GroundZ(int x, int y)
{
    int bx;
    int by;
    int ny;
    int n;
    int px;
    int py;

    bx = (x >> 25) - g_BlockX0;
    ny = -y;
    by = (ny >> 25) - g_BlockY0;
    if (bx & g_BlockXMask)
        bx = ~(bx >> 31);
    if (by & g_BlockYMask)
        by = ~(by >> 31);
    n = g_Blocks[(by & 15) * 16 + (bx & 15)] - 1;
    if (n < 0)
        return 0;
    px = (x >> 16) & 0x1ff;
    py = (ny >> 16) & 0x1ff;
    if (n & 1)
        py += 0x200;
    if (n & 2)
        px += 0x200;
    return g_HeightMap[(py << 10) + px] << 8;
}
