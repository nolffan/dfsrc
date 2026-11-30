// polytrn.cpp -- the storage of the terrain LODs (the streams DPTH, POLY
// and CPT0 of LodStorageStream) and the parameters of the polygon
// terrain.
// Reconstructed for dfsrc from dfbhd.exe (0x538900..0x5397f0). The
// initialisers of its globals open it (the XCU block 0x538900).

#include <stdlib.h>
#include <string.h>
#include "object.h"

// A stream of the storage of a terrain LOD (0x201c bytes).
class LodStorageStream {
public:
    LodStorageStream();
    ~LodStorageStream();
    void SetUnknown2010(int value);

    int unknown0000;
    int used;                                   // +0x0004
    char unknown0008[0x2008 - 0x8];
    void *data;                                 // +0x2008
    int unknown200c;
    int unknown2010;                            // +0x2010
    int unknown2014[2];
};

extern "C" {
void SetTerrainParams(int a, int b, int c, int d, int e, int f, int g, int h);
void SetTerrainScale(int scale);
int LodUsed(int i);
LodStorageStream *GetLodStream(int i);
}

LodStorageStream g_LodStreams[8];                            // 0xe5d780
int g_TerrainA;                                              // 0xe5d748
int g_TerrainB;                                              // 0xe5d74c
int g_TerrainC;                                              // 0xe5d770
int g_TerrainD;                                              // 0xe5d774
int g_TerrainE;                                              // 0xe5d738
int g_TerrainF;                                              // 0xe5d73c
int g_TerrainG;                                              // 0xe6d910
int g_TerrainH;                                              // 0xe6d914
float g_TerrainScale = 0.125f;                               // 0x652b98

// 0x538990
LodStorageStream::LodStorageStream()
{
    memset(this, 0, sizeof(*this));
}

// 0x5389b0
LodStorageStream::~LodStorageStream()
{
    if (data) {
        free(data);
        data = 0;
    }
}

// 0x5389e0
void SetTerrainParams(int a, int b, int c, int d, int e, int f, int g, int h)
{
    g_TerrainA = a;
    g_TerrainB = b;
    g_TerrainC = c;
    g_TerrainD = d;
    g_TerrainE = e;
    g_TerrainF = f;
    g_TerrainG = g;
    g_TerrainH = h;
}

// 0x538a30: the scale in 1/512.
void SetTerrainScale(int scale)
{
    g_TerrainScale = scale * (1.0f / 512.0f);
}

// 0x538a50
int LodUsed(int i)
{
    return g_LodStreams[i].used != 0;
}

// 0x538a80
LodStorageStream *GetLodStream(int i)
{
    return &g_LodStreams[i];
}

// 0x538aa0
void LodStorageStream::SetUnknown2010(int value)
{
    unknown2010 = value;
}

extern "C" {
void FreeLodData(void);
int LodValue1(int i);
int LodValue2(int i);
void fmem_Free(void *p);                                     // 0x563a20
}

int g_LodLoaded;                                             // 0xe5d744
void *g_LodBuffer;                                           // 0xe6d918

// 0x538b00
void FreeLodData(void)
{
    LodStorageStream *s;

    for (s = g_LodStreams; s->used; s++) {
        if (s->data) {
            free(s->data);
            s->data = 0;
        }
    }
    g_LodLoaded = 0;
    if (g_LodBuffer) {
        fmem_Free(g_LodBuffer);
        g_LodBuffer = 0;
    }
}

// 0x5390c0
int LodValue1(int i)
{
    return g_LodStreams[i].unknown2014[0];
}

// 0x5390e0
int LodValue2(int i)
{
    return g_LodStreams[i].unknown2014[1];
}
