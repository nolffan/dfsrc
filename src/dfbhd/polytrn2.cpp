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

extern "C" float g_LodDetail;                                // 0x652bd0

GTexture *g_TerrainTex[4];                                   // 0xe722bc
unsigned short *g_HeightMap;                                 // 0xe722d0
GTexture *g_TerrainTex2;                                     // 0xe7523c
int g_TargetSize;                                            // 0xe752fc
TERRAINTARGET g_TerrainTargets[72];                          // 0xe75340
GTexture *g_TerrainTex3;                                     // 0xe7533c
GTarget *g_TerrainTarget;                                    // 0xe6f308
int g_TerrainTargetSize;                                     // 0xe89efc

// A node of the quad tree of the terrain.
struct QUADNODE {
    char unknown00[0x40];
    QUADNODE *child[4];                         // +0x40
    ~QUADNODE();
};

typedef int (*SELECTFN)(GTarget *t, CColor color, float z);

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
extern "C" int g_TerrainFrame;                               // 0xe6f304
extern "C" GTexture *g_TerrainTex4;                          // 0xe75308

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

extern TSDNAME g_TsdNames[];                                 // 0x652bf0, "TSD_NULL", ...
extern char g_TileTsd[];                                     // 0xe73108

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
    SetLodDetail(g_LodDetail);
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

extern "C" {
void TerrainFn53b070(int a);                                 // 0x53b070
void TerrainFn53b6b0(int a);                                 // 0x53b6b0
}

extern "C" float g_TerrainDetail2;                           // 0x652bd4
extern "C" int g_TerrainA8;                                  // 0x652bd8
extern "C" int g_TerrainAc;                                  // 0x652bdc
extern "C" int g_TerrainB0;                                  // 0x652be0
extern "C" int g_TerrainDrawOn;                              // 0x653130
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
int LoadPictureAny(PICTURE *pic, char *name);                // 0x4ec9e0
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
}
extern unsigned char *g_TileFlags;                           // 0xe71010
extern int g_TileFlagsShift;                                 // 0xe6f2f8
extern int g_TileFlagsPitch;                                 // 0xe722b0
extern char g_FoliageMapName[];                              // 0xe71a30

// 0x53ec40: the foliage map (the flags of the tiles).
extern "C" void LoadFoliageMap(void)
{
    PICTURE pic;
    int n, w, i;

    InitPicture(&pic);
    if (!LoadPictureAny(&pic, g_FoliageMapName)) {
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
    g_LodDetail = detail;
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
extern void *g_SectorData;                                   // 0xe6f274
extern SECTOR *g_Sectors;                                    // 0xe6f300
extern int g_NumSectors;                                     // 0xe722cc
extern void *g_TerrainE75e54;                                // 0xe75e54
extern void *g_TerrainE75330;                                // 0xe75330
extern void *g_TerrainE70fec;                                // 0xe70fec
extern void *g_TerrainE722b8;                                // 0xe722b8
extern QUADNODE *g_QuadTree;                                 // 0xe75e44
extern "C" void FreeLodData(void);                           // 0x538b00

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
