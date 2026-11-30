// polytrn2.cpp -- the polygon terrain: its textures (the colour map, the
// mips, the shadow, the foliage and character maps, the depth), its
// buffers and render targets, its draw.
// Reconstructed for dfsrc from dfbhd.exe (0x5397f0..0x53fa40).

#include <stdlib.h>
#include <string.h>
#include "render.h"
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
void Unknown5381c0(void);                                    // 0x5381c0
void Unknown537580(int a, int b, unsigned short *c);         // 0x537580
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

// 0x539ec0
QUADNODE::~QUADNODE()
{
    delete child[0];
    delete child[1];
    delete child[2];
    delete child[3];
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
    Unknown5381c0();
}

// 0x53d310
void RestoreTerrainStates(void)
{
    SetLodDetail(g_LodDetail);
    Unknown537580(0x400, 0x20, g_HeightMap);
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
void Unknown538880(void);                                    // 0x538880
void Unknown538230(void);                                    // 0x538230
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

// 0x53efb0: frees the render targets of the tiles inside the bounds.
// near: VC6 folds ((k >> 16 & 0x1ff) + ox) << 16 into one mask and add;
// retail shifts the sum.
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
        x = (((key >> 16) & 0x1ff) + g_TerrainTargets[i].ox) << 16;
        y = -((key & 0x1ff) + g_TerrainTargets[i].oy) << 16;
        if (lo[0] <= x + (size << 16) && lo[1] <= y && hi[0] >= x
            && hi[1] >= y - (size << 16)) {
            g_TerrainTargets[i].key = -1;
            g_TerrainTargets[i].unknown10 = 0;
        }
    }
}

// 0x53f040: the loop of InvalidateTargets is written again here (retail
// does not inline this function into its callers).
// near: as InvalidateTargets.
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
        x = (((key >> 16) & 0x1ff) + g_TerrainTargets[i].ox) << 16;
        y = -((key & 0x1ff) + g_TerrainTargets[i].oy) << 16;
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

// 0x53f6f0
void ResetTerrainTargets(void)
{
    int i;

    Unknown538880();
    Unknown538230();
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
