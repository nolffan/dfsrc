// polytrn2.cpp -- the polygon terrain: its textures (the colour map, the
// mips, the shadow, the foliage and character maps, the depth), its
// buffers and render targets, its draw.
// Reconstructed for dfsrc from dfbhd.exe (0x5397f0..0x53fa40).

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "render1.h"
#include "terrain.h"

// A render target of a tile of the terrain (0x18 bytes).
struct TERRAINTARGET {
    int level;                                  // +0x00, the size is 0x400 >> level
    int key;                                    // +0x04, the tile (x << 16 | y), -1: free
    int ox;                                     // +0x08
    int oy;                                     // +0x0c
    int unknown10;                              // +0x10
    GTarget *target;                            // +0x14
};

extern "C" {
void InvalidateTargets(int *lo, int *hi);
void AddCrater(int kind, int x, int y, int w, int h);
void SetTerrainDetail(float detail, int a, int b, int c);
void SetTerrainColor(unsigned int c);
void Unknown53f6e0(void);
void ResetTerrainTargets(void);
void TerrainFn53f720(int a);
void TerrainFn53f750(int *a, int *b);
void TerrainFn53f790(int a);
unsigned int TerrainColorAt(int x, int y);
unsigned int TerrainLightAt(int x, int y);
void AddWeaponCrater(int x, int y, int kind);
void AddSizedCrater(int x, int y, int kind, int size);
void InvalidateTargets2(int *lo, int *hi);
}


GTexture *g_TerrainTex[4];                                   // 0xe722bc
unsigned short *g_HeightMap;                                 // 0xe722d0
GTexture *g_TerrainTex2;                                     // 0xe7523c
int g_TargetSize;                                            // 0xe752fc
TERRAINTARGET g_TerrainTargets[72];                          // 0xe75340
GTexture *g_TerrainTex3;                                     // 0xe7533c
GTarget *g_TerrainTarget;                                    // 0xe6f308
int g_TerrainTargetSize;                                     // 0xe89efc

// The map of the terrain (polytrnmp.cpp uses them).
float g_MapSin;                                              // 0xe6f2fc
int g_MapCX;                                                 // 0xe6f31c
int g_MapCY;                                                 // 0xe6f320
int g_MapY0;                                                 // 0xe7102c
float g_MapCos;                                              // 0xe75224
float g_e75238;                                              // 0xe75238
VECTOR g_TerrainStep;                                        // 0xe75ea0
int g_TileTypeShift;                                         // 0xe8ef10
int g_TileTypePitch;                                         // 0xe8ef28
// A colour that nothing reads; its initialiser is the third of the file's
// constructor table (0x539810).
GColor g_TerrainColor0(0xffff0000);                          // 0xe6d9e8

// A node of the quad tree of the terrain.
struct QUADNODE {
    int unknown00;
    int leaf;                                   // +0x04
    int id;                                     // +0x08
    int ox;                                     // +0x0c
    int oy;                                     // +0x10
    int unknown14;
    float x0, y0, z0;                           // +0x18, the bounds in the block
    float x1, y1, z1;                           // +0x24
    float cx;                                   // +0x30, the centre of the bounds
    float height;                               // +0x34, the y of the centre
    float cz;                                   // +0x38
    float radius;                               // +0x3c, of the sphere around the bounds
    QUADNODE *child[4];                         // +0x40
    QUADNODE(int size, int min, int x, int y);                   // 0x539860
    QUADNODE(int size, int x, int y);                            // 0x539a70
    ~QUADNODE();
    int Behind(float *plane, float *m);                          // 0x53a020
    void Collect();                                              // 0x53a330
    void Draw(TERRAINVIEW *v, char lods, char bounds);           // 0x53a530
};

typedef int (*SELECTFN)(GTarget *t, CColor color, float z);

extern "C" void SetDetailAngle(float a);

int g_QuadSize;                                              // 0xe89ed0, the size of the root
int g_QuadMin;                                               // 0xe6f314, the size of the tiles
int g_QuadDepth;                                             // 0xe75e4c, the deepest level
int g_QuadLevel;                                             // 0xe89f00, the level that is made
unsigned char *g_QuadHeights[16];                            // 0xe6f278, for each level: the lowest and highest height of each node

// The four children of a node (s: their size).
#define QUAD_SPLIT(s, x, y)                                 \
    {                                                       \
        s = unknown14 >> 1;                                 \
        g_QuadLevel++;                                      \
        child[0] = new QUADNODE(s, x, y);                   \
        child[1] = new QUADNODE(s, x + s, y);               \
        child[2] = new QUADNODE(s, x, y + s);               \
        child[3] = new QUADNODE(s, x + s, y + s);           \
        g_QuadLevel--;                                      \
    }

// 0x539860: the root of the quad tree of a block of size x size; the
// leaves are the tiles of size min.
// near: the FPU schedule (retail keeps x0 and z0 on the FPU stack and has
// one more local).
QUADNODE::QUADNODE(int size, int min, int x, int y)
{
    float dx, dy, dz;

    g_QuadSize = size;
    g_QuadMin = min;
    g_QuadDepth = 0;
    g_QuadLevel = 1;
    SetDetailAngle(90.0f);
    memset(this, 0, sizeof(QUADNODE));
    id = 0;
    ox = x;
    oy = y;
    unknown14 = size;
    x0 = (float)x;
    y0 = g_QuadHeights[id][0] * 0.5f;
    z0 = (float)y;
    x1 = (float)(x + size);
    y1 = g_QuadHeights[id][1] * 0.5f;
    z1 = (float)(y + size);
    cx = (x0 + x1) * 0.5f;
    height = (y0 + y1) * 0.5f;
    cz = (z0 + z1) * 0.5f;
    dx = cx - x0;
    dy = height - y0;
    dz = cz - z0;
    radius = (float)sqrt(dx * dx + dy * dy + dz * dz);
    size >>= 1;
    child[0] = new QUADNODE(size, x, y);
    child[1] = new QUADNODE(size, x + size, y);
    child[2] = new QUADNODE(size, x, y + size);
    child[3] = new QUADNODE(size, x + size, y + size);
}

// 0x539a70: a node of the level g_QuadLevel; it is split until its size is
// half the size of a tile.
// near: as the root (the FPU schedule; the order of the first stores).
QUADNODE::QUADNODE(int size, int x, int y)
{
    unsigned char *h;
    int i;
    int s;
    float dx, dy, dz;

    memset(this, 0, sizeof(QUADNODE));
    oy = y;
    unknown14 = size;
    ox = x;
    id = g_QuadLevel;
    i = (g_QuadSize / size) * (x / size) + y / size;
    x0 = (float)(x & 0x1ff);
    h = g_QuadHeights[id] + i * 2;
    y0 = h[0] * 0.5f;
    z0 = (float)(y & 0x1ff);
    x1 = size + x0;
    y1 = h[1] * 0.5f;
    z1 = size + z0;
    cx = (x0 + x1) * 0.5f;
    height = (y0 + y1) * 0.5f;
    cz = (z0 + z1) * 0.5f;
    dx = cx - x0;
    dy = height - y0;
    dz = cz - z0;
    radius = (float)sqrt(dx * dx + dy * dy + dz * dz);
    if (g_QuadLevel > g_QuadDepth)
        g_QuadDepth = g_QuadLevel;
    if (unknown14 > g_QuadMin)
        QUAD_SPLIT(s, x, y)
    else {
        unknown00 = 1;
        if (unknown14 == g_QuadMin)
            QUAD_SPLIT(s, x, y)
        else if (unknown14 == g_QuadMin >> 1)
            QUAD_SPLIT(s, x, y)
        else
            leaf = 1;
    }
}

// 0x539ec0 (ResetTerrainMaps 0x53f5e0 calls it: not inline)
#pragma auto_inline(off)
QUADNODE::~QUADNODE()
{
    delete child[0];
    delete child[1];
    delete child[2];
    delete child[3];
}
#pragma auto_inline(on)

float g_DetailAngle = 45.0f;                                 // 0x652bc8
float g_DetailAngle2 = 36.0f;                                // 0x652bcc
extern "C" {
float g_652bd0 = 1.0f;                                       // 0x652bd0
float g_TerrainDetail2 = 1.0f;                               // 0x652bd4
int g_TerrainA8 = 1;                                         // 0x652bd8
int g_TerrainAc = 2;                                         // 0x652bdc
int g_TerrainB0 = 1;                                         // 0x652be0
int g_TerrainStreams = 1;                                    // 0x652be4, the device can use the streams
int g_TerrainPShaders = 1;                                   // 0x652be8, the device has pixel shaders
float g_TerrainFar = 2000.0f;                                // 0x652bec
}
float g_DetailRot1[4];                                       // 0xe75320
float g_DetailRot2[4];                                       // 0xe6d940
float g_DetailRot3[4];                                       // 0xe75310
float g_DetailRot4[4];                                       // 0xe75208

// 0x539f30: the rotations of the texture coordinates of the two detail
// layers (the angle in degrees).
#ifdef DFSRC_MODERN
#include "display.h"
extern D3DVIEWPORT8 g_Viewport3D;                            // 0xbea6e0 (texcache.cpp)
#endif
extern "C" void SetDetailAngle(float a)
{
    double c;

    g_DetailRot1[1] = 0;
    g_DetailRot1[3] = 0;
    g_DetailRot2[1] = 0;
    g_DetailRot2[3] = 0;
#ifdef DFSRC_MODERN
    /* Hor+ (display.cpp): the side planes of the tiles are those of the
     * wider view; with the 4:3 angle of retail the tiles at the sides of a
     * wide screen are not drawn (issue 3). The vertical planes stay. */
    g_DetailAngle = (float)(atan(tan(a * 0.5 * 0.01745327777777778)
                                 * display_Aspect((float)g_Viewport3D.Width,
                                                  (float)g_Viewport3D.Height))
                            / 0.01745327777777778);
#else
    g_DetailAngle = a * 0.5f;
#endif
    g_DetailRot3[0] = 0;
    g_DetailRot3[3] = 0;
    g_DetailRot4[0] = 0;
    g_DetailRot4[3] = 0;
    g_DetailAngle2 = 0.5f * (a * 0.8333333f);
    c = cos(g_DetailAngle * 0.01745327777777778);
    g_DetailRot1[0] = (float)c;
    g_DetailRot1[2] = (float)sin(g_DetailAngle * 0.01745327777777778);
    g_DetailRot2[0] = (float)-c;
    g_DetailRot2[2] = g_DetailRot1[2];
    c = cos(g_DetailAngle2 * 0.01745327777777778);
    g_DetailRot3[1] = (float)c;
    g_DetailRot3[2] = (float)sin(g_DetailAngle2 * 0.01745327777777778);
    g_DetailRot4[1] = (float)-c;
    g_DetailRot4[2] = g_DetailRot3[2];
}

extern GTexture *g_StageTex[32];                             // 0xe9f728 (gpermute.cpp)
extern "C" { int g_TerrainFrame; }                           // 0xe6f304
extern "C" { GTexture *g_TerrainTex4; }                      // 0xe75308

int g_View6c;                                                // 0xe6d924
int g_TerrainDrawing;                                        // 0xe6d93c
int g_View68;                                                // 0xe6d9e4
int g_View5c;                                                // 0xe6f270
float g_View50;                                              // 0xe71024
float g_ViewEyeX;                                            // 0xe75220
float g_ViewDetail;                                          // 0xe75228
int g_ViewNoSea;                                             // 0xe7522c
int g_View60;                                                // 0xe75e40
int g_View70;                                                // 0xe75e48
float g_ViewEyeY;                                            // 0xe89eb4
float g_ViewEyeZ;                                            // 0xe8ef08
extern D3DVECTOR g_TerrainE89ec0;                            // 0xe89ec0, the lower bound of the drawn
extern D3DVECTOR g_TerrainE6d950;                            // 0xe6d950, the upper bound
int g_DrawBlockKey;                                          // 0xe6f30c
int g_BlockXMask;                                            // 0xe71014
int g_DrawBlockX;                                            // 0xe722b4
int g_BlockY0;                                               // 0xe730d8
int g_BlockX0;                                               // 0xe7521c
int g_BlockYMask;                                            // 0xe75a20
int g_Blocks[256];                                           // 0xe75a24
QUADNODE *g_QuadTree;                                        // 0xe75e44
int g_DrawBlockY;                                            // 0xe89eb8

// A static of DrawTerrainMain with an empty destructor (its atexit
// function is 0x53b060).
struct TERRAINSTATIC {
    ~TERRAINSTATIC() {}
};

// A leaf of the quad tree near the eye (0x1c bytes).
struct NEARTILE {
    int key;                                    // +0x00
    int id;                                     // +0x04
    int unknown08;
    int bx, by;                                 // +0x0c, the corner of the block
    float dist;                                 // +0x14
    QUADNODE *node;                             // +0x18
};

int g_NearKeys[0x80];                                        // 0xe720b0
NEARTILE g_NearTiles[0x80];                                  // 0xe722d8
int g_NumNearTiles;                                          // 0xe752f8
int g_NumNearKeys;                                           // 0xe75e50

// 0x53a020: 1 when the eight corners of the bounds of the node (moved to
// the block that is drawn, flat when g_DrawBlockKey is set), transformed
// by the matrix m, are all behind the plane (a, b, c, d).
// near (765 of 783 bytes): the transform, the three edges and the copy of
// the first corner (structures, the copy as dwords) are retail's code.
// What is left is in the eight tests: retail adds the terms of the plane
// in the order x, z, y (ours: z, y, x, for each order of the source, with
// structures and with arrays), and adds an edge as `fld edge; fadd q`
// (ours: `fld q; fadd edge` with structures). Retail keeps q.x on the FPU
// stack and multiplies it first.
int QUADNODE::Behind(float *plane, float *m)
{
    struct V3 { float x, y, z; };
    V3 p, a, b, c, q;
    float x, y, z;
    float d;

    x = x0 + (float)(g_DrawBlockY << 9);
    y = g_DrawBlockKey ? 0.0f : y0;
    z = z0 + (float)(g_DrawBlockX << 9);
    p.x = x * m[0] + z * m[8] + y * m[4] + m[12];
    p.y = x * m[1] + z * m[9] + y * m[5] + m[13];
    p.z = z * m[10] + y * m[6] + x * m[2] + m[14];
    d = x1 - x0;
    a.x = d * m[0];
    a.y = d * m[1];
    a.z = d * m[2];
    if (g_DrawBlockKey) {
        b.z = 0.0f;
        b.y = 0.0f;
        b.x = 0.0f;
    } else {
        d = y1 - y0;
        b.x = d * m[4];
        b.y = d * m[5];
        b.z = d * m[6];
    }
    d = z1 - z0;
    c.x = d * m[8];
    c.y = d * m[9];
    c.z = d * m[10];
    q = p;
    if (plane[0] * p.x + plane[1] * p.y + plane[2] * p.z + plane[3] > 0.0f)
        return 0;
    q.x = a.x + q.x;
    q.y = a.y + q.y;
    q.z = a.z + q.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    q.x = c.x + q.x;
    q.y = c.y + q.y;
    q.z = c.z + q.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    q.x -= a.x;
    q.y -= a.y;
    q.z -= a.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    q.x = b.x + q.x;
    q.y = b.y + q.y;
    q.z = b.z + q.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    q.x -= c.x;
    q.y -= c.y;
    q.z -= c.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    q.x = a.x + q.x;
    q.y = a.y + q.y;
    q.z = a.z + q.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    q.x = c.x + q.x;
    q.y = c.y + q.y;
    q.z = c.z + q.z;
    if (plane[0] * q.x + plane[1] * q.y + plane[2] * q.z + plane[3] > 0.0f)
        return 0;
    return 1;
}

// 0x53a330: the leaves of the tree within 48 of the eye (96 when the
// detail is 1 or g_View70 is set), into g_NearTiles and g_NearKeys.
void QUADNODE::Collect()
{
    int bx, by;
    float x0, x1, z0, z1;
    float dx, dz, dy;
    float d;
    float h;
    int key;

    if (!leaf) {
        child[0]->Collect();
        child[1]->Collect();
        child[2]->Collect();
        child[3]->Collect();
        return;
    }
    h = height;
    bx = g_DrawBlockY << 9;
    by = g_DrawBlockX << 9;
    x0 = bx + this->x0;
    z0 = by + this->z0;
    x1 = bx + this->x1;
    z1 = by + this->z1;
    if (g_ViewEyeX < x0)
        dx = (float)fabs(x0 - g_ViewEyeX);
    else if (g_ViewEyeX > x1)
        dx = (float)fabs(g_ViewEyeX - x1);
    else
        dx = 0.0f;
    if (g_ViewEyeZ < z0)
        dz = (float)fabs(z0 - g_ViewEyeZ);
    else if (g_ViewEyeZ > z1)
        dz = (float)fabs(g_ViewEyeZ - z1);
    else
        dz = 0.0f;
    dy = (float)fabs(h - g_ViewEyeY);
    d = (float)sqrt(dy * dy + dz * dz + dx * dx);
    if (g_TerrainAc == 1 || g_View70)
        d += d;
    if (d > 48.0f)
        return;
    key = g_DrawBlockKey + (((g_DrawBlockX << 10) + oy) & 0x7fff) * 0x10000
        + (((g_DrawBlockY << 10) + ox) & 0x7fff);
    if (g_NumNearTiles < 0x80) {
        g_NearTiles[g_NumNearTiles].key = key;
        g_NearTiles[g_NumNearTiles].id = id;
        g_NearTiles[g_NumNearTiles].unknown08 = 0;
        g_NearTiles[g_NumNearTiles].bx = bx;
        g_NearTiles[g_NumNearTiles].by = by;
        g_NearTiles[g_NumNearTiles].dist = d;
        g_NearTiles[g_NumNearTiles].node = this;
        g_NumNearTiles++;
    }
    if (g_NumNearKeys < 0x80)
        g_NearKeys[g_NumNearKeys++] = key;
}

// A tile of the terrain to draw into its render target (0x1c bytes).
struct DRAWTILE {
    int key;                                    // +0x00
    int level;                                  // +0x04
    int lod;                                    // +0x08, 0..15
    int bx;                                     // +0x0c, the corner of the block
    int by;                                     // +0x10
    int unknown14;
    QUADNODE *node;                             // +0x18
};

int g_NumDrawTiles;                                          // 0xe6f328
DRAWTILE g_DrawTiles[224];                                   // 0xe6f330, the count is not known (224 fill the space to 0xe70bb4)
int g_LodIds[7][32];                                         // 0xe70bb4
int g_TerrainE70fe8;                                         // 0xe70fe8
int g_LodCounts[7];                                          // 0xe75e24
extern "C" int FindLod(int i, int *ids, int n, int max);     // 0x538720 (rstream3.cpp)
extern "C" void DrawTile(int a, int b, int c, int d);        // 0x53c730

DRAWTILE g_FarTiles[224];                                    // 0xe6d9f0, the tiles of DrawTerrainMain
int g_LevelTiles[9];                                         // 0xe75a00, the number of tiles of each level
int g_NewLods;                                               // 0xe75334, the LODs that DrawTerrain can add

// 0x53a530: draws the node of the tree of the block that is drawn: it is
// culled by the far clip and the four planes of the view; a node near the
// eye is split into its children. lods: the LODs of the tiles are found
// (DrawTerrain), else the tiles are kept for DrawTerrainMain. bounds: only
// the bounds of what is drawn are found.
// The matrix of the transform is read through the parameter (M): VC6 then
// keeps the order of the terms of the source; through the local pointer m
// it sorts them. The transformed point is an array; -radius is written in
// each test (retail keeps it on the FPU stack).
#define M ((float *)v)
void QUADNODE::Draw(TERRAINVIEW *v, char lods, char bounds)
{
    float *m = (float *)v;
    float ex, ez;
    int bx, by;
    float x, y, z;
    float tv[3];
    float d0, d1, d2, d3;
    int split;
    float lx, lz, hx, hz;
    float dx, dz, dy;
    float d;
    float far16;
    int lim;
    float t;
    int lod;
    int lvl;
    int cnt;
    int key;
    int found;
    int j;

    bx = g_DrawBlockY << 9;
    ex = (float)bx;
    x = ex + cx;
    by = g_DrawBlockX << 9;
    y = height;
    split = 0;
    ez = (float)by;
    z = ez + cz;
    if (g_DrawBlockKey)
        y = 0.0f;
    tv[0] = x * M[0] + z * M[8] + y * M[4] + M[12];
    tv[1] = x * M[1] + z * M[9] + y * M[5] + M[13];
    tv[2] = z * M[10] + y * M[6] + x * M[2] + M[14];
    if (tv[2] - radius > g_TerrainFar)
        return;
    if (tv[2] + radius < 0.0f)
        return;
    if (tv[2] - g_TerrainFar > 0.0f && id == 0)
        split = 1;
    if (tv[2] - g_TerrainFar > radius * 0.25f && id == 1)
        split = 1;
    d0 = g_DetailRot1[2] * tv[2] + g_DetailRot1[0] * tv[0] + g_DetailRot1[1] * tv[1] + g_DetailRot1[3];
    if (d0 < -radius)
        return;
    d1 = g_DetailRot2[2] * tv[2] + g_DetailRot2[0] * tv[0] + g_DetailRot2[1] * tv[1] + g_DetailRot2[3];
    if (d1 < -radius)
        return;
    d2 = g_DetailRot4[2] * tv[2] + g_DetailRot4[0] * tv[0] + g_DetailRot4[1] * tv[1] + g_DetailRot4[3];
    if (d2 < -radius)
        return;
    d3 = g_DetailRot3[2] * tv[2] + g_DetailRot3[0] * tv[0] + g_DetailRot3[1] * tv[1] + g_DetailRot3[3];
    if (d3 < -radius)
        return;
    if (d0 < -(radius * 0.33f)) {
        if (Behind(g_DetailRot1, m))
            return;
        if (id < 3)
            split = 1;
    }
    if (d1 < -(radius * 0.33f)) {
        if (Behind(g_DetailRot2, m))
            return;
        if (id < 3)
            split = 1;
    }
    if (d2 < -(radius * 0.33f)) {
        if (Behind(g_DetailRot4, m))
            return;
        if (id < 3)
            split = 1;
    }
    if (d3 < -(radius * 0.33f)) {
        if (Behind(g_DetailRot3, m))
            return;
        if (id < 3)
            split = 1;
    }
    lx = ex + x0;
    lz = ez + z0;
    hx = ex + x1;
    hz = ez + z1;
    if (g_ViewEyeX < lx)
        dx = (float)fabs(lx - g_ViewEyeX);
    else if (g_ViewEyeX > hx)
        dx = (float)fabs(g_ViewEyeX - hx);
    else
        dx = 0.0f;
    if (g_ViewEyeZ < lz)
        dz = (float)fabs(lz - g_ViewEyeZ);
    else if (g_ViewEyeZ > hz)
        dz = (float)fabs(g_ViewEyeZ - hz);
    else
        dz = 0.0f;
    dy = (float)fabs(y - g_ViewEyeY);
    d = (float)sqrt(dy * dy + dz * dz + dx * dx);
    far16 = g_ViewDetail * 16.0f;
    if (d > far16)
        d -= far16;
    else
        d = 0.0f;
    if (!unknown00) {
        if (d >= unknown14 * g_ViewDetail * 0.7f && !split && !bounds)
            goto draw;
        lim = (unsigned int)g_QuadDepth > (unsigned int)g_View6c ? g_View6c : g_QuadDepth;
        if (id < lim) {
            child[0]->Draw(v, lods, bounds);
            child[1]->Draw(v, lods, bounds);
            child[2]->Draw(v, lods, bounds);
            child[3]->Draw(v, lods, bounds);
            return;
        }
    }
    if (bounds) {
        if (x0 < g_TerrainE89ec0.x)
            g_TerrainE89ec0.x = x0;
        if (y0 < g_TerrainE89ec0.y)
            g_TerrainE89ec0.y = y0;
        if (z0 < g_TerrainE89ec0.z)
            g_TerrainE89ec0.z = z0;
        if (x1 > g_TerrainE6d950.x)
            g_TerrainE6d950.x = x1;
        if (y1 > g_TerrainE6d950.y)
            g_TerrainE6d950.y = y1;
        if (z1 > g_TerrainE6d950.z)
            g_TerrainE6d950.z = z1;
        return;
    }
draw:
    t = unknown14 * 0.7f;
    lod = (int)((d - t) / (t * 2 - t) * 16.0f);
    if (lod > 15)
        lod = 15;
    else if (lod < 0)
        lod = 0;
    if (lods) {
        if (g_NewLods > 0) {
            lvl = id;
            cnt = g_LodCounts[lvl];
            if (cnt < 32) {
                key = (oy << 16) + ox + g_DrawBlockKey;
                found = 0;
                for (j = 0; j < cnt; j++)
                    if (g_LodIds[lvl][j] == key)
                        found = 1;
                if (!found) {
                    g_LodIds[lvl][cnt] = key;
                    g_LodCounts[id]++;
                    g_NewLods--;
                }
            }
        }
        if (g_NumDrawTiles < 224) {
            g_DrawTiles[g_NumDrawTiles].key = (oy << 16) + ox + g_DrawBlockKey;
            g_DrawTiles[g_NumDrawTiles].level = id;
            g_DrawTiles[g_NumDrawTiles].lod = lod;
            g_DrawTiles[g_NumDrawTiles].bx = bx;
            g_DrawTiles[g_NumDrawTiles].by = by;
            g_DrawTiles[g_NumDrawTiles].node = this;
            g_NumDrawTiles++;
        }
        return;
    }
    if (g_TerrainE70fe8 < 224) {
        g_FarTiles[g_TerrainE70fe8].key = (oy << 16) + ox + g_DrawBlockKey;
        g_FarTiles[g_TerrainE70fe8].level = id;
        g_FarTiles[g_TerrainE70fe8].lod = lod;
        g_FarTiles[g_TerrainE70fe8].bx = bx;
        g_FarTiles[g_TerrainE70fe8].by = by;
        g_FarTiles[g_TerrainE70fe8].node = this;
        g_TerrainE70fe8++;
    }
    g_LevelTiles[id]++;
    if (g_LodCounts[id] < 32) {
        g_LodIds[id][g_LodCounts[id]] = (oy << 16) + ox + g_DrawBlockKey;
        g_LodCounts[id]++;
    }
    if (g_TerrainAc && g_View68 && id >= 3 && d <= 48.0f)
        Collect();
}
#undef M

// 0x53ac30: draws the 11x11 blocks of the map around the eye as DrawTerrainMain,
// then finds the LODs of the visible tiles and draws the tiles into their
// render targets.
extern "C" void DrawTerrain(TERRAINVIEW *v)
{
    static TERRAINSTATIC s;
    int ex, ez;
    int j;
    int x, y;
    int k;
    int n;
    int bx, by;
    int i;

    g_ViewEyeX = v->eye.x;
    g_ViewEyeY = v->eye.y;
    g_ViewEyeZ = v->eye.z;
    g_View5c = v->unknown5c;
    g_TerrainDrawing = 1;
    g_View60 = v->unknown60;
    g_ViewNoSea = v->unknown64;
    g_View68 = v->unknown68;
    g_View50 = v->unknown50;
    g_ViewDetail = g_TerrainDetail2 * v->unknown54;
    g_View6c = v->unknown6c;
    g_View70 = v->unknown70;
    if (v->farclip > 0.0f)
        g_TerrainFar = v->farclip;
    memset(g_LodCounts, 0, sizeof(g_LodCounts));
    g_TerrainE70fe8 = 0;
    g_NumNearKeys = 0;
    g_NumNearTiles = 0;
    g_NumDrawTiles = 0;
    ex = (int)v->eye.x >> 9;
    ez = (int)v->eye.z >> 9;
    for (j = -5; j <= 5; j++) {
        for (k = -5; k <= 5; k++) {
            y = ex + j;
            x = ez + k;
            g_DrawBlockY = y;
            g_DrawBlockX = x;
            bx = x - g_BlockX0;
            by = y - g_BlockY0;
            if (bx & g_BlockXMask)
                bx = ~(bx >> 31);
            if (by & g_BlockYMask)
                by = ~(by >> 31);
            n = g_Blocks[(by & 15) * 16 + (bx & 15)];
            if (n) {
                g_DrawBlockKey = 0;
                g_QuadTree->child[n - 1]->Draw(v, 1, 0);
            } else {
                g_DrawBlockKey = 0x80000000;
                if (!g_ViewNoSea)
                    g_QuadTree->child[0]->Draw(v, 1, 0);
            }
        }
    }
    for (i = 0; i < 7; i++)
        if (g_LodCounts[i] && FindLod(i, g_LodIds[i], g_LodCounts[i], 1))
            break;
    Ghw_SaveTarget();
    for (i = 0; i < g_NumDrawTiles; i++)
        DrawTile(g_DrawTiles[i].level, g_DrawTiles[i].key, g_DrawTiles[i].bx, g_DrawTiles[i].by);
    Ghw_RestoreTarget();
}

// 0x53ae80: draws the 11x11 blocks of the map around the eye: the tree of
// each block (an empty block draws the tree of the sea, unless there is no
// sea).
extern "C" void DrawTerrainMain(TERRAINVIEW *v)
{
    static TERRAINSTATIC s;
    int ex, ez;
    int j;
    int x, y;
    int k;
    int n;
    int bx, by;

    g_ViewEyeX = v->eye.x;
    g_ViewEyeY = v->eye.y;
    g_ViewEyeZ = v->eye.z;
    g_View5c = v->unknown5c;
    g_TerrainDrawing = 1;
    g_View60 = v->unknown60;
    g_ViewNoSea = v->unknown64;
    g_View68 = v->unknown68;
    g_View50 = v->unknown50;
    g_ViewDetail = g_TerrainDetail2 * v->unknown54;
    g_View6c = v->unknown6c;
    g_View70 = v->unknown70;
    if (v->farclip > 0.0f)
        g_TerrainFar = v->farclip;
    g_TerrainE89ec0.x = 1073741824.0f;
    g_TerrainE89ec0.y = 1073741824.0f;
    g_TerrainE89ec0.z = 1073741824.0f;
    g_TerrainE6d950.x = -1073741824.0f;
    g_TerrainE6d950.y = -1073741824.0f;
    g_TerrainE6d950.z = -1073741824.0f;
    ex = (int)v->eye.x >> 9;
    ez = (int)v->eye.z >> 9;
    for (j = -5; j <= 5; j++) {
        for (k = -5; k <= 5; k++) {
            y = ex + j;
            x = ez + k;
            g_DrawBlockY = y;
            g_DrawBlockX = x;
            bx = x - g_BlockX0;
            by = y - g_BlockY0;
            if (bx & g_BlockXMask)
                bx = ~(bx >> 31);
            if (by & g_BlockYMask)
                by = ~(by >> 31);
            n = g_Blocks[(by & 15) * 16 + (bx & 15)];
            if (n) {
                g_DrawBlockKey = 0;
                g_QuadTree->child[n - 1]->Draw(v, 0, 1);
            } else {
                g_DrawBlockKey = 0x80000000;
                if (!g_ViewNoSea)
                    g_QuadTree->child[0]->Draw(v, 0, 1);
            }
        }
    }
}

extern "C" {
D3DXMATRIX *FMatrixInvert(D3DXMATRIX *m);                    // 0x55d920 (fixmath.cpp)
D3DXMATRIX *FMulMatrix(D3DXMATRIX *a, D3DXMATRIX *b);        // 0x55d780 (fixmath.cpp)
}

D3DXMATRIX g_LastView;                                       // 0xe72070, the view of the last frame
D3DVECTOR g_LastEye;                                         // 0xe6d930

// 0x53b070: the LODs and the render targets of the tiles for the view v:
// the 11x11 blocks around the eye. When the LODs are all ready, the LODs
// of the next frames are found from the movement of the view since the
// last frame (up to 7 steps ahead), until FindLod finds work.
// near: the stack slots: retail puts ex at -0xc, ez at -0x10 and the
// counter of the k loop at -8 (ours: -0x10, -8, -0xc). Tried (no change):
// other orders of the declarations, x before y in the loop.
extern "C" void UpdateTerrain(TERRAINVIEW *v)
{
    static TERRAINSTATIC s;
    int ex, ez;
    int j;
    int x, y;
    int k;
    int n;
    int bx, by;
    int i;
    float f;
    D3DXMATRIX step;
    D3DXMATRIX view;
    D3DXMATRIX m;
    D3DXMATRIX last;
    D3DXMATRIX cur;
    float pos[3];
    float dpos[3];
    float deye[3];

    g_TerrainFrame++;
    SetDetailAngle(v->fov);
    g_ViewEyeX = v->eye.x;
    g_ViewEyeY = v->eye.y;
    g_ViewEyeZ = v->eye.z;
    g_View5c = v->unknown5c;
    g_TerrainDrawing = 1;
    g_View60 = v->unknown60;
    g_ViewNoSea = v->unknown64;
    g_View68 = v->unknown68;
    g_View50 = v->unknown50;
    g_ViewDetail = g_TerrainDetail2 * v->unknown54;
    g_View6c = v->unknown6c;
    g_View70 = v->unknown70;
    if (v->farclip > 0.0f)
        g_TerrainFar = v->farclip;
    memset(g_LodCounts, 0, sizeof(g_LodCounts));
    g_TerrainE70fe8 = 0;
    g_NumNearKeys = 0;
    g_NumNearTiles = 0;
    g_NumDrawTiles = 0;
    g_TerrainE89ec0.x = 1073741824.0f;
    g_TerrainE89ec0.y = 1073741824.0f;
    g_TerrainE89ec0.z = 1073741824.0f;
    g_TerrainE6d950.x = -1073741824.0f;
    g_TerrainE6d950.y = -1073741824.0f;
    g_TerrainE6d950.z = -1073741824.0f;
    ex = (int)v->eye.x >> 9;
    ez = (int)v->eye.z >> 9;
    for (j = -5; j <= 5; j++) {
        for (k = -5; k <= 5; k++) {
            y = ex + j;
            x = ez + k;
            g_DrawBlockY = y;
            g_DrawBlockX = x;
            bx = x - g_BlockX0;
            by = y - g_BlockY0;
            if (bx & g_BlockXMask)
                bx = ~(bx >> 31);
            if (by & g_BlockYMask)
                by = ~(by >> 31);
            n = g_Blocks[(by & 15) * 16 + (bx & 15)];
            if (n) {
                g_DrawBlockKey = 0;
                g_QuadTree->child[n - 1]->Draw(v, 0, 0);
            } else {
                g_DrawBlockKey = 0x80000000;
                if (!g_ViewNoSea)
                    g_QuadTree->child[0]->Draw(v, 0, 0);
            }
        }
    }
    n = 0;
    for (i = 0; i < 7; i++)
        if (g_LodCounts[i])
            n += FindLod(i, g_LodIds[i], g_LodCounts[i], 999);
    if (!n && !g_View70) {
        cur = *FMatrixInvert(&v->matrix);
        last = *FMatrixInvert(&g_LastView);
        dpos[0] = cur._41 - last._41;
        dpos[1] = cur._42 - last._42;
        dpos[2] = cur._43 - last._43;
        pos[0] = cur._41;
        pos[1] = cur._42;
        pos[2] = cur._43;
        deye[0] = v->eye.x - g_LastEye.x;
        cur._43 = 0.0f;
        cur._42 = 0.0f;
        cur._41 = 0.0f;
        last._43 = 0.0f;
        last._42 = 0.0f;
        deye[1] = v->eye.y - g_LastEye.y;
        last._41 = 0.0f;
        deye[2] = v->eye.z - g_LastEye.z;
        step = *FMulMatrix(&cur, FMatrixInvert(&last));
        m = cur;
        g_NewLods = 999;
        if (fabs(deye[0]) < 2.0 && fabs(deye[1]) < 2.0 && fabs(deye[2]) < 2.0) {
            for (i = 1; i < 8; i++) {
                m = *FMulMatrix(&m, &step);
                f = (float)i;
                m._41 = f * dpos[0] + pos[0];
                m._42 = f * dpos[1] + pos[1];
                m._43 = f * dpos[2] + pos[2];
                view = *FMatrixInvert(&m);
                g_ViewEyeX = f * deye[0] + v->eye.x;
                g_ViewEyeY = f * deye[1] + v->eye.y;
                g_ViewEyeZ = f * deye[2] + v->eye.z;
                ex = (int)g_ViewEyeX >> 9;
                ez = (int)g_ViewEyeZ >> 9;
                for (j = -5; j <= 5; j++) {
                    for (k = -5; k <= 5; k++) {
                        y = ex + j;
                        x = ez + k;
                        g_DrawBlockY = y;
                        g_DrawBlockX = x;
                        bx = x - g_BlockX0;
                        by = y - g_BlockY0;
                        if (bx & g_BlockXMask)
                            bx = ~(bx >> 31);
                        if (by & g_BlockYMask)
                            by = ~(by >> 31);
                        n = g_Blocks[(by & 15) * 16 + (bx & 15)];
                        if (n) {
                            g_DrawBlockKey = 0;
                            g_QuadTree->child[n - 1]->Draw((TERRAINVIEW *)&view, 1, 0);
                        } else {
                            g_DrawBlockKey = 0x80000000;
                            if (!g_ViewNoSea)
                                g_QuadTree->child[0]->Draw((TERRAINVIEW *)&view, 1, 0);
                        }
                    }
                }
                for (j = 0; j < 7; j++)
                    if (g_LodCounts[j] && FindLod(j, g_LodIds[j], g_LodCounts[j], 1))
                        goto found;
            }
        }
    }
found:
    Ghw_SaveTarget();
    for (i = 0; i < g_TerrainE70fe8; i++)
        DrawTile(g_FarTiles[i].level, g_FarTiles[i].key, g_FarTiles[i].bx, g_FarTiles[i].by);
    Ghw_RestoreTarget();
    for (i = 0; i < 4; i++)
        if (g_NumNearKeys)
            FindStreamTiles(i, g_NearKeys, g_NumNearKeys);
    g_LastView = v->matrix;
    g_LastEye.x = v->eye.x;
    g_LastEye.y = v->eye.y;
    g_LastEye.z = v->eye.z;
}

// What GetLodTile and GetStreamTile give (0x1c bytes): the buffers and the
// primitives of a tile.
struct TILEINFO {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int base;                                   // +0x08, the first vertex
    int numverts;                               // +0x0c
    int start;                                  // +0x10, the first index
    int count;                                  // +0x14, the indexes
    int strip;                                  // +0x18, a triangle strip, else a list
};

// Draws the primitives of the tile t.
#define DRAW_TILEINFO(dev, t)                                                       \
    if ((t).strip)                                                                  \
        dev->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, (t).numverts, (t).start, (t).count - 2); \
    else                                                                            \
        dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, (t).numverts, (t).start, (t).count / 3)

// The same, and counts the triangles.
#define DRAW_TILEINFO_COUNT(dev, t)                                                 \
    DRAW_TILEINFO(dev, t);                                                          \
    if ((t).strip)                                                                  \
        g_TerrainTris += (t).count - 2;                                             \
    else                                                                            \
        g_TerrainTris += (t).count / 3

void SetLightTexture(int id, int spot);                      // 0x50d790 (lights.cpp)
void SetLightTexturePS(int id, int spot);                    // 0x50da40 (lights.cpp)
extern D3DXMATRIX g_b808c8;                                  // 0xb808c8 (texcache.cpp), the inverse of the view
extern D3DMATRIX g_StageMatrix[24];                          // 0xe9f128 (gpermute.cpp)
// A colour of floats (a D3DCOLORVALUE).
struct FCOLOR {
    float r, g, b, a;
};

extern FCOLOR g_FogColors[7];                                // 0xe6d960
extern FCOLOR g_FogWhite[7];                                 // 0xe70f78
extern int g_TerrainE752dc[7];                               // 0xe752dc, the tiles drawn of each level
extern "C" void SelectTerrainTarget(int level, int key, int ox, int oy);

extern GHWCAPS g_TerrainCaps;                                // 0xe75258 (below)
#define g_TerrainLightPS (g_TerrainCaps.pshaders)           // 0xe752a8, the lights use the pixel shaders
int g_TerrainMats;                                           // 0xe7524c, the materials selected
int g_TerrainTris;                                           // 0xe75304, the triangles drawn
int g_TerrainWire;                                           // 0xe89ed4, the wires over the tiles
GMaterial *g_TerrainSeaMat;                                  // 0xe70bb0
GMaterial *g_TerrainLitMat;                                  // 0xe8ef2c
GMaterial *g_TerrainLitMat2;                                 // 0xe7101c
GMaterial *g_TerrainMat;                                     // 0xe6d9ec

// 0x53b6b0: draws the tiles of UpdateTerrain with their render targets (lit
// by the lights near them), then the tiles near the eye.
// near: the stack slots (the instruction count is the same, 970). Retail's
// frame is 0x188 bytes, ours 0x198. Retail keeps i of the sort at -4 and
// the count of the inner loop in the slot of v (8); in the loop of the
// far tiles the pointer into g_FarTiles is in the slot of v and i at
// -0x2c. Ours has i in the slot of v in the two loops. Wave 4 found: the
// far tiles are read as g_FarTiles[i] (the base of retail's pointer is
// +0x18, the node), tmp and the two tile records are block locals (they
// share the slot -0x20), and the stage matrix is copied from the result
// of FMulMatrix. Tried: the order of the declarations of i and j (the
// same code), a different variable for the loop of the far tiles (the
// base of the pointer goes back to +4).
extern "C" void DrawTerrainTiles(TERRAINVIEW *v)
{
    IDirect3DDevice8 *dev;
    int i;
    int j;
    int nlights;
    int *lights;
    int vis;
    int first;
    NEARTILE *nt;
    float fx;
    D3DXVECTOR3 a;
    D3DXVECTOR3 b;
    VECTOR va;
    VECTOR vb;
    D3DMATERIAL8 mat;
    D3DXMATRIX m;
    D3DLIGHT8 light;
    D3DXMATRIX world;
    D3DXMATRIX *pm;
    D3DVECTOR dir;

    dev = Ghw_GetDevice();
    SetDetailAngle(v->fov);
    g_ViewEyeX = v->eye.x;
    g_ViewEyeY = v->eye.y;
    g_ViewEyeZ = v->eye.z;
    g_View5c = v->unknown5c;
    g_TerrainDrawing = 1;
    g_View60 = v->unknown60;
    g_ViewNoSea = v->unknown64;
    g_View68 = v->unknown68;
    g_View50 = v->unknown50;
    g_ViewDetail = g_TerrainDetail2 * v->unknown54;
    g_View70 = v->unknown70;
    if (g_ViewNoSea) {
        memset(&m, 0, sizeof(m));
        m._41 = 0.45f - g_View50;
        m._11 = 0.0f;
        m._21 = 1.0f;
        m._31 = 0.0f;
        m._44 = 1.0f;
        pm = FMulMatrix(&g_b808c8, &m);
        m = *pm;
        g_StageMatrix[12] = *pm;
        Ghw_SetAlphaRef(0x80);
    }
    Ghw_SetE9e6b4(1);
    memset(&mat, 0, sizeof(mat));
    mat.Diffuse.a = 1.0f;
    dev->SetVertexShader(0x242);
    for (i = 0; i < g_TerrainE70fe8; i++) {
        for (j = 0; j < i; j++) {
            if (*(float *)&g_FarTiles[j].unknown14 > *(float *)&g_FarTiles[j + 1].unknown14) {
                DRAWTILE tmp;

                tmp = g_FarTiles[j];
                g_FarTiles[j] = g_FarTiles[j + 1];
                g_FarTiles[j + 1] = tmp;
            }
        }
    }
    for (i = 0; i < g_TerrainE70fe8; i++) {
        TILEINFO tile;

        if (GetLodTile(g_FarTiles[i].level, g_FarTiles[i].key, g_FarTiles[i].lod, (LODINFO *)&tile))
            continue;
        g_TerrainE752dc[g_FarTiles[i].level]++;
        D3DXMatrixTranslation(&world, (float)g_FarTiles[i].bx, 0.0f, (float)g_FarTiles[i].by);
        dev->SetTransform(D3DTS_WORLD, &world);
        if (!g_TerrainDrawing)
            continue;
        nlights = 0;
        if (g_TerrainStreams) {
            fx = (float)g_FarTiles[i].bx;
            a.x = fx + g_FarTiles[i].node->x0;
            b.y = g_FarTiles[i].node->y0;
            fx = (float)g_FarTiles[i].by;
            b.z = fx + g_FarTiles[i].node->z0;
            b.x = (float)g_FarTiles[i].bx + g_FarTiles[i].node->x1;
            a.y = g_FarTiles[i].node->y1;
            a.z = fx + g_FarTiles[i].node->z1;
            D3DToVec(&vb, &b);
            D3DToVec(&va, &a);
            lights = FindLights(&vb, &va, &nlights, 16);
            SetLightView(0, 0);
            SetLightView2(0, 0);
            vis = 0;
            for (j = 0; j < nlights; j++)
                if (LightVisible(lights[j]))
                    vis++;
            if (!vis)
                nlights = 0;
        }
        if (g_View5c)
            dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
        dev->SetStreamSource(0, tile.vb, 0x20);
        dev->SetIndices(tile.ib, tile.base);
        SelectTerrainTarget(g_FarTiles[i].level, g_FarTiles[i].key, g_FarTiles[i].bx, g_FarTiles[i].by);
        if (nlights && !g_ViewNoSea) {
            first = 1;
            for (j = 0; j < nlights; j++) {
                if (LightVisible(lights[j])) {
                    if (g_TerrainLightPS)
                        SetLightTexturePS(lights[j], first);
                    else
                        SetLightTexture(lights[j], first);
                    DRAW_TILEINFO_COUNT(dev, tile);
                    first = 0;
                }
            }
            Ghw_Draw2D(0, 1, 0);
            Ghw_Draw2D(1, 1, 0);
            if (g_TerrainLightPS) {
                Ghw_Draw2D(2, 1, 0);
                Ghw_Draw2D(3, 1, 0);
            }
            if (!g_View60) {
                g_TerrainMats++;
                if (g_ViewNoSea)
                    Ghw_SelectMaterial(g_TerrainSeaMat, 0);
                else
                    Ghw_SelectMaterial(g_TerrainLitMat, 0);
            }
            mat.Ambient = *(D3DCOLORVALUE *)&g_FogWhite[g_FarTiles[i].level];
            dev->SetMaterial(&mat);
            DRAW_TILEINFO_COUNT(dev, tile);
            if (!g_View60) {
                g_TerrainMats++;
                if (g_ViewNoSea)
                    Ghw_SelectMaterial(g_TerrainSeaMat, 0);
                else
                    Ghw_SelectMaterial(g_TerrainLitMat2, 0);
            }
            mat.Ambient = *(D3DCOLORVALUE *)&g_FogColors[g_FarTiles[i].level];
            dev->SetMaterial(&mat);
            DRAW_TILEINFO_COUNT(dev, tile);
        } else {
            if (!g_View60) {
                g_TerrainMats++;
                if (g_ViewNoSea)
                    Ghw_SelectMaterial(g_TerrainSeaMat, 0);
                else
                    Ghw_SelectMaterial(g_TerrainMat, 0);
            }
            if (g_ViewNoSea || !g_View60) {
                mat.Ambient = *(D3DCOLORVALUE *)&g_FogColors[g_FarTiles[i].level];
                dev->SetMaterial(&mat);
            }
            DRAW_TILEINFO_COUNT(dev, tile);
            if (g_TerrainWire) {
                Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
                dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
                DRAW_TILEINFO(dev, tile);
                dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
            }
        }
        if (g_View5c)
            dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        if (g_TerrainWire) {
            Ghw_SelectMaterial(Ghw_GetMaterial(1), 0);
            dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
            DRAW_TILEINFO(dev, tile);
            dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        }
    }
    memset(&mat, 0, sizeof(mat));
    mat.Diffuse.a = 1.0f;
    LightsOff();
    memset(&light, 0, sizeof(light));
    light.Ambient.r = g_FogColors[0].r * 2;
    light.Ambient.g = g_FogColors[0].g * 2;
    light.Ambient.b = g_FogColors[0].b * 2;
    dir.x = 1.0f;
    dir.y = 0.0f;
    dir.z = 0.0f;
    light.Type = D3DLIGHT_DIRECTIONAL;
    light.Direction = dir;
    light.Attenuation0 = 1.0f;
    light.Range = 100000.0f;
    dev->SetLight(4, &light);
    dev->LightEnable(4, TRUE);
    for (i = 0; i < g_NumNearTiles; i++) {
        nt = &g_NearTiles[i];
        for (j = 0; j < 4; j++) {
            TILEINFO tile;

            memset(&tile, 0, sizeof(tile));
            if (GetStreamTile(j, nt->key, nt->unknown08, (RTILEINFO *)&tile) || !tile.count)
                continue;
            D3DXMatrixTranslation(&world, (float)nt->bx, 0.0f, (float)nt->by);
            dev->SetTransform(D3DTS_WORLD, &world);
            if (!g_TerrainDrawing)
                continue;
            if (!g_View60) {
                dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
                dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
                dev->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
                dev->SetRenderState(D3DRS_AMBIENT, 0);
                mat.Diffuse.r = 0.8f;
                mat.Diffuse.g = 1.0f;
                mat.Diffuse.b = 0.7f;
                if (nt->dist > 28.0f)
                    mat.Diffuse.a = 1.0f - (nt->dist - 28.0f) * 0.025f;
                else
                    mat.Diffuse.a = 1.0f;
                dev->SetMaterial(&mat);
            }
            fx = (float)nt->bx;
            b.x = fx + nt->node->x0;
            a.y = nt->node->y0;
            fx = (float)nt->by;
            a.z = fx + nt->node->z0;
            a.x = (float)nt->bx + nt->node->x1;
            b.y = nt->node->y1;
            b.z = fx + nt->node->z1;
            D3DToVec(&vb, &a);
            D3DToVec(&va, &b);
            SetBoxLights(&vb, &va);
            dev->SetStreamSource(0, tile.vb, 0x24);
            dev->SetIndices(tile.ib, tile.base);
            dev->SetVertexShader(0x152);
            DRAW_TILEINFO(dev, tile);
        }
    }
    Ghw_SetE9e6b4(0);
    dev->LightEnable(4, FALSE);
}

// 0x53c260: the render target of the tile (level, key, ox, oy) and the
// textures of the terrain to the stages of the material.
extern "C" void SelectTerrainTarget(int level, int key, int ox, int oy)
{
    int i;
    int all = key & 0x80000000;

    if (all) {
        level = 0;
        ox = 0;
        key = all;
        oy = 0;
    }
    g_StageTex[1] = 0;
    for (i = 0; i < 72; i++) {
        if (g_TerrainTargets[i].level == level && g_TerrainTargets[i].key == key
            && g_TerrainTargets[i].ox == ox && g_TerrainTargets[i].oy == oy) {
            g_StageTex[1] = (GTexture *)g_TerrainTargets[i].target;
            g_TerrainTargets[i].unknown10 = g_TerrainFrame;
            break;
        }
    }
    g_StageTex[2] = g_TerrainTex2;
    g_StageTex[3] = g_TerrainTex3;
    g_StageTex[25] = g_TerrainTex4;
}

// A set of meshes of a model (MODEL+0x90): the fields that the shadows of
// the tiles use.
struct TILEMESHSET {
    char unknown00[0x10];
    int numgroups;                              // +0x10
    char unknown14[0x50 - 0x14];
    int flags;                                  // +0x50, 1: DrawModels2
};

// A float matrix of Direct3D (world.h's FMATRIX).
struct TILEMATRIX {
    float m[16];
};

// The material of DrawTileShadows (0x60 bytes, Unknown4fcb70).
struct TILEMATERIAL {
    int unknown00[0x17];
    int unknown5c;                              // +0x5c
};

extern "C" {
void SetTopShadowView(D3DVECTOR *dir, float size);           // 0x4fba40 (texcache.cpp)
void FPlaceMatrix(TILEMATRIX *m, PLACE *place);              // 0x55db60 (fixmath.cpp)
}

extern OBJECT *g_Objects2;                                   // 0x715908, the vehicles
extern int g_NumObjects2;                                    // 0x683f14
extern OBJECT *g_ObjectsB;                                   // 0x715904, the static things
extern int g_NumObjectsB;                                    // 0x70dddc
OBJECT *g_TileObjs[0x400];                                   // 0xe74208, the objects over the tile
TILEMATRIX g_TileMatrices[64];                               // 0xe73208, by the group of the meshes

// 0x53c300: draws the shadows of the vehicles and of the static things
// (only the kinds 0x1002, 0x1004..0x1007) that are over the tile (level,
// key, ox, oy) into g_TerrainTarget, seen from the sun. 0: no object.
// near: retail computes kx before ky, keeps x0 (not x1) in -0x30, and
// computes size << 16 two times; its pass loop is in edi and tests pass
// at the top (here a jmp into the loop). Tried: the order of ky and x0,
// "ox + (key & 0x1ff)", "<< 16", "kx + oy".
extern "C" int DrawTileShadows(int level, int key, int ox, int oy)
{
    IDirect3DDevice8 *dev;
    int kx;
    int size;
    int x0, x1;
    int y0, y1;
    int ky;
    int n;
    int pass;
    OBJECT *objs;
    int num;
    OBJECT **list;
    int i;
    OBJECT *o;
    MODEL *m;
    int r;
    TILEMESHSET *set;
    float dir[3];
    float uv[4];
    float pos[4];
    PLACE pl;
    TILEMATRIX fm;
    TILEMATERIAL mat;

    dev = Ghw_GetDevice();
    kx = (key >> 16) & 0x1ff;
    size = 0x400 >> level;
    ky = (key & 0x1ff) + ox;
    x0 = (oy + kx) * 0x10000;
    x1 = x0 + size * 0x10000;
    y1 = -ky * 0x10000;
    y0 = y1 - size * 0x10000;
    n = 0;
    for (pass = 0; pass < 2; pass++) {
        if (pass == 0) {
            objs = g_Objects2;
            num = g_NumObjects2;
        } else if (pass == 1) {
            objs = g_ObjectsB;
            num = g_NumObjectsB;
        }
        list = &g_TileObjs[n];
        for (i = 0; i < num; i++) {
            o = &objs[i];
            if (!o->used || (o->flags & 2) || !o->def || (o->def->flags & 0x4000000) || o->def->numparts)
                continue;
            if (pass == 1 && o->def->kind != 0x1002 && o->def->kind != 0x1004 && o->def->kind != 0x1005
                && o->def->kind != 0x1006 && o->def->kind != 0x1007)
                continue;
            if (!(o->flags & 8) || (m = (MODEL *)o->unknown2c) == 0) {
                m = o->model;
                if (!m)
                    continue;
            }
            r = m->unknown60;
            if (o->pos.x + r < x0 || o->pos.x - r > x1 || o->pos.y + r < y0 || o->pos.y - r > y1)
                continue;
            if (list < &g_TileObjs[0x400]) {
                *list++ = o;
                n++;
            }
        }
    }
    if (!n)
        return 0;
    ((SELECTFN)GTarget_Select)(g_TerrainTarget, -1, 0.99995f);
    Ghw_BeginScene();
    dev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_POINT);
    Ghw_SetColor(0xff808080);
    Ghw_SetZ(0.5f);
    dir[0] = 0.0f;
    dir[1] = 1.0f;
    dir[2] = 0.7f;
    SunDirF(dir);
    dir[0] = -dir[0];
    dir[2] = -dir[2];
    SetTopShadowView((D3DVECTOR *)dir, size * 0.5f);
    memset(&mat, 0, sizeof(mat));
    mat.unknown5c = 1;
    Unknown4fcb70((int)&mat);
    Ghw_SetE9e6b4(0);
    for (i = 0; i < n; i++) {
        o = g_TileObjs[i];
        if (!(o->flags & 8) || (m = (MODEL *)o->unknown2c) == 0)
            m = o->model;
        set = (TILEMESHSET *)m->set;
        pl = o->place;
        pl.pos.z = o->pos.z - GroundZ(o->pos.x, o->pos.y);
        pl.pos.x -= (oy << 16) + (kx << 16) + ((size >> 1) << 16);
        pl.pos.y += ((size >> 1) + ky) << 16;
        FPlaceMatrix(&fm, &pl);
        for (r = 0; r < set->numgroups + 1; r++)
            g_TileMatrices[r] = fm;
        PushGState2();
        if (set->flags & 1)
            DrawModels2((int)set, (int)g_TileMatrices);
        else
            DrawModels((int)set, (int)g_TileMatrices);
        PopGState();
    }
    FlushObjects();
    Ghw_SetE9e6b4(0);
    pos[3] = pos[2] = (float)g_TerrainTargetSize;
    uv[0] = 0.0f;
    uv[1] = 0.0f;
    uv[2] = 1.0f;
    uv[3] = 1.0f;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    Ghw_SelectMaterial(Ghw_GetMaterial(6), 0x700000);
    Ghw_SetColor(g_TerrainColor0);
    Ghw_SetZ(0.5f);
    Ghw_DrawRect(uv, pos);
    Ghw_EndScene();
    GTarget_End(g_TerrainTarget);
    return 1;
}

int g_TargetsMade;                                           // 0xe71018, render targets drawn
int g_TargetsMade2;                                          // 0xe89eb0
GMaterial *g_TileMat;                                        // 0xe6f324, the tile from the textures
GMaterial *g_TileDetailMat;                                  // 0xe8ef14
GMaterial *g_TileShadowMat;                                  // 0xe6d928
GMaterial *g_CraterMats[8];                                  // 0xe89ed8, by the kind of crater
#define g_TerrainDark (g_TerrainCaps.stageOps)              // 0xe75270, half bright colours
extern unsigned int g_TerrainColor;                          // 0xe89ef8
extern unsigned int g_TerrainShade;                          // 0xe8ef30
extern int g_TerrainE75234;                                  // 0xe75234, the number of craters

// A crater (0x14 bytes).
struct CRATER {
    int kind;                                   // +0x00
    int x0, y0;                                 // +0x04, the bounds (16.16)
    int x1, y1;                                 // +0x0c
};

extern CRATER g_Craters[0x1000];                             // 0xe75eb0
extern int g_NumSectors;                                     // 0xe722cc
extern SECTOR *g_Sectors;                                    // 0xe6f300
extern "C" int g_TerrainDrawOn;                              // 0x653130
extern GMaterial *g_ColorMapMat;                             // 0xe73104
extern int g_ColorMapCellsX;                                 // 0xe730e8
extern float g_ColorMapCellU;                                // 0xe730f0
extern float g_ColorMapCellV;                                // 0xe730f4
void DrawMapQuad(float *uv, float *rect, DWORD color, unsigned char flags);

// 0x53c730: draws the tile (level, key, ox, oy) into a render target: the
// target that has it already is only marked as used; else the target that
// was not used for the longest time gets it. The tile is the terrain
// textures, the detail, the colour map of the sectors, the craters and the
// shadows of the objects.
extern "C" void DrawTile(int level, int key, int ox, int oy)
{
    IDirect3DDevice8 *dev;
    int shadows;
    int i;
    int all;
    int best;
    int maxage;
    int frame;
    int age;
    int size;
    int kx, ky;
    int x0;
    int sizes;
    int ys, y1;
    int n;
    SECTOR *sec;
    int sx, sy;
    int dx, dy;
    float scale;
    float u, v;
    int ya, yb, xb;
    CRATER *c;
    GMaterial *mat;
    float f;
    float pos[4];
    float uv[4];

    dev = Ghw_GetDevice();
    shadows = 0;
    all = key & 0x80000000;
    if (all) {
        level = 0;
        key = all;
        ox = 0;
        oy = 0;
    }
    for (i = 0; i < 72; i++) {
        if (g_TerrainTargets[i].level == level && g_TerrainTargets[i].key == key
            && g_TerrainTargets[i].ox == ox && g_TerrainTargets[i].oy == oy) {
            g_TerrainTargets[i].unknown10 = g_TerrainFrame;
            return;
        }
    }
    frame = g_TerrainFrame;
    best = -1;
    maxage = 1;
    for (i = 0; i < 72; i++) {
        age = frame - g_TerrainTargets[i].unknown10;
        if (age > maxage) {
            maxage = age;
            best = i;
        }
    }
    if (best == -1)
        return;
    g_TargetsMade++;
    g_TargetsMade2++;
    g_TerrainTargets[best].level = level;
    g_TerrainTargets[best].key = key;
    g_TerrainTargets[best].ox = ox;
    g_TerrainTargets[best].oy = oy;
    g_TerrainTargets[best].unknown10 = frame;
    if (g_TerrainB0)
        shadows = DrawTileShadows(level, key, ox, oy);
    ((SELECTFN)GTarget_Select)(g_TerrainTargets[best].target, CColor(g_TerrainTargets[best].key | 0xff00e000), 0.99995f);
    Ghw_BeginScene();
    Ghw_SetColor(0xff808080);
    Ghw_SetZ(0.5f);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0xf);
    kx = (key >> 16) & 0x1ff;
    uv[0] = kx * (1.0f / 512);
    ky = key & 0x1ff;
    uv[1] = ky * (1.0f / 512);
    size = 0x400 >> level;
    uv[2] = (kx + size) * (1.0f / 512);
    uv[3] = (ky + size) * (1.0f / 512);
    if (key & 0x80000000)
        uv[0] = uv[1] = uv[2] = uv[3] = 0.0f;
    pos[3] = pos[2] = (float)g_TargetSize;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    g_StageTex[1] = g_TerrainTex[(((unsigned int)key >> 24) & 2) + (((unsigned int)key >> 9) & 1)];
    Ghw_SelectMaterial(g_TileMat, 0x1700000);
    Ghw_DrawRect(uv, pos);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 7);
    if (g_TerrainDrawOn) {
        Ghw_SelectMaterial(g_TileDetailMat, 0x700000);
        dev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_POINT);
        pos[3] = pos[2] = (float)g_TargetSize - 0.5f;
        uv[0] = 0.0f;
        uv[1] = 0.0f;
        uv[2] = 1.0f;
        uv[3] = 1.0f;
        pos[0] = -0.5f;
        pos[1] = -0.5f;
        if (g_TerrainDark)
            Ghw_SetColor(0xff808080);
        else
            Ghw_SetColor(0xffffffff);
        Ghw_DrawRect(uv, pos);
    }
    x0 = (kx + oy) << 16;
    ky += ox;
    sizes = size << 16;
    ys = ky << 16;
    y1 = sizes + ys;
    if (!(key & 0x80000000) && g_Sectors) {
        sec = g_Sectors;
        n = g_NumSectors;
    } else
        n = 0;
    Ghw_SelectMaterial(g_ColorMapMat, 0x700000);
    Ghw_SetZ(0.5f);
    for (; n > 0; n--, sec++) {
        sx = sec->x;
        sy = -sec->y;
        if (sx > x0 + sizes || sy > y1 || sx + 0x100000 < x0 || sy + 0x100000 < ys)
            continue;
        scale = (float)g_TargetSize / size * (1.0f / 65536);
        dx = sx - x0;
        dy = sy - ys;
        pos[0] = dx * scale;
        pos[1] = dy * scale;
        pos[2] = (dx + 0x100000) * scale;
        pos[3] = (dy + 0x100000) * scale;
        u = (((unsigned char *)sec)[8] % g_ColorMapCellsX) * g_ColorMapCellU;
        v = (((unsigned char *)sec)[8] / g_ColorMapCellsX) * g_ColorMapCellV;
        uv[0] = u;
        uv[1] = v;
        uv[2] = u + g_ColorMapCellU;
        uv[3] = v + g_ColorMapCellV;
        if (g_TerrainStreams && g_TerrainPShaders) {
            if (g_TerrainDark)
                DrawMapQuad(uv, pos, g_TerrainShade, ((unsigned char *)sec)[9]);
            else
                DrawMapQuad(uv, pos, g_TerrainColor, ((unsigned char *)sec)[9]);
        } else {
            if (g_TerrainDark)
                DrawMapQuad(uv, pos, ((g_TerrainShade >> 1) & 0x7f7f7f) | 0xff000000, ((unsigned char *)sec)[9]);
            else
                DrawMapQuad(uv, pos, ((g_TerrainColor >> 1) & 0x7f7f7f) | 0xff000000, ((unsigned char *)sec)[9]);
        }
    }
    ya = -ky << 16;
    sizes = size << 16;
    yb = ya - sizes;
    xb = sizes + x0;
    for (i = 0; i < g_TerrainE75234; i++) {
        c = &g_Craters[i];
        if (c->x0 > xb || c->y0 > ya || c->x1 < x0 || c->y1 < yb)
            continue;
        mat = g_CraterMats[c->kind];
        if (!mat)
            continue;
        scale = (float)g_TargetSize;
        f = scale / sizes;
        pos[0] = (c->x0 - x0) * f;
        pos[1] = scale - (c->y0 - yb) * f;
        pos[2] = (c->x1 - x0) * f;
        pos[3] = scale - (c->y1 - yb) * f;
        Ghw_SelectMaterial(mat, 0x700000);
        if (g_TerrainDark)
            Ghw_SetColor(0xff808080);
        else
            Ghw_SetColor(0xffffffff);
        Ghw_SetZ(0.5f);
        uv[0] = 0.0f;
        uv[1] = 0.0f;
        uv[2] = 1.0f;
        uv[3] = 1.0f;
        Ghw_DrawRect(uv, pos);
    }
    if (g_TerrainB0 && shadows) {
        dev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        Ghw_SelectMaterial(g_TileShadowMat, 0x700000);
        GTarget_SetTexture(g_TerrainTarget, 0);
        pos[3] = pos[2] = (float)g_TargetSize - 0.5f;
        uv[0] = 0.0f;
        uv[1] = 0.0f;
        uv[2] = 1.0f;
        uv[3] = 1.0f;
        pos[0] = -0.5f;
        pos[1] = -0.5f;
        if (g_TerrainDark)
            Ghw_SetColor(0xff808080);
        else
            Ghw_SetColor(0xffffffff);
        Ghw_DrawRect(uv, pos);
    }
    dev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0xf);
    Ghw_EndScene();
    GTarget_End(g_TerrainTargets[best].target);
}

// A line of a tile set file (name = value).
struct TSDLINE {
    int unknown00;
    char *name;                                 // +0x04
    char *value;                                // +0x08
};

extern "C" int TsdIndex(TSDLINE *l);
// A name of a tile set (0x40 bytes).
struct TSDNAME {
    char name[0x40];
};

// The names of the tile sets of the .tsd files (the last one is empty).
TSDNAME g_TsdNames[21] = {                                   // 0x652bf0
    { "TSD_NULL" },
    { "TSD_DIRT" },
    { "TSD_GRASS" },
    { "TSD_SNOW" },
    { "TSD_CEMENT" },
    { "TSD_SAND" },
    { "TSD_PACKEDDIRT" },
    { "TSD_UNDERWATER" },
    { "TSD_RAILROAD" },
    { "TSD_MUD" },
    { "TSD_ICE" },
    { "TSD_QUICKSAND" },
    { "TSD_STONE" },
    { "TSD_WOOD" },
    { "TSD_METAL" },
    { "TSD_GLASS" },
    { "TSD_CLOTH" },
    { "TSD_FOLIAGE" },
    { "TSD_HMETAL" },
    { "TSD_FLESH" },
    { "" },
};
extern "C" { int g_TerrainDrawOn = 1; }                      // 0x653130
char g_TileTsd[256];                                         // 0xe73108, by the tile type (an unsigned char)

extern "C" {
int file_CloseEx(void);                                      // 0x5641e0
int file_ExistsEx(char *name);                               // 0x564200
int file_OpenEx(char *name);                                 // 0x564380
int ByteSum(unsigned char *p, unsigned int size);            // 0x4bd1c0 (gameloop.cpp)
}
#include "blk_sums.h"
GTexture *g_ColorMapTex;                                     // 0xe73100
GMaterial *g_ColorMapMat;                                    // 0xe73104
int g_ColorMapW;                                             // 0xe730e0
int g_ColorMapH;                                             // 0xe730e4
int g_ColorMapCellsX;                                        // 0xe730e8
int g_ColorMapCellsY;                                        // 0xe730ec
float g_ColorMapCellU;                                       // 0xe730f0
float g_ColorMapCellV;                                       // 0xe730f4
float g_ColorMapU;                                           // 0xe730f8
float g_ColorMapV;                                           // 0xe730fc

// A vertex of GLib2 (GVERTEX without its destructor).
struct MAPVERTEX {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

// 0x53ce80: draws a quad of the colour map: rect is the place on the
// screen (left, top, right, bottom), uv the place in the map. flags: 1
// mirrors u, 2 mirrors v, 4 turns the quad. The coordinates move half a
// texel to the inside.
// near: retail keeps v[0].u0 in st(0) from the load of uv[0] to the end and
// adds du to it there (fadds du); here VC6 loads du and adds st(1), then
// pops st(0) (one more instruction), and du and t use the slot of flags,
// not of rect. The order of the stores (rect, the chains) is retail's.
// Tried: "du + v.u0", "v.u0 = v.u0 + du", "du *= g_ColorMapU", other
// names of t, du and dv.
void DrawMapQuad(float *uv, float *rect, DWORD color, unsigned char flags)
{
    MAPVERTEX v[4];
    float t;
    float du;
    float dv;

    v[0].x = rect[0];
    v[2].x = rect[0];
    v[0].y = rect[1];
    v[1].y = rect[1];
    v[1].x = rect[2];
    v[3].x = rect[2];
    v[2].y = rect[3];
    v[3].y = rect[3];
    v[0].u0 = uv[0];
    v[2].u0 = uv[0];
    v[1].u0 = uv[2];
    v[3].u0 = uv[2];
    v[0].v0 = uv[1];
    v[1].v0 = uv[1];
    v[2].v0 = uv[3];
    v[3].v0 = uv[3];
    if (flags & 1) {
        t = v[0].u0;
        v[0].u0 = v[1].u0;
        v[1].u0 = t;
        t = v[2].u0;
        v[2].u0 = v[3].u0;
        v[3].u0 = t;
    }
    if (flags & 2) {
        t = v[0].v0;
        v[0].v0 = v[2].v0;
        v[2].v0 = t;
        t = v[1].v0;
        v[1].v0 = v[3].v0;
        v[3].v0 = t;
    }
    if (flags & 4) {
        t = v[0].u0;
        v[0].u0 = v[1].u0;
        v[1].u0 = v[3].u0;
        v[3].u0 = v[2].u0;
        v[2].u0 = t;
        t = v[0].v0;
        v[0].v0 = v[1].v0;
        v[1].v0 = v[3].v0;
        v[3].v0 = v[2].v0;
        v[2].v0 = t;
    }
    if (v[0].u0 > v[1].u0 || v[0].u0 > v[2].u0)
        du = -0.5f;
    else
        du = 0.5f;
    if (v[0].v0 > v[2].v0 || v[0].v0 > v[1].v0)
        dv = -0.5f;
    else
        dv = 0.5f;
    du = g_ColorMapU * du;
    dv = g_ColorMapV * dv;
    v[0].diffuse = v[1].diffuse = v[2].diffuse = v[3].diffuse = color;
    v[0].specular = v[1].specular = v[2].specular = v[3].specular = 0xff000000;
    v[0].z = v[1].z = v[2].z = v[3].z = 0.5f;
    v[0].rhw = v[1].rhw = v[2].rhw = v[3].rhw = 1.0f;
    v[0].u0 += du;
    v[0].v0 += dv;
    v[1].u0 += du;
    v[1].v0 += dv;
    v[2].u0 += du;
    v[2].v0 += dv;
    v[3].u0 += du;
    v[3].v0 += dv;
    Ghw_DrawPrimitive(D3DPT_TRIANGLESTRIP, (GVERTEX *)v, 4);
}

// 0x53d0a0: the colour map of the terrain (a TGA file): its texture, its
// size in cells of 64 pixels.
extern "C" void LoadColorMap(char *name)
{
    IMAGEFILE img;

    g_ColorMapCellsX = 1;
    InitImage(&img);
    if (!file_ExistsEx(name))
        return;
    if (LoadTGA(&img, name))
        return;
    g_ColorMapSum = ByteSum((unsigned char *)img.data, img.width * img.height * 4);
    g_ColorMapTex = Ghw_CreateTexture(name, img.data, img.width, img.height, 0, 0x100003);
    g_ColorMapMat = Ghw_CreateMaterial(g_ColorMapTex, 0x631);
    g_ColorMapW = img.width;
    g_ColorMapH = img.height;
    g_ColorMapCellsX = img.width / 64;
    g_ColorMapCellsY = img.height / 64;
    if (!g_ColorMapCellsX)
        g_ColorMapCellsX = 1;
    g_ColorMapCellU = 1.0f / g_ColorMapCellsX;
    g_ColorMapCellV = 1.0f / g_ColorMapCellsY;
    g_ColorMapU = 1.0f / g_ColorMapW;
    g_ColorMapV = 1.0f / g_ColorMapH;
    FreeImage(&img);
}

// 0x53d1d0: a line INDEX_n = name: the number of the name for the tile n.
int TsdIndex(TSDLINE *l)
{
    int idx = 0;
    int n;

    if (l) {
        for (n = 0; g_TsdNames[n].name; n++) {
            if (!_stricmp(l->value, g_TsdNames[n].name)) {
                idx = n;
                break;
            }
        }
        if (!_strnicmp(l->name, "INDEX_", 6))
            g_TileTsd[atoi(l->name + 6)] = (char)idx;
    }
    return 0;
}

// 0x53d250
void FreeTerrainTextures(void)
{
    Ghw_DestroyTexture(g_TerrainTex[0]);
    Ghw_DestroyTexture(g_TerrainTex[1]);
    Ghw_DestroyTexture(g_TerrainTex[2]);
    Ghw_DestroyTexture(g_TerrainTex[3]);
    Ghw_DestroyTexture(g_TerrainTex2);
    Ghw_DestroyTexture(g_TerrainTex3);
}

// 0x53d2a0
void FreeTerrainBuffers(void)
{
    int i;

    for (i = 0; i < 72; i++) {
        GTarget_Delete(g_TerrainTargets[i].target);
        g_TerrainTargets[i].target = 0;
        g_TerrainTargets[i].key = -1;
        g_TerrainTargets[i].level = -1;
        g_TerrainTargets[i].ox = 0x12345678;
        g_TerrainTargets[i].oy = 0x12345678;
        g_TerrainTargets[i].unknown10 = 0;
    }
    GTarget_Delete(g_TerrainTarget);
    g_TerrainTarget = 0;
}

// 0x53d300
void ReleaseTerrainBuffers(void)
{
    FreeLodStreams();
    FreeStreams();
}

// 0x53d310
void RestoreTerrainStates(void)
{
    SetLodDetail(g_652bd0);
    InitStreams(0x400, 0x20, g_HeightMap);
}

// 0x53d340
void CreateTerrainBuffers(void)
{
    int i;

    for (i = 0; i < 72; i++) {
        g_TerrainTargets[i].target = GTarget_NewDepth(g_TargetSize, g_TargetSize, 0);
        g_TerrainTargets[i].key = -1;
        g_TerrainTargets[i].level = -1;
        g_TerrainTargets[i].ox = 0x12345678;
        g_TerrainTargets[i].oy = 0x12345678;
        g_TerrainTargets[i].unknown10 = 0;
        ((SELECTFN)GTarget_Select)(g_TerrainTargets[i].target, 0xffff6060, 0.99995f);
        GTarget_End(g_TerrainTargets[i].target);
    }
    g_TerrainTarget = GTarget_NewDepth(g_TerrainTargetSize, g_TerrainTargetSize, 0);
}

// A colour of four floats (a D3DCOLORVALUE).
FCOLOR g_FogColors[7];                                       // 0xe6d960
FCOLOR g_FogWhite[7];                                        // 0xe70f78

// 0x53d3d0: the colours of the terrain for the fog colour fog and the
// ambient colour; g_TerrainColor0 is the ambient part of them.
// near: retail stores the three sums to scratch slots (the slots of the
// parameters and -0x4) with fsts before the loop, and copies g and b from
// there to c after the loop; ours stores them to c before the loop. The
// rest is the same (the sums stay on the FPU stack in the loop, the frame
// of 0x34 bytes with the three D3DXCOLOR f, a, c; s uses the slots of f).
// Tried: scalars r, g, b before the loop with c(r, g, b) after it (VC6
// removes c), c from the sums after the loop (only the last sum stays on
// the FPU stack), operators of D3DXCOLOR (all the products first), an
// inline function with r, g, b by value for the end (no copies).
void SetTerrainFog(CColor fog, GColor ambient)
{
    D3DXCOLOR f(((unsigned char *)&fog)[2] * (1.0f / 255.0f),
                ((unsigned char *)&fog)[1] * (1.0f / 255.0f),
                ((unsigned char *)&fog)[0] * (1.0f / 255.0f), 1.0f);
    D3DXCOLOR a(((unsigned char *)&ambient)[2] * (1.0f / 255.0f),
                ((unsigned char *)&ambient)[1] * (1.0f / 255.0f),
                ((unsigned char *)&ambient)[0] * (1.0f / 255.0f), 1.0f);
    int i;
    D3DXCOLOR c(f.r * 0.707f + a.r, f.g * 0.707f + a.g, f.b * 0.707f + a.b, 1.0f);

    for (i = 0; i < 7; i++) {
        g_FogWhite[i].r = 1.0f;
        g_FogColors[i].r = f.r * 0.707f + a.r;
        g_FogWhite[i].g = 1.0f;
        g_FogWhite[i].b = 1.0f;
        g_FogColors[i].g = f.g * 0.707f + a.g;
        g_FogWhite[i].a = 1.0f;
        g_FogColors[i].b = f.b * 0.707f + a.b;
        g_FogColors[i].a = 1.0f;
    }

    D3DXCOLOR s(1.0f, 1.0f, 1.0f, 1.0f);

    if (c.r != 0.0f)
        s.r = a.r / c.r;
    if (c.g != 0.0f)
        s.g = a.g / c.g;
    if (c.b != 0.0f)
        s.b = a.b / c.b;
    ((unsigned char *)&g_TerrainColor0)[2] = (unsigned char)(s.r * 255.0f);
    ((unsigned char *)&g_TerrainColor0)[1] = (unsigned char)(s.g * 255.0f);
    ((unsigned char *)&g_TerrainColor0)[0] = (unsigned char)(s.b * 255.0f);
    ((unsigned char *)&g_TerrainColor0)[3] = 0xff;
}

extern "C" {
}

unsigned int g_TerrainColor;                                 // 0xe89ef8
unsigned int g_TerrainShade;                                 // 0xe8ef30
int g_TerrainE752dc[7];                                      // 0xe752dc
int g_TerrainE75234;                                         // 0xe75234
D3DVECTOR g_TerrainE89ec0;                                   // 0xe89ec0
D3DVECTOR g_TerrainE6d950;                                   // 0xe6d950
unsigned int *g_TerrainColors;                               // 0xe6d920

CRATER g_Craters[0x1000];                                    // 0xe75eb0

extern "C" {
extern "C++" int LoadPcxPicture(PICTURE *pic, char *name);                // 0x4ec9e0
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
}
int g_TileFlagsShift;                                        // 0xe6f2f8
unsigned char *g_TileFlags;                                  // 0xe71010
int g_TileFlagsPitch;                                        // 0xe722b0

extern "C" {
void AddError(int code, char *where, char *detail);          // 0x469c60
void SaveImage(IMAGEFILE *img, char *name);                  // 0x4ec4a0
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void LoadProgressNow(void);                                  // 0x4b8f30
}
extern char g_9f1f62[];                                      // 0x9f1f62, the name of the map
unsigned short *g_TerrainE75e54;                             // 0xe75e54, the shadow map
extern "C" int g_MakeShadows;                                // 0x95bb1c

extern void *g_TerrainE722b8;                                // 0xe722b8, the mips of the height map
int g_DepthMipLevel;                                         // 0xe70f34
// The class of polytrn.cpp (only the method that is used here).
class LodStorageStream {
public:
    void SetUnknown2010(int value);                             // 0x538aa0
};

extern "C" {
LodStorageStream *GetLodStream(int i);                       // 0x538a80 (polytrn.cpp)
extern "C++" GTexture *LoadBumpTexture(char *name, int a, unsigned flags, float f); // 0x4faa50
int RandomD(void);                                           // 0x55e870 (fixmath.cpp)
int ParseFile(char *file, void *fn, int magic);              // 0x4c6230
}
extern "C++" GTexture *LoadTexture(char *name, int a, unsigned flags); // 0x4f9f30 (texcache.cpp)
struct SKYINFO;
extern "C++" SKYINFO g_Sky;                                  // 0xb63320 (sky.h)
#define g_WaterLevel (*(int *)((char *)&g_Sky + 0x54)) // 0xb63374, g_Sky.water, (16.16)
extern GTexture *g_TerrainTex3;                              // 0xe7533c
extern unsigned int *g_TerrainColors;                        // 0xe6d920
extern void *g_TerrainE70fec;                                // 0xe70fec
extern "C" void LoadColorMap(char *name);                    // 0x53d0a0
GTexture *g_DepthSpinTex;                                    // 0xe75218
GMaterial *g_DepthSpinMat;                                   // 0xe70f74
GMaterial *g_DepthSpinMat2;                                  // 0xe75250
GMaterial *g_TerrainE75338;                                  // 0xe75338
GMaterial *g_ColorMats[4];                                   // 0xe8ef18, the four quarters of the colour map
GMaterial *g_TerrainE75a1c;                                  // 0xe75a1c
GTexture *g_TerrainTempTex;                                  // 0xe75300
GTexture *g_TerrainNoiseTex;                                 // 0xe75230
GTexture *g_CraterTex[5];                                    // 0xe70ff0

// The material of GLib2 from the descriptor (the descriptor is copied).
static inline GMaterial *PermMaterial(int c1, int c2, int c3, int c4, GPERM perm, int pass)
{
    return Ghw_NewColorStageMaterial(c1, c2, c3, c4, &perm, pass);
}

// 0x53d580: loads the textures of the polygon terrain and makes its
// materials: the height map (for the shading and the depth spin), the
// detail map, the colour map (in four quarters, and premultiplied by its
// alpha), the shaded colour map of 256x256 (the terrain under the water
// is darker and blue), the noise, the craters and the tile sets.
// near: the registers and the loops. The sums r, g and b of the shaded
// colour map are unsigned (retail divides them with `shr`). The nearcheck
// findings are not errors: the FIELD at 0x53dbae is the same four bytes of
// the depth map from another base pointer, and the TWIN calls are
// RandomD (0x55e870, the seed 0xe934f4), as in retail.
extern "C" void LoadTerrainTextures(void)
{
    unsigned char *depth;
    unsigned char *p;
    int i;
    int *pixels;
    int *src;
    int *dst;
    int w;
    int half;
    int size;
    int q;
    int y, x;
    int n;
    unsigned int c;
    unsigned int a;
    unsigned char thr;
    int rowc, colc, out;
    unsigned char *drow, *dcol;
    unsigned char *cp;
    unsigned char *pp;
    unsigned char d;
    unsigned int r, g, b;
    int j, k;
    unsigned char *o;
    unsigned int *buf;
    unsigned int *bp;
    int *noise;
    int *np;
    int v;
    unsigned int col;
    char *err;
    int clip[16];
    GPERM *perm;
    IMAGEFILE img;
    IMAGEFILE map;
    GSTAGEDESC desc;

    depth = new unsigned char[0x100000];
    file_OpenEx(g_PolyFiles.depthmap);
    p = depth;
    for (i = 0x400; i; i--) {
        file_ReadEx(p, 0x400);
        p += 0x400;
    }
    file_CloseEx();
    InitImage(&img);
    g_9f52a4 = 0;
    if (file_ExistsEx(g_PolyFiles.detailmap) && !LoadTGA(&img, g_PolyFiles.detailmap))
        g_9f52a4 = ByteSum((unsigned char *)img.data, img.width * img.height * 4);
    FreeImage(&img);
    if (g_TerrainDark)
        g_TerrainTex2 = LoadTexture(g_PolyFiles.detailmap, 1, 0);
    else
        g_TerrainTex2 = LoadBrightTexture(g_PolyFiles.detailmap, 1, 0);
    g_TerrainTex3 = LoadBumpTexture(g_PolyFiles.detailmap, 1, 0, 0.03125f);
    InitImage(&map);
    if (!file_ExistsEx(g_PolyFiles.colormap)) {
        AddError(2, "Polytrn", "colormap");
        return;
    }
    if (LoadTGA(&map, g_PolyFiles.colormap)) {
        err = "colortga";
        goto error;
    }
    g_9f52a8 = ByteSum((unsigned char *)map.data, 0x400000);
    if (g_TerrainStreams && g_TerrainPShaders) {
        pixels = new int[map.width * map.height];
        w = map.width;
        half = w >> 1;
        size = map.width >> 1;
        dst = pixels;
        for (q = 0; q < 4; q++) {
            src = (int *)map.data;
            if (q & 1)
                src += half * w;
            if (q & 2)
                src += half;
            for (y = 0; y < half; y++) {
                for (x = 0; x < half; x++)
                    *dst++ = src[x];
                src += w;
            }
        }
        g_TerrainTex[0] = Ghw_CreateTexture("Colormap0", pixels, size, size, 0, 0x100001);
        g_TerrainTex[1] = Ghw_CreateTexture("Colormap1", pixels + size * size, size, size, 0, 0x100001);
        g_TerrainTex[2] = Ghw_CreateTexture("Colormap2", pixels + size * size * 2, size, size, 0, 0x100001);
        g_TerrainTex[3] = Ghw_CreateTexture("Colormap3", pixels + size * size * 3, size, size, 0, 0x100001);
        delete pixels;
    }
    g_TerrainColors = (unsigned int *)fmem_AllocAlign(0x400000, 0x10, 0, "PolyTrn colormap", 0xa100);
    if (!g_TerrainColors) {
        err = "colormap";
        goto error;
    }
    for (i = 0; i < 0x400000; i += 4) {
        c = *(unsigned int *)((char *)map.data + i);
        a = c >> 24;
        *(unsigned int *)((char *)g_TerrainColors + i) = ((((a << 8) + (((c >> 16) & 0xff) * a >> 8)) << 8)
            + (((c >> 8) & 0xff) * a >> 8)) * 0x100 + ((c & 0xff) * a >> 8);
    }
    g_TerrainE70fec = fmem_AllocAlign(0x40000, 0x10, 0, "PolyTrn colormap2", 0xa100);
    if (!g_TerrainE70fec) {
        g_TerrainE70fec = 0;
        err = "colormipmap";
        goto error;
    }
    thr = (unsigned char)(g_WaterLevel >> 15);
    rowc = 0;
    out = 0;
    drow = depth;
    do {
        colc = rowc;
        dcol = drow;
        for (n = 0x100; n; n--) {
            cp = (unsigned char *)g_TerrainColors + colc;
            r = 0;
            o = (unsigned char *)g_TerrainE70fec + out;
            b = 0;
            g = 0;
            for (j = 0, k = 0; k < 0x1000; j++, k += 0x400) {
                d = dcol[j];
                for (i = 0; i < 4; i++) {
#ifdef DFSRC_MODERN
                    // the depth of each texel of the 4x4 block (the rows
                    // of the depth map are 0x400 bytes, as k steps); retail
                    // reads dcol[j], the first row (RETAIL_BUGS.md)
                    d = dcol[k + i];
#endif
                    if (d > thr) {
                        pp = cp + (k + i) * 4;
                        r += pp[2];
                        g += pp[1];
                        b += pp[0];
                    } else {
                        pp = cp + (k + i) * 4;
                        r += (pp[2] >> 2) + 0x20;
                        g += (pp[1] >> 2) + 0x20;
                        b += (pp[0] >> 2) + 0x30;
                    }
                }
            }
            o[2] = (unsigned char)((((unsigned char *)&g_TerrainColor)[2] * r) >> 12);
            o[1] = (unsigned char)((((unsigned char *)&g_TerrainColor)[1] * g) >> 12);
            o[0] = (unsigned char)(((g_TerrainColor & 0xff) * b) >> 12);
            colc += 0x10;
            dcol += 4;
            out += 4;
        }
        rowc += 0x4000;
        drow += 0x1000;
    } while (out < 0x40000);
    if (!g_TerrainStreams || !g_TerrainPShaders) {
        pixels = new int[map.width * map.height];
        w = map.width;
        half = w >> 1;
        size = map.width >> 1;
        dst = pixels;
        for (q = 0; q < 4; q++) {
            src = (int *)g_TerrainColors;
            if (q & 1)
                src += half * w;
            if (q & 2)
                src += half;
            for (y = 0; y < half; y++) {
                for (x = 0; x < half; x++)
                    *dst++ = src[x];
                src += w;
            }
        }
        g_TerrainTex[0] = Ghw_CreateTexture("Colormap0", pixels, size, size, 0, 0x100001);
        g_TerrainTex[1] = Ghw_CreateTexture("Colormap1", pixels + size * size, size, size, 0, 0x100001);
        g_TerrainTex[2] = Ghw_CreateTexture("Colormap2", pixels + size * size * 2, size, size, 0, 0x100001);
        g_TerrainTex[3] = Ghw_CreateTexture("Colormap3", pixels + size * size * 3, size, size, 0, 0x100001);
        delete pixels;
    }
    FreeImage(&map);
    buf = new unsigned int[0x10000];
    p = depth + 2;
    bp = buf;
    for (y = 0x100; y; y--) {
        pp = p;
        for (x = 0x100; x; x--) {
            *bp++ = ((pp[0x800] + pp[0x7fe] + pp[-2] + pp[0]) << 22) | 0xffffff;
            pp += 4;
        }
        p += 0x1000;
    }
    g_DepthSpinTex = Ghw_CreateTexture("depthspin", buf, 0x100, 0x100, 0, 0x140000);
    g_DepthSpinMat = Ghw_NewMaterial(g_DepthSpinTex, 0x40230);
    g_DepthSpinMat2 = Ghw_NewMaterial(g_DepthSpinTex, 0x40232);
    delete buf;
    for (i = 0; i < 16; i++)
        clip[i] = (i & 2) ? 0xff808080 : 0x808080;
    g_TerrainTex4 = Ghw_CreateTexture("PolyTrnClip", clip, 4, 4, 0, 0x140003);
    if (!g_TerrainStreams || !g_TerrainPShaders) {
        g_TerrainE75338 = Ghw_NewColorMaterial2(1, 2, 0x20620, 0);
        g_TileMat = Ghw_NewColorMaterial(1, 0x20620);
        g_ColorMats[0] = Ghw_NewMaterial(g_TerrainTex[0], 0x20621);
        g_ColorMats[1] = Ghw_NewMaterial(g_TerrainTex[1], 0x20621);
        g_ColorMats[2] = Ghw_NewMaterial(g_TerrainTex[2], 0x20621);
        g_ColorMats[3] = Ghw_NewMaterial(g_TerrainTex[3], 0x20621);
    } else {
        g_TerrainE75338 = Ghw_NewColorMaterial2(1, 2, 0x20650, 0);
        g_TileMat = Ghw_NewColorMaterial(1, 0x20650);
        memset(&desc, 0, sizeof(desc));
        desc.stage1.state[6] = 1;
        desc.stage1.state[2] = 1;
        desc.color[3] = 1;
        desc.color[0] = 2;
        desc.stage0.state[4] = 5;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 2;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        desc.stage1.state[4] = 5;
        desc.stage1.state[7] = 0x21;
        desc.stage1.state[0] = 3;
        desc.stage1.state[3] = 0;
        desc.color[1] = 5;
        desc.color[2] = 6;
        g_ColorMats[0] = Ghw_NewStageMaterial(g_TerrainTex[0], &desc, 0x20000);
        g_ColorMats[1] = Ghw_NewStageMaterial(g_TerrainTex[1], &desc, 0x20000);
        g_ColorMats[2] = Ghw_NewStageMaterial(g_TerrainTex[2], &desc, 0x20000);
        g_ColorMats[3] = Ghw_NewStageMaterial(g_TerrainTex[3], &desc, 0x20000);
    }
    g_TerrainSeaMat = Ghw_NewColorMaterial2(1, 0x19, 0x1060660, 0);
    g_TerrainSeaMat->Set44(1, 0, 0, 0);
    g_TerrainSeaMat->SetStage(1, 0xc, 0xc);
    g_TerrainE75a1c = Ghw_CreateMaterial(0, 0x100);
    for (i = 0; i < 7; i++) {
        ((FCOLOR *)g_FogWhite)[i].r = 1.0f;
        ((FCOLOR *)g_FogColors)[i].r = 1.0f;
        ((FCOLOR *)g_FogWhite)[i].g = 1.0f;
        ((FCOLOR *)g_FogColors)[i].g = 1.0f;
        ((FCOLOR *)g_FogWhite)[i].b = 1.0f;
        ((FCOLOR *)g_FogColors)[i].b = 1.0f;
        ((FCOLOR *)g_FogWhite)[i].a = 1.0f;
        ((FCOLOR *)g_FogColors)[i].a = 1.0f;
        GetLodStream(i)->SetUnknown2010(0x3f800000);
    }
    noise = new int[0x10000];
    v = 0;
    for (y = 0; y < 0x80; y++) {
        np = noise + v;
        for (x = 0; x < 0x80; x++) {
            if ((y ^ x) & 1)
                *np = 0xffff40c0;
            else
                *np = 0xffffc040;
            v++;
            np++;
        }
    }
    g_TerrainTempTex = Ghw_CreateTexture("PolyTrnTemp", noise, 0x80, 0x80, 0, 0);
    delete noise;
    buf = new unsigned int[0x10000];
    col = 0xff000000;
    bp = buf;
    for (y = 0x100; y; y--) {
        for (x = 0x100; x; x--) {
            v = (RandomD() & 0xf) - 8;
            if (v < 0) {
                ((unsigned char *)&col)[2] = (unsigned char)(v - (RandomD() & 3) - 0x80);
                ((unsigned char *)&col)[1] = (unsigned char)(v - (RandomD() & 3) - 0x80);
                ((unsigned char *)&col)[0] = (unsigned char)(v - (RandomD() & 3) - 0x80);
            } else {
                ((unsigned char *)&col)[2] = (unsigned char)((RandomD() & 3) + v - 0x80);
                ((unsigned char *)&col)[1] = (unsigned char)((RandomD() & 3) + v - 0x80);
                ((unsigned char *)&col)[0] = (unsigned char)((RandomD() & 3) + v - 0x80);
            }
            *bp++ = col;
        }
    }
    g_TerrainNoiseTex = Ghw_CreateTexture("PolyTrnNoise", buf, g_TargetSize, g_TargetSize, 0, 0);
    g_TileDetailMat = Ghw_NewMaterial(g_TerrainNoiseTex, 0x428);
    delete buf;
    memset(&desc, 0, sizeof(desc));
    if (!g_TerrainStreams) {
        desc.color[0] = 2;
        desc.stage0.state[4] = 5;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 2;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        desc.stage1.state[4] = 6;
        desc.stage1.state[6] = 2;
        desc.stage1.state[7] = 1;
        desc.stage1.state[0] = 2;
        desc.stage1.state[2] = 1;
        desc.stage1.state[3] = 1;
        desc.color[3] = 0;
        g_TerrainMat = PermMaterial(1, 2, 0, 0, GPERM(desc), 0x1020000);
        g_TerrainLitMat = 0;
        g_TerrainLitMat2 = 0;
    } else if (!g_TerrainPShaders) {
        desc.color[0] = 2;
        desc.stage0.state[4] = 5;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 2;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        desc.stage1.state[4] = 6;
        desc.stage1.state[6] = 2;
        desc.stage1.state[7] = 1;
        desc.stage1.state[0] = 2;
        desc.stage1.state[2] = 1;
        desc.stage1.state[3] = 1;
        desc.color[3] = 0;
        g_TerrainMat = PermMaterial(1, 2, 0, 0, GPERM(desc), 0x1020000);
        g_TerrainMat->Set44(1, 0, 0, 0);
        g_TerrainLitMat = Ghw_NewColorMaterial2(1, 2, 0x1000628, 0);
        g_TerrainLitMat->Set44(1, 0, 0, 0);
        desc.color[3] = 1;
        desc.color[1] = 2;
        desc.color[2] = 2;
        g_TerrainLitMat2 = PermMaterial(1, 2, 0, 0, GPERM(desc), 0x1020002);
        g_TerrainLitMat2->Set44(1, 0, 0, 0);
    } else {
        desc.stage0.state[4] = 5;
        desc.stage1.state[4] = 5;
        desc.stage2.state[4] = 5;
        desc.color[0] = 3;
        desc.stage0.state[6] = 2;
        desc.stage0.state[7] = 0;
        desc.stage0.state[0] = 2;
        desc.stage0.state[2] = 2;
        desc.stage0.state[3] = 0;
        desc.stage1.state[6] = 2;
        desc.stage1.state[7] = 1;
        desc.stage1.state[0] = 2;
        desc.stage1.state[2] = 1;
        desc.stage1.state[3] = 1;
        desc.stage2.state[6] = 1;
        desc.stage2.state[7] = 0x21;
        desc.stage2.state[0] = 2;
        desc.stage2.state[2] = 1;
        desc.stage2.state[3] = 1;
        desc.color[3] = 0;
        g_TerrainMat = PermMaterial(1, 2, 0, 0, GPERM(desc), 0x1020000);
        g_TerrainMat->Set44(1, 0, 0, 0);
        g_TerrainLitMat = Ghw_NewColorMaterial(1, 0x1000626);
        g_TerrainLitMat->Set44(1, 0, 0, 0);
        desc.color[3] = 1;
        desc.color[1] = 2;
        desc.color[2] = 2;
        g_TerrainLitMat2 = PermMaterial(1, 2, 0, 0, GPERM(desc), 0x1020002);
        g_TerrainLitMat2->Set44(1, 0, 0, 0);
    }
    g_TileShadowMat = Ghw_NewMaterial(g_TerrainTempTex, 0x1000626);
    g_CraterTex[0] = LoadTexture("trscrch1.tga", 0, 0);
    g_CraterMats[0] = Ghw_NewMaterial(g_CraterTex[0], 0x300628);
    g_CraterTex[1] = LoadTexture("trscrch2.tga", 0, 0);
    g_CraterMats[1] = Ghw_NewMaterial(g_CraterTex[1], 0x300628);
    g_CraterTex[2] = LoadTexture("trscrch3.tga", 0, 0);
    g_CraterMats[2] = Ghw_NewMaterial(g_CraterTex[2], 0x300628);
    g_CraterTex[3] = 0;
    g_CraterMats[3] = 0;
    g_CraterTex[4] = LoadTexture("qburn01.tga", 0, 0);
    g_CraterMats[4] = Ghw_NewMaterial(g_CraterTex[4], 0x300628);
    g_TerrainE75234 = 0;
    LoadColorMap(g_PolyFiles.tga);
    memset(g_TileTsd, 0, sizeof(g_TileTsd));
    if (file_ExistsEx(g_PolyFiles.tsd))
        ParseFile(g_PolyFiles.tsd, (void *)TsdIndex, 0);
    g_9f52b0 = g_PolyFiles.unknown1010;
    delete depth;
    return;
error:
    AddError(1, "Polytrn", err);
}

unsigned char *g_DepthMips[10];                              // 0xe70f38, by the level (TerrainSight reads level 1)

// The height of the texel x, y of the height map (the map wraps).
inline int MapHeight(int x, int y)
{
    return g_HeightMap[(x & 0x3ff) + ((y & 0x3ff) << 10)];
}

// An entry of a level of g_DepthMips.
struct MIPENTRY {
    unsigned char lo;                           // +0, the lowest height
    unsigned char hi;                           // +1, the highest height
};

// The entry x, y of a level that is w entries wide.
inline MIPENTRY MipAt(MIPENTRY *level, int w, int x, int y)
{
    return level[y * w + x];
}

// 0x53e6f0: the mips of the height map: in each entry the lowest and the
// highest height (in 1/128) of 3x3 texels, then of 2x2 entries of the
// level before, down to 1x1; g_QuadHeights from the smallest level.
// The loops go over the entries of the new level: VC6 makes the pointers.
// `n = 0;` is the first statement that names a variable of the loops:
// this sets the order in which VC6 loads n, the level pointer and size
// again after the loop of y.
extern "C" void MakeDepthMips(void)
{
    unsigned char *levels[16];
    unsigned char *p;
    unsigned char *cur;
    MIPENTRY *src;
    int size, n;
    int x, y;
    int h0, h1, h2, h3, h4, h5, h6, h7, h8;
    int lo, hi;
    unsigned char **q;
    MIPENTRY e0, e1, e2, e3;
    unsigned char ml, mh;

    g_TerrainE722b8 = fmem_AllocAlign(0xaaaac, 16, 0, "PolyTrn mips", 0xa100);
    if (!g_TerrainE722b8) {
        AddError(1, "Polytrn", "depthmapm");
        return;
    }
    cur = (unsigned char *)g_TerrainE722b8;
    n = 0;
    size = 0x200;
    p = cur;
    levels[n++] = cur;
    for (y = 0; y < 0x200; y++) {
        for (x = 0; x < 0x200; x++) {
            h0 = MapHeight(x * 2, y * 2);
            h1 = MapHeight(x * 2, y * 2 + 1);
            h2 = MapHeight(x * 2, y * 2 + 2);
            h3 = MapHeight(x * 2 + 1, y * 2);
            h4 = MapHeight(x * 2 + 1, y * 2 + 1);
            h5 = MapHeight(x * 2 + 1, y * 2 + 2);
            h6 = MapHeight(x * 2 + 2, y * 2);
            h7 = MapHeight(x * 2 + 2, y * 2 + 1);
            h8 = MapHeight(x * 2 + 2, y * 2 + 2);
            lo = h0;
            if (h1 < lo)
                lo = h1;
            if (h2 < lo)
                lo = h2;
            if (h3 < lo)
                lo = h3;
            if (h4 < lo)
                lo = h4;
            if (h5 < lo)
                lo = h5;
            if (h6 < lo)
                lo = h6;
            if (h7 < lo)
                lo = h7;
            if (h8 < lo)
                lo = h8;
            hi = h0;
            if (h1 > hi)
                hi = h1;
            if (h2 > hi)
                hi = h2;
            if (h3 > hi)
                hi = h3;
            if (h4 > hi)
                hi = h4;
            if (h5 > hi)
                hi = h5;
            if (h6 > hi)
                hi = h6;
            if (h7 > hi)
                hi = h7;
            if (h8 > hi)
                hi = h8;
            p[0] = lo >> 7;
            p[1] = (hi + 0x7f) >> 7;
            p += 2;
        }
    }
    do {
        src = (MIPENTRY *)cur;
        cur = p;
        size >>= 1;
        levels[n++] = p;
        for (y = 0; y < size; y++) {
            for (x = 0; x < size; x++) {
                e0 = MipAt(src, size * 2, x * 2, y * 2);
                e1 = MipAt(src, size * 2, x * 2, y * 2 + 1);
                e2 = MipAt(src, size * 2, x * 2 + 1, y * 2);
                e3 = MipAt(src, size * 2, x * 2 + 1, y * 2 + 1);
                ml = e0.lo;
                if (e1.lo < ml)
                    ml = e1.lo;
                if (e2.lo < ml)
                    ml = e2.lo;
                if (e3.lo < ml)
                    ml = e3.lo;
                mh = e0.hi;
                if (e1.hi > mh)
                    mh = e1.hi;
                if (e2.hi > mh)
                    mh = e2.hi;
                if (e3.hi > mh)
                    mh = e3.hi;
                p[0] = ml;
                p[1] = mh;
                p += 2;
            }
        }
    } while (size > 1);
    n--;
    if (n >= 0) {
        q = g_QuadHeights;
        do {
            *q++ = levels[n];
            g_DepthMips[n] = levels[n];
        } while (--n >= 0);
    }
    g_DepthMipLevel = 0;
}

// The index in the height map of the point x, y (16.16).
inline int ShadowIndex(int x, int y)
{
    int ix = (x >> 16) & 0x3ff;
    int iy = (y >> 16) & 0x3ff;
    return (ix << 10) + iy;
}

// 0x53e9f0: the shadow map of the terrain (1024x1024
// heights): the file .smp of the map, else made from the height map (the
// sun is low in y), and saved when g_MakeShadows is set.
// near: same size; in the loop of k retail loads the row to ebx and loads
// g_HeightMap after the add, ours loads the row to ecx and g_HeightMap
// before the add (3 instructions). Found: the index comes from an inline
// function with the two 16.16 coordinates (then VC6 does not fold the
// shifts of x); `v = y << 16` in the initialiser of the loop of x stops
// the strength reduction of y; the loop of the file reads 32-bit pixels
// with one index. Tried for the rest: the terms of the index in the other
// order, compound operators in the inline, the height read before or after
// `h -= 0x10000`, the height in the test, an unsigned index, `p +=` in the
// argument, a local pointer to the height map; the index written two times
// gives retail's registers but a common `idx * 2`.
// Wave 5 (no change, or 592 bytes): the index assigned in the subscript,
// `p +=` in the call, the height through an inline function, the shift by
// 10 in the initialiser of ix or as `ix <<= 10`, `iy += ix`, the
// parameters used as the locals.
extern "C" void LoadShadowMap(void)
{
    char path[0x104];
    IMAGEFILE img;
    int y, x;
    int p, h, lit, k, row, idx, hh, lim, i, v;
    int *buf;

    if (!g_HeightMap)
        return;
    g_TerrainE75e54 = (unsigned short *)fmem_AllocAlign(0x200000, 16, 0, "PolyTrn Shd", 0xa100);
    if (!g_TerrainE75e54) {
        AddError(1, "Polytrn", "shadowmap");
        return;
    }
    memset(g_TerrainE75e54, 0, 0x200000);
    strcpy(path, g_9f1f62);
    SetExtension(path, "smp");
    if (file_ExistsEx(path) && !g_MakeShadows) {
        InitImage(&img);
        if (!LoadPicture(&img, path))
            for (i = 0; i < 0x100000; i++)
                g_TerrainE75e54[i] = ((int *)img.data)[i] & 0xff;
        FreeImage(&img);
        return;
    }
    for (y = 0; y < 0x400; y++) {
        LoadProgressNow();
        for (x = 0, v = y << 16; x < 0x400; x++) {
            p = v - 0xb33300;
            row = x << 16;
            h = 0x1000000;
            lit = 0;
            for (k = 0; k < 0x100; k++) {
                p += 0xb333;
                idx = ShadowIndex(row, p);
                hh = g_HeightMap[idx];
                h -= 0x10000;
                lim = h >> 8;
                if (hh >= lim)
                    lit = 1;
                else if (!lit)
                    continue;
                if (g_TerrainE75e54[idx] < lim)
                    g_TerrainE75e54[idx] = lim;
            }
        }
    }
    if (g_MakeShadows) {
        buf = new int[0x100000];
        for (i = 0; i < 0x100000; i++) {
            v = g_TerrainE75e54[i] >> 7;
            buf[i] = ((((v << 8) + v) << 8) + v << 8) + v;
        }
        img.data = buf;
        img.width = 0x400;
        img.height = 0x400;
        SaveImage(&img, path);
        delete buf;
    }
}

// 0x53ec40: the foliage map (the flags of the tiles).
extern "C" void LoadFoliageMap(void)
{
    PICTURE pic;
    int n, w, i;

    InitPicture(&pic);
    if (!LoadPcxPicture(&pic, g_PolyFiles.foliagemap)) {
        g_TileFlags = (unsigned char *)fmem_AllocAlign(pic.width * pic.height, 16, 0,
                                                       "PolyTrn Foliagemap", 0xa100);
        memcpy(g_TileFlags, pic.data, pic.width * pic.height);
        g_TileFlagsPitch = pic.width;
        n = 0;
        for (w = pic.width; (unsigned)w > 1; w = (unsigned)w >> 1)
            n++;
        g_TileFlagsShift = n;
        for (i = 0; i < pic.width * pic.height; i++)
            g_TileFlags[i] = StreamKeyMask(g_TileFlags[i]);
    }
    FreePicture(&pic);
}

POLYFILES g_PolyFiles;                                       // 0xe71030
int g_HeightScale;                                           // 0xe6d9d0

// 0x53ed20: the height map (1024x1024 bytes in the file g_PolyFiles.depthmap,
// times g_HeightScale), smoothed in each quarter (1 2 1, 2 4 2, 1 2 1).
// near: the strength reduction of the inner loops (retail tests y against
// the end with another variable). Retail keeps y * 0x400 as the induction
// of the store and adds x (a slot that the i loop increments) in each
// iteration; ours puts x into the induction. Tried: the index as
// "x + y * 0x400", "(y << 10) + x", "(qy + j) * 0x400 + x", "... + qx + i".
extern "C" void LoadDepthMap(void)
{
    unsigned char *buf;
    unsigned char *p;
    int i;
    int x, y;
    int qx, qy;
    int xm, xp;
    int j;

    if (g_HeightMap)
        return;
    g_HeightMap = (unsigned short *)fmem_AllocAlign(0x200000, 16, 0, "PolyTrn Depth", 0xa100);
    if (!g_HeightMap) {
        AddError(1, "Polytrn", "depthmap");
        if (!g_HeightMap)
            return;
    }
    if (!file_ExistsEx(g_PolyFiles.depthmap))
        return;
    file_OpenEx(g_PolyFiles.depthmap);
    buf = (unsigned char *)malloc(0x100000);
    p = buf;
    for (i = 0x400; i; i--) {
        file_ReadEx(p, 0x400);
        p += 0x400;
    }
    file_CloseEx();
    for (y = 0; y < 0x400; y++)
        for (x = 0; x < 0x400; x++)
            g_HeightMap[y * 0x400 + x] = buf[(y & 0x3ff) * 0x400 + (x & 0x3ff)] * g_HeightScale;
    for (qx = 0; qx < 0x400; qx += 0x200) {
        for (qy = 0; qy < 0x400; qy += 0x200) {
            for (i = 2; i < 500; i++) {
                x = qx + i;
                xm = x - 1 & 0x3ff;
                xp = x + 1 & 0x3ff;
                for (j = 2; j < 500; j++) {
                    y = qy + j;
                    g_HeightMap[y * 0x400 + x] =
                        (((buf[((y - 1) & 0x3ff) * 0x400 + (x & 0x3ff)] +
                           buf[(y & 0x3ff) * 0x400 + (x & 0x3ff)] * 2 +
                           buf[(y & 0x3ff) * 0x400 + xp] +
                           buf[(y & 0x3ff) * 0x400 + xm] +
                           buf[((y + 1) & 0x3ff) * 0x400 + (x & 0x3ff)]) * 2 +
                          buf[((y - 1) & 0x3ff) * 0x400 + xp] +
                          buf[((y - 1) & 0x3ff) * 0x400 + xm] +
                          buf[((y + 1) & 0x3ff) * 0x400 + xp] +
                          buf[((y + 1) & 0x3ff) * 0x400 + xm]) * g_HeightScale) >> 4;
                }
            }
        }
    }
    free(buf);
}

// 0x53efb0: frees the render targets of the tiles inside the bounds.
// The field key is read again in each expression, not kept in a local:
// with a local, the pointer of the loop points at oy, not at key.
// "* 0x10000" keeps the shift of the sum (with "<< 16" VC6 folds it into
// one mask and add).
void InvalidateTargets(int *lo, int *hi)
{
    int i;
    int size;
    int x;
    int y;

    for (i = 0; i < 72; i++) {
        if (g_TerrainTargets[i].key == -1)
            continue;
        size = 0x400 >> g_TerrainTargets[i].level;
        x = (((g_TerrainTargets[i].key >> 16) & 0x1ff) + g_TerrainTargets[i].oy) * 0x10000;
        y = -((g_TerrainTargets[i].key & 0x1ff) + g_TerrainTargets[i].ox) * 0x10000;
        if (lo[0] <= x + (size << 16) && lo[1] <= y && hi[0] >= x
            && hi[1] >= y - (size << 16)) {
            g_TerrainTargets[i].key = -1;
            g_TerrainTargets[i].unknown10 = 0;
        }
    }
}

// 0x53f040: the loop of InvalidateTargets is written again here (retail
// does not inline this function into its callers).
void AddCrater(int kind, int x, int y, int w, int h)
{
    CRATER *c;
    int *lo;
    int *hi;
    int i;
    int size;

    if (g_TerrainE75234 >= 0x1000)
        return;
    c = &g_Craters[g_TerrainE75234++];
    c->kind = kind;
    c->x0 = x - w;
    c->y0 = y - h;
    c->x1 = x + w;
    c->y1 = y + h;
    lo = &c->x0;
    hi = &c->x1;
    for (i = 0; i < 72; i++) {
        if (g_TerrainTargets[i].key == -1)
            continue;
        size = 0x400 >> g_TerrainTargets[i].level;
        x = (((g_TerrainTargets[i].key >> 16) & 0x1ff) + g_TerrainTargets[i].oy) * 0x10000;
        y = -((g_TerrainTargets[i].key & 0x1ff) + g_TerrainTargets[i].ox) * 0x10000;
        if (lo[0] <= x + (size << 16) && lo[1] <= y && hi[0] >= x
            && hi[1] >= y - (size << 16)) {
            g_TerrainTargets[i].key = -1;
            g_TerrainTargets[i].unknown10 = 0;
        }
    }
}

// 0x53f110
void SetTerrainDetail(float detail, int a, int b, int c)
{
    if (detail < 0.0f)
        detail = 0.0f;
    else if (detail > 1.0f)
        detail = 1.0f;
    g_652bd0 = detail;
    g_TerrainA8 = a;
    g_TerrainAc = c;
    g_TerrainB0 = b;
    g_TerrainDetail2 = detail * 0.75f + 0.25f;
}

// 0x53f180
void SetTerrainColor(unsigned int c)
{
    g_TerrainColor = c | 0xff000000;
    g_TerrainShade = ((c >> 1) & 0x7f7f7f) | 0xff000000;
}

struct SECTOR;
struct SECTORDATA;
SECTORDATA *g_SectorData;                                    // 0xe6f274
SECTOR *g_Sectors;                                           // 0xe6f300
void *g_TerrainE70fec;                                       // 0xe70fec
void *g_TerrainE722b8;                                       // 0xe722b8
int g_NumSectors;                                            // 0xe722cc
void *g_TerrainE75330;                                       // 0xe75330
extern "C" void FreeLodData(void);                           // 0x538b00

int g_PolyLeft;                                              // 0xe89ecc
int g_PolyUp;                                                // 0xe6f318
GHWCAPS g_TerrainCaps;                                       // 0xe75258
class GHW;
extern "C++" GHW g_Ghw;
#define g_e9e5a0 (*(int *)((char *)&g_Ghw + 0x40)) // g_Ghw+0x40; 0xe9e5a0, 'P' or 'I'
extern int g_IsHost;                                         // 0x9f2190 (links.cpp)
extern SECTORDATA *g_SectorData;                             // 0xe6f274
extern SECTOR *g_Sectors;                                    // 0xe6f300
extern int g_NumSectors;                                     // 0xe722cc
extern void *g_TerrainE75330;                                // 0xe75330, the tile types (the charmap)
extern "C" {
void InitLods(int size, int min, int c, char *name);         // 0x538ab0 (polytrn.cpp)
void SetTerrainParams(int a, int b, int c, int d, int e, int f, int g, int h); // 0x5389e0
void SetTerrainScale(int scale);                             // 0x538a30
int file_SetDiskFirst(int on);                               // 0x563fa0
void *file_LoadFileEx(char *name);                           // 0x564890
void fmem_SetId(void *p, int id);                            // 0x563a40
}

// The sectors of a multiplayer map from the file name: 0 when the file is
// not there or is not a file of sectors (InitPolytrn has it inline).
static int LoadSectors(char *name)
{
    int old = file_SetDiskFirst(1);

    if (!file_ExistsEx(name)) {
        g_SectorData = 0;
        g_Sectors = 0;
        g_NumSectors = 0;
        file_SetDiskFirst(old);
        return 0;
    }
    g_SectorData = (SECTORDATA *)file_LoadFileEx(name);
    if (g_SectorData) {
        fmem_SetId(g_SectorData, 0xa100);
        if (g_SectorData->magic != 'til0') {
            fmem_Free(g_SectorData);
            g_SectorData = 0;
            g_Sectors = 0;
            g_NumSectors = 0;
            file_SetDiskFirst(old);
            return 0;
        }
        g_Sectors = g_SectorData->sectors;
        g_NumSectors = g_SectorData->count;
    }
    file_SetDiskFirst(old);
    return 1;
}

// 0x53f1b0: starts the polygon terrain of a map: its files and settings,
// the height map and its LODs and mips, the tile types, the foliage map,
// the quad tree, the shadow map and, in a replay, the sectors.
// The two masks are made from the globals g_PolyLeft and g_PolyUp (VC6
// keeps their values in registers over the copy of the cells), and the
// shift of the tile types is counted in a local and stored one time.
extern "C" void InitPolytrn(POLYTRN *pt)
{
    PICTURE pic;
    unsigned int w;
    int x, y;

    memcpy(&g_PolyFiles, pt, sizeof(g_PolyFiles));
    if (pt->unknown1038) {
        g_TargetSize = 0x100;
        g_TerrainTargetSize = 0x200;
    } else {
        g_TargetSize = 0x80;
        g_TerrainTargetSize = 0x100;
    }
    g_PolyLeft = pt->left;
    g_PolyUp = pt->up;
    for (x = 0; x < 16; x++)
        for (y = 0; y < 16; y++)
            g_Blocks[y * 16 + x] = pt->cells[y][x];
    g_BlockXMask = g_PolyLeft ? 0 : -0x10;
    g_BlockYMask = g_PolyUp ? 0 : -0x10;
    g_BlockX0 = pt->unknown1008[0];
    g_BlockY0 = pt->unknown1008[1];
    g_HeightScale = pt->unknown1010;
    Ghw_GetDeviceCaps(&g_TerrainCaps);
    if (g_TerrainCaps.streams) {
        g_TerrainStreams = 1;
        g_TerrainPShaders = g_TerrainCaps.pshaders != 0;
        if (g_e9e5a0 == 'P' || g_e9e5a0 == 'I')
            g_TerrainStreams = 0;
    } else {
        g_TerrainStreams = 0;
        g_TerrainPShaders = 0;
    }
    LoadDepthMap();
    if (!g_HeightMap)
        return;
    LoadProgressNow();
    InitLods(0x400, 0x40, (int)g_HeightMap, pt->polydata);
    SetTerrainParams(pt->unknown1014[0], pt->unknown1014[1], pt->unknown1014[2],
                     pt->unknown1014[3], pt->unknown1014[4], pt->unknown1014[5],
                     pt->unknown1014[6], pt->unknown1014[7]);
    SetTerrainScale(pt->unknown1034);
    LoadProgressNow();
    MakeDepthMips();
    if (!g_TerrainE722b8)
        return;
    LoadProgressNow();
    InitPicture(&pic);
    if (!LoadPcxPicture(&pic, g_PolyFiles.charmap)) {
        g_TerrainE75330 = fmem_AllocAlign(pic.width * pic.height, 16, 0, "PolyTrn Charmap", 0xa100);
        memcpy(g_TerrainE75330, pic.data, pic.width * pic.height);
        x = 0;
        g_TileTypePitch = pic.width;
        for (w = g_TileTypePitch; w > 1; w >>= 1)
            x++;
        g_TileTypeShift = x;
    }
    FreePicture(&pic);
    LoadFoliageMap();
    LoadProgressNow();
    g_QuadTree = new QUADNODE(0x400, 0x40, 0, 0);
    LoadProgressNow();
    LoadShadowMap();
    if (g_IsHost && !LoadSectors(pt->til2))
        LoadSectors(pt->til);
}

// 0x53f5e0: frees the maps of the terrain.
void ResetTerrainMaps(void)
{
    if (g_SectorData) {
        fmem_Free(g_SectorData);
        g_SectorData = 0;
        g_Sectors = 0;
        g_NumSectors = 0;
    }
    if (g_HeightMap) {
        fmem_Free(g_HeightMap);
        g_HeightMap = 0;
    }
    if (g_TerrainE75e54) {
        fmem_Free(g_TerrainE75e54);
        g_TerrainE75e54 = 0;
    }
    if (g_TerrainE75330) {
        fmem_Free(g_TerrainE75330);
        g_TerrainE75330 = 0;
    }
    if (g_TileFlags) {
        fmem_Free(g_TileFlags);
        g_TileFlags = 0;
    }
    if (g_TerrainColors) {
        fmem_Free(g_TerrainColors);
        g_TerrainColors = 0;
    }
    if (g_TerrainE70fec) {
        fmem_Free(g_TerrainE70fec);
        g_TerrainE70fec = 0;
    }
    if (g_TerrainE722b8) {
        fmem_Free(g_TerrainE722b8);
        g_TerrainE722b8 = 0;
    }
    if (g_QuadTree) {
        delete g_QuadTree;
        g_QuadTree = 0;
    }
    FreeLodData();
}

// 0x53f6e0: frees the vertex streams of the terrain (the device is lost).
// The name is that of the callers (render1.h); a better name is
// ReleaseTerrainStreams.
void Unknown53f6e0(void)
{
    FreeStreams();
    FreeLodStreams();
}

// 0x53f6f0
void ResetTerrainTargets(void)
{
    int i;

    RestoreLodStreams();
    ResetStreams();
    for (i = 0; i < 72; i++) {
        g_TerrainTargets[i].key = -1;
        g_TerrainTargets[i].level = -1;
        g_TerrainTargets[i].unknown10 = 0;
    }
}

// 0x53f720
void TerrainFn53f720(int a)
{
    memset(g_TerrainE752dc, 0, sizeof(g_TerrainE752dc));
    UpdateTerrain((TERRAINVIEW *)a);
}

// 0x53f750
void TerrainFn53f750(int *a, int *b)
{
    VECTOR v1;
    VECTOR v2;

    D3DToVec(&v1, &g_TerrainE89ec0);
    D3DToVec(&v2, &g_TerrainE6d950);
    *a = v1.z;
    *b = v2.z;
}

// 0x53f790
void TerrainFn53f790(int a)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();

    dev->SetRenderState(D3DRS_AMBIENT, 0xffffff);
    DrawTerrainTiles((TERRAINVIEW *)a);
    dev->SetRenderState(D3DRS_LIGHTING, 0);
}

// 0x53f7d0
void ResetTerrainState(void)
{
    int i;

    g_TerrainE75234 = 0;
    for (i = 0; i < 72; i++) {
        g_TerrainTargets[i].key = -1;
        g_TerrainTargets[i].unknown10 = 0;
    }
    g_TerrainDrawOn = !g_TerrainDrawOn;
}

// 0x53f810: the colour of the terrain at (x, y) (16.16).
unsigned int TerrainColorAt(int x, int y)
{
    return g_TerrainColors[(((-y >> 16) & 0x3ff) << 10) + ((x >> 16) & 0x3ff)];
}

// 0x53f840: the same, lit by g_TerrainColor.
unsigned int TerrainLightAt(int x, int y)
{
    unsigned int c;
    unsigned int r;
    int v;

    c = g_TerrainColors[(((-y >> 16) & 0x3ff) << 10) + ((x >> 16) & 0x3ff)];
    v = ((unsigned int)((unsigned char *)&g_TerrainColor)[2] * ((unsigned char *)&c)[2]) >> 7;
    if (v > 255)
        v = 255;
    ((unsigned char *)&r)[2] = v;
    v = ((unsigned int)((unsigned char *)&g_TerrainColor)[1] * ((unsigned char *)&c)[1]) >> 7;
    if (v > 255)
        v = 255;
    ((unsigned char *)&r)[1] = v;
    v = ((unsigned int)((unsigned char *)&g_TerrainColor)[0] * ((unsigned char *)&c)[0]) >> 7;
    if (v > 255)
        v = 255;
    ((unsigned char *)&r)[3] = ((unsigned char *)&c)[3];
    ((unsigned char *)&r)[0] = v;
    return r;
}

// 0x53f8f0: a crater of a weapon of the given kind.
void AddWeaponCrater(int x, int y, int kind)
{
    switch (kind) {
    case 1:
        AddCrater(rand() % 3, x, y, 0x4000, 0x4000);
        break;
    case 2:
    case 7:
        AddCrater(rand() % 3, x, y, 0x40000, 0x40000);
        break;
    case 8:
        AddCrater(4, x, y, 0xc0000, 0x140000);
        break;
    }
}

// 0x53f9a0
void AddSizedCrater(int x, int y, int kind, int size)
{
    switch (kind) {
    case 1:
    case 2:
    case 7:
        AddCrater(rand() % 3, x, y, size, size);
        break;
    case 8:
        AddCrater(4, x, y, size, size);
        break;
    }
}

// 0x53fa20
void InvalidateTargets2(int *lo, int *hi)
{
    InvalidateTargets(lo, hi);
}
