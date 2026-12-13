// rstream3.cpp -- the streams of the levels of detail of the terrain
// (eight), their detail and their buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x538260..0x538900).

#include <string.h>
#include "dfsrc_compat.h"
#include "render.h"

// The storage of a level of detail of the terrain (polytrn.cpp, package
// P11; its methods are not written yet).
class LodStorageStream {
public:
    void FillVerts(int id, void *verts);                        // 0x539100
    void Select(int key);                                       // 0x539460 (polytrn.cpp)
    void ReadHeights(short *out, int *count, int *base, int *flag); // 0x5395b0 (polytrn.cpp)
};

extern "C" {
int LodUsed(int i);                                          // 0x538a50 (polytrn.cpp, package P11)
LodStorageStream *GetLodStream(int i);                       // 0x538a80
int LodValue1(int i);                                        // 0x5390c0
int LodValue2(int i);                                        // 0x5390e0
}

// A level of a tile in a stream (0x10 bytes).
struct LODLEVEL {
    int start;                                  // +0x00, the first index
    int count;                                  // +0x04
    int a;                                      // +0x08
    int b;                                      // +0x0c
};

// A tile in a stream (0x110 bytes).
struct LODTILE {
    int id;                                     // +0x00, -1: empty
    int frame;                                  // +0x04, the frame of the last use
    int numlevels;                              // +0x08
    char used;                                  // +0x0c
    LODLEVEL levels[16];                        // +0x10
};

// What GetLodTile gives (0x1c bytes).
struct LODINFO {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int base;                                   // +0x08, the first vertex
    int a;                                      // +0x0c
    int start;                                  // +0x10
    int count;                                  // +0x14
    int b;                                      // +0x18
};

// A stream of the levels of detail (0x2ef0 bytes).
struct LODSTREAM {
    int index;                                  // +0x00
    IDirect3DVertexBuffer8 *vb;                 // +0x04
    IDirect3DIndexBuffer8 *ib;                  // +0x08
    DWORD usage;                                // +0x0c
    int pool;                                   // +0x10
    int numverts;                               // +0x14, of a tile
    int numindices;                             // +0x18, of a tile
    int numtiles;                               // +0x1c
    int result;                                 // +0x20
    int loads;                                  // +0x24
    int vbsize;                                 // +0x28
    int ibsize;                                 // +0x2c
    LODTILE tiles[44];                          // +0x30
    LODSTREAM() { memset(this, 0, sizeof(*this)); }
    // 0x5382e0: the link folds the empty functions of the game into it.
    ~LODSTREAM() {}
    void Reset(int i);                                          // 0x538380
    void Find(int *ids, int n, int max);                        // 0x538490
};

// The capabilities of the device (glib.h's GHWCAPS): +0x64 is not 0 when
// the device does the vertex processing in hardware.
#define CAPS_HWVP(c) (*(int *)((char *)&(c) + 0x64))

// The streams: the static member of a template (its destructor is
// guarded).
template <class T> class CLodPool {
public:
    static T s_Items[8];
};

DFSRC_SPEC LODSTREAM CLodPool<LODSTREAM>::s_Items[8] DFSRC_SPEC_INIT;                   // 0xe3bfa0
#define g_LodPool CLodPool<LODSTREAM>::s_Items

float g_LodDetail;                                           // 0xe5372c
int g_LodShift;                                              // 0xe5d734
int g_LodFrame;                                              // 0xe5d730

// 0x5382f0: the detail of the terrain, 0..1.
void SetLodDetail(float detail)
{
    int i;

    if (detail < 0.0f)
        detail = 0.0f;
    else if (detail > 1.0f)
        detail = 1.0f;
    g_LodDetail = detail;
    g_LodShift = 12 - (int)(detail * -32.0f);
    for (i = 0; i < 8; i++) {
        if (LodUsed(i))
            g_LodPool[i].Reset(i);
    }
}

// 0x538380: make the buffers of the stream i.
// The usage of a software device is D3DUSAGE_DYNAMIC (0x208), not
// D3DUSAGE_SOFTWAREPROCESSING.
// The parameter i is the counter of the tiles too (retail keeps it in
// ebx and the device in a stack slot), and size and count are set to 0
// together after the test of the capabilities, in this order.
void LODSTREAM::Reset(int i)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int size, count, k;
    GHWCAPS caps;

    index = i;
    numverts = LodValue1(i);
    numindices = LodValue2(i);
    Ghw_GetDeviceCaps(&caps);
    if (CAPS_HWVP(caps)) {
        usage = D3DUSAGE_WRITEONLY;
        pool = 0;
    } else {
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC;
        pool = 0x1000;
    }
    size = 0;
    count = 0;
    i = (1 << (i * 2)) * 3;
    if (i > g_LodShift)
        i = g_LodShift;
    for (; i > 0; i--) {
        if (numverts + size < 0xffff) {
            size += numverts;
            count++;
        }
    }
    numtiles = count;
    for (k = 0; k < numtiles; k++)
        tiles[k].id = -1;
    ibsize = numindices * numtiles * 2;
    ib = 0;
    dev->CreateIndexBuffer(ibsize, usage, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &ib);
    vb = 0;
    vbsize = size * 32;
    dev->CreateVertexBuffer(vbsize, usage, 0x242, D3DPOOL_DEFAULT, &vb);
    result = 0;
    loads = 0;
}

// 0x538490: load the tiles of ids that are not in the stream, at most max,
// in the place of the tiles that were used last.
// The offset and the size of each lock are locals (start, then size):
// this gives retail's registers (this in esi, the storage stream in a
// stack slot). count = 0 is before the increment of the frame. There is
// no pointer to the tile: retail addresses the fields from
// this + oldest * 0x110.
void LODSTREAM::Find(int *ids, int n, int max)
{
    LodStorageStream *ls;
    int k, count, w, j, id, age, best, oldest;
    int start, size;
    unsigned short *p;
    unsigned short *ip;
    BYTE *vp;
    int want[64];

    count = 0;
    g_LodFrame++;
    for (k = 0; k < numtiles; k++)
        tiles[k].used = 0;
    for (j = 0; j < n; j++) {
        id = ids[j];
        for (k = 0; k < numtiles; k++) {
            if (tiles[k].id == id) {
                tiles[k].used = 1;
                tiles[k].frame = g_LodFrame;
                goto next;
            }
        }
        for (k = 0; k < count; k++) {
            if (want[k] == id)
                break;
        }
        if (k == count)
            want[count++] = id;
next:   ;
    }
    if (count > max)
        count = max;
    for (w = 0; w < count; w++) {
        best = -1;
        oldest = -1;
        for (k = 0; k < numtiles; k++) {
            age = g_LodFrame - tiles[k].frame;
            if (age > best) {
                best = age;
                oldest = k;
            }
        }
        if (oldest == -1)
            return;
        result++;
        loads++;
        ls = GetLodStream(index);
        start = numverts * oldest * 32;
        size = numverts * 32;
        if (vb->Lock(start, size, &vp, pool) >= 0) {
            ls->FillVerts(want[w] & 0x83ff03ff, vp);
            vb->Unlock();
        }
        tiles[oldest].numlevels = 8;
        ls->Select(want[w] & 0x83ff03ff);
        start = numindices * oldest * 2;
        size = numindices * 2;
        if (ib->Lock(start, size, (BYTE **)&ip, pool) >= 0) {
            p = ip;
            for (j = 0; j < tiles[oldest].numlevels; j++) {
                tiles[oldest].levels[j].start = p - (ip - numindices * oldest);
                ls->ReadHeights((short *)p, &tiles[oldest].levels[j].count, &tiles[oldest].levels[j].a, &tiles[oldest].levels[j].b);
                p += tiles[oldest].levels[j].count;
            }
            ib->Unlock();
        }
        tiles[oldest].id = want[w];
        tiles[oldest].frame = g_LodFrame;
    }
}

// 0x538720
int FindLod(int i, int *ids, int n, int max)
{
    LODSTREAM *s;
    int r = 0;

    if (i >= 0 && i < 8) {
        s = &g_LodPool[i];
        if (s->vb) {
            s->result = r;
            s->Find(ids, n, max);
            r = s->result;
        }
    }
    return r;
}

// 0x538770: where the tile id of the stream i is, at the detail (in
// 1/16) of its levels.
int GetLodTile(int i, int id, int detail, LODINFO *out)
{
    LODSTREAM *s;
    int k, l, n;

    if (i >= 0 && i < 8) {
        s = &g_LodPool[i];
        for (k = 0; k < s->numtiles; k++) {
            if (s->tiles[k].id == id) {
                n = s->tiles[k].numlevels;
                l = n * detail / 16;
                if (l > n - 1)
#ifdef DFSRC_MODERN
                    l = n - 1;  // the last level (RETAIL_BUGS.md)
#else
                    l = n;
#endif
                out->vb = s->vb;
                out->ib = s->ib;
                out->base = s->numverts * k;
                out->a = s->tiles[k].levels[l].a;
                out->start = s->tiles[k].levels[l].start;
                out->count = s->tiles[k].levels[l].count;
                out->b = s->tiles[k].levels[l].b;
                return 0;
            }
        }
    }
    return -1;
}

// 0x538830
void FreeLodStreams(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (g_LodPool[i].vb) {
            g_LodPool[i].vb->Release();
            g_LodPool[i].vb = 0;
        }
        if (g_LodPool[i].ib) {
            g_LodPool[i].ib->Release();
            g_LodPool[i].ib = 0;
        }
        memset(&g_LodPool[i], 0, sizeof(LODSTREAM));
    }
}

// 0x538880
void RestoreLodStreams(void)
{
    SetLodDetail(g_LodDetail);
}
