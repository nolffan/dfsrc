// gtarget.cpp -- GLib2's render targets: the textures and the cube
// textures that the device draws into, their depth surfaces, the save
// and the restore of the target of the device, and their loss and
// remaking at a reset.
// Reconstructed for dfsrc from dfbhd.exe (0x5b5060..0x5b6e00; the start
// is not proven: 0x5b5060 is the destructor of GTarget).

#include <stdio.h>
#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include <d3dx8.h>
#include "glib.h"

char g_TargetMsg[512];              // 0xecc870
IDirect3DSurface8 *g_SavedDS;       // 0xecd070
IDirect3DSurface8 *g_SavedRT;       // 0xecd074
D3DVIEWPORT8 g_SavedViewport;       // 0xecd078
GTarget *GTarget::s_List;           // 0xecd090
int g_TargetSaved;                  // 0xecd094
GEnvCube *g_CubeList;               // 0xecd098

extern int g_TexMem;                // 0xecd830 (gtexture.cpp)
extern D3DDEVTYPE g_DevType;        // 0x65be08 (gdevice.cpp)

// The depth formats to try, for a target of 32 and of 16 bits.
static D3DFORMAT s_TargetDepth32[] = {
    D3DFMT_D24S8, D3DFMT_D24X8, D3DFMT_D32, D3DFMT_D16, (D3DFORMAT)0
};                                  // 0x65cf90
static D3DFORMAT s_TargetDepth16[] = {
    D3DFMT_D16, D3DFMT_D15S1, (D3DFORMAT)0
};                                  // 0x65cfa4

// 0x5b5060
GTarget::~GTarget()
{
    GTarget *p;

    Ghw_StatSub(5, (m_bDepth ? 2 : 1) * m_Height * m_Width * 4);
    if (m_pTex) {
        m_pTex->Release();
        m_pTex = 0;
    }
    if (m_pDepth) {
        m_pDepth->Release();
        m_pDepth = 0;
    }
    if (s_List == this) {
        s_List = m_pNext;
    } else {
        for (p = s_List; p; p = p->m_pNext)
            if (p->m_pNext == this)
                p->m_pNext = m_pNext;
    }
}

// 0x5b5120
void GTarget::LoseAll()
{
    GTarget *t;

    for (t = s_List; t; t = t->m_pNext) {
        if (t->m_pTex) {
            t->m_pTex->Release();
            t->m_pTex = 0;
        }
        if (t->m_pDepth) {
            t->m_pDepth->Release();
            t->m_pDepth = 0;
        }
    }
}

// 0x5b5160
void GTarget::RestoreAll()
{
    GTarget *t;

    for (t = s_List; t; t = t->m_pNext)
        t->Create();
}

// 0x5b5180. Makes the texture (32 bits with alpha when the device
// allows it) and its depth surface.
int GTarget::Create()
{
    D3DFORMAT fmt;
    D3DFORMAT *p;
    HRESULT hr;

    fmt = g_Ghw.m_pp.BackBufferFormat;
    if (fmt == D3DFMT_X8R8G8B8)
        fmt = D3DFMT_A8R8G8B8;
    if (g_Ghw.m_pD3D->CheckDeviceFormat(g_Ghw.m_Adapter, g_DevType, (D3DFORMAT)g_Ghw.m_3c,
            D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8) >= 0)
        fmt = D3DFMT_A8R8G8B8;
    hr = D3DXCreateTexture(g_Ghw.m_pDevice, m_Width, m_Height, 1, D3DUSAGE_RENDERTARGET,
                           fmt, D3DPOOL_DEFAULT, &m_pTex);
    if (hr < 0)
        return 0xffff9003;
    if (m_bDepth) {
        switch (fmt) {
        case D3DFMT_A8R8G8B8:
            p = s_TargetDepth32;
            break;
        case D3DFMT_R5G6B5:
        case D3DFMT_X1R5G5B5:
        case D3DFMT_A1R5G5B5:
        case D3DFMT_A4R4G4B4:
        case D3DFMT_X4R4G4B4:
            p = s_TargetDepth16;
            break;
        default:
            p = s_TargetDepth16;
            break;
        }
        for (; *p; p++) {
            hr = g_Ghw.m_pDevice->CreateDepthStencilSurface(m_Width, m_Height, *p,
                                                            D3DMULTISAMPLE_NONE, &m_pDepth);
            if (hr >= 0)
                return 0;
        }
        if (hr < 0)
            return 0xffff9004;
    }
    return 0;
}

// 0x5b5280. Keeps the target of the device for Ghw_RestoreTarget.
void Ghw_SaveTarget(void)
{
    IDirect3DDevice8 *dev;

    dev = g_Ghw.m_pDevice;
    dev->GetViewport(&g_SavedViewport);
    dev->GetRenderTarget(&g_SavedRT);
    dev->GetDepthStencilSurface(&g_SavedDS);
    g_TargetSaved = 1;
}

// 0x5b52c0
void Ghw_RestoreTarget(void)
{
    IDirect3DDevice8 *dev;

    dev = g_Ghw.m_pDevice;
    if (g_TargetSaved) {
        if (dev->SetRenderTarget(g_SavedRT, g_SavedDS) < 0)
            return;
        g_SavedRT->Release();
        g_SavedDS->Release();
        if (dev->SetViewport(&g_SavedViewport) < 0)
            return;
    }
    dev->SetRenderState(D3DRS_ZENABLE, TRUE);
    g_TargetSaved = 0;
}

// 0x5b5330. The device draws into the target; color 0xabcdabcd keeps
// its pixels.
int GTarget::Select(DWORD color, float z)
{
    IDirect3DDevice8 *dev;
    IDirect3DSurface8 *surf;
    D3DVIEWPORT8 vp;
    HRESULT hr;

    dev = g_Ghw.m_pDevice;
    if (!m_pTex) {
        sprintf(g_TargetMsg, "GTarget::Select()   m_pTex is NULL\n");
        g_Ghw.Log(g_TargetMsg);
        return -1;
    }
    if (!g_TargetSaved) {
        dev->GetViewport(&m_Viewport);
        dev->GetRenderTarget(&m_pOldRT);
        dev->GetDepthStencilSurface(&m_pOldDS);
    } else {
        dev->GetViewport(&m_Viewport);
    }
    vp = m_Viewport;
    vp.Width = m_Width;
    vp.Height = m_Height;
    vp.X = 0;
    vp.Y = 0;
    m_pTex->GetSurfaceLevel(0, &surf);
    hr = dev->SetRenderTarget(surf, m_pDepth);
    if (hr < 0) {
        sprintf(g_TargetMsg, "GTarget::Select()   Error calling SetRenderTarget()   (%08x)\n", hr);
        g_Ghw.Log(g_TargetMsg);
        return 0xffff9000;
    }
    surf->Release();
    hr = dev->SetViewport(&vp);
    if (hr < 0) {
        sprintf(g_TargetMsg, "GTarget::Select()   Error calling SetViewport()   (%08x)\n", hr);
        g_Ghw.Log(g_TargetMsg);
        return 0xffff9001;
    }
    if (!m_bDepth) {
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        if (color != 0xabcdabcd)
            dev->Clear(0, 0, D3DCLEAR_TARGET, color, z, 0);
        return 0;
    }
    if (color != 0xabcdabcd)
        dev->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, color, z, 0);
    else
        dev->Clear(0, 0, D3DCLEAR_ZBUFFER, 0, z, 0);
    return 0;
}

// A pixel of 16 bits in 32 bits (the low bits copy the high bits).
#define PIXEL565(c) ((((c & 0xffe0) + (c >> 6 & 0x18)) << 5 & 0xff00) \
                     + (((c & 0xf800) + (c >> 5 & 0x700)) << 8 & 0xff0000) \
                     + ((c * 8 + (c >> 2 & 7)) & 0xff))
#define PIXEL555(c) ((((c & 0xffe0) + (c >> 5 & 0x1c)) << 6 & 0xff00) \
                     + (((c & 0x7ffc00) + (c >> 5 & 0x380)) << 9 & 0xff0000) \
                     + ((c * 8 + (c >> 2 & 7)) & 0xff))

// 0x5b5500. Copies the pixels of the target (of rect, or all of it) to out
// in 32 bits, at most count pixels, through a surface in system memory.
// Only mode 1 converts the pixels.
// The loop counters y and x are locals of the function, not of the
// blocks: this gives retail's stack frame.
int GTarget::GetSnapshot(RECT *rect, DWORD *out, int count, int mode)
{
    IDirect3DSurface8 *sys;
    IDirect3DSurface8 *surf;
    int w;
    DWORD *row;
    D3DLOCKED_RECT lr;
    D3DSURFACE_DESC desc;
    int h;
    int n;
    int y;
    int x;

    if (!out)
        return -1;
    if (!count)
        return -1;
    g_Ghw.Log("Taking Snapshot\n");
    surf = 0;
    sys = 0;
    if (m_pTex->GetSurfaceLevel(0, &surf) < 0) {
        sprintf(g_TargetMsg, "GTarget::GetSnapshot()   Error calling GetSurfaceLevel()\n");
        g_Ghw.Log(g_TargetMsg);
        return -1;
    }
    if (surf->GetDesc(&desc) < 0)
        return -1;
    g_Ghw.m_pDevice->CreateImageSurface(desc.Width, desc.Height, desc.Format, &sys);
    if (g_Ghw.m_pDevice->CopyRects(surf, 0, 0, sys, 0) < 0)
        return -1;
    sys->LockRect(&lr, 0, D3DLOCK_READONLY);
    n = count;
    row = (DWORD *)lr.pBits;
    if (rect) {
        row += (rect->top * lr.Pitch >> 2) + rect->left;
        w = rect->right - rect->left;
        h = rect->bottom - rect->top;
    } else {
        w = m_Width;
        h = m_Height;
    }
    if (mode == 1) {
        if (desc.Format == D3DFMT_X1R5G5B5 || desc.Format == D3DFMT_A1R5G5B5) {
            for (y = h; y > 0; y--) {
                unsigned short *src = (unsigned short *)row;
                for (x = w; x > 0; x--) {
                    unsigned short c = *src++;

                    *out++ = PIXEL555(c);
                    if (!--n)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        } else if (desc.Format == D3DFMT_R5G6B5) {
            for (y = h; y > 0; y--) {
                unsigned short *src = (unsigned short *)row;
                for (x = w; x > 0; x--) {
                    unsigned short c = *src++;

                    *out++ = PIXEL565(c);
                    if (!--n)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        } else if (desc.Format == D3DFMT_X8R8G8B8 || desc.Format == D3DFMT_A8R8G8B8) {
            for (y = h; y > 0; y--) {
                DWORD *src = row;
                for (x = w; x > 0; x--) {
                    *out++ = *src++;
                    if (!--n)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        }
    }
done:
    sys->UnlockRect();
    sys->Release();
    surf->Release();
    return 0;
}

// 0x5b5850. Retail bug: the target is used also when new fails (see
// docs/RETAIL_BUGS.md).
GTarget *GTarget_New(int width, int height)
{
    GTarget *t;

    t = new GTarget(width, height, 1);
#ifdef DFSRC_MODERN
    if (t)      // retail calls Create on NULL (RETAIL_BUGS.md)
#endif
    t->Create();
    return t;
}

// 0x5b58e0
GTarget *GTarget_NewDepth(int width, int height, int depth)
{
    GTarget *t;

    t = new GTarget(width, height, depth);
#ifdef DFSRC_MODERN
    if (t)      // retail calls Create on NULL (RETAIL_BUGS.md)
#endif
    t->Create();
    return t;
}

// 0x5b5980
int GTarget_Delete(GTarget *t)
{
    if (t) {
        delete t;
        return 0;
    }
    return -1;
}

// 0x5b59b0
int GTarget_Select(GTarget *t, DWORD color, float z)
{
    return t->Select(color, z);
}

// 0x5b59d0. The device draws into its target of before GTarget_Select
// again.
int GTarget_End(GTarget *t)
{
    IDirect3DDevice8 *dev;

    dev = g_Ghw.m_pDevice;
    if (!t->m_pTex)
        return -1;
    if (!g_TargetSaved) {
        if (dev->SetRenderTarget(t->m_pOldRT, t->m_pOldDS) < 0)
            return 0xffff9002;
        t->m_pOldRT->Release();
        t->m_pOldDS->Release();
        if (dev->SetViewport(&t->m_Viewport) < 0)
            return 0xffff9002;
        if (!t->m_bDepth)
            dev->SetRenderState(D3DRS_ZENABLE, TRUE);
    }
    return 0;
}

// 0x5b5a50
void GTarget_SetTexture(GTarget *t, int stage)
{
    g_Ghw.m_pDevice->SetTexture(stage, t->m_pTex);
}

// An object class with an empty destructor (not known). Only the unwind
// code of the destructors 0x5b5060 (GTarget), 0x5b5af0 (GEnvCube),
// 0x5b78e0 and 0x5b7a90 (gtexture.cpp) calls it: thus it is probably the
// destructor of a base class (between GObject and these classes) that
// these destructors inline.
class GUnknownObject : public GObject {
public:
    ~GUnknownObject();
};

// 0x5b5a70: see GUnknownObject.
GUnknownObject::~GUnknownObject()
{
}

// 0x5b5a80
GEnvCube::GEnvCube(int size, int unused, int bits) : GObject(4)
{
    m_14 = 0;
    m_18 = 0;
    m_Mem = 0;
    m_20 = 0;
    m_24 = 0;
    m_pCube = 0;
    m_pDepth = 0;
    m_Size = size;
    m_Size2 = size;
    m_Bits = 0;
    if (bits == 16 || bits == 32)
        m_Bits = bits;
    m_34 = 0;
    m_Mem = size * size * 26;
    Ghw_StatAdd(4, m_Mem);
    m_pNext = g_CubeList;
    g_CubeList = this;
}

// 0x5b5af0
GEnvCube::~GEnvCube()
{
    GEnvCube *p;

    g_TexMem -= m_Mem;
    if (m_pDepth) {
        m_pDepth->Release();
        m_pDepth = 0;
    }
    if (m_pCube) {
        m_pCube->Release();
        m_pCube = 0;
    }
    Ghw_StatSub(4, m_Mem);
    if (g_CubeList == this) {
        g_CubeList = m_pNext;
    } else {
        for (p = g_CubeList; p; p = p->m_pNext)
            if (p->m_pNext == this)
                p->m_pNext = m_pNext;
    }
}

// 0x5b5bb0
void GEnvCube::LoseAll()
{
    GEnvCube *c;

    for (c = g_CubeList; c; c = c->m_pNext) {
        if (!c->m_34) {
            if (c->m_pDepth) {
                c->m_pDepth->Release();
                c->m_pDepth = 0;
            }
            if (c->m_pCube) {
                c->m_pCube->Release();
                c->m_pCube = 0;
            }
        }
    }
}

// 0x5b5bf0
void GEnvCube::RestoreAll()
{
    GEnvCube *c;

    for (c = g_CubeList; c; c = c->m_pNext)
        if (!c->m_34)
            c->Create();
}

static D3DFORMAT s_CubeDepth32[] = {
    D3DFMT_D24S8, D3DFMT_D24X8, D3DFMT_D32, D3DFMT_D16, (D3DFORMAT)0
};                                  // 0x65d08c
static D3DFORMAT s_CubeDepth16[] = {
    D3DFMT_D16, D3DFMT_D15S1, (D3DFORMAT)0
};                                  // 0x65d0a0

// 0x5b5c20
int GEnvCube::Create()
{
    D3DFORMAT fmt;
    D3DFORMAT *p;
    HRESULT hr;

    fmt = g_Ghw.m_pp.BackBufferFormat;
    if (!m_34) {
        hr = g_Ghw.m_pDevice->CreateCubeTexture(m_Size, 1, D3DUSAGE_RENDERTARGET, fmt,
                                                D3DPOOL_DEFAULT, &m_pCube);
        if (hr < 0)
            return -1;
        switch (fmt) {
        case D3DFMT_A8R8G8B8:
            p = s_CubeDepth32;
            break;
        case D3DFMT_R5G6B5:
        case D3DFMT_X1R5G5B5:
        case D3DFMT_A1R5G5B5:
        case D3DFMT_A4R4G4B4:
        case D3DFMT_X4R4G4B4:
            p = s_CubeDepth16;
            break;
        default:
            p = s_CubeDepth16;
            break;
        }
        for (; *p; p++) {
            hr = g_Ghw.m_pDevice->CreateDepthStencilSurface(m_Size, m_Size, *p,
                                                            D3DMULTISAMPLE_NONE, &m_pDepth);
            if (hr >= 0)
                return 0;
        }
        if (hr < 0)
            return 0xffff9004;
    }
    return 0;
}

// 0x5b5ce0. Fills the six faces with a normalisation map: the colour of
// each texel is its direction from the centre of the cube, made unit
// length (r, g, b = x, y, z * 127.5 + 128).
// near: registers (retail keeps this in ebx) and the order of the sums.
void GEnvCube::Fill()
{
    union {
        DWORD d;
        struct {
            BYTE b, g, r, a;
        } c;
    } px;
    IDirect3DTexture8 *tex;
    IDirect3DSurface8 *surf;
    IDirect3DSurface8 *face;
    DWORD *buf, *p;
    unsigned f;
    int x, y, half;
    float fx, fy;
    unsigned int oldcw, newcw;
    RECT r;
    D3DXVECTOR3 dir, up, right, v;

    px.d = 0xff000000;
    if (m_34 || !m_pCube)
        return;
    D3DXCreateTexture(g_Ghw.m_pDevice, m_Size, m_Size, 1, 0, g_Ghw.m_pp.BackBufferFormat,
                      D3DPOOL_SYSTEMMEM, &tex);
    tex->GetSurfaceLevel(0, &surf);
    buf = new DWORD[m_Size * m_Size];
#ifdef DFSRC_NOASM
    oldcw = 0;  /* (no x87 here: its precision control has nothing to set) */
#else
    __asm fstcw word ptr oldcw
#endif
    newcw = oldcw | 0x300;
#ifdef DFSRC_NOASM
    ;
#else
    __asm fldcw word ptr newcw
#endif
    for (f = 0; f < 6; f++) {
        m_pCube->GetCubeMapSurface((D3DCUBEMAP_FACES)f, 0, &face);
        if (!face)
            continue;
        switch (f) {
        case D3DCUBEMAP_FACE_POSITIVE_X:
            dir = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        case D3DCUBEMAP_FACE_NEGATIVE_X:
            dir = D3DXVECTOR3(-1.0f, 0.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        case D3DCUBEMAP_FACE_POSITIVE_Y:
            dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
            break;
        case D3DCUBEMAP_FACE_NEGATIVE_Y:
            dir = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
            break;
        case D3DCUBEMAP_FACE_POSITIVE_Z:
            dir = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        case D3DCUBEMAP_FACE_NEGATIVE_Z:
            dir = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        }
        D3DXVec3Cross(&right, &dir, &up);
        p = buf;
        for (y = 0; y < m_Size; y++) {
            half = m_Size / 2;
            fy = (float)(half - y) / half;
            for (x = 0; x < m_Size; x++) {
                half = m_Size / 2;
                fx = (float)(half - x) / half;
                v = dir + up * fy + right * fx;
                D3DXVec3Normalize(&v, &v);
                px.c.r = (BYTE)(v.x * 127.5 + 128.0);
                px.c.g = (BYTE)(v.y * 127.5 + 128.0);
                px.c.b = (BYTE)(v.z * 127.5 + 128.0);
                *p++ = px.d;
            }
        }
        r.left = 0;
        r.top = 0;
        r.right = m_Size;
        r.bottom = m_Size;
        D3DXLoadSurfaceFromMemory(surf, 0, 0, buf, D3DFMT_A8R8G8B8, m_Size * 4, 0, &r,
                                  D3DX_FILTER_NONE, 0);
        g_Ghw.m_pDevice->CopyRects(surf, 0, 0, face, 0);
        face->Release();
    }
#ifdef DFSRC_NOASM
    ;
#else
    __asm fldcw word ptr oldcw
#endif
    delete buf;
    surf->Release();
    tex->Release();
}

// A light of FillLights (0x18 bytes).
struct GCUBELIGHT {
    float x, y, z;              // +0x00: the direction of its light
    BYTE b, g, r, a;            // +0x0c: its colour
    float scale;                // +0x10
    int power;                  // +0x14: the exponent of the cosine
};

// 0x5b6230. Fills the six faces with the light of n lights for each
// direction from the centre of the cube: the sum of each light's colour
// times scale times the cosine to the power `power', at most 255.
// near: the order of the sums.
void GEnvCube::FillLights(void *lights, int n, int unused)
{
    union {
        DWORD d;
        struct {
            BYTE b, g, r, a;
        } c;
    } px;
    IDirect3DTexture8 *tex;
    IDirect3DSurface8 *surf;
    IDirect3DSurface8 *face;
    DWORD *buf, *p;
    GCUBELIGHT *l;
    unsigned f;
    int x, y, half, i;
    float fx, fy;
    float cr, cg, cb;
    double d, k;
    unsigned int oldcw, newcw;
    RECT r;
    D3DXVECTOR3 dir, up, right, v;

    px.d = 0xff000000;
    if (m_34 || !m_pCube)
        return;
    D3DXCreateTexture(g_Ghw.m_pDevice, m_Size, m_Size, 1, 0, g_Ghw.m_pp.BackBufferFormat,
                      D3DPOOL_SYSTEMMEM, &tex);
    tex->GetSurfaceLevel(0, &surf);
    buf = new DWORD[m_Size * m_Size];
#ifdef DFSRC_NOASM
    oldcw = 0;  /* (no x87 here: its precision control has nothing to set) */
#else
    __asm fstcw word ptr oldcw
#endif
    newcw = oldcw | 0x300;
#ifdef DFSRC_NOASM
    ;
#else
    __asm fldcw word ptr newcw
#endif
    for (f = 0; f < 6; f++) {
        m_pCube->GetCubeMapSurface((D3DCUBEMAP_FACES)f, 0, &face);
        if (!face)
            continue;
        switch (f) {
        case D3DCUBEMAP_FACE_POSITIVE_X:
            dir = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        case D3DCUBEMAP_FACE_NEGATIVE_X:
            dir = D3DXVECTOR3(-1.0f, 0.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        case D3DCUBEMAP_FACE_POSITIVE_Y:
            dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
            break;
        case D3DCUBEMAP_FACE_NEGATIVE_Y:
            dir = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
            up = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
            break;
        case D3DCUBEMAP_FACE_POSITIVE_Z:
            dir = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        case D3DCUBEMAP_FACE_NEGATIVE_Z:
            dir = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
            up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
            break;
        }
        D3DXVec3Cross(&right, &dir, &up);
        p = buf;
        for (y = 0; y < m_Size; y++) {
            half = m_Size / 2;
            fy = ((float)half - ((float)y + 0.5f)) / (float)half;
            for (x = 0; x < m_Size; x++) {
                half = m_Size / 2;
                fx = ((float)half - ((float)x + 0.5f)) / (float)half;
                v = dir + up * fy + right * fx;
                D3DXVec3Normalize(&v, &v);
                cr = 0.0f;
                cb = 0.0f;
                cg = 0.0f;
                if (n > 0) {
                    for (i = n, l = (GCUBELIGHT *)lights; i; i--, l++) {
                        d = -(v.z * l->z + v.x * l->x + v.y * l->y);
                        if (d > 0.0) {
                            k = pow(d, l->power);
                            cr += (float)(l->r * k * l->scale);
                            cg += (float)(l->g * k * l->scale);
                            cb += (float)(l->b * k * l->scale);
                        }
                    }
                    if (cr > 255.0f)
                        cr = 255.0f;
                    if (cg > 255.0f)
                        cg = 255.0f;
                    if (cb > 255.0f)
                        cb = 255.0f;
                }
                px.c.r = (BYTE)cr;
                px.c.g = (BYTE)cg;
                px.c.b = (BYTE)cb;
                *p++ = px.d;
            }
        }
        r.left = 0;
        r.top = 0;
        r.right = m_Size;
        r.bottom = m_Size;
        D3DXLoadSurfaceFromMemory(surf, 0, 0, buf, D3DFMT_A8R8G8B8, m_Size * 4, 0, &r,
                                  D3DX_FILTER_NONE, 0);
        g_Ghw.m_pDevice->CopyRects(surf, 0, 0, face, 0);
        face->Release();
    }
#ifdef DFSRC_NOASM
    ;
#else
    __asm fldcw word ptr oldcw
#endif
    delete buf;
    surf->Release();
    tex->Release();
}

// 0x5b6880. Draws one face of the cube (the next one in turn at each
// call) from (x, y, z): the device draws into it through face(view
// matrix, face, size) with a field of view of 90 degrees; the target,
// the viewport and the transforms of the device are kept and restored.
// near: registers and the order of the stores of the matrices.
void GEnvCube::Render(float x, float y, float z, void (*face)(int, int, int))
{
    IDirect3DDevice8 *dev;
    IDirect3DSurface8 *oldRT, *oldDS, *surf;
    int stencil;
    unsigned f;
    D3DXVECTOR3 at, up, eye;
    D3DXMATRIX world, view, proj;
    D3DXMATRIX oldWorld, oldView, oldProj;
    D3DVIEWPORT8 oldvp, vp;

    dev = g_Ghw.m_pDevice;
    if (m_34 || !m_pCube)
        return;
    dev->GetViewport(&oldvp);
    dev->GetTransform(D3DTS_WORLD, &oldWorld);
    dev->GetTransform(D3DTS_VIEW, &oldView);
    dev->GetTransform(D3DTS_PROJECTION, &oldProj);
    dev->GetRenderTarget(&oldRT);
    dev->GetDepthStencilSurface(&oldDS);
    dev->GetViewport(&vp);
    vp.Width = m_Size;
    vp.Height = m_Size;
    f = m_30 % 6;
    m_30 = (m_30 + 1) % 6;
    m_pCube->GetCubeMapSurface((D3DCUBEMAP_FACES)f, 0, &surf);
    dev->SetRenderTarget(surf, m_pDepth);
    surf->Release();
    dev->SetViewport(&vp);
    switch (f) {
    case D3DCUBEMAP_FACE_POSITIVE_X:
        at = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
        up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        break;
    case D3DCUBEMAP_FACE_NEGATIVE_X:
        at = D3DXVECTOR3(-1.0f, 0.0f, 0.0f);
        up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        break;
    case D3DCUBEMAP_FACE_POSITIVE_Y:
        at = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        up = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
        break;
    case D3DCUBEMAP_FACE_NEGATIVE_Y:
        at = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
        up = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
        break;
    case D3DCUBEMAP_FACE_POSITIVE_Z:
        at = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
        up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        break;
    case D3DCUBEMAP_FACE_NEGATIVE_Z:
        at = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
        up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        break;
    }
    eye = D3DXVECTOR3(x, y, z);
    at += eye;
    D3DXMatrixIdentity(&world);
    D3DXMatrixLookAtLH(&view, &eye, &at, &up);
    D3DXMatrixPerspectiveFovLH(&proj, D3DX_PI / 2, 1.0f, 0.5f, 1000.0f);
    dev->SetTransform(D3DTS_WORLD, &world);
    dev->SetTransform(D3DTS_VIEW, &view);
    dev->SetTransform(D3DTS_PROJECTION, &proj);
    stencil = g_Ghw.m_bStencil;
    g_Ghw.m_bStencil = 0;
    face((int)&view, f, m_Size);
    g_Ghw.m_bStencil = stencil;
    dev->SetRenderTarget(oldRT, oldDS);
    oldRT->Release();
    oldDS->Release();
    dev->SetTransform(D3DTS_WORLD, &oldWorld);
    dev->SetTransform(D3DTS_VIEW, &oldView);
    dev->SetTransform(D3DTS_PROJECTION, &oldProj);
    dev->SetViewport(&oldvp);
}
