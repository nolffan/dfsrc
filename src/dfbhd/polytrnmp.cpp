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
void MapPointRotated(D3DXVECTOR3 *out, VECTOR *p, float c, float s);
void MapPoint(D3DXVECTOR3 *out, VECTOR *p);
float MapDistance(int d);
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
extern int g_MapX0;                                          // 0xe71028
extern int g_MapY0;                                          // 0xe7102c
extern float g_MapScale;                                     // 0xe75238
extern int g_MapCX;                                          // 0xe6f31c
extern int g_MapCY;                                          // 0xe6f320
extern float g_MapCos;                                       // 0xe75224
extern float g_MapSin;                                       // 0xe6f2fc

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

// 0x5407f0: the flags of the tile at (x, y) of the map of 16 blocks.
// near: as GroundZ (registers, the order of the first loads).
extern "C" int BlockTileFlags(int x, int y)
{
    unsigned char *flags = g_TileFlags;
    int bx;
    int by;
    int ny;
    int n;
    int px;
    int py;
    int shift;

    if (!flags)
        return 0;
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
    shift = 10 - g_TileFlagsShift;
    return flags[(py >> shift) * g_TileFlagsPitch + (px >> shift)];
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

// 0x540de0: a point of the world on the map, turned by (c, s).
void MapPointRotated(D3DXVECTOR3 *out, VECTOR *p, float c, float s)
{
    float x = (p->x - g_MapX0) / g_MapScale * (1.0f / 65536.0f);
    float y = (p->y - g_MapY0) / g_MapScale * (-1.0f / 65536.0f);
    float z = p->z / g_MapScale * (1.0f / 65536.0f);

    out->x = x * c + g_MapCX - y * s;
    out->y = g_MapCY + x * s + y * c;
    out->z = z;
}

// 0x540e70: a point of the world on the map, turned as the map is.
// near: the stack slots of x and of a temporary (swapped).
void MapPoint(D3DXVECTOR3 *out, VECTOR *p)
{
    float x, y, z;
    float c = g_MapCos;
    float s = g_MapSin;

    x = (p->x - g_MapX0) / g_MapScale * (1.0f / 65536.0f);
    y = (p->y - g_MapY0) / g_MapScale * (-1.0f / 65536.0f);
    z = p->z / g_MapScale * (1.0f / 65536.0f);
    out->x = x * c + g_MapCX - y * s;
    out->y = x * s + y * c + g_MapCY;
    out->z = z;
}

// 0x540f10: a distance of the world on the map.
float MapDistance(int d)
{
    return d / g_MapScale * (1.0f / 65536.0f);
}
