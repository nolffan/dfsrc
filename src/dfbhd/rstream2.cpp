// rstream2.cpp -- the render streams: a pool of four streams and the
// table of the streams of the keys.
// Reconstructed for dfsrc from dfbhd.exe (0x537450..0x538260).

#include "dfint.h"
#include <string.h>
#include "dfsrc_compat.h"
#include "render.h"

extern "C" {
extern "C++" GTexture *LoadTexture(char *name, int a, unsigned flags);         // 0x4f9f30 (texcache.cpp, P9)
void SetMaterialStage(int a, int b);                            // 0x4fd460 (texcache.cpp, P9)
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
    DFINT numverts;                               // +0x08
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
#define RGEOMOF(m) (**(RGEOM ***)(*(char **)((char *)(m)->verts + 0x14)))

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

DFSRC_SPEC RSTREAM CStreamPool<RSTREAM>::s_Items[4] DFSRC_SPEC_INIT;                    // 0xe19df8
#define g_StreamPool CStreamPool<RSTREAM>::s_Items
D3DXMATRIX g_StreamMatrix;                                   // (an empty constructor, 0x5374b0)
RKEYS g_StreamKeys[4];                                       // 0xe3b730
RMODEL g_StreamModels[4];                                    // 0xe3b6a0
int g_StreamFrame;                                           // 0xe3b698
int g_StreamSize;                                            // 0xe19df4
int g_StreamMask;                                            // 0xe3bf94
unsigned short *g_StreamHeights;                             // 0xe3b72c
unsigned char g_StreamColor[4];                              // 0xe3bf90
unsigned int g_StreamSeed;                                   // 0xe3b720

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
            g_StreamModels[i].unknown04 = model->numverts;
            g_StreamModels[i].numverts = (DFINT)model->mesh;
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
// The test of the model reads the table with the member index, not with
// the parameter: this sets the order of the operands of the product of
// ibsize (retail loads numindices and multiplies by numtiles in memory).
// The order of the factors in the source does not change that order.
// (size = 0 next to count = 0 gives retail's zero register edi.)
void RSTREAM::Reset(int i)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    int size, count, k;
    GHWCAPS caps;

    index = i;
    if (!g_StreamModels[index].model)
        return;
    numverts = g_StreamModels[i].numverts * 36;
    numindices = g_StreamModels[i].numindices * 36;
    Ghw_GetDeviceCaps(&caps);
    if (CAPS_HWVP(caps)) {
        usage = D3DUSAGE_WRITEONLY;
        lock = 0;
    } else {
        usage = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC;
        lock = D3DLOCK_NOOVERWRITE;
    }
    size = 0;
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
// The offset and the size of each lock are locals (start, then size):
// this gives retail's registers (this in esi). count = 0 is before the
// increment of the frame. There is no pointer to the tile: retail
// addresses the fields from this + oldest * 0x10c.
// near: 6 instructions in 2 places, the same size. (1) The arguments of
// Fill: retail pushes ip and vp, then loads want[w] into eax and pushes
// it; ours loads want[w] into edx before the push of vp. (2) After Fill
// retail has `mov %edi,%edx; imul 0x18(%esi),%edx; mov %edx,0x34(%ebx)`;
// ours has `mov 0x18(%esi),%eax; imul %edi,%eax; mov %eax,0x34(%ebx)`.
// Tried for (2): the two orders of the factors, a local for the product
// (start, j), oldest in a local first, casts, `start = oldest; start *=
// numindices`, a callee that returns int.
void RSTREAM::Find(int *ids, int n)
{
    int k, count, w, j, id, age, best, oldest;
    int start, size;
    BYTE *vp;
    unsigned short *ip;
    int want[64];

    count = 0;
    g_StreamFrame++;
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
        start = numverts * oldest * 36;
        size = numverts * 36;
        if (vb->Lock(start, size, &vp, lock) >= 0) {
            start = numindices * oldest * 2;
            size = numindices * 2;
            if (ib->Lock(start, size, (BYTE **)&ip, lock) >= 0) {
                Fill(want[w], vp, ip, &tiles[oldest].a, &tiles[oldest].count, &tiles[oldest].b);
                tiles[oldest].start = numindices * oldest;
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
void SetStreamColors(CColor fog, CColor ambient)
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

extern "C" {
int InSector(int x, int y, int r);                           // 0x540650 (polytrnmp.cpp)
unsigned int TerrainColorAt(int x, int y);                   // 0x53f810 (polytrn2.cpp)
int TileFlagsAt(int x, int y);                               // 0x5408b0 (polytrnmp.cpp)
unsigned int TerrainLightAt(int x, int y);                   // 0x53f840 (polytrn2.cpp)
int GroundZSmooth(int x, int y);                             // 0x540bb0 (polytrnmp.cpp)
}
#include <math.h>

// The key flags of the stream i (+0x214) and its two colour modes
// (+0x100: the low vertices, +0x104: the others).
#define KEYINT(i, off) (*(int *)((char *)&g_StreamKeys[i] + (off)))
#define MODELSRC(m) (*(char **)((char *)(m) + 0x04))
#define MODELIDX(m) (*(unsigned short **)((char *)(m) + 0x0c))

// 0x537b20: the vertices and the indices of the tile id: 36 copies of the
// model of the stream at random places of a grid of 6 x 6 in the tile
// (not in a sector, on a tile of the kind of the stream), each turned
// at random, with the colour of the light of the terrain and on the
// ground. Returns the counts.
// near: the registers.
void RSTREAM::Fill(int id, BYTE *verts, unsigned short *indices, int *a, int *count, int *b)
{
    int tx, ty;
    unsigned int seed;
    int n;
    int k;
    int r;
    float ox, oy, ang;
    float ftx, fty;
    float fx, fy;
    float sn, cs;
    float px, pz, h;
    int wx, wy;
    int gx, gy;
    int j, off;
    char *src;
    BYTE *dst;
    unsigned int c1, c2, c3, c4;
    unsigned int alpha, rgb;
    int mode;
    int t, i, base;

    tx = id & 0x3ff;
    ty = (id >> 16) & 0x3ff;
    n = 0;
    if ((unsigned int)id >> 31) {
        *a = 0;
        *count = 0;
        *b = 0;
        return;
    }
    id &= 0x7fffffff;
    seed = id;
    seed = _rotl(0xa55b1eed, seed & 0x1f) + seed;
    fty = (float)ty;
    g_StreamSeed = seed;
    ftx = (float)tx;
    dst = verts;
    for (k = 0; k < 0x24; k++) {
        seed = g_StreamSeed;
#ifdef DFSRC_NOASM
        seed = dfsrc_rol(dfsrc_rol(seed, 11) + seed, 4) ^ 1;
        r = (int)(seed & 0xffff);
#else
        __asm {
            mov eax, seed
            rol eax, 11
            add eax, seed
            rol eax, 4
            xor eax, 1
            mov seed, eax
            and eax, 0xffff
            mov r, eax
        }
#endif
        g_StreamSeed = seed;
        ox = k % 6 * 2.6f + 1.0f + r * 2.746581958490424e-05f;
#ifdef DFSRC_NOASM
        seed = dfsrc_rol(dfsrc_rol(seed, 11) + seed, 4) ^ 1;
        r = (int)(seed & 0xffff);
#else
        __asm {
            mov eax, seed
            rol eax, 11
            add eax, seed
            rol eax, 4
            xor eax, 1
            mov seed, eax
            and eax, 0xffff
            mov r, eax
        }
#endif
        g_StreamSeed = seed;
        oy = k / 6 * 2.6f + 1.0f + r * 2.746581958490424e-05f;
#ifdef DFSRC_NOASM
        seed = dfsrc_rol(dfsrc_rol(seed, 11) + seed, 4) ^ 1;
        r = (int)(seed & 0xffff);
#else
        __asm {
            mov eax, seed
            rol eax, 11
            add eax, seed
            rol eax, 4
            xor eax, 1
            mov seed, eax
            and eax, 0xffff
            mov r, eax
        }
#endif
        g_StreamSeed = seed;
        ang = r * 9.587372187525034e-05f;
        wx = (int)((fty + ox) * 65536.0f);
        wy = (int)((ftx + oy) * 65536.0f);
        if (!(KEYINT(index, 0x214) & 1)) {
            if (InSector((int)((float)(((((int)(id << 1) >> 27) << 9) + (((unsigned int)id >> 16) & 0x1ff)) << 16) + ox * 65536.0f),
                         (int)((float)(((((int)(id << 17) >> 27) << 9) + (id & 0x1ff)) << 16) + oy * 65536.0f), 0x20000))
                continue;
        }
        TerrainColorAt(wx, -wy);
        TerrainColorAt(wx + 0x10000, -wy);
        TerrainColorAt(wx, -wy - 0x10000);
        TerrainColorAt(wx + 0x10000, -wy - 0x10000);
        if (!(TileFlagsAt(wx, -wy) & (1 << index)))
            continue;
        sn = (float)sin(ang);
        cs = (float)cos(ang);
        if (g_StreamModels[index].numverts > 0) {
            fx = (float)(tx & 0x1ff);
            fy = (float)(ty & 0x1ff);
            for (j = 0, off = 0; j < g_StreamModels[index].numverts; j++, off += 0x28) {
                src = MODELSRC(&g_StreamModels[index]) + off;
                *(int *)(dst + 0x0c) = *(int *)(src + 0x14);
                *(int *)(dst + 0x10) = *(int *)(src + 0x10);
                *(int *)(dst + 0x14) = *(int *)(src + 0x14);
                *(int *)(dst + 0x1c) = *(int *)(src + 0x18);
                *(int *)(dst + 0x20) = *(int *)(src + 0x1c);
                px = cs * ((float *)src)[0] + ox - sn * ((float *)src)[2];
                h = ((float *)src)[1] * 0.5f;
                pz = sn * ((float *)src)[0] + cs * ((float *)src)[2] + oy;
                ((float *)dst)[0] = fx + pz;
                ((float *)dst)[2] = fy + px;
                gx = (int)((fty + px) * 65536.0f);
                gy = (int)((ftx + pz) * 65536.0f);
                c1 = TerrainLightAt(gx - 0x8000, -gy + 0x8000);
                c2 = TerrainLightAt(gx + 0x8000, -gy + 0x8000);
                c3 = TerrainLightAt(gx - 0x8000, -gy - 0x8000);
                c4 = TerrainLightAt(gx + 0x8000, -gy - 0x8000);
                alpha = ((c3 >> 24) + (c4 >> 24) + (c2 >> 24) + (c1 >> 24)) >> 2;
                rgb = ((c4 & 0xf0f0f0) + (c3 & 0xf0f0f0) + (c2 & 0xf0f0f0) + (c1 & 0xf0f0f0)) >> 2 & 0xf0f0f0;
                rgb += ((c4 & 0xf0f0f) + (c3 & 0xf0f0f) + (c2 & 0xf0f0f) + (c1 & 0xf0f0f)) >> 2 & 0xf0f0f;
                if (((float *)src)[1] <= 0.125f)
                    mode = KEYINT(index, 0x100);
                else
                    mode = KEYINT(index, 0x104);
                switch (mode) {
                case 0:
                    *(DWORD *)(dst + 0x18) = rgb;
                    break;
                case 1:
                    *(DWORD *)(dst + 0x18) = (rgb >> 1 & 0x7f7f7f) + 0xff404040;
                    break;
                case 2:
                    *(DWORD *)(dst + 0x18) = alpha * 0x10101 - 0x1000000;
                    break;
                default:
                    *(DWORD *)(dst + 0x18) = 0xffff2020;
                    break;
                }
                ((float *)dst)[1] = GroundZSmooth(gx, gy) * (1.0f / 65536.0f) + h;
                dst += 0x24;
            }
        }
        n++;
    }
    for (t = 0, base = 0; t < n; t++) {
        for (i = 0; i < g_StreamModels[index].numindices; i++)
            *indices++ = MODELIDX(&g_StreamModels[index])[i] + base;
        base += g_StreamModels[index].numverts;
    }
    *a = g_StreamModels[index].numindices * n;
    *count = g_StreamModels[index].numverts * n;
    *b = 0;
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
// near (184 of 180 bytes): the registers of the counter and of the stream
// (retail: s in eax, k in ecx, the count in edx; it addresses the tile as
// offset + s, ours with a lea). Tried: other names for k, no s local, a
// tile pointer local, numtiles > k, a count local, k = 0 before s.
// `int n = g_StreamPool[i].numtiles;` (not s->numtiles) gives retail's
// registers (count edx, s eax, k ecx), but then VC6 makes the address of
// s with shl and the tile with a lea (191 bytes).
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
                SetMaterialStage(g_StreamModels[i].unknown14, 0);
                return 0;
            }
        }
    }
    return -1;
}

// 0x5381c0
void FreeStreams(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (g_StreamPool[i].vb) {
            RSTREAM *st = &g_StreamPool[i];

            st->vb->Release();
            st->vb = 0;
            g_StreamMem.vb -= st->vbsize;
        }
        if (g_StreamPool[i].ib) {
            RSTREAM *st = &g_StreamPool[i];

            st->ib->Release();
            st->ib = 0;
            g_StreamMem.ib -= st->ibsize;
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
