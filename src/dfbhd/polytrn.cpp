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
    void Select(int key);
    void ReadHeights(short *out, int *count, int *base, int *flag);

    int tile;                                   // +0x0000, the size of a tile
    int used;                                   // +0x0004
    int offset1[0x400];                         // +0x0008
    int offset2[0x400];                         // +0x1008
    void *data;                                 // +0x2008
    int unknown200c;
    int unknown2010;                            // +0x2010
    int unknown2014[2];

    // The streams of the LODs: a static member, thus its atexit
    // destructor (0x538930) tests and sets a guard bit (0xe5d740).
    static LodStorageStream all[8];
};

extern "C" {
void SetTerrainParams(int a, int b, int c, int d, int e, int f, int g, int h);
void SetTerrainScale(int scale);
int LodUsed(int i);
LodStorageStream *GetLodStream(int i);
}

LodStorageStream LodStorageStream::all[8];                   // 0xe5d780

// A bit stream of rstream1.cpp (CBitStream, render.h: it conflicts with
// this file's fmem_Free, thus only its constructor here), whose destructor
// is the empty function 0x5382e0.
class CBitStream {
public:
    char *data;                                 // +0x00
    int size;                                   // +0x04
    int owned;                                  // +0x08
    int nbits;                                  // +0x0c, of the last read
    int pos;                                    // +0x10, the byte
    int bit;                                    // +0x14, the bit of the byte
    int mask;                                   // +0x18, of the last read
    int unknown1c;
    CBitStream(int n);                                          // 0x5372d0
    void SetData(void *p, int n);                               // 0x537310
    void Seek(int byte, int bits);                              // 0x537350

    void AlignByte();                                           // 0x5373b0
    void SetBits(int n)
    {
        nbits = n;
        mask = (1 << n) - 1;
    }
    int Read()
    {
        int v = *(unsigned int *)(data + pos) >> bit & mask;

        Skip(nbits);
        return v;
    }
    void Skip(int n)
    {
        bit += n;
        pos += bit >> 3;
        bit &= 7;
    }
    int Get(int n)
    {
        int v;

        nbits = n;
        mask = (1 << n) - 1;
        v = *(unsigned int *)(data + pos) >> bit & mask;
        Skip(n);
        return v;
    }
};

class CTerrainBits : public CBitStream {
public:
    CTerrainBits(int n) : CBitStream(n) {}
    ~CTerrainBits();                                             // 0x5382e0
};

CTerrainBits g_TerrainBits(0);                               // 0xe5d750 (0x538960)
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
    return LodStorageStream::all[i].used != 0;
}

// 0x538a80
LodStorageStream *GetLodStream(int i)
{
    return &LodStorageStream::all[i];
}

// 0x538aa0
void LodStorageStream::SetUnknown2010(int value)
{
    unknown2010 = value;
}

extern "C" {
void InitLods(int size, int min, int c, int d);
void LoadLods(int d);                                        // 0x538b60
}

extern int g_LodLoaded;                                      // 0xe5d744
int g_LodSize;                                               // 0xe5d778
int g_LodMask;                                               // 0xe6d908
int g_LodParam;                                              // 0xe6d91c

// 0x538ab0: the size of the terrain (a power of 2), the number of its LODs
// down to the size min.
void InitLods(int size, int min, int c, int d)
{
    int n;

    g_LodSize = size;
    g_LodMask = size - 1;
    g_LodParam = c;
    n = 0;
    while (size >= min) {
        size >>= 1;
        n++;
    }
    g_LodLoaded = n;
    LoadLods(d);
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

    for (s = LodStorageStream::all; s->used; s++) {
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
    return LodStorageStream::all[i].unknown2014[0];
}

// 0x5390e0
int LodValue2(int i)
{
    return LodStorageStream::all[i].unknown2014[1];
}

extern void *g_LodData;                                      // 0xe6d918
extern int g_LodDataSize;                                    // 0xe6d904
extern int g_LodE6d900;                                      // 0xe6d900

// 0x539460: the stream of the tile key (x | y << 16) of the LOD.
void LodStorageStream::Select(int key)
{
    int i = (key & 0xfff) / tile * (g_LodSize / tile) + (int)((unsigned int)key >> 16 & 0xfff) / tile;

    g_TerrainBits.SetData(g_LodData, g_LodDataSize);
    g_TerrainBits.Seek(unknown200c ? offset1[0] : offset1[i], 0);
    g_TerrainBits.Skip(10);
    g_TerrainBits.Skip(10);
    g_TerrainBits.Skip(16);
    g_TerrainBits.Skip(4);
    g_TerrainBits.Skip(7);
    g_TerrainBits.Skip(1);
    g_LodE6d900 = g_TerrainBits.Get(8);
    g_TerrainBits.Seek(unknown200c ? offset2[0] : offset2[i], 0);
}

// 0x5395b0: the heights of the selected tile: count values, in runs of
// at most g_LodE6d900, each run a width of bits and a base.
// near: retail loads the byte position again at the top of the inner loop
// (here after the store of a height).
void LodStorageStream::ReadHeights(short *out, int *count, int *base, int *flag)
{
    int n, b, f;
    int left, done, run;
    int bits, lo;
    int j;

    g_TerrainBits.AlignByte();
    n = g_TerrainBits.Get(16);
    b = g_TerrainBits.Get(15);
    f = g_TerrainBits.Get(1);
    left = n;
    done = 0;
    for (; left > 0; left -= g_LodE6d900) {
        run = g_LodE6d900;
        if (left <= run)
            run = left;
        bits = g_TerrainBits.Get(4);
        lo = g_TerrainBits.Get(12);
        g_TerrainBits.SetBits(bits);
        for (j = 0; j < run; j++)
            out[done + j] = lo + g_TerrainBits.Read();
        done += run;
    }
    *count = n;
    *base = b;
    *flag = f;
}
