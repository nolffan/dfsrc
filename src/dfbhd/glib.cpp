// glib.cpp -- GLib2's interface for the game: the window and the device,
// the scene, the creation of the textures and the materials, and the 2D
// drawing (lines, rectangles, primitives through one dynamic vertex
// buffer and one index buffer).
// Reconstructed for dfsrc from dfbhd.exe (0x5a89b0..0x5aa7e0); the first
// object of GLib2, after d3dx8.lib.

#ifdef DFSRC_LINUX
/* On Linux C++ names of globals are not decorated with their type:
 * this file's global of this name is another than the other files'
 * (retail has two), so it has a name of its own (docs/PORTING.md). */
#define g_BlendMode g_BlendMode_e96820
#endif
#include "dfint.h"
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

static RECT s_WindowRect;           // 0xe94898: the window before Ghw_Init
static LONG s_WindowStyle;          // 0xe948a8
D3DGAMMARAMP g_GammaRamp;           // 0xe948b0: see Ghw_SetGammaRamp (gversion.cpp)
int g_Stat[10];                     // 0xe94eb0: see Ghw_StatAdd (gversion.cpp)
// 0xe94ed8..0xe94eef: no code uses these; their initialisers are only `ret`.
GEMPTY g_GlibUnknown1;              // (0x5a89b0)
GEMPTY g_GlibUnknown2;              // (0x5a89c0)
GEMPTY g_GlibUnknown3;              // (0x5a89d0)
GEMPTY g_GlibUnknown4;              // (0x5a89e0)
GEMPTY g_GlibUnknown5;              // (0x5a89f0)
GEMPTY g_GlibUnknown6;              // (0x5a8a00)
GMaterial *g_MatSolid;              // 0xe94ef0
WORD g_QuadIndices[512][6];         // 0xe94ef4: two triangles for each quad
GIndexBuffer g_IB;                  // 0xe966f8
GVertexBuffer g_VB;                 // 0xe96710
int g_InScene;                      // 0xe96764
int g_Ready;                        // 0xe96768
HWND g_PresentWindow;               // 0xe9676c
GMaterial *g_Mat[10];               // 0xe96770..0xe96794 (see Ghw_GetMaterial)
GHWCAPS g_Caps;                     // 0xe96798
GFOG g_Fog2;                        // 0xe96730: the fog of the blend modes 4..7
GFOG g_Fog;                         // 0xe96748: the fog of the blend modes 0..3
POINT g_LinePos;                    // 0xe96828
GMaterial *g_UserMat;               // 0xe96824
DWORD g_BlendMode;                  // 0xe96820: see Ghw_SetBlendMode
DWORD g_AlphaRef;                   // 0xe96830
float g_Z;                          // 0xe96834
float g_ClearZ;                     // 0xe96838
int g_83c;                          // 0xe9683c
DWORD g_Color;                      // 0xe96840
DWORD g_ClearColor;                 // 0xe96844
DWORD g_BackColor;                  // 0xe96848
char g_DeviceLost;                  // 0xe9684c
int g_CheckImages = 1;              // 0x65bc44: see GImage::IsValid (gimage.cpp)
float g_Gamma = 1.0f;               // 0x65bc48

#define g_StatTris      g_Stat[4]   // 0xe94ec0
#define g_StatPolys     g_Stat[5]   // 0xe94ec4
#define g_StatVerts     g_Stat[8]   // 0xe94ed0
#define g_StatPrims     g_Stat[9]   // 0xe94ed4

// The materials of Ghw_GetMaterial (1..6, 8..10 and 16).
#define g_MatTex        g_Mat[9]    // 0xe96794 (1)
#define g_MatAdd        g_Mat[8]    // 0xe96790 (2)
#define g_MatAlpha      g_Mat[7]    // 0xe9678c (3)
#define g_MatMul        g_Mat[6]    // 0xe96788 (4)
#define g_MatAlphaTest  g_Mat[1]    // 0xe96774 (5)
#define g_MatAddAlpha   g_Mat[5]    // 0xe96784 (6)
#define g_Mat8          g_Mat[4]    // 0xe96780 (8)
#define g_Mat9          g_Mat[3]    // 0xe9677c (9)
#define g_Mat10         g_Mat[2]    // 0xe96778 (10)
#define g_Mat16         g_Mat[0]    // 0xe96770 (16)

extern int g_TexNew;                // 0xecd828 (gtexture.cpp)
extern int g_TexMem;                // 0xecd830

// 0x5a8a70
// near: the registers of the window offsets (dx, dy) in the windowed branch
// (retail adds cur.right in edx and loads cur.top into eax early; ours
// the other way). Tried (no change): other orders of the four adds and of
// the width and height, width and height as arguments of MoveWindow.
int Ghw_Init(DFINT a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e)
{
    WINDOWPLACEMENT wp;
    RECT wr, adj, padj, cur;
    HWND parent;
    int dx, dy;
    LONG style, exstyle;
    int i;
    int v;
    int hr;
    float bias;

    if (!hwnd)
        return 0xffff8008;
    hr = g_Ghw.Init(a, hwnd, b, width, height, c, windowed, d, e);
    if (hr)
        return hr;
    if (!windowed) {
        s_WindowStyle = GetWindowLong(hwnd, GWL_STYLE);
        GetWindowRect(hwnd, &s_WindowRect);
        SetWindowLong(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_SYSMENU);
    }
    memset(&wp, 0, sizeof(wp));
    wp.length = sizeof(wp);
    GetWindowPlacement(hwnd, &wp);
    GetWindowRect(hwnd, &wr);
    if (windowed) {
        parent = GetParent(hwnd);
        dx = 0;
        dy = 0;
        if (parent) {
            style = GetWindowLong(parent, GWL_STYLE);
            exstyle = GetWindowLong(parent, GWL_EXSTYLE);
            padj.left = 0;
            padj.top = 0;
            padj.right = width;
            padj.bottom = height;
            AdjustWindowRectEx(&padj, style, FALSE, exstyle);
            dx = padj.left;
            dy = padj.top;
        }
        style = GetWindowLong(hwnd, GWL_STYLE);
        exstyle = GetWindowLong(hwnd, GWL_EXSTYLE);
        adj.left = 0;
        adj.top = 0;
        adj.right = width;
        adj.bottom = height;
        AdjustWindowRectEx(&adj, style, FALSE, exstyle);
        GetWindowRect(hwnd, &cur);
        cur.bottom += dy;
        cur.right += dx;
        height = adj.bottom - adj.top;
        cur.top += dy;
        cur.left += dx;
        width = adj.right - adj.left;
        MoveWindow(hwnd, cur.left, cur.top, width, height, TRUE);
    } else {
        MoveWindow(hwnd, 0, 0, width, height, TRUE);
    }
    g_VB.Init(GVERTEX_FVF, sizeof(GVERTEX), 0x640);
    g_IB.Init(0x2000);
    GMaterial::DestroyAll();
    GTexture::DestroyAll();
    g_Ghw.GetCurrentCaps(&g_Caps);
    GTexture::SetLimits(g_Caps.maxTexWidth, g_Caps.maxTexHeight);
    GMaterial::SetFilter(g_Caps.filter);
    g_MatTex = Ghw_CreateMaterial(0, 0x80200);
    g_MatAdd = Ghw_CreateMaterial(0, 0x221);
    g_MatAlpha = Ghw_CreateMaterial(0, 0x226);
    g_MatMul = Ghw_CreateMaterial(0, 0x228);
    g_MatAlphaTest = Ghw_CreateMaterial(0, 0x200021);
    g_MatAddAlpha = Ghw_CreateMaterial(0, 0x222);
    g_MatSolid = Ghw_CreateMaterial(0, 0x224);
    v = 0;
    for (i = 0; i < 512; i++) {
        g_QuadIndices[i][0] = v;
        g_QuadIndices[i][1] = v + 1;
        g_QuadIndices[i][2] = v + 2;
        g_QuadIndices[i][3] = v + 1;
        g_QuadIndices[i][4] = v + 3;
        g_QuadIndices[i][5] = v + 2;
        v += 2;
    }
    g_Ghw.m_pDevice->SetRenderState(D3DRS_DITHERENABLE, TRUE);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_AMBIENT, 0x88888888);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_COLORVERTEX, TRUE);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, FALSE);
    bias = 0.0f;
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MAXMIPLEVEL, 0);
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_POINT);
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MAXANISOTROPY, 2);
    g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MIPMAPLODBIAS, *(DWORD *)&bias);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MAXMIPLEVEL, 0);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MIPFILTER, D3DTEXF_POINT);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MAXANISOTROPY, 2);
    g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MIPMAPLODBIAS, *(DWORD *)&bias);
    g_Ghw.m_bReady = 1;
    g_BlendMode = -1;
    g_Ready = 1;
    return 0;
}

// 0x5a8f80
void Ghw_Shutdown()
{
    GImage_DestroyAll();
    GMaterial::DestroyAll();
    GTexture::DestroyAll();
    g_VB.Free();
    g_IB.Free();
    GObject_Report();
    g_Ghw.Shutdown();
    g_Ready = 0;
}

// Inlined into Ghw_Reset and Ghw_TestDevice: the device again, then the
// buffers and the states of Ghw_Init.
static inline int RestoreDevice()
{
    float bias;

    g_VB.Free();
    g_IB.Free();
    if (g_Ghw.Reset() == 0) {
        g_VB.Init(GVERTEX_FVF, sizeof(GVERTEX), 0x640);
        g_IB.Init(0x2000);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_DITHERENABLE, TRUE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_AMBIENT, 0x88888888);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_COLORVERTEX, TRUE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_CLIPPING, TRUE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
        g_Ghw.m_pDevice->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, FALSE);
        bias = 0.0f;
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MAXMIPLEVEL, 0);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_POINT);
        g_Ghw.m_pDevice->SetTextureStageState(0, D3DTSS_MIPMAPLODBIAS, *(DWORD *)&bias);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MAXMIPLEVEL, 0);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MIPFILTER, D3DTEXF_POINT);
        g_Ghw.m_pDevice->SetTextureStageState(1, D3DTSS_MIPMAPLODBIAS, *(DWORD *)&bias);
        return 0;
    }
    return -1;
}

// 0x5a8fc0
int Ghw_Reset(HWND hwnd, int width, int height)
{
    g_Ghw.m_pp.BackBufferWidth = width;
    g_Ghw.m_pp.BackBufferHeight = height;
    g_Ghw.m_pp.hDeviceWindow = hwnd;
    return RestoreDevice();
}

// 0x5a9210
void Ghw_GetDeviceCaps(GHWCAPS *caps)
{
    g_Ghw.GetCurrentCaps(caps);
}

// 0x5a9220
void Ghw_GetViewport(RECT *r)
{
    D3DVIEWPORT8 vp;

    memset(r, 0, sizeof(RECT));
    if (g_Ghw.m_pDevice && SUCCEEDED(g_Ghw.m_pDevice->GetViewport(&vp))) {
        r->left = vp.X;
        r->top = vp.Y;
        r->right = vp.X + vp.Width;
        r->bottom = vp.Y + vp.Height;
    }
}

// 0x5a9280
int Ghw_GetStat(int which)
{
    switch (which) {
    case 1: return g_TexMem;
    case 2: return g_TexNew;
    case 4: return g_StatPolys;
    case 5: return g_StatVerts;
    case 6: return g_StatPrims;
    case 7: return g_StatTris;
    }
    return 0;
}

// 0x5a92e0
GMaterial *Ghw_GetMaterial(int which)
{
    switch (which) {
    case 1: return g_MatTex;
    case 2: return g_MatAdd;
    case 3: return g_MatAlpha;
    case 4: return g_MatMul;
    case 5: return g_MatAlphaTest;
    case 6: return g_MatAddAlpha;
    case 8: return g_Mat8;
    case 9: return g_Mat9;
    case 10: return g_Mat10;
    case 16: return g_Mat16;
    }
    return 0;
}

// 0x5a9370
int Ghw_DestroyAllObjects()
{
    g_Ghw.Log("Call to: Ghw.DestroyAllObjects\n");
    GObject_Report();
    GImage_Report();
    GMaterial::DestroyAll();
    GTexture::DestroyAll();
    g_MatTex = Ghw_CreateMaterial(0, 0x80200);
    g_MatAdd = Ghw_CreateMaterial(0, 0x221);
    g_MatAlpha = Ghw_CreateMaterial(0, 0x226);
    g_MatMul = Ghw_CreateMaterial(0, 0x228);
    g_MatAlphaTest = Ghw_CreateMaterial(0, 0x200021);
    g_MatAddAlpha = Ghw_CreateMaterial(0, 0x222);
    g_MatSolid = Ghw_CreateMaterial(0, 0x224);
    return 0;
}

// 0x5a9410
int Ghw_TestDevice()
{
    HRESULT hr;

    if (!g_Ready)
        return 0xffff8001;
    hr = g_Ghw.m_pDevice->TestCooperativeLevel();
    if (FAILED(hr)) {
        if (hr != D3DERR_DEVICELOST) {
            if (hr == D3DERR_DEVICENOTRESET && RestoreDevice() == 0) {
                Ghw_SetGammaRamp(g_Gamma);
                g_DeviceLost = 0;
            }
            return -1;
        }
        return 0xffff8009;
    }
    return 0;
}

// 0x5a9690
int Ghw_BeginScene()
{
    if (g_InScene)
        return 0xffff800a;
    if (SUCCEEDED(g_Ghw.m_pDevice->BeginScene())) {
        g_InScene = 1;
        g_Ghw.m_Dirty = 1;
        g_VB.m_Discard = 1;
        g_IB.m_Discard = 1;
        return 0;
    }
    return -1;
}

// 0x5a96e0
int Ghw_EndScene()
{
    HRESULT hr;

    g_Ghw.m_pDevice->SetTexture(0, 0);
    g_Ghw.m_pDevice->SetTexture(1, 0);
    g_Ghw.m_pDevice->SetStreamSource(0, 0, 0);
    g_Ghw.m_pDevice->SetIndices(0, 0);
    g_Ghw.m_pDevice->SetPixelShader(0);
    hr = g_Ghw.m_pDevice->EndScene();
    g_InScene = 0;
    return SUCCEEDED(hr) ? 0 : -1;
}

// 0x5a9760
int Ghw_Present()
{
    HRESULT hr;

    g_Ghw.m_Frames++;
    GTexture::ResetStats();
    g_Ghw.m_Dirty = 1;
    hr = g_Ghw.m_pDevice->Present(0, 0, g_PresentWindow, 0);
    if (hr == 0)
        return 0;
    if (hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET)
        g_DeviceLost = 1;
    return -1;
}

// 0x5a97b0
int Ghw_SetPresentWindow(HWND hwnd)
{
    if (hwnd) {
        if (IsWindow(hwnd)) {
            g_PresentWindow = hwnd;
            return 0;
        }
        return 0xffff8008;
    }
    g_PresentWindow = 0;
    return 0;
}

// 0x5a97f0
GTexture *Ghw_LoadTexture(const char *name, int unused, DWORD flags)
{
    GTexture *t;

    t = GTexture::Find(name);
    if (t)
        return t;
    t = new GTexture(name);
    t->InitFromFile(name, flags);
    t->SetFlags(flags);
    return t;
}

// 0x5a9870
GTexture *Ghw_LoadTextureFromMemory(const char *name, void *data, int size,
                                    int unused, DWORD flags)
{
    GTexture *t;

    t = GTexture::Find(name);
    if (t)
        return t;
    t = new GTexture(name);
    t->InitFromMemory(data, size, flags);
    t->SetFlags(flags);
    if (!t->m_pTex && !(flags & 0x10000000)) {
        delete t;
        return 0;
    }
    return t;
}

// 0x5a9940
GTexture *Ghw_CreateTexture(const char *name, void *data, int width, int height,
                            int unused, DWORD flags)
{
    GTexture *t;

    t = GTexture::Find(name);
    if (t)
        return t;
    t = new GTexture(name);
    t->Create(width, height, data, flags);
    t->SetFlags(flags);
    return t;
}

// 0x5a99d0
GTexture *Ghw_CreatePalettedTexture(const char *name, void *data, void *palette, int width,
                                    int height, int unused, DWORD flags)
{
    GTexture *t;

    t = GTexture::Find(name);
    if (t)
        return t;
    t = new GTexture(name);
    t->CreatePaletted(width, height, (const BYTE *)data, (const RGBQUAD *)palette, flags);
    t->SetFlags(flags);
    return t;
}

// 0x5a9a70
int Ghw_SetTextureLod(GTexture *t, int lod)
{
    if (!t)
        return 0xffff0101;
    t->SetLod(lod);
    return 0;
}

// 0x5a9a90
int Ghw_DestroyTexture(GTexture *t)
{
    if (!t)
        return 0xffff0101;
    if (!GTexture::IsValid(t))
        return 0xffff0101;
    delete t;
    return 0;
}

// 0x5a9ad0
GMaterial *Ghw_CreateMaterial(GTexture *t, DWORD blend)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetTexture(t);
    m->SetBlend(blend);
    return m;
}

// 0x5a9b60
GMaterial *Ghw_CreateMaterial2(GTexture *t, GTexture *t2, int a, int b)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetTexture(t);
    m->SetTexture2(t2);
    m->SetAlpha(a, b);
    return m;
}

// 0x5a9c00
GMaterial *Ghw_CreateColorMaterial(int c1, int c2, int a, int b)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetColors(c1, c2, 0, 0);
    m->SetAlpha(a, b);
    return m;
}

// 0x5a9ca0
int Ghw_SelectMaterial(GMaterial *m, DWORD flags)
{
    if (!m)
        return 0xffff0101;
    return m->Select(flags);
}

// 0x5a9cc0
int Ghw_DestroyMaterial(GMaterial *m)
{
    if (!m)
        return 0xffff0101;
    if (!GMaterial::IsValid(m))
        return 0xffff0101;
    delete m;
    return 0;
}

// 0x5a9d00
void Ghw_SetBackColor(GColor c)
{
    g_BackColor = c.color;
    g_Ghw.m_ClearColor = c.color;
}

// 0x5a9d10
void Ghw_SetClearColor(GColor c)
{
    g_ClearColor = c.color;
}

// 0x5a9d20
void Ghw_SetColor(GColor c)
{
    g_Color = c.color;
}

// 0x5a9d30
void Ghw_Set83c(GColor v)
{
    g_83c = v.color;
}

// 0x5a9d40
void Ghw_SetClearZ(float z)
{
    g_ClearZ = z;
}

// 0x5a9d50
void Ghw_SetZ(float z)
{
    g_Z = z;
}

// 0x5a9d60
// A negative value selects D3DCMP_LESSEQUAL with its
// negation as the reference, else D3DCMP_GREATER.
void Ghw_SetAlphaRef(DWORD ref)
{
    g_AlphaRef = ref;
    if (!g_Ghw.m_pDevice)
        return;
    if (ref & 0x80000000) {
        ref = -(int)ref;
        g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_LESSEQUAL);
    } else
        g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    g_Ghw.m_pDevice->SetRenderState(D3DRS_ALPHAREF, ref);
}

// 0x5a9dc0
GMaterial *Ghw_SetUserMaterial(GMaterial *m)
{
    GMaterial *old;

    old = g_UserMat;
    g_UserMat = m;
    return old;
}

// 0x5a9dd0
void Ghw_Clear(RECT *r, int flags)
{
    D3DRECT rc;
    DWORD f;
    DWORD color;

    f = 0;
    if (r) {
        rc.x1 = r->left;
        rc.y1 = r->top;
        rc.x2 = r->right;
        rc.y2 = r->bottom;
    }
    if (flags & 1)
        f = D3DCLEAR_TARGET;
    if (flags & 2)
        f |= D3DCLEAR_ZBUFFER;
    if (g_Ghw.m_bStencil)
        f |= D3DCLEAR_STENCIL;
    color = g_ClearColor;
    if (!g_Ghw.m_bColor32)
        color = (color >> 1) & 0x7f7f7f7f;
    g_Ghw.m_InClear = 1;
    g_Ghw.Flush();
    if (r)
        g_Ghw.m_pDevice->Clear(1, &rc, f, color, g_ClearZ, 0);
    else
        g_Ghw.m_pDevice->Clear(0, 0, f, color, g_ClearZ, 0);
    g_Ghw.m_InClear = 0;
}

// 0x5a9e90
int Ghw_MoveTo(POINT *p)
{
    g_LinePos.x = p->x;
    g_LinePos.y = p->y;
    return 0;
}

// 0x5a9eb0
int Ghw_MoveToXY(int x, int y)
{
    g_LinePos.x = x;
    g_LinePos.y = y;
    return 0;
}

// The material of the 2D functions: the game's, else the plain one.
static void SelectMaterial2D()
{
    if (g_UserMat)
        g_UserMat->Select(0);
    else if (g_MatTex)
        g_MatTex->Select(0x300000);
}

// 0x5a9ed0
int Ghw_Line(POINT *from, POINT *to)
{
    GVERTEX *v;
    unsigned start;

    v = 0;
    if (g_VB.Lock(2, &start, (void **)&v) == 0 && v) {
        v[0].x = (float)from->x;
        v[0].y = (float)from->y;
        v[1].x = (float)to->x;
        v[1].y = (float)to->y;
        v[1].z = g_Z;
        v[0].z = g_Z;
        v[1].rhw = 1.0f;
        v[0].rhw = 1.0f;
        v[1].diffuse = g_Color;
        v[0].diffuse = g_Color;
        v[0].u0 = 0.0f;
        v[0].v0 = 0.0f;
        v[1].u0 = 1.0f;
        v[1].v0 = 0.0f;
        v[1].v1 = 0.0f;
        v[1].u1 = 0.0f;
        v[0].v1 = 0.0f;
        v[0].u1 = 0.0f;
        SelectMaterial2D();
        g_VB.Unlock();
        g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
        g_Ghw.m_pDevice->SetStreamSource(0, g_VB.m_pVB, sizeof(GVERTEX));
        g_Ghw.m_pDevice->DrawPrimitive(D3DPT_LINELIST, start, 1);
    }
    g_LinePos.x = to->x;
    g_LinePos.y = to->y;
    return 0;
}

// 0x5aa040
void Ghw_LineXY(int x0, int y0, int x1, int y1)
{
    POINT from, to;

    from.x = x0;
    from.y = y0;
    to.x = x1;
    to.y = y1;
    Ghw_Line(&from, &to);
}

// 0x5aa080
void Ghw_LineTo(POINT *to)
{
    Ghw_Line(&g_LinePos, to);
}

// 0x5aa0a0
void Ghw_LineToXY(int x, int y)
{
    POINT to;

    to.x = x;
    to.y = y;
    Ghw_Line(&g_LinePos, &to);
}

// 0x5aa0d0. When the vertex buffer cannot be locked it draws from the
// caller's memory; for another type it returns an undefined value
// (docs/RETAIL_BUGS.md).
// near: retail keeps `start` in the home slot of `count` and has one more
// zeroed local; the code is the same. A second local that is set to 0 and
// not used is removed (the frame becomes push ecx).
int Ghw_DrawPrimitive(D3DPRIMITIVETYPE type, GVERTEX *v, unsigned count)
{
    GVERTEX *p;
    unsigned start;
    HRESULT hr;

    p = 0;
    start = 0;
    if (g_VB.Lock(count, &start, (void **)&p) == 0) {
        if (p) {
            memcpy(p, v, count * sizeof(GVERTEX));
            g_VB.Unlock();
            g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
            g_Ghw.m_pDevice->SetStreamSource(0, g_VB.m_pVB, sizeof(GVERTEX));
            if (type == D3DPT_TRIANGLESTRIP)
                g_Ghw.m_pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, start, count - 2);
            else if (type == D3DPT_TRIANGLELIST)
                g_Ghw.m_pDevice->DrawPrimitive(D3DPT_TRIANGLELIST, start, count / 3);
            else if (type == D3DPT_TRIANGLEFAN)
                g_Ghw.m_pDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, start, count - 2);
            else if (type == D3DPT_LINESTRIP)
                g_Ghw.m_pDevice->DrawPrimitive(D3DPT_LINESTRIP, start, count - 1);
            else if (type == D3DPT_LINELIST)
                g_Ghw.m_pDevice->DrawPrimitive(D3DPT_LINELIST, start, count / 2);
            return 0;
        }
        return -1;
    }
    g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
    if (type == D3DPT_TRIANGLELIST)
        return g_Ghw.m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLELIST, count / 3, v, sizeof(GVERTEX));
    if (type == D3DPT_TRIANGLESTRIP)
        return g_Ghw.m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, count - 2, v, sizeof(GVERTEX));
    if (type == D3DPT_TRIANGLEFAN)
        return g_Ghw.m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, count - 2, v, sizeof(GVERTEX));
    if (type == D3DPT_LINELIST)
        return g_Ghw.m_pDevice->DrawPrimitiveUP(D3DPT_LINELIST, count / 2, v, sizeof(GVERTEX));
    if (type == D3DPT_LINESTRIP)
        return g_Ghw.m_pDevice->DrawPrimitiveUP(D3DPT_LINESTRIP, count - 1, v, sizeof(GVERTEX));
#ifdef DFSRC_MODERN
    return 0;       // as when the buffer locks (retail: hr has no value)
#else
    return hr;
#endif
}

// 0x5aa320
// near: the block order of the checks of the two locks (retail puts the
// two unlocks and then the UP fallback after the test of p and q, and the
// copy last). Tried: "if (p && q)" with the unlocks after it, the tests
// of p and q the other way; `if (p && q) goto draw` with the copy at the
// end of the function; an else-if chain of the three cases.
int Ghw_DrawIndexed(D3DPRIMITIVETYPE type, GVERTEX *v, unsigned nverts,
                    WORD *idx, unsigned nidx)
{
    GVERTEX *p;
    WORD *q;
    unsigned vstart, istart;
    HRESULT hr;

    p = 0;
    q = 0;
    if (g_VB.Lock(nverts, &vstart, (void **)&p) == 0) {
        if (g_IB.Lock(nidx, &istart, (void **)&q) == 0) {
            if (!p || !q) {
                g_VB.Unlock();
                g_IB.Unlock();
            } else {
                memcpy(p, v, nverts * sizeof(GVERTEX));
                memcpy(q, idx, nidx * sizeof(WORD));
                g_VB.Unlock();
                g_IB.Unlock();
                g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
                g_Ghw.m_pDevice->SetStreamSource(0, g_VB.m_pVB, sizeof(GVERTEX));
                g_Ghw.m_pDevice->SetIndices(g_IB.m_pIB, vstart);
                if (type == D3DPT_TRIANGLELIST)
                    g_Ghw.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, nverts, istart, nidx / 3);
                else if (type == D3DPT_TRIANGLESTRIP)
                    g_Ghw.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, nverts, istart, nidx - 2);
                else if (type == D3DPT_TRIANGLEFAN)
                    g_Ghw.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLEFAN, 0, nverts, istart, nidx - 2);
                return 0;
            }
        } else {
            g_VB.Unlock();
        }
    }
    g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
    if (type == D3DPT_TRIANGLELIST)
        return g_Ghw.m_pDevice->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, nverts, nidx / 3,
                                                       idx, D3DFMT_INDEX16, v, sizeof(GVERTEX));
    if (type == D3DPT_TRIANGLESTRIP)
        return g_Ghw.m_pDevice->DrawIndexedPrimitiveUP(D3DPT_TRIANGLESTRIP, 0, nverts, nidx - 2,
                                                       idx, D3DFMT_INDEX16, v, sizeof(GVERTEX));
#ifdef DFSRC_MODERN
    return 0;       // another type (retail: hr has no value)
#else
    return hr;
#endif
}

// 0x5aa550. pos and uv are left, top, right, bottom. When the vertex
// buffer cannot be locked the vertices are written to a static array and
// nothing is drawn.
int Ghw_DrawRect(const float *uv, const float *pos)
{
    // 0xe947f0; its guard is 0xe94890 and its destructor (0x5aa7d0) is empty.
    static struct GRECTVERTS {
        GVERTEXDATA v[4];
        ~GRECTVERTS() {}
    } s_Rect;
    GVERTEX *v;
    unsigned start;
    int ok;

    v = 0;
    if (g_VB.Lock(4, &start, (void **)&v) == 0) {
        ok = 1;
    } else {
        v = (GVERTEX *)s_Rect.v;
        ok = 0;
    }
    if (!v) {
        v = (GVERTEX *)s_Rect.v;
        ok = 0;
    }
    v[0].x = pos[0];
    v[2].x = pos[0];
    v[0].y = pos[1];
    v[1].y = pos[1];
    v[1].x = pos[2];
    v[3].x = pos[2];
    v[2].y = pos[3];
    v[3].y = pos[3];
    v[0].u0 = uv[0];
    v[2].u0 = uv[0];
    v[1].u0 = uv[2];
    v[3].u0 = uv[2];
    v[0].v0 = uv[1];
    v[1].v0 = uv[1];
    v[2].v0 = uv[3];
    v[3].v0 = uv[3];
    v[3].z = g_Z;
    v[2].z = g_Z;
    v[1].z = g_Z;
    v[0].z = g_Z;
    v[3].diffuse = g_Color;
    v[2].diffuse = g_Color;
    v[1].diffuse = g_Color;
    v[0].diffuse = g_Color;
    v[3].specular = 0xff000000;
    v[2].specular = 0xff000000;
    v[1].specular = 0xff000000;
    v[0].specular = 0xff000000;
    v[3].rhw = 1.0f;
    v[2].rhw = 1.0f;
    v[1].rhw = 1.0f;
    v[0].rhw = 1.0f;
    v[0].u1 = v[0].u0;
    v[0].v1 = v[0].v0;
    v[1].u1 = v[1].u0;
    v[1].v1 = v[1].v0;
    v[2].u1 = v[2].u0;
    v[2].v1 = v[2].v0;
    v[3].u1 = v[3].u0;
    v[3].v1 = v[3].v0;
    if (ok) {
        g_VB.Unlock();
        g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
        g_Ghw.m_pDevice->SetStreamSource(0, g_VB.m_pVB, sizeof(GVERTEX));
        g_Ghw.m_pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, start, 2);
    }
#ifdef DFSRC_MODERN
    else {
        // draw from the static array, as Ghw_DrawPrimitive does when the
        // buffer does not lock (retail draws nothing: RETAIL_BUGS.md)
        g_Ghw.m_pDevice->SetVertexShader(GVERTEX_FVF);
        g_Ghw.m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(GVERTEX));
    }
#endif
    return 0;
}
