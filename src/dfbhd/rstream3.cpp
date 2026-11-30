// rstream3.cpp -- the streams of the levels of detail of the terrain
// (eight), their detail and their buffers.
// Reconstructed for dfsrc from dfbhd.exe (0x538260..0x538900).

#include <string.h>
#include "render.h"

extern "C" {
int Unknown538a50(int i);                                    // 0x538a50 (polytrn.cpp, package P11)
}

// A stream of the levels of detail (0x2ef0 bytes).
struct LODSTREAM {
    int unknown00;                              // +0x00
    IUnknown *vb;                               // +0x04
    IUnknown *ib;                               // +0x08
    char unknown0c[0x20 - 0x0c];
    int result;                                 // +0x20
    char unknown24[0x2ef0 - 0x24];
    LODSTREAM() { memset(this, 0, sizeof(*this)); }
    // 0x5382e0: the link folds the empty functions of the game into it.
    ~LODSTREAM() {}
    void Reset(int i);                                          // 0x538380
    void Find(int a, int b, int c);                             // 0x538490
};

// The streams: the static member of a template (its destructor is
// guarded).
template <class T> class CLodPool {
public:
    static T s_Items[8];
};

LODSTREAM CLodPool<LODSTREAM>::s_Items[8];                   // 0xe3bfa0
#define g_LodStreams CLodPool<LODSTREAM>::s_Items

float g_LodDetail;                                           // 0xe5372c
int g_LodShift;                                              // 0xe5d734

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
        if (Unknown538a50(i))
            g_LodStreams[i].Reset(i);
    }
}

// 0x538720
int FindLod(int i, int a, int b, int c)
{
    LODSTREAM *s;
    int r = 0;

    if (i >= 0 && i < 8) {
        s = &g_LodStreams[i];
        if (s->vb) {
            s->result = r;
            s->Find(a, b, c);
            r = s->result;
        }
    }
    return r;
}

// 0x538830
void FreeLodStreams(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (g_LodStreams[i].vb) {
            g_LodStreams[i].vb->Release();
            g_LodStreams[i].vb = 0;
        }
        if (g_LodStreams[i].ib) {
            g_LodStreams[i].ib->Release();
            g_LodStreams[i].ib = 0;
        }
        memset(&g_LodStreams[i], 0, sizeof(LODSTREAM));
    }
}

// 0x538880
void RestoreLodStreams(void)
{
    SetLodDetail(g_LodDetail);
}
