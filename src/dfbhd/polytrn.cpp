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
    void FillVerts(int key, void *verts);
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

// A position in a bit stream (render.h).
struct BITPOS {
    int pos;
    int bit;
};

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
    void SetData(char *p, int n);                               // 0x537310
    void Seek(int byte, int bits);                              // 0x537350

    BITPOS *Tell();                                             // 0x537390
    void AlignByte();                                           // 0x5373b0
    void AlignDword();                                          // 0x5373d0
    void Read(void *dst, int n);                                // 0x537400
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
void InitLods(int size, int min, int c, char *name);
void LoadLods(char *name);                                   // 0x538b60
}

extern int g_LodLoaded;                                      // 0xe5d744
int g_LodSize;                                               // 0xe5d778
int g_LodE6d900;                                             // 0xe6d900, the most values in one run of bits
int g_LodDataSize;                                           // 0xe6d904, the size of g_LodBuffer
int g_LodMask;                                               // 0xe6d908
unsigned short *g_LodParam;                                  // 0xe6d91c, the heights

// 0x538ab0: the size of the terrain (a power of 2), the number of its LODs
// down to the size min.
void InitLods(int size, int min, int c, char *name)
{
    int n;

    g_LodSize = size;
    g_LodMask = size - 1;
    g_LodParam = (unsigned short *)c;
    n = 0;
    while (size >= min) {
        size >>= 1;
        n++;
    }
    g_LodLoaded = n;
    LoadLods(name);
}

extern "C" {
int file_CloseEx(void);                                      // 0x5641e0
int file_ExistsEx(char *name);                               // 0x564200
int file_OpenEx(char *name);                                 // 0x564380
int file_ReadEx(void *buf, int size);                        // 0x564610
int file_FileSizeEx(char *name);                             // 0x5646d0
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
int ByteSum(unsigned char *p, unsigned int size);            // 0x4bd1c0 (gameloop.cpp)
void FreeLodData(void);
int LodValue1(int i);
int LodValue2(int i);
void fmem_Free(void *p);                                     // 0x563a20
}

int g_LodLoaded;                                             // 0xe5d744
void *g_LodBuffer;                                           // 0xe6d918
extern int g_9f52b4;                                         // 0x9f52b4 (gameloop.cpp), the sum of the file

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

// 0x538b60: reads the file of the LODs of the terrain: the heights (the
// block DPTH), then for each LOD the place of the stream of each tile,
// the size of its tiles and the largest numbers of vertices and indices.
// near: retail walks the offsets of a LOD with a pointer and keeps more in
// stack slots (the shape of the loops).
void LoadLods(char *name)
{
    int size;
    char *hdr;
    int tag;
    int n, k;
    int tile;
    LodStorageStream *s;
    int x, y, i;
    int nverts, nidx;
    int maxverts, maxidx;
    int levels, flag, run;
    int count, bits, j;

    if (!file_ExistsEx(name))
        return;
    size = file_FileSizeEx(name);
    hdr = (char *)fmem_AllocAlign(size, 0x10, 0, "LodStorageStream", 0xa101);
    g_LodBuffer = hdr;
    g_LodDataSize = size;
    file_OpenEx(name);
    file_ReadEx(g_LodBuffer, size);
    file_CloseEx();
    g_9f52b4 = ByteSum((unsigned char *)g_LodBuffer, size);
    g_TerrainBits.SetData((char *)g_LodBuffer, size);
    g_TerrainBits.Seek(0xa0, 0);
    if (*(int *)hdr == *(int *)"CPT0") {
        g_TerrainBits.AlignDword();
        tag = *(int *)"POLY";
    } else {
        do {
            g_TerrainBits.AlignDword();
            g_TerrainBits.Read(&tag, 4);
            if (tag == *(int *)"DPTH")
                g_TerrainBits.Read(g_LodParam, 0x200000);
        } while (tag != *(int *)"POLY");
    }
    n = *(unsigned short *)(hdr + 6);
    if (n > g_LodLoaded)
        n = g_LodLoaded;
    tile = g_LodSize;
    for (k = 0; k < n; k++) {
        s = &LodStorageStream::all[k];
        i = 0;
        maxverts = 0;
        maxidx = 0;
        for (x = 0; x < g_LodSize; x += tile) {
            for (y = 0; y < g_LodSize; y += tile) {
                nidx = 0;
                g_TerrainBits.AlignDword();
                s->offset1[i] = g_TerrainBits.Tell()->pos;
                g_TerrainBits.Skip(10);
                g_TerrainBits.Skip(10);
                nverts = g_TerrainBits.Get(16);
                bits = g_TerrainBits.Get(4);
                levels = g_TerrainBits.Get(7);
                flag = g_TerrainBits.Get(1);
                run = g_TerrainBits.Get(8);
                g_TerrainBits.SetBits(bits);
                for (j = nverts; j > 0; j--) {  // two values for each vertex
                    g_TerrainBits.Read();
                    g_TerrainBits.Read();
                }
                g_TerrainBits.AlignDword();
                s->offset2[i] = g_TerrainBits.Tell()->pos;
                for (; levels; levels--) {
                    g_TerrainBits.AlignByte();
                    count = g_TerrainBits.Get(16);
                    g_TerrainBits.Get(15);
                    g_TerrainBits.Get(1);
                    nidx += count;
                    for (; count > 0; count -= run) {
                        j = run;
                        if (count <= j)
                            j = count;
                        bits = g_TerrainBits.Get(4);
                        g_TerrainBits.Get(12);
                        g_TerrainBits.SetBits(bits);
                        for (; j > 0; j--)
                            g_TerrainBits.Read();
                    }
                }
                if (maxverts < nverts)
                    maxverts = nverts;
                if (maxidx < nidx)
                    maxidx = nidx;
                if (flag)
                    break;
                i++;
            }
            if (flag)
                break;
        }
        s->tile = tile;
        tile >>= 1;
        s->used = (g_LodSize / s->tile) * (g_LodSize / s->tile);
        s->unknown200c = flag;
        s->unknown2014[0] = maxverts;
        s->unknown2014[1] = maxidx;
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


// A vertex of a tile of the terrain (0x20 bytes).
struct LODVERTEX {
    float x;                                    // +0x00
    float z;                                    // +0x04
    float y;                                    // +0x08
    unsigned long color;                        // +0x0c
    float u, v;                                 // +0x10, in the tile
    float u2, v2;                               // +0x18, in the map
};

// The two flags of a quarter of the height map (SetTerrainParams): whether
// the quarter wraps in y and in x.
struct LODQUARTER {
    int wrapy;
    int wrapx;
};

// 0x539100: the vertices of the tile key (x | y << 16; bit 31: flat, without
// heights).
// near (851 of 851 bytes): the schedule in the loop (retail loads bit
// before pos in the first Read, and compares flat after the last store).
// Tried: the index of g_LodParam in the other order, bx before ay, the
// bit in a local in Read (worse). Tried in wave 5, all in the inline Read
// and all not better: pos + data, &data[pos], the mask shifted before the
// shift, the sum bit + nbits in a local before the load, pos and bit in
// locals, the value made in three statements (load, >>=, &=).
void LodStorageStream::FillVerts(int key, void *verts)
{
    int x = key & 0xfff;
    int y = (unsigned int)key >> 16 & 0xfff;
    int flat = key & 0x80000000;
    int i = x / tile * (g_LodSize / tile) + y / tile;
    LODQUARTER *q;
    LODVERTEX *v = (LODVERTEX *)verts;
    int n, bits;
    int masky, offy, maskx, offx;
    int a, b;
    int ay, bx;
    int off;
    int j;

    off = offset1[i];
    if (unknown200c)
        off = offset1[0];
    g_TerrainBits.SetData((char *)g_LodBuffer, g_LodDataSize);
    g_TerrainBits.Seek(off, 0);
    g_TerrainBits.Skip(10);
    g_TerrainBits.Skip(10);
    n = g_TerrainBits.Get(16);
    bits = g_TerrainBits.Get(4);
    g_TerrainBits.Skip(7);
    g_TerrainBits.Skip(1);
    g_TerrainBits.Skip(8);
    if (y < 0x200) {
        if (x < 0x200)
            q = (LODQUARTER *)&g_TerrainA;
        else
            q = (LODQUARTER *)&g_TerrainE;
    } else {
        if (x < 0x200)
            q = (LODQUARTER *)&g_TerrainC;
        else
            q = (LODQUARTER *)&g_TerrainG;
    }
    if (q->wrapy) {
        offy = y & 0x200;
        masky = 0x1ff;
    } else {
        masky = 0x3ff;
        offy = 0;
    }
    if (q->wrapx) {
        maskx = 0x1ff;
        offx = x & 0x200;
    } else {
        maskx = 0x3ff;
        offx = 0;
    }
    g_TerrainBits.SetBits(bits);
    for (j = 0; j < n; j++) {
        a = g_TerrainBits.Read();
        b = g_TerrainBits.Read();
        v->x = (float)((x & 0x1ff) + b);
        v->y = (float)((y & 0x1ff) + a);
        ay = a + y;
        bx = b + x;
        v->z = (float)g_LodParam[((bx & maskx) + offx) * g_LodSize + (ay & masky) + offy] * (1.0f / 256.0f);
        v->color = 0xffffffff;
        v->u = 1.0f / tile * a;
        v->v = 1.0f / tile * b;
        v->u2 = ay * g_TerrainScale;
        v->v2 = bx * g_TerrainScale;
        if (flat) {
            v->z = 0;
            v->u = 0;
            v->v = 0;
        }
        v++;
    }
}

// 0x539460: the stream of the tile key (x | y << 16) of the LOD.
void LodStorageStream::Select(int key)
{
    int i = (key & 0xfff) / tile * (g_LodSize / tile) + (int)((unsigned int)key >> 16 & 0xfff) / tile;

    g_TerrainBits.SetData((char *)g_LodBuffer, g_LodDataSize);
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
// (here after the store of a height). Tried: Read() + lo, the value of Read
// in a local of the loop (no change).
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

#pragma auto_inline(off)
// An empty destructor (folded into 0x5382e0 by the retail link).
CTerrainBits::~CTerrainBits() {}
#pragma auto_inline(on)
