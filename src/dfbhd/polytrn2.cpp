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
unsigned char *g_ShadeMap;                                   // 0xe70f44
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
    void Draw(TERRAINVIEW *v, int a, int b);                     // 0x53a530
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
extern "C" void SetDetailAngle(float a)
{
    double c;

    g_DetailRot1[1] = 0;
    g_DetailRot1[3] = 0;
    g_DetailRot2[1] = 0;
    g_DetailRot2[3] = 0;
    g_DetailAngle = a * 0.5f;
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
int g_View50;                                                // 0xe71024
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
// near (748 of 783 bytes): retail walks a copy of the first corner (a
// vector copied as dwords), adds the terms of the plane in the order x, z,
// y and has one return for each test.
int QUADNODE::Behind(float *plane, float *m)
{
    float px, py, pz;
    float ax, ay, az;
    float bx, by, bz;
    float cx, cy, cz;
    float x, y, z;
    float d;

    x = x0 + (float)(g_DrawBlockY << 9);
    y = g_DrawBlockKey ? 0.0f : y0;
    z = z0 + (float)(g_DrawBlockX << 9);
    px = x * m[0] + y * m[4] + z * m[8] + m[12];
    py = x * m[1] + y * m[5] + z * m[9] + m[13];
    pz = x * m[2] + y * m[6] + z * m[10] + m[14];
    d = x1 - x0;
    ax = d * m[0];
    ay = d * m[1];
    az = d * m[2];
    if (g_DrawBlockKey) {
        bz = 0.0f;
        by = 0.0f;
        bx = 0.0f;
    } else {
        d = y1 - y0;
        bx = d * m[4];
        by = d * m[5];
        bz = d * m[6];
    }
    d = z1 - z0;
    cx = d * m[8];
    cy = d * m[9];
    cz = d * m[10];
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px += ax;
    py += ay;
    pz += az;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px += cx;
    py += cy;
    pz += cz;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px -= ax;
    py -= ay;
    pz -= az;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px += bx;
    py += by;
    pz += bz;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px -= cx;
    py -= cy;
    pz -= cz;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px += ax;
    py += ay;
    pz += az;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
        return 0;
    px += cx;
    py += cy;
    pz += cz;
    if (plane[0] * px + plane[1] * py + plane[2] * pz + plane[3] > 0.0f)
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
    int a;                                      // +0x00
    int b;                                      // +0x04
    int unknown08;
    int c;                                      // +0x0c
    int d;                                      // +0x10
    int unknown14[2];
};

int g_NumDrawTiles;                                          // 0xe6f328
DRAWTILE g_DrawTiles[224];                                   // 0xe6f330, the count is not known (224 fill the space to 0xe70bb4)
int g_LodIds[7][32];                                         // 0xe70bb4
int g_TerrainE70fe8;                                         // 0xe70fe8
int g_LodCounts[7];                                          // 0xe75e24
extern "C" int FindLod(int i, int *ids, int n, int max);     // 0x538720 (rstream3.cpp)
extern "C" void DrawTile(int a, int b, int c, int d);        // 0x53c730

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
        DrawTile(g_DrawTiles[i].b, g_DrawTiles[i].a, g_DrawTiles[i].c, g_DrawTiles[i].d);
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
extern int g_ColorMapSum;                                    // 0x9f52ac (gameloop.cpp)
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

// 0x53ce80: draws a quad of the colour map: rect is the place on the
// screen (left, top, right, bottom), uv the place in the map. flags: 1
// mirrors u, 2 mirrors v, 4 turns the quad. The coordinates move half a
// texel to the inside.
// A vertex of GLib2 (GVERTEX without its destructor).
struct MAPVERTEX {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

void DrawMapQuad(float *uv, float *rect, DWORD color, unsigned char flags)
{
    MAPVERTEX v[4];
    float t;
    float du;
    float dv;

    v[0].x = rect[0];
    v[0].y = rect[1];
    v[1].x = rect[2];
    v[1].y = rect[1];
    v[2].x = rect[0];
    v[2].y = rect[3];
    v[3].x = rect[2];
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
    v[0].diffuse = color;
    v[1].diffuse = color;
    v[2].diffuse = color;
    v[3].diffuse = color;
    v[0].specular = 0xff000000;
    v[1].specular = 0xff000000;
    v[2].specular = 0xff000000;
    v[3].specular = 0xff000000;
    v[0].z = 0.5f;
    v[1].z = 0.5f;
    v[2].z = 0.5f;
    v[3].z = 0.5f;
    v[0].rhw = 1.0f;
    v[1].rhw = 1.0f;
    v[2].rhw = 1.0f;
    v[3].rhw = 1.0f;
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
// near: retail tests the address of the table before the loop.
int TsdIndex(TSDLINE *l)
{
    int idx = 0;
    int n;
    TSDNAME *t;

    if (l) {
        for (n = 0, t = g_TsdNames; t->name; n++, t++) {
            if (!_stricmp(l->value, t->name)) {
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
struct FCOLOR {
    float r, g, b, a;
};

FCOLOR g_FogColors[7];                                       // 0xe6d960
FCOLOR g_FogWhite[7];                                        // 0xe70f78

// 0x53d3d0: the colours of the terrain for the fog colour fog and the
// ambient colour; g_TerrainColor0 is the ambient part of them.
// near: retail keeps r, g and b on the FPU stack in the loop (here they are
// copied with integer moves).
void SetTerrainFog(CColor fog, GColor ambient)
{
    D3DXCOLOR f(((unsigned char *)&fog)[2] * (1.0f / 255.0f),
                ((unsigned char *)&fog)[1] * (1.0f / 255.0f),
                ((unsigned char *)&fog)[0] * (1.0f / 255.0f), 1.0f);
    D3DXCOLOR a(((unsigned char *)&ambient)[2] * (1.0f / 255.0f),
                ((unsigned char *)&ambient)[1] * (1.0f / 255.0f),
                ((unsigned char *)&ambient)[0] * (1.0f / 255.0f), 1.0f);
    float sr, sg, sb;
    float r, g, b;
    int i;

    r = f.r * 0.707f + a.r;
    g = f.g * 0.707f + a.g;
    b = f.b * 0.707f + a.b;
    for (i = 0; i < 7; i++) {
        g_FogWhite[i].r = 1.0f;
        g_FogColors[i].r = r;
        g_FogWhite[i].g = 1.0f;
        g_FogWhite[i].b = 1.0f;
        g_FogColors[i].g = g;
        g_FogWhite[i].a = 1.0f;
        g_FogColors[i].b = b;
        g_FogColors[i].a = 1.0f;
    }
    sr = 1.0f;
    sg = 1.0f;
    sb = 1.0f;
    if (r != 0.0f)
        sr = a.r / r;
    if (g != 0.0f)
        sg = a.g / g;
    if (b != 0.0f)
        sb = a.b / b;
    ((unsigned char *)&g_TerrainColor0)[2] = (unsigned char)(sr * 255.0f);
    ((unsigned char *)&g_TerrainColor0)[1] = (unsigned char)(sg * 255.0f);
    ((unsigned char *)&g_TerrainColor0)[0] = (unsigned char)(sb * 255.0f);
    ((unsigned char *)&g_TerrainColor0)[3] = 0xff;
}

extern "C" {
void TerrainFn53b070(int a);                                 // 0x53b070
void TerrainFn53b6b0(int a);                                 // 0x53b6b0
}

unsigned int g_TerrainColor;                                 // 0xe89ef8
unsigned int g_TerrainShade;                                 // 0xe8ef30
int g_TerrainE752dc[7];                                      // 0xe752dc
int g_TerrainE75234;                                         // 0xe75234
D3DVECTOR g_TerrainE89ec0;                                   // 0xe89ec0
D3DVECTOR g_TerrainE6d950;                                   // 0xe6d950
unsigned int *g_TerrainColors;                               // 0xe6d920

// A crater (0x14 bytes).
struct CRATER {
    int kind;                                   // +0x00
    int x0, y0;                                 // +0x04, the bounds (16.16)
    int x1, y1;                                 // +0x0c
};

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
unsigned char *g_DepthMips[10];                              // 0xe70f38, by the level (TerrainSight reads level 1)

// 0x53e6f0: the mips of the height map: in each entry the lowest and the
// highest height (in 1/128) of 3x3 texels, then of 2x2 entries of the
// level before, down to 1x1; g_QuadHeights from the smallest level.
// near: retail walks the entries of a level with pointers (the loops).
extern "C" void MakeDepthMips(void)
{
    unsigned char *levels[16];
    unsigned char *p;
    unsigned char *cur;
    unsigned char *a, *b;
    int size, n;
    int x, y;
    int r0, r1, r2;
    int c0, c1, c2;
    int h0, h1, h2, h3, h4, h5, h6, h7, h8;
    int lo, hi;
    int i, j;
    unsigned char **q;

    g_TerrainE722b8 = fmem_AllocAlign(0xaaaac, 16, 0, "PolyTrn mips", 0xa100);
    if (!g_TerrainE722b8) {
        AddError(1, "Polytrn", "depthmapm");
        return;
    }
    cur = (unsigned char *)g_TerrainE722b8;
    size = 0x200;
    p = cur;
    levels[0] = cur;
    n = 1;
    for (y = 2; y < 0x402; y += 2) {
        r0 = (y - 2 & 0x3ff) << 10;
        r1 = (y - 1 & 0x3ff) << 10;
        r2 = (y & 0x3ff) << 10;
        for (x = 2; x < 0x402; x += 2) {
            c0 = x - 2 & 0x3ff;
            h0 = g_HeightMap[c0 + r0];
            h1 = g_HeightMap[c0 + r1];
            h2 = g_HeightMap[c0 + r2];
            c1 = x - 1 & 0x3ff;
            h3 = g_HeightMap[c1 + r0];
            h4 = g_HeightMap[c1 + r1];
            h5 = g_HeightMap[c1 + r2];
            c2 = x & 0x3ff;
            h6 = g_HeightMap[c2 + r0];
            h7 = g_HeightMap[c2 + r1];
            h8 = g_HeightMap[c2 + r2];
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
        a = cur;
        size >>= 1;
        levels[n++] = p;
        cur = p;
        b = a + size * 4;
        for (i = size; i > 0; i--) {
            for (j = 0; j < size; j++) {
                lo = a[j * 4];
                if (b[j * 4] < lo)
                    lo = b[j * 4];
                if (a[j * 4 + 2] < lo)
                    lo = a[j * 4 + 2];
                if (b[j * 4 + 2] < lo)
                    lo = b[j * 4 + 2];
                hi = a[j * 4 + 1];
                if (b[j * 4 + 1] > hi)
                    hi = b[j * 4 + 1];
                if (a[j * 4 + 3] > hi)
                    hi = a[j * 4 + 3];
                if (b[j * 4 + 3] > hi)
                    hi = b[j * 4 + 3];
                p[1] = hi;
                p[0] = lo;
                p += 2;
            }
            a += size * 8;
            b += size * 8;
        }
    } while (size > 1);
    q = g_QuadHeights;
    for (i = n - 1; i >= 0; i--) {
        *q++ = levels[i];
        g_DepthMips[i] = levels[i];
    }
    g_DepthMipLevel = 0;
}

// 0x53e9f0: the shadow map of the terrain (1024x1024
// heights): the file .smp of the map, else made from the height map (the
// sun is low in y), and saved when g_MakeShadows is set.
// near: registers of the loops (retail keeps y in esi, and the row of x
// shifted 16 bits left and right).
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
            for (i = 0, k = 0; i < 0x400000; i += 4, k++)
                g_TerrainE75e54[k] = ((char *)img.data)[i] & 0xff;
        FreeImage(&img);
        return;
    }
    for (y = 0; y < 0x400; y++) {
        LoadProgressNow();
        v = (y << 16) - 0xb33300;
        for (x = 0; x < 0x400; x++) {
            p = v;
            lim = x << 16;
            row = ((lim >> 16) & 0x3ff) << 10;
            h = 0x1000000;
            lit = 0;
            for (k = 0; k < 0x100; k++) {
                p += 0xb333;
                idx = ((p >> 16) & 0x3ff) + row;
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
// the end with another variable).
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
// near: the pointer of the loop points at key in retail, at oy here (the
// other offsets follow). "* 0x10000" keeps the shift of the sum (with
// "<< 16" VC6 folds it into one mask and add). x adds oy (+0x0c) and y
// adds ox (+0x08), as in retail.
void InvalidateTargets(int *lo, int *hi)
{
    int i;
    int key;
    int size;
    int x;
    int y;

    for (i = 0; i < 72; i++) {
        key = g_TerrainTargets[i].key;
        if (key == -1)
            continue;
        size = 0x400 >> g_TerrainTargets[i].level;
        x = (((key >> 16) & 0x1ff) + g_TerrainTargets[i].oy) * 0x10000;
        y = -((key & 0x1ff) + g_TerrainTargets[i].ox) * 0x10000;
        if (lo[0] <= x + (size << 16) && lo[1] <= y && hi[0] >= x
            && hi[1] >= y - (size << 16)) {
            g_TerrainTargets[i].key = -1;
            g_TerrainTargets[i].unknown10 = 0;
        }
    }
}

// 0x53f040: the loop of InvalidateTargets is written again here (retail
// does not inline this function into its callers).
// near: as InvalidateTargets (the pointer of the loop).
void AddCrater(int kind, int x, int y, int w, int h)
{
    CRATER *c;
    int *lo;
    int *hi;
    int i;
    int key;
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
        key = g_TerrainTargets[i].key;
        if (key == -1)
            continue;
        size = 0x400 >> g_TerrainTargets[i].level;
        x = (((key >> 16) & 0x1ff) + g_TerrainTargets[i].oy) * 0x10000;
        y = -((key & 0x1ff) + g_TerrainTargets[i].ox) * 0x10000;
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
extern int g_e9e5a0;                                         // 0xe9e5a0 (not defined yet), 'P' or 'I'
extern int g_Replay;                                         // 0x9f2190 (links.cpp)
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
        if (g_SectorData->magic != '0lit') {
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
// near: retail keeps left and up in registers over the copy of the cells
// (and the count of that loop in a stack slot).
extern "C" void InitPolytrn(POLYTRN *pt)
{
    PICTURE pic;
    unsigned int w;
    int x, y;
    int left, up;

    memcpy(&g_PolyFiles, pt, sizeof(g_PolyFiles));
    if (pt->unknown1038) {
        g_TargetSize = 0x100;
        g_TerrainTargetSize = 0x200;
    } else {
        g_TargetSize = 0x80;
        g_TerrainTargetSize = 0x100;
    }
    left = pt->left;
    g_PolyLeft = left;
    up = pt->up;
    g_PolyUp = up;
    for (x = 0; x < 16; x++)
        for (y = 0; y < 16; y++)
            g_Blocks[y * 16 + x] = pt->cells[y][x];
    g_BlockXMask = left ? 0 : -0x10;
    g_BlockYMask = up ? 0 : -0x10;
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
        g_TileTypeShift = 0;
        g_TileTypePitch = pic.width;
        for (w = g_TileTypePitch; w > 1; w >>= 1)
            g_TileTypeShift++;
    }
    FreePicture(&pic);
    LoadFoliageMap();
    LoadProgressNow();
    g_QuadTree = new QUADNODE(0x400, 0x40, 0, 0);
    LoadProgressNow();
    LoadShadowMap();
    if (g_Replay && !LoadSectors(pt->til2))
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
    TerrainFn53b070(a);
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
    TerrainFn53b6b0(a);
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
