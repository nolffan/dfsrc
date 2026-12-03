// polytrnmp.cpp -- the maps of the polygon terrain: the height map, the
// sectors of the map, the tile data of a multiplayer map (c4mapicn.pcx),
// the settings polytrn_*.
// Reconstructed for dfsrc from dfbhd.exe (0x53fa40..0x542300).

#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "terrain.h"
#include "render1.h"

// A sector of the map (0x0c bytes).
struct SECTOR {
    int x;                                      // +0x00, the corner (16.16)
    int y;                                      // +0x04, the corner (16.16, negated)
    int unknown08;
};

// The sectors of a multiplayer map as the server sends them: a header and
// the sectors.
struct SECTORDATA {
    int magic;                                  // +0x00, '0lit'
    unsigned int count;                         // +0x04
    int size;                                   // +0x08
    int unknown0c;
    SECTOR sectors[1];                          // +0x10
};

extern "C" {
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align);  // 0x563930
int InSector(int x, int y, int r);
int TileFlagsAt(int x, int y);
int GroundZ(int x, int y);
void MapPointRotated(D3DXVECTOR3 *out, VECTOR *p, float c, float s);
void MapPoint(D3DXVECTOR3 *out, VECTOR *p);
float MapDistance(int d);
}

extern unsigned short *g_HeightMap;                          // 0xe722d0
extern unsigned char *g_DepthMips[10];                       // 0xe70f38 (polytrn2.cpp)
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
extern float g_e75238;                                     // 0xe75238
extern int g_MapCX;                                          // 0xe6f31c
extern int g_MapCY;                                          // 0xe6f320
extern float g_MapCos;                                       // 0xe75224
extern float g_MapSin;                                       // 0xe6f2fc

extern "C" {
int TerrainSight(VECTOR *a, VECTOR *b, VECTOR *hit);         // 0x53fcd0
int TerrainRayMarch(VECTOR *a, VECTOR *b, VECTOR *hit);      // 0x5400a0
int GroundHeight(int x, int y);                              // 0x5409a0
}
extern VECTOR g_TerrainStep;                                 // 0xe75ea0
extern unsigned char *g_ShadeMap;                            // 0xe70f44

// 0x53fa50: the ray from a to b against the terrain; the point of a hit is
// then moved onto the ground (8 steps back, 8 steps on, 8 halved steps).
extern "C" int TerrainRayHit(VECTOR *a, VECTOR *b, VECTOR *hit)
{
    int x, y, z;
    int n;
    int r;
    VECTOR d;

    r = TerrainRayMarch(a, b, hit);
    if (r)
        return r;
    if (!hit)
        return 0;
    d.x = g_TerrainStep.x >> 2;
    d.y = -g_TerrainStep.y >> 2;
    d.z = g_TerrainStep.z >> 2;
    x = hit->x;
    y = hit->y;
    z = hit->z;
    n = 8;
    while (z < GroundHeight(x, y)) {
        x -= d.x;
        y -= d.y;
        z -= d.z;
        if (!n--)
            break;
    }
    n = 8;
    while (z > GroundHeight(x, y)) {
        x += d.x;
        y += d.y;
        z += d.z;
        if (!n--)
            break;
    }
    n = 8;
    do {
        if (z < GroundHeight(x, y)) {
            x -= d.x;
            y -= d.y;
            z -= d.z;
        } else {
            x += d.x;
            y += d.y;
            z += d.z;
        }
        d.x >>= 1;
        d.y >>= 1;
        d.z >>= 1;
    } while (--n);
    hit->x = x;
    hit->y = y;
    hit->z = z;
    return 0;
}

// 0x53fb90: the shade of the ground at (x, y) - (1, 1) (16.16): the high
// bytes of the 64x64 shade map of the block, interpolated.
// near: VC6 folds -(y + 0x100000) (retail: add, then neg) and the
// registers of the first loads differ.
extern "C" int Unknown53fb90(int x, int y)
{
    int bx, by;
    int n;
    int fx, fy;
    int w01, w11, w10, w00;
    int px, py, px1, py1;
    unsigned char *m;

    x -= 0x100000;
    y += 0x100000;
    y = -y;
    bx = (x >> 25) - g_BlockX0;
    by = (y >> 25) - g_BlockY0;
    if (bx & g_BlockXMask)
        bx = ~(bx >> 31);
    if (by & g_BlockYMask)
        by = ~(by >> 31);
    n = g_Blocks[(by & 15) * 16 + (bx & 15)] - 1;
    if (n < 0)
        return 0;
    fx = (x >> 12) & 0xff;
    fy = (y >> 12) & 0xff;
    w01 = (0x100 - fx) * fy;
    w11 = fy * fx;
    w00 = (0x100 - fx) * (0x100 - fy);
    w10 = (0x100 - fy) * fx;
    px = (x >> 20) & 0x1f;
    py = (y >> 20) & 0x1f;
    if (n & 1)
        py += 0x20;
    if (n & 2)
        px += 0x20;
    m = g_ShadeMap;
    px1 = (px + 1) & 0x3f;
    py1 = (py + 1) & 0x3f;
    return (m[((py << 6) + px1) * 2 + 1] * w10 + m[((py1 << 6) + px1) * 2 + 1] * w11
        + m[((py << 6) + px) * 2 + 1] * w00 + m[((py1 << 6) + px) * 2 + 1] * w01) >> 1;
}

extern QUARTER g_Quarters[4];                                // 0xe72044

// The next block of the height map on the way of the ray (TerrainSight,
// TerrainRayMarch).
#define NEXTBLOCK() \
    { \
        bx = bx + fx & 0xfe000000; \
        by = by + fy & 0xfe000000; \
        i = (bx >> 25) - g_BlockX0; \
        j = (by >> 25) - g_BlockY0; \
        if (i & g_BlockXMask) \
            i = ~(i >> 31); \
        if (j & g_BlockYMask) \
            j = ~(j >> 31); \
        cur = blk[g_Blocks[(j & 15) * 16 + (i & 15)]]; \
        fx &= 0x1ffffff; \
        fy &= 0x1ffffff; \
    }

// 0x53fcd0: the line of sight from a to b over the terrain, in steps of
// four texels against the lowest heights of level 1 of g_DepthMips: 1 when it is
// clear, else 0 (the point and the step in hit and g_TerrainStep). A short
// line tests only the ground at a and at b.
// Retail bug: the y of the point of the hit is -0x10000 - y, not
// 0x10000 - y (docs/RETAIL_BUGS.md).
// near: the registers and the place of the start values.
int TerrainSight(VECTOR *a, VECTOR *b, VECTOR *hit)
{
    unsigned short *blk[5];
    int ax, ay, az;
    int dx, dy, dz;
    int adx, ady;
    int k;
    int sx, sy, sz;
    int t;
    int bx, by;
    int fx, fy;
    int cz;
    unsigned short *cur;
    int i, j;

    ay = 0x10000 - a->y;
    az = a->z;
    ax = a->x + 0x10000;
    dx = b->x + 0x10000 - ax;
    dz = b->z - az;
    dy = 0x10000 - b->y - ay;
    adx = abs(dx);
    ady = abs(dy);
    if (adx < 0x20000 && ady < 0x20000) {
        if (GroundZ(a->x, a->y) > a->z) {
            if (hit)
                *hit = *a;
            return 0;
        }
        if (GroundZ(b->x, b->y) > b->z) {
            if (hit)
                *hit = *a;
            return 0;
        }
        return 1;
    }
    if (adx > ady)
        k = FixedDiv(0x40000, adx);
    else
        k = FixedDiv(0x40000, ady);
    sx = FixedMul(dx, k);
    sy = FixedMul(dy, k);
    sz = FixedMul(dz, k);
    bx = ax;
    by = ay;
    cz = az;
    t = 0x10000;
    if (!g_DepthMips[1])
        return 0;
    blk[0] = 0;
    blk[1] = (unsigned short *)g_DepthMips[1];
    blk[2] = (unsigned short *)(g_DepthMips[1] + 0x10000);
    blk[3] = (unsigned short *)(g_DepthMips[1] + 0x100);
    blk[4] = (unsigned short *)(g_DepthMips[1] + 0x10100);
    fx = 0;
    fy = 0;
    NEXTBLOCK();
    fx = ax & 0x1ffffff;
    fy = ay & 0x1ffffff;
    for (;;) {
        while (cur) {
            if ((*(unsigned char *)&cur[(fy >> 18 & 0x7f) * 0x100 + (fx >> 18 & 0x7f)] << 15) >= cz)
                goto blocked;
            fx += sx;
            fy += sy;
            cz += sz;
            t -= k;
            if (t <= 0)
                return 1;
            if ((fy | fx) & 0xfe000000)
                NEXTBLOCK();
        }
        if (cz <= 0)
            goto blocked;
        fx += sx;
        fy += sy;
        cz += sz;
        t -= k;
        if (t <= 0)
            return 1;
        if ((fy | fx) & 0xfe000000)
            NEXTBLOCK();
    }
blocked:
    if (hit) {
        hit->x = bx - 0x10000 + fx;
        hit->z = cz;
        hit->y = -0x10000 - fy - by;
        g_TerrainStep.x = sx;
        g_TerrainStep.y = sy;
        g_TerrainStep.z = sz;
    }
    return 0;
}

// 0x5400a0: the ray from a to b against the terrain, in steps of at most
// one texel: 1 when it does not reach b, else 0 (the point of the hit and
// the step in hit and g_TerrainStep). A short ray tests only the ground at
// a: 1 when both ends are on one side of it.
// near: the registers and the place of the start values.
int TerrainRayMarch(VECTOR *a, VECTOR *b, VECTOR *hit)
{
    unsigned short *blk[5];
    int ax, ay, az;
    int dx, dy, dz;
    int adx, ady;
    int k;
    int sx, sy, sz;
    int t;
    int bx, by;
    int fx, fy;
    int cz;
    unsigned short *cur;
    int h;
    int i, j;

    ax = a->x + 0x8000;
    ay = 0x8000 - a->y;
    az = a->z;
    dx = b->x + 0x8000 - ax;
    dy = 0x8000 - b->y - ay;
    dz = b->z - az;
    adx = abs(dx);
    ady = abs(dy);
    if (adx ? adx < 0x1000 && ady < 0x1000 : !ady || ady < 0x1000) {
        h = GroundZ(a->x, a->y);
        if (hit) {
            hit->x = a->x;
            hit->y = a->y;
            hit->z = h;
        }
        if (h < a->z && h < b->z)
            return 1;
        if (h > a->z && h > b->z)
            return 1;
        return 0;
    }
    bx = ax;
    by = ay;
    cz = az;
    if (adx > ady)
        k = FixedDiv(0x10000, adx);
    else
        k = FixedDiv(0x10000, ady);
    sx = FixedMul(dx, k);
    sy = FixedMul(dy, k);
    sz = FixedMul(dz, k);
    t = 0x10000;
    if (!g_HeightMap)
        return 0;
    blk[0] = 0;
    blk[1] = g_HeightMap;
    blk[2] = (unsigned short *)((char *)g_HeightMap + 0x100000);
    blk[3] = (unsigned short *)((char *)g_HeightMap + 0x400);
    blk[4] = (unsigned short *)((char *)g_HeightMap + 0x100400);
    fx = 0;
    fy = 0;
    NEXTBLOCK();
    fx = ax & 0x1ffffff;
    fy = ay & 0x1ffffff;
    for (;;) {
        while (!cur) {
            if (cz <= 0) {
                if (hit) {
                    hit->x = bx - 0x8000 + fx;
                    hit->z = cz;
                    hit->y = 0x8000 - fy - by;
                    g_TerrainStep.x = sx;
                    g_TerrainStep.y = sy;
                    g_TerrainStep.z = sz;
                }
                return 0;
            }
            fx += sx;
            fy += sy;
            cz += sz;
            t -= k;
            if (t <= 0)
                return 1;
            if ((fy | fx) & 0xfe000000)
                NEXTBLOCK();
        }
        if ((cur[(fy >> 16 & 0x1ff) * 0x400 + (fx >> 16 & 0x1ff)] << 8) >= cz) {
            h = GroundHeight(bx - 0x8000 + fx, 0x8000 - fy - by);
            if (h >= cz) {
                if (hit) {
                    hit->x = bx - 0x8000 + fx;
                    hit->y = 0x8000 - fy - by;
                    hit->z = cz;
                    g_TerrainStep.x = sx;
                    g_TerrainStep.y = sy;
                    g_TerrainStep.z = sz;
                }
                return 0;
            }
        }
        fx += sx;
        fy += sy;
        cz += sz;
        t -= k;
        if (t <= 0)
            return 1;
        if ((fy | fx) & 0xfe000000)
            NEXTBLOCK();
    }
}

// 0x5404c0: the slope of the ground at (x, y): the differences of the
// heights on both sides in x and in y.
extern "C" void GroundSlope(int x, int y, int *dx, int *dy)
{
    int bx;
    int by;
    int ny;
    int n;
    int px;
    int py;
    QUARTER *q;
    int maskx, basex;
    int masky, basey;
    int row;
    int up, down, left, right;

    bx = (x >> 25) - g_BlockX0;
    ny = -y;
    by = (ny >> 25) - g_BlockY0;
    if (bx & g_BlockXMask)
        bx = ~(bx >> 31);
    if (by & g_BlockYMask)
        by = ~(by >> 31);
    n = g_Blocks[(by & 15) * 16 + (bx & 15)] - 1;
    if (n < 0)
        return;
    px = (x >> 16) & 0x1ff;
    py = (ny >> 16) & 0x1ff;
    if (n & 1)
        py += 0x200;
    if (n & 2)
        px += 0x200;
    *dy = 0;
    *dx = 0;
    if (px < 0x200) {
        if (py < 0x200)
            q = &g_Quarters[0];
        else
            q = &g_Quarters[2];
    } else {
        if (py < 0x200)
            q = &g_Quarters[1];
        else
            q = &g_Quarters[3];
    }
    if (q->wrapx) {
        maskx = 0x1ff;
        basex = px & 0x200;
    } else {
        maskx = 0x3ff;
        basex = 0;
    }
    if (q->wrapy) {
        masky = 0x1ff;
        basey = py & 0x200;
    } else {
        masky = 0x3ff;
        basey = 0;
    }
    up = g_HeightMap[((((py - 1) & masky) + basey) << 10) + px];
    down = g_HeightMap[((((py + 1) & masky) + basey) << 10) + px];
    row = py << 10;
    left = g_HeightMap[((px - 1) & maskx) + row + basex];
    right = g_HeightMap[((px + 1) & maskx) + row + basex];
    *dx = right - left;
    *dy = down - up;
}

// 0x540650: the circle (x, y, r) touches a sector (0x100000 square).
int InSector(int x, int y, int r)
{
    int i;
    int sx, sy;

    for (i = 0; i < g_NumSectors; i++) {
        sy = -g_Sectors[i].y;
        sx = g_Sectors[i].x;
        if (sx <= x + r && sy <= y + r && sx + 0x100000 >= x - r
            && sy + 0x100000 >= y - r)
            return 1;
    }
    return 0;
}

extern void *g_TerrainE75330;                                // 0xe75330, the tile types
extern int g_TileTypeShift;                                  // 0xe8ef10
extern int g_TileTypePitch;                                  // 0xe8ef28
extern char g_TileTsd[];                                     // 0xe73108

// 0x5406c0: the type of the ground at (x, y): the type of a sector, else
// that of the tile of the map of 16 blocks (1 without a map, 7 outside the
// blocks).
extern "C" int TerrainTypeAt(int x, int y)
{
    unsigned char *types = (unsigned char *)g_TerrainE75330;
    int bx;
    int by;
    int ny;
    int n;
    int px;
    int py;
    int shift;
    int t;
    int i;
    int sx, sy;
    SECTOR *s;

    if (!types)
        return 1;
    bx = (x >> 25) - g_BlockX0;
    ny = -y;
    by = (ny >> 25) - g_BlockY0;
    if (bx & g_BlockXMask)
        bx = ~(bx >> 31);
    if (by & g_BlockYMask)
        by = ~(by >> 31);
    n = g_Blocks[(by & 15) * 16 + (bx & 15)] - 1;
    if (n < 0)
        return 7;
    px = (x >> 16) & 0x1ff;
    py = (ny >> 16) & 0x1ff;
    if (n & 1)
        py += 0x200;
    if (n & 2)
        px += 0x200;
    shift = 10 - g_TileTypeShift;
    t = types[(py >> shift) * g_TileTypePitch + (px >> shift)];
    for (i = 0; i < g_NumSectors; i++) {
        s = &g_Sectors[i];
        sy = -s->y;
        sx = s->x;
        if (sx <= x && sy <= y && sx + 0x100000 >= x && sy + 0x100000 >= y)
            return (unsigned char)g_TileTsd[(unsigned char)s->unknown08];
    }
    return t;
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

// 0x5409a0: the height of the ground at (x, y) (16.16), interpolated
// between the four heights around it (the quarters of the map may wrap at
// their edges).
extern "C" int GroundHeight(int x, int y)
{
    int bx;
    int by;
    int ny;
    int n;
    int fx, fy;
    int w00, w10, w01, w11;
    int px;
    int py;
    QUARTER *q;
    int maskx, basex;
    int masky, basey;
    int h00, h10, h01, h11;

    bx = (x >> 25) - g_BlockX0;
    ny = -y;
    by = (ny >> 25) - g_BlockY0;
    if (bx & g_BlockXMask)
        bx = ~(bx >> 31);
    if (by & g_BlockYMask)
        by = ~(by >> 31);
    n = g_Blocks[(by & 15) * 16 + (bx & 15)] - 1;
    if (n < 0 || !g_HeightMap)
        return 0;
    fx = x & 0xffff;
    fy = ny & 0xffff;
    w00 = FixedMul(0x10000 - fy, 0x10000 - fx);
    w10 = FixedMul(0x10000 - fy, fx);
    w01 = FixedMul(fy, 0x10000 - fx);
    w11 = FixedMul(fy, fx);
    px = (x >> 16) & 0x1ff;
    py = (ny >> 16) & 0x1ff;
    if (n & 1)
        py += 0x200;
    if (n & 2)
        px += 0x200;
    if (px < 0x200) {
        if (py < 0x200)
            q = &g_Quarters[0];
        else
            q = &g_Quarters[2];
    } else {
        if (py < 0x200)
            q = &g_Quarters[1];
        else
            q = &g_Quarters[3];
    }
    if (q->wrapx) {
        maskx = 0x1ff;
        basex = px & 0x200;
    } else {
        maskx = 0x3ff;
        basex = 0;
    }
    if (q->wrapy) {
        masky = 0x1ff;
        basey = py & 0x200;
    } else {
        masky = 0x3ff;
        basey = 0;
    }
    h00 = g_HeightMap[(py << 10) + px] << 8;
    h10 = g_HeightMap[(py << 10) + ((px + 1) & maskx) + basex] << 8;
    h01 = g_HeightMap[((((py + 1) & masky) + basey) << 10) + px] << 8;
    h11 = g_HeightMap[((((py + 1) & masky) + basey) << 10) + ((px + 1) & maskx) + basex] << 8;
    return FixedMul(h00, w00) + FixedMul(h10, w10) + FixedMul(h01, w01) + FixedMul(h11, w11);
}

// 0x540bb0: the height of the ground at (x, y) (16.16) of the whole height
// map, interpolated between its four corners (__asm).
#pragma warning(disable: 4035)
extern "C" int GroundZSmooth(int x, int y)
{
    unsigned short *map = g_HeightMap;
    int h[4];

    if (!map)
        return 0;
    __asm {
        mov ecx, x
        mov edx, y
        shr ecx, 16
        shr edx, 16
        and ecx, 0x3ff
        and edx, 0x3ff
        shl edx, 10
        mov esi, map
        mov eax, ecx
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[0], ebx
        mov eax, ecx
        inc eax
        and eax, 0x3ff
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[4], ebx
        add edx, 0x400
        and edx, 0xffc00
        mov eax, ecx
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[8], ebx
        mov eax, ecx
        inc eax
        and eax, 0x3ff
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[12], ebx
        mov ebx, x
        mov ecx, y
        and ebx, 0xffff
        and ecx, 0xffff
        mov esi, h[0]
        mov eax, h[8]
        sub eax, esi
        imul ecx
        add esi, esi
        shrd eax, edx, 15
        add esi, eax
        mov edi, h[4]
        mov eax, h[12]
        sub eax, edi
        imul ecx
        add edi, edi
        shrd eax, edx, 15
        add eax, edi
        sub eax, esi
        imul ebx
        shrd eax, edx, 16
        add eax, esi
        shl eax, 7
    }
}
#pragma warning(default: 4035)

extern SECTORDATA *g_SectorData;                             // 0xe6f274

// 0x5415a0: the message of the sectors from the sector *next on: the
// header first (its number is then -1), then as many sectors as fit.
// Returns 1 when there is nothing more to send.
// near: retail puts the block of the failure after the tests, copies the
// header through another register and gives add -4.
extern "C" int BuildSectorMsg(char *buf, unsigned int size, short *next, int *len)
{
    short i;
    char *p;

    if (!g_SectorData || (i = *next) < 0 || i >= g_NumSectors) {
        if (len)
            *len = 0;
        return 1;
    }
    size -= 4;
    p = buf + 4;
    if (i == 0 && size >= 16) {
        ((int *)p)[0] = g_SectorData->magic;
        ((int *)p)[1] = g_SectorData->count;
        ((int *)p)[2] = g_SectorData->size;
        ((int *)p)[3] = g_SectorData->unknown0c;
        p += 16;
        size -= 16;
        *(short *)buf = -1;
    } else
        *(short *)buf = i;
    while (size >= 12 && i < g_NumSectors) {
        *(SECTOR *)p = g_Sectors[i];
        p += 12;
        size -= 12;
        i++;
    }
    ((short *)buf)[1] = i;
    *next = i;
    if (len)
        *len = p - buf;
    return 0;
}

// 0x541690: the sectors of a message of BuildSectorMsg.
extern "C" int ReadSectorMsg(char *msg)
{
    char *p = msg + 4;
    int i;
    int size;

    if (*(short *)msg == -1) {
        if (*(int *)p != 0x74696c30)
            return 1;
        size = ((int *)p)[1] * sizeof(SECTOR) + 16;
        g_SectorData = (SECTORDATA *)fmem_AllocAlign(size, 0x10, 0, "PolyTrn MP TileData", 0xa100);
        g_SectorData->magic = 0x74696c30;
        g_SectorData->count = ((int *)p)[1];
        g_SectorData->size = size;
        g_SectorData->unknown0c = 0;
        g_Sectors = g_SectorData->sectors;
        g_NumSectors = 0;
        i = 0;
        p += 16;
    } else
        i = *(short *)msg;
    if (!g_SectorData)
        return 1;
    if ((unsigned int)((short *)msg)[1] > g_SectorData->count)
        return 1;
    for (; i < ((short *)msg)[1]; i++) {
        g_Sectors[i] = *(SECTOR *)p;
        g_NumSectors++;
        p += 12;
    }
    return 0;
}

extern unsigned short *g_TerrainE75e54;                      // 0xe75e54, a second height map

// The height (16.16) of a 1024x1024 height map at (x, y), interpolated
// between its four corners (__asm; the result is in eax).
#pragma warning(disable: 4035)
inline int SmoothHeight(unsigned short *map, int x, int y)
{
    int h[4];

    __asm {
        mov ecx, x
        mov edx, y
        shr ecx, 16
        shr edx, 16
        and ecx, 0x3ff
        and edx, 0x3ff
        shl edx, 10
        mov esi, map
        mov eax, ecx
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[0], ebx
        mov eax, ecx
        inc eax
        and eax, 0x3ff
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[4], ebx
        add edx, 0x400
        and edx, 0xffc00
        mov eax, ecx
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[8], ebx
        mov eax, ecx
        inc eax
        and eax, 0x3ff
        add eax, edx
        movzx ebx, word ptr [esi+eax*2]
        mov h[12], ebx
        mov ebx, x
        mov ecx, y
        and ebx, 0xffff
        and ecx, 0xffff
        mov esi, h[0]
        mov eax, h[8]
        sub eax, esi
        imul ecx
        add esi, esi
        shrd eax, edx, 15
        add esi, eax
        mov edi, h[4]
        mov eax, h[12]
        sub eax, edi
        imul ecx
        add edi, edi
        shrd eax, edx, 15
        add eax, edi
        sub eax, esi
        imul ebx
        shrd eax, edx, 16
        add eax, esi
        shl eax, 7
    }
}
#pragma warning(default: 4035)

// 0x540c80: the depth of the point (x, y, z) under the second height map
// (16.16 / 8, 0 to 1.0).
// near: the registers of x and -y (as GroundZ).
extern "C" int DepthAt(int x, int y, int z)
{
    int bx;
    int by;
    int ny;
    int n;
    int px;
    int py;
    int d;
    unsigned short *map;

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
    px = x & 0x1ffffff;
    py = ny & 0x1ffffff;
    if (n & 1)
        py += 0x2000000;
    if (n & 2)
        px += 0x2000000;
    map = g_TerrainE75e54;
    d = (SmoothHeight(map, px, py) - z) >> 3;
    if (d < 0)
        return 0;
    if (d > 0x10000)
        d = 0x10000;
    return d;
}

// 0x540de0: a point of the world on the map, turned by (c, s).
void MapPointRotated(D3DXVECTOR3 *out, VECTOR *p, float c, float s)
{
    float x = (p->x - g_MapX0) / g_e75238 * (1.0f / 65536.0f);
    float y = (p->y - g_MapY0) / g_e75238 * (-1.0f / 65536.0f);
    float z = p->z / g_e75238 * (1.0f / 65536.0f);

    out->x = x * c + g_MapCX - y * s;
    out->y = g_MapCY + x * s + y * c;
    out->z = z;
}

// 0x540e70: a point of the world on the map, turned as the map is.
// near: the stack slots of x and of a temporary (swapped).
void MapPoint(D3DXVECTOR3 *out, VECTOR *p)
{
    float c;                            // this order of the locals is retail's
    float x, z, y;
    float s = g_MapSin;
    c = g_MapCos;

    x = (p->x - g_MapX0) / g_e75238 * (1.0f / 65536.0f);
    y = (p->y - g_MapY0) / g_e75238 * (-1.0f / 65536.0f);
    z = p->z / g_e75238 * (1.0f / 65536.0f);
    out->x = x * c + g_MapCX - y * s;
    out->y = x * s + y * c + g_MapCY;
    out->z = z;
}

// 0x540f10: a distance of the world on the map.
float MapDistance(int d)
{
    return d / g_e75238 * (1.0f / 65536.0f);
}

extern "C" { int g_EnvLocked; }                              // 0xe8ef38 (tiles.cpp; between polytrn2.cpp's .bss and this file's)
GImage *g_MapIcons;                                          // 0xe8ef3c
extern "C" {
int g_SeaVisible;                                            // 0xe8ef40 (tiles.cpp)
int g_SeaDrawn;                                              // 0xe8ef44
}

// 0x5417a0: the icons of the map (c4mapicn.pcx: frames of 12 lines, the
// alpha of each pixel is its index).
void LoadTerrainMaps(void)
{
    IMAGEFILE img;
    int i;

    InitImage(&img);
    if (!LoadPicture(&img, "c4mapicn.pcx")) {
        for (i = 0; i < img.width * img.height; i++)
            ((DWORD *)img.data)[i] = ((DWORD *)img.data)[i] << 24 | 0xffffff;
        g_MapIcons = new GImage;
        g_MapIcons->CreateFrames(img.data, img.width, img.height, 12, 0x231, 0x200000);
    }
    FreeImage(&img);
}

POLYTRN g_Polytrn;                                           // 0xe8ef48

// 0x541880: moves the cells of the 16x16 map by the shift (columns, then
// rows).
extern "C" int ShiftMapCells(void)
{
    int i, j;

    if (g_Polytrn.left) {
        for (j = 0; j < g_Polytrn.shifty; j++)
            for (i = g_Polytrn.shiftx; i < 16; i++)
                g_Polytrn.cells[j][i] = g_Polytrn.cells[j][i - g_Polytrn.shiftx];
    } else {
        for (j = 0; j < g_Polytrn.shifty; j++)
            for (i = g_Polytrn.shiftx; i < 16; i++)
                g_Polytrn.cells[j][i] = g_Polytrn.cells[j][i - 1];
    }
    if (g_Polytrn.up) {
        for (j = g_Polytrn.shifty; j < 16; j++)
            for (i = 0; i < 16; i++)
                g_Polytrn.cells[j][i] = g_Polytrn.cells[j - g_Polytrn.shifty][i];
    } else {
        for (j = g_Polytrn.shifty; j < 16; j++)
            for (i = 0; i < 16; i++)
                g_Polytrn.cells[j][i] = g_Polytrn.cells[j - 1][i];
    }
    return 0;
}

extern "C" {
void InitSky(void);                                          // 0x4f43e0
int LoadSky(char *trn, char *env, int arg);                  // 0x4f4580
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void FatalError2(char *text);                                // 0x469860
void ResetModelLight(DWORD light);                           // 0x518770 (it has no parameter)
int PolytrnLine(struct TSDLINE *l);                               // 0x541b70
}
extern int g_Unknown9f20b4;                                  // 0x9f20b4
extern int g_ShotFlags;                                      // 0x95b9e8
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_MapPath ((char *)&g_MapHeader + 0x118)             // 0x7157b0
extern SKYINFO g_Sky;                                        // 0xb63320
int g_UnknownE90a08;                                         // 0xe90a08
int g_PolytrnState;                                          // 0xe91910
extern "C" { int g_SeaForced; }                              // 0xe91914 (tiles.cpp)
int g_UnknownE91918;                                         // 0xe91918
int g_PolytrnCount;                                          // 0xe907ec
extern "C" {
int g_TerrainHi;                                             // 0xe907f0 (tiles.cpp)
int g_TerrainLo;                                             // 0xe907f4
int g_TerrainE907f8[0x84];                                   // 0xe907f8
}
int g_Unknowne90a0c;                                         // 0xe90a0c (tiles.cpp, wake.cpp)

// 0x5419b0: loads the polygon terrain of a map: its settings (LoadSky with
// PolytrnLine), the names of its colour and tile files, the checks of the
// sectors.
extern "C" void LoadPolytrn(char *trn, char *env)
{
    InitSky();
    memset(&g_Polytrn, 0, sizeof(g_Polytrn));
    g_Polytrn.unknown1010 = 0x80;
    g_Polytrn.unknown1034 = 0x80;
    g_UnknownE90a08 = 0;
    if (g_Unknown9f20b4 >= 3 || g_ShotFlags || g_UnknownE91918)
        g_Polytrn.unknown1038 = 1;
    else
        g_Polytrn.unknown1038 = 0;
    g_PolytrnState = 0;
    g_PolytrnCount = 0;
    LoadSky(trn, env, (int)PolytrnLine);
    if (g_MapPath[0]) {
        strcpy(g_Polytrn.tga, g_MapPath);
        SetExtension(g_Polytrn.tga, "TGA");
        strcpy(g_Polytrn.tsd, g_MapPath);
        SetExtension(g_Polytrn.tsd, "TSD");
    }
    if (!g_Polytrn.colormap[0])
        FatalError2("!Polytrn Color Map not specified");
    if (!g_Polytrn.detailmap[0])
        FatalError2("!Polytrn Detail Map not specified");
    if (!g_Polytrn.polydata[0])
        FatalError2("!Polytrn PolyData not specified");
    if (g_Polytrn.shifty > 16)
        FatalError2("!Polytrn Sectors exceed 16 lines");
    if (g_Polytrn.shiftx > 16)
        FatalError2("!Polytrn Sector Count exceeds 16");
    if (g_Polytrn.shifty & (g_Polytrn.shifty - 1))
        FatalError2("!Polytrn Sector linecount not power of 2");
    if (g_Polytrn.shiftx & (g_Polytrn.shiftx - 1))
        FatalError2("!Polytrn Sector Count not power of 2");
    if (ShiftMapCells())
        FatalError2("!Polytrn Sector Map error");
    ResetModelLight(g_Sky.unknown250);
}
