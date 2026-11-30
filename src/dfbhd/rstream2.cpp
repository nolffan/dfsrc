// rstream2.cpp -- the render streams: a pool of four streams and the
// table of the streams of the keys.
// Reconstructed for dfsrc from dfbhd.exe (0x537450..0x538260).

#include <string.h>
#include "render.h"

extern "C" {
GTexture *LoadTexture(char *name, int a, int flags);         // 0x4f9f30 (texcache.cpp, P9)
void Unknown4fd460(int a, int b);                            // 0x4fd460 (texcache.cpp, P9)
}

// A tile of a stream (0x10c bytes).
struct RTILE {
    int id;                                     // +0x00, -1: empty
    int frame;                                  // +0x04, the frame of the last use
    char used;                                  // +0x08
    int start;                                  // +0x0c, the first index
    int a;                                      // +0x10
    int count;                                  // +0x14
    int b;                                      // +0x18
    char unknown1c[0x10c - 0x1c];
};

// What GetStreamTile gives (0x1c bytes).
struct RTILEINFO {
    IDirect3DVertexBuffer8 *vb;                 // +0x00
    IDirect3DIndexBuffer8 *ib;                  // +0x04
    int base;                                   // +0x08, the first vertex
    int count;                                  // +0x0c
    int start;                                  // +0x10
    int a;                                      // +0x14
    int b;                                      // +0x18
};

// A render stream (0x8628 bytes).
struct RSTREAM {
    int index;                                  // +0x00
    IDirect3DVertexBuffer8 *vb;                 // +0x04
    IDirect3DIndexBuffer8 *ib;                  // +0x08
    DWORD usage;                                // +0x0c
    DWORD lock;                                 // +0x10, the flags of a lock
    int numverts;                               // +0x14, of a tile
    int numindices;                             // +0x18, of a tile
    int vbsize;                                 // +0x1c
    int ibsize;                                 // +0x20
    int numtiles;                               // +0x24
    RTILE tiles[128];                           // +0x28
    RSTREAM() { memset(this, 0, sizeof(*this)); }
    ~RSTREAM() {}
    void Reset(int i);
    void Find(int *ids, int n);
    void Fill(int id, BYTE *verts, unsigned short *indices, int *a, int *count, int *b); // 0x537b20
};

// The model of a stream (0x20 bytes, four at 0xe3b6a0).
struct RMODEL {
    CModel *model;                              // +0x00
    int unknown04;                              // +0x04
    int numverts;                               // +0x08
    char *verts;                                // +0x0c
    int numindices;                             // +0x10
    int unknown14;                              // +0x14
    GTexture *tex;                              // +0x18
    GMaterial *mat;                             // +0x1c
};

// The geometry of the first object of a model of a stream.
struct RGEOM {
    int unknown00;
    int unknown04;
    unsigned short numindices;                  // +0x08
};
#define RGEOMOF(m) (**(RGEOM ***)(*(char **)((char *)(m)->time + 0x14)))

// The pool of the streams: the static member of a template (its
// destructor is guarded).
template <class T> class CStreamPool {
public:
    static T s_Items[4];
};

// An entry of the table of the keys (0x218 bytes).
struct RKEYS {
    char name[0x108];                           // +0x000
    char keys[4];                               // +0x108
    char texture[0x218 - 0x10c];                // +0x10c
};

RSTREAM CStreamPool<RSTREAM>::s_Items[4];                    // 0xe19df8
#define g_StreamPool CStreamPool<RSTREAM>::s_Items
D3DXMATRIX g_StreamMatrix;                                   // (an empty constructor, 0x5374b0)
RKEYS g_StreamKeys[4];                                       // 0xe3b730
RMODEL g_StreamModels[4];                                    // 0xe3b6a0
int g_StreamFrame;                                           // 0xe3b698
int g_StreamSize;                                            // 0xe19df4
int g_StreamMask;                                            // 0xe3bf94
unsigned short *g_StreamHeights;                             // 0xe3b72c
unsigned char g_StreamColor[4];                              // 0xe3bf90

// The memory of the buffers of the streams.
struct RSTREAMMEM {
    int vb;                                     // 0xe3b724
    int ib;                                     // 0xe3b728
};
RSTREAMMEM g_StreamMem;

// The capabilities of the device (glib.h's GHWCAPS): +0x64 is not 0 when
// the device does the vertex processing in hardware.
#define CAPS_HWVP(c) (*(int *)((char *)&(c) + 0x64))

// 0x5374e0
void SetStreamKeys(RKEYS *keys)
{
    memcpy(g_StreamKeys, keys, sizeof(g_StreamKeys));
}

// 0x537500: the streams (one bit each) that the key c starts.
unsigned char StreamKeyMask(char c)
{
    unsigned char mask = 0;
    int i;

    if (!c)
        return 0;
    for (i = 0; i < 4; i++) {
        if (g_StreamKeys[i].name[0]) {
            if (c == g_StreamKeys[i].keys[0])
                mask |= 1 << i;
            if (c == g_StreamKeys[i].keys[1])
                mask |= 1 << i;
            if (c == g_StreamKeys[i].keys[2])
                mask |= 1 << i;
            if (c == g_StreamKeys[i].keys[3])
                mask |= 1 << i;
        }
    }
    return mask;
}

// 0x537580: load the models of the streams and make their buffers.
void InitStreams(int size, int unused, unsigned short *heights)
{
    CModel *model;
    int i, n;

    memset(g_StreamModels, 0, sizeof(g_StreamModels));
    for (i = 0; i < 4; i++) {
        SetLoadFlags(0x40000, 0x30000f);
        model = LoadGpmModel(g_StreamKeys[i].name, &n);
        if (model) {
            SetModelDrawn(model);
            g_StreamModels[i].model = model;
            g_StreamModels[i].unknown04 = model->unknown8c;
            g_StreamModels[i].numverts = (int)model->mesh;
            g_StreamModels[i].verts = (char *)RGEOMOF(model) + 0x28;
            g_StreamModels[i].numindices = RGEOMOF(model)->numindices;
            g_StreamModels[i].unknown14 = RGEOMOF(model)->unknown00;
            if (g_StreamKeys[i].texture[0]) {
                g_StreamModels[i].tex = LoadTexture(g_StreamKeys[i].texture, 0, 0x100001);
                g_StreamModels[i].mat = Ghw_CreateMaterial(g_StreamModels[i].tex, 0x651);
            }
        } else {
            g_StreamModels[i].model = 0;
        }
    }
    SetLoadFlags(0, 0);
    g_StreamSize = size;
    g_StreamMask = size - 1;
    g_StreamHeights = heights;
    for (i = 0; i < 4; i++)
        g_StreamPool[i].Reset(i);
}

// 0x5376b0: make the buffers of the stream i.
// near: retail compares with the zero of size (edi); we make a zero in ecx.
void RSTREAM::Reset(int i)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int size, count, k;
    GHWCAPS caps;

    size = 0;
    index = i;
    if (!g_StreamModels[i].model)
        return;
    numverts = g_StreamModels[i].numverts * 36;
    numindices = g_StreamModels[i].numindices * 36;
    Ghw_GetDeviceCaps(&caps);
    if (CAPS_HWVP(caps)) {
        usage = D3DUSAGE_WRITEONLY;
        lock = 0;
    } else {
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_SOFTWAREPROCESSING;
        lock = D3DLOCK_NOOVERWRITE;
    }
    count = 0;
    for (k = 0; k < 0x80; k++) {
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
    g_StreamMem.ib += ibsize;
    vb = 0;
    vbsize = size * 36;
    dev->CreateVertexBuffer(vbsize, usage, 0x152, D3DPOOL_DEFAULT, &vb);
    g_StreamMem.vb += vbsize;
}

// 0x5377e0: load the tiles of ids that are not in the stream, in the
// place of the tiles that were used last.
// near: as LODSTREAM::Find (rstream3.cpp).
void RSTREAM::Find(int *ids, int n)
{
    RTILE *t;
    int k, count, w, j, id, age, best, oldest;
    BYTE *vp;
    unsigned short *ip;
    int want[64];

    g_StreamFrame++;
    count = 0;
    for (k = 0; k < numtiles; k++)
        tiles[k].used = 0;
    for (j = 0; j < n; j++) {
        id = ids[j];
        for (k = 0; k < numtiles; k++) {
            if (tiles[k].id == id) {
                tiles[k].used = 1;
                tiles[k].frame = g_StreamFrame;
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
    for (w = 0; w < count; w++) {
        best = -1;
        oldest = -1;
        for (k = 0; k < numtiles; k++) {
            age = g_StreamFrame - tiles[k].frame;
            if (age > best) {
                best = age;
                oldest = k;
            }
        }
        if (oldest == -1)
            return;
        if (vb->Lock(numverts * oldest * 36, numverts * 36, &vp, lock) >= 0) {
            if (ib->Lock(numindices * oldest * 2, numindices * 2, (BYTE **)&ip, lock) >= 0) {
                t = &tiles[oldest];
                Fill(want[w], vp, ip, &t->a, &t->count, &t->b);
                t->start = oldest * numindices;
                ib->Unlock();
            }
            vb->Unlock();
        }
        tiles[oldest].id = want[w];
        tiles[oldest].frame = g_StreamFrame;
    }
}

// 0x5379f0: the colour of the streams, between the colour of the fog and
// the ambient colour.
void SetStreamColors(GColor fog, GColor ambient)
{
    D3DXCOLOR f, a, c;
    int n;

    f.r = ((unsigned char *)&fog)[2] * (1.0f / 255.0f);
    f.g = ((unsigned char *)&fog)[1] * (1.0f / 255.0f);
    f.b = ((unsigned char *)&fog)[0] * (1.0f / 255.0f);
    a.r = ((unsigned char *)&ambient)[2] * (1.0f / 255.0f);
    a.g = ((unsigned char *)&ambient)[1] * (1.0f / 255.0f);
    a.b = ((unsigned char *)&ambient)[0] * (1.0f / 255.0f);
    c.r = (f.r * 0.707f + a.r) * 0.6666667f;
    c.g = (f.g * 0.707f + a.g) * 0.6666667f;
    c.b = (f.b * 0.707f + a.b) * 0.6666667f;
    n = (int)(c.r * 255.0f);
    g_StreamColor[2] = n;
    if (n >= 255)
        g_StreamColor[2] = 255;
    n = (int)(c.g * 255.0f);
    g_StreamColor[1] = n;
    if (n >= 255)
        g_StreamColor[1] = 255;
    n = (int)(c.b * 255.0f);
    g_StreamColor[0] = n;
    if (n >= 255)
        g_StreamColor[0] = 255;
}

// 0x5380b0
void FindStreamTiles(int i, int *ids, int n)
{
    RSTREAM *s;

    if (g_StreamModels[i].model && i >= 0 && i < 4) {
        s = &g_StreamPool[i];
        if (s->vb)
            s->Find(ids, n);
    }
}

// 0x538100: where the tile id of the stream i is.
// near: the registers of the counter and of the stream.
int GetStreamTile(int i, int id, int unused, RTILEINFO *out)
{
    RSTREAM *s;
    int k;

    if (g_StreamModels[i].model && i >= 0 && i < 4) {
        s = &g_StreamPool[i];
        for (k = 0; k < s->numtiles; k++) {
            if (s->tiles[k].id == id) {
                out->vb = s->vb;
                out->ib = s->ib;
                out->base = s->numverts * k;
                out->count = s->tiles[k].count;
                out->start = s->tiles[k].start;
                out->a = s->tiles[k].a;
                out->b = s->tiles[k].b;
                Unknown4fd460(g_StreamModels[i].unknown14, 0);
                return 0;
            }
        }
    }
    return -1;
}

// 0x5381c0
// near: retail loads the counter of the memory before it clears the
// buffer.
void FreeStreams(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (g_StreamPool[i].vb) {
            g_StreamPool[i].vb->Release();
            g_StreamPool[i].vb = 0;
            g_StreamMem.vb -= g_StreamPool[i].vbsize;
        }
        if (g_StreamPool[i].ib) {
            g_StreamPool[i].ib->Release();
            g_StreamPool[i].ib = 0;
            g_StreamMem.ib -= g_StreamPool[i].ibsize;
        }
        memset(&g_StreamPool[i], 0, sizeof(RSTREAM));
    }
}

// 0x538230
void ResetStreams(void)
{
    int i;

    for (i = 0; i < 4; i++)
        g_StreamPool[i].Reset(i);
}
