// glib.cpp -- GLib2's interface for the game: the window and the device,
// the scene, the creation of the textures and the materials, and the 2D
// drawing (lines, rectangles, primitives through one dynamic vertex
// buffer and one index buffer).
// Reconstructed for dfsrc from dfbhd.exe (0x5a89b0..0x5aa7e0); the first
// object of GLib2, after d3dx8.lib.

#include <string.h>
#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

static RECT s_WindowRect;           // 0xe94898: the window before Ghw_Init
static LONG s_WindowStyle;          // 0xe948a8
D3DGAMMARAMP g_GammaRamp;           // 0xe948b0: see Ghw_SetGammaRamp (gversion.cpp)
extern "C" void *_ReturnAddress(void);
#pragma intrinsic(_ReturnAddress)

char g_GlibMsg[256];                // 0x251dcd0: the messages to the log
void Ghw_CreateStdMaterials();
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

// 0x47cda0
// dfbhd.exe 0x5a8a70
// near: the registers of the window offsets (dx, dy) in the windowed branch
// (retail adds cur.right in edx and loads cur.top into eax early; ours
// the other way). Tried (no change): other orders of the four adds and of
// the width and height, width and height as arguments of MoveWindow.
int Ghw_Init(int a, HWND hwnd, int b, int width, int height, int c,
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
    Ghw_CreateStdMaterials();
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

// 0x47b990: the first function of GLib2 in the editor. The page window
// (PageWndProc, oedinfo.cpp) calls it for WM_PAINT when the rendered view
// is on. It does nothing and returns 0. The game has no such function.
// The name is ours.
LRESULT RenderPaint(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    return 0;
}

// 0x47b9a0
// dfbhd.exe 0x5a9210
void Ghw_GetDeviceCaps(GHWCAPS *caps)
{
    g_Ghw.GetCurrentCaps(caps);
}

// 0x47b9b0
// dfbhd.exe 0x5a9220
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

// 0x47c600
// dfbhd.exe 0x5a9280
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

// 0x47ba10
// dfbhd.exe 0x5a92e0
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

// 0x47c580: the standard materials (the game has them in Ghw_Init).
void Ghw_CreateStdMaterials()
{
    g_MatTex = Ghw_CreateMaterial(0, 0x80200);
    g_MatAdd = Ghw_CreateMaterial(0, 0x221);
    g_MatAlpha = Ghw_CreateMaterial(0, 0x226);
    g_MatMul = Ghw_CreateMaterial(0, 0x228);
    g_MatAlphaTest = Ghw_CreateMaterial(0, 0x200021);
    g_MatAddAlpha = Ghw_CreateMaterial(0, 0x222);
    g_MatSolid = Ghw_CreateMaterial(0, 0x224);
}

// 0x47c660
// dfbhd.exe 0x5a9370
int Ghw_DestroyAllObjects()
{
    g_Ghw.Log("Call to: Ghw.DestroyAllObjects\n");
    GObject_Report();
    GImage_Report();
    GMaterial::DestroyAll();
    GTexture::DestroyAll();
    Ghw_CreateStdMaterials();
    return 0;
}

// 0x47c690
// dfbhd.exe 0x5a9690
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

// 0x47baa0
// dfbhd.exe 0x5a96e0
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

// 0x47c6e0
// dfbhd.exe 0x5a9760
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

// 0x47bb20
// dfbhd.exe 0x5a97b0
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

// 0x47c730
// near: retail saves edi in the prologue (before the search), ours after it.
// dfbhd.exe 0x5a9870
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

// 0x47bb60
// dfbhd.exe 0x5a9940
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

// 0x47bbf0
// dfbhd.exe 0x5a9a90
int Ghw_DestroyTexture(GTexture *t)
{
    if (!t)
        return 0xffff0101;
    if (!GTexture::IsValid(t))
        return 0xffff0101;
    delete t;
    return 0;
}

// 0x47bc30
// dfbhd.exe 0x5a9ad0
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

// 0x47bcc0
// dfbhd.exe 0x5a9b60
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

// 0x47bd60
// dfbhd.exe 0x5a9c00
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

// 0x47be00
// dfbhd.exe 0x5a9ca0. This version tests the handle and writes the
// caller's address to the log (GHW::Log) for a handle that is not valid.
int Ghw_SelectMaterial(GMaterial *m, DWORD flags)
{
    if (!m)
        return 0xffff0101;
    if (!GMaterial::IsValid(m)) {
        sprintf(g_GlibMsg, "Invalid GHMAT 0x%08x submitted to SelectMaterial!  Called by code at 0x%08x",
                m, _ReturnAddress());
        g_Ghw.Log(g_GlibMsg);
        return 0xffff0101;
    }
    return m->Select(flags);
}

// 0x47be60: the same for a GMaterial pointer.
int Ghw_SelectMaterialPtr(GMaterial *m, DWORD flags)
{
    if (!m)
        return 0xffff0101;
    if (!GMaterial::IsValid(m)) {
        sprintf(g_GlibMsg, "Invalid GMaterial* 0x%8x submitted to SelectMaterial!  Called by code at 0x%08x",
                m, _ReturnAddress());
        g_Ghw.Log(g_GlibMsg);
        return 0xffff0101;
    }
    return m->Select(flags);
}

// 0x47bec0
// dfbhd.exe 0x5a9cc0
int Ghw_DestroyMaterial(GMaterial *m)
{
    if (!m)
        return 0xffff0101;
    if (!GMaterial::IsValid(m))
        return 0xffff0101;
    delete m;
    return 0;
}

// 0x47bf00
// dfbhd.exe 0x5a9d00
void Ghw_SetBackColor(GColor c)
{
    g_BackColor = c.color;
    g_Ghw.m_ClearColor = c.color;
}

// 0x47bf10
// dfbhd.exe 0x5a9d10
void Ghw_SetClearColor(GColor c)
{
    g_ClearColor = c.color;
}

// 0x47bf20
// dfbhd.exe 0x5a9d20
void Ghw_SetColor(GColor c)
{
    g_Color = c.color;
}

// 0x47bf30
// dfbhd.exe 0x5a9d30
void Ghw_Set83c(GColor v)
{
    g_83c = v.color;
}

// 0x47bf40
// dfbhd.exe 0x5a9d40
void Ghw_SetClearZ(float z)
{
    g_ClearZ = z;
}

// 0x47bf50
// dfbhd.exe 0x5a9d50
void Ghw_SetZ(float z)
{
    g_Z = z;
}

// 0x47bf60
// dfbhd.exe 0x5a9d60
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

// 0x47bfc0
// dfbhd.exe 0x5a9dd0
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

// The material of the 2D functions: the game's, else the plain one.
static void SelectMaterial2D()
{
    if (g_UserMat)
        g_UserMat->Select(0);
    else if (g_MatTex)
        g_MatTex->Select(0x300000);
}

// 0x47c7f0
// dfbhd.exe 0x5aa0d0. When the vertex buffer cannot be locked it draws from the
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
    return hr;
}

// The functions of gversion.cpp of the game: in this version of GLib2
// they are in glib.cpp.

// 0x47c400
// dfbhd.exe 0x5aaff0
void Ghw_Log(const char *msg)
{
    g_Ghw.Log(msg);
}

// 0x47c410
// dfbhd.exe 0x5ab1a0
int Ghw_Startup()
{
    int r;

    r = g_Ghw.Create();
    Ghw_Idle();
    return r;
}

// 0x47c430
// dfbhd.exe 0x5ab370
GTexture *Ghw_FindTexture(const char *name)
{
    return GTexture::Find(name);
}

// 0x47ca20
// dfbhd.exe 0x5ab380
GMaterial *Ghw_NewMaterial(GTexture *t, DWORD blend)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetTexture(t);
    m->SetBlend(blend);
    m->SetStages(1, 0);
    return m;
}

// 0x47cac0
// dfbhd.exe 0x5ab4d0
GMaterial *Ghw_NewColorMaterial(int c, DWORD blend)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetColors(c, 0, 0, 0);
    m->SetBlend(blend);
    m->SetStages(1, 0);
    return m;
}

// 0x47cb60
// dfbhd.exe 0x5ab570
GMaterial *Ghw_NewColorMaterial2(int c1, int c2, int a, int b)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetColors(c1, c2, 0, 0);
    m->SetAlpha(a, b);
    m->SetStages(1, 0);
    return m;
}

// 0x47cc10
// dfbhd.exe 0x5ab760
GMaterial *Ghw_NewStageMaterial2(GTexture *t, GTexture *t2, GSTAGEDESC *desc,
                                 int pass)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    GPERM perm(*desc);
    m = new GMaterial;
    if (t)
        m->SetTexture(t);
    if (t2)
        m->SetTexture2(t2);
    m->SetPermutation(&perm, pass);
    m->SetStages(1, 0);
    return m;
}

// 0x47ccf0
// dfbhd.exe 0x5abba0
GMaterial *Ghw_NewColorStageMaterial(int c1, int c2, int c3, int c4,
                                     GPERM *perm, int pass)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetColors(c1, c2, c3, c4);
    m->SetPermutation(perm, pass);
    m->SetStages(1, 0);
    return m;
}

// 0x47c440
// dfbhd.exe 0x5abc50
int Ghw_GetTextureSize(GTexture *t, int *width, int *height)
{
    if (!GTexture::IsValid(t))
        return 0xffff0101;
    t->GetSize(width, height);
    return 0;
}

// 0x47c470
// dfbhd.exe 0x5abc80
int Ghw_GetTexturePixels(GTexture *t, DWORD *dst, int level)
{
    if (!GTexture::IsValid(t))
        return 0xffff0101;
    t->GetPixels(dst, level);
    return 0;
}

// 0x47c4a0
// dfbhd.exe 0x5abcb0. The counts of the memory of each kind (1..9).
void Ghw_StatSub(int which, int n)
{
    if (which >= 1 && which <= 9)
        g_Stat[which] -= n;
}

// 0x47c4d0
// dfbhd.exe 0x5abce0
void Ghw_StatAdd(int which, int n)
{
    if (which >= 1 && which <= 9)
        g_Stat[which] += n;
}

// The functions of gsnap.cpp of the game: in this version of GLib2 they
// are in glib.cpp too.

extern GFOG g_Fog;                  // 0xe96748 (glib.cpp)
extern GFOG g_Fog2;                 // 0xe96730
extern DWORD g_BlendMode;           // 0xe96820
extern DWORD g_BackColor;           // 0xe96848
extern GHWCAPS g_Caps;              // 0xe96798 (glib.cpp)
extern D3DGAMMARAMP g_GammaRamp;    // 0xe948b0 (glib.cpp)

// The pixels of the snapshot go through the gamma ramp of the device.
// The three parts of a 16-bit pixel are int values: the cast to DWORD
// before the shift of the index stops VC6 from joining the two shifts
// (retail: shl 8, shr 16, and 0xff).
#define SNAP565R(c) ((int)((c & 0xfffff800) + (c >> 5 & 0x700)) << 8)
#define SNAP565G(c) ((int)((c & 0xffffffe0) + (c >> 6 & 0x18)) << 5)
#define SNAP565B(c) (c * 8 + (c >> 2 & 7))
#define SNAP555R(c) ((int)((c & 0x7ffc00) + (c >> 5 & 0x380)) << 9)
#define SNAP555G(c) ((int)((c & 0xffffffe0) + (c >> 5 & 0x1c)) << 6)
#define SNAP555B(c) (c * 8 + (c >> 2 & 7))
#define SNAPGAMMA3(r, g, b) (((g_GammaRamp.red[(DWORD)(r) >> 16 & 0xff] << 8) & 0xffff0000) \
                      + (g_GammaRamp.green[(DWORD)(g) >> 8 & 0xff] & 0xffffff00) \
                      + (g_GammaRamp.blue[(b) & 0xff] >> 8))
#define SNAPGAMMA(p) (((g_GammaRamp.red[(p) >> 16 & 0xff] << 8) & 0xffff0000) \
                      + (g_GammaRamp.green[(p) >> 8 & 0xff] & 0xffffff00) \
                      + (g_GammaRamp.blue[(p) & 0xff] >> 8))

// 0x47c080
// dfbhd.exe 0x5aabd0
void Ghw_Draw2D(int a, int b, int c)
{
    GMaterial_Draw2D(a, b, c);
}

// 0x47c090
// dfbhd.exe 0x5aabf0. The modes 0..3 use g_Fog, 4..7 g_Fog2, 8..11 no fog; the
// low two bits select the fog color.
void Ghw_SetBlendMode(DWORD mode)
{
    if ((g_BlendMode ^ mode) & ~3) {
        switch (mode & ~3) {
        case 0:
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGTABLEMODE, g_Fog.tableMode);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGVERTEXMODE, g_Fog.vertexMode);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGSTART, *(DWORD *)&g_Fog.start);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGEND, *(DWORD *)&g_Fog.end);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGDENSITY, *(DWORD *)&g_Fog.density);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_RANGEFOGENABLE, g_Fog.rangeFog);
            break;
        case 4:
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGTABLEMODE, g_Fog2.tableMode);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGVERTEXMODE, g_Fog2.vertexMode);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGSTART, *(DWORD *)&g_Fog2.start);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGEND, *(DWORD *)&g_Fog2.end);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGDENSITY, *(DWORD *)&g_Fog2.density);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_RANGEFOGENABLE, g_Fog2.rangeFog);
            break;
        case 8:
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
            g_Ghw.m_pDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_NONE);
            break;
        }
    }
    switch (mode) {
    case 0: case 4: case 8:
        g_BlendMode = mode;
        g_Ghw.m_ClearColor = g_BackColor;
        return;
    case 1: case 5: case 9:
        g_BlendMode = mode;
        g_Ghw.m_ClearColor = 0xff7f7f7f;
        return;
    case 2: case 6: case 10:
        g_BlendMode = mode;
        g_Ghw.m_ClearColor = 0xff000000;
        return;
    case 3: case 7: case 11:
        g_Ghw.m_ClearColor = 0xffffffff;
        break;
    }
    g_BlendMode = mode;
}

// 0x47c270
// dfbhd.exe 0x5aadf0. start == end turns the fog off (linear from 1000 to 1001).
// Else linear (from start to end), or exponential with the density
// ln 64 / end.
// near: retail keeps ln 64 in the slot of `start` and has the other
// register for the constant 3 in the first branch.
void Ghw_SetFog(float start, float end, int linear)
{
    float density;

    if (start == end) {
        g_Fog.tableMode = D3DFOG_NONE;
        g_Fog.vertexMode = D3DFOG_LINEAR;
        g_Fog.start = 1000.0f;
        g_Fog.end = 1001.0f;
        g_Fog.density = 0.0f;
        g_Fog.rangeFog = 0;
        g_Fog2.tableMode = D3DFOG_NONE;
        g_Fog2.vertexMode = D3DFOG_LINEAR;
        g_Fog2.start = 1000.0f;
        g_Fog2.end = 1001.0f;
        g_Fog2.density = 0.0f;
        g_Fog2.rangeFog = 0;
        return;
    }
    if (!linear) {
        start = (float)log(64.0);
        density = start / end;
        end = start / (end * 3.0f);
        if (g_Caps.tableFog) {
            g_Fog.density = density;
            g_Fog.vertexMode = D3DFOG_NONE;
            g_Fog.tableMode = D3DFOG_EXP;
            g_Fog.rangeFog = 0;
            g_Fog2.tableMode = D3DFOG_EXP;
            g_Fog2.vertexMode = D3DFOG_NONE;
            g_Fog2.rangeFog = 0;
            g_Fog2.density = end;
            return;
        }
        g_Fog.tableMode = D3DFOG_NONE;
        g_Fog.density = density;
        g_Fog.vertexMode = D3DFOG_EXP;
        g_Fog.rangeFog = 0;
        g_Fog2.tableMode = D3DFOG_NONE;
        g_Fog2.vertexMode = D3DFOG_EXP;
        if (g_Caps.rangeFog) {
            g_Fog2.rangeFog = 0;
            g_Fog2.density = end;
        } else {
            g_Fog2.rangeFog = 0;
            g_Fog2.density = end;
        }
        return;
    }
    g_Fog.start = start;
    g_Fog.vertexMode = D3DFOG_LINEAR;
    g_Fog.end = end;
    g_Fog2.vertexMode = D3DFOG_LINEAR;
    g_Fog2.end = end * 3.0f;
    g_Fog.tableMode = D3DFOG_NONE;
    g_Fog.density = 0.0f;
    g_Fog.rangeFog = 1;
    g_Fog2.tableMode = D3DFOG_NONE;
    g_Fog2.start = start;
    g_Fog2.density = 0.0f;
    g_Fog2.rangeFog = 1;
}

// 0x47c3e0
// dfbhd.exe 0x5aaf80
IDirect3DDevice8 *Ghw_GetDevice()
{
    return g_Ghw.m_pDevice;
}

// 0x47c3f0
// dfbhd.exe 0x5aafd0
void Ghw_SetE9e6b4(int v)
{
    g_Ghw.m_154 = v;
}
