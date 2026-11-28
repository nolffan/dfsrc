// glib.h -- GLib2, NovaLogic's C++ library over Direct3D 8
// (0x5a89b0..0x5b8cd0 in dfbhd.exe; dfbhdmed.exe links the same library).
// Reconstructed for dfsrc. The game calls the functions `Ghw_*` (the
// library's log calls them "Ghw.DestroyAllObjects" and so on); the
// classes are the library's own.

#ifndef GLIB_H
#define GLIB_H

#include <windows.h>
#include <d3d8.h>

// The pre-transformed vertex of the 2D functions (FVF 0x2c4: XYZRHW,
// DIFFUSE, SPECULAR, TEX2; 0x28 bytes).
#define GVERTEX_FVF 0x2c4

struct GVERTEX {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
    ~GVERTEX() {}
};

// A color given by value (0x00rrggbb). Its constructor is not inline:
// the link folded it into the game's identical CColor::CColor (0x41a7a0).
struct GColor {
    unsigned long color;
    GColor(unsigned long c);
    GColor(const GColor &c) { color = c.color; }
};

// The fog states of Ghw_SetBlendMode (gsnap.cpp): the render states
// D3DRS_FOGTABLEMODE, FOGVERTEXMODE, RANGEFOGENABLE, FOGSTART, FOGEND
// and FOGDENSITY.
struct GFOG {
    DWORD tableMode;            // +0x00
    DWORD vertexMode;           // +0x04
    DWORD rangeFog;             // +0x08
    float start;                // +0x0c
    float end;                  // +0x10
    float density;              // +0x14
};

// The base of the counted objects (gobject.cpp): a type and a serial
// number; the counts of each type are in gobject.cpp.
class GObject {
public:
    int m_Type;                 // +0x00: 1 GTexture, 2 GMaterial, ...
    int m_Id;                   // +0x04
    GObject(int type);          // 0x5b8900
    ~GObject();                 // 0x5b8940
};

// A 2D image (gimage.cpp): a texture and its frames.
class GImage : public GObject {
public:
    char m_08[0x14 - 0x08];
    int m_FrameHeight;          // +0x14
    int Create(void *data, int width, int height, int format, DWORD flags);  // 0x5abfe0
    void Draw(int *rect, GColor color);                         // 0x5ac3c0
    void DrawFrame(int *rect, GColor color, int frame);         // 0x5ac5b0
    void DrawScaled(int *rect, GColor color, int frame);        // 0x5ac820
};

// A vertex buffer that is filled from the start again when it is full
// (glib.cpp's g_VB, 0xe96710).
class GVertexBuffer {
public:
    IDirect3DVertexBuffer8 *m_pVB;  // +0x00
    unsigned m_Count;               // +0x04: vertices
    unsigned m_Stride;              // +0x08
    unsigned m_Pos;                 // +0x0c: the next free vertex
    int m_Locked;                   // +0x10
    int m_Discard;                  // +0x14
    unsigned m_LockCount;           // +0x18
    GVertexBuffer();                                            // 0x5b1e00
    ~GVertexBuffer();                                           // (folded into 0x5382e0)
    int Init(DWORD fvf, unsigned stride, unsigned count);       // 0x5b1e20
    int Free();                                                 // 0x5b1e90
    int Lock(unsigned count, unsigned *start, void **data);    // 0x5b1ed0
    int Unlock();                                               // 0x5b2070
};

// The index buffer of the same kind (glib.cpp's g_IB, 0xe966f8).
class GIndexBuffer {
public:
    IDirect3DIndexBuffer8 *m_pIB;   // +0x00
    unsigned m_Count;               // +0x04
    unsigned m_Pos;                 // +0x08
    int m_Locked;                   // +0x0c
    int m_Discard;                  // +0x10
    unsigned m_LockCount;           // +0x14
    GIndexBuffer();                                             // 0x5b20f0
    ~GIndexBuffer();                                            // (folded into 0x5382e0)
    int Init(unsigned count);                                   // 0x5b2110
    int Free();                                                 // 0x5b2170
    int Lock(unsigned count, unsigned *start, void **data);    // 0x5b21a0
    int Unlock();                                               // 0x5b2340
};

class GTexture : public GObject {
public:
    IDirect3DTexture8 *m_pTex;      // +0x08
    int m_0c, m_10, m_14;           // +0x0c
    DWORD m_Flags;                  // +0x18
    int m_Size;                     // +0x1c
    int m_Frame;                    // +0x20
    int m_24;                       // +0x24
    char m_Name[0x40];              // +0x28
    int m_68;                       // +0x68
    GTexture *m_pNext;              // +0x6c

    GTexture(const char *name);                                 // 0x5b7a20
    ~GTexture();                                                // 0x5b7a90
    void SetFlags(DWORD flags);                                 // 0x5b2560 (folded)
    void Touch(int frame);                                      // 0x5b7990
    void SetLod(int lod);                                       // 0x5b7b30
    int Create(int width, int height, int format, DWORD flags); // 0x5b7e30
    int CreateTarget(int width, int height, int format, int levels, DWORD flags); // 0x5b7fe0
    int InitFromFile(const char *name, DWORD flags);            // 0x5b81b0
    int InitFromMemory(void *data, int size, DWORD flags);      // 0x5b8280
    static void ResetStats();                                   // 0x5b7980
    static void DestroyAll();                                   // 0x5b79c0
    static void SetLimits(int a, int b);                        // 0x5b7a00
    static int IsValid(GTexture *t);                            // 0x5b8870
    static GTexture *Find(const char *name);                    // 0x5b88a0
};

class GMaterial : public GObject {
public:
    DWORD m_Flags;                  // +0x08
    GTexture *m_pTex;               // +0x0c
    int m_10, m_14;                 // +0x10
    DWORD m_Mode;                   // +0x18
    int m_1c, m_20, m_24, m_28;     // +0x1c
    int m_2c, m_30, m_34, m_38;     // +0x2c
    int m_3c, m_40;                 // +0x3c
    int m_44;                       // +0x44
    GMaterial *m_pNext;             // +0x48

    GMaterial();                                                // 0x5b2470
    ~GMaterial();                                               // 0x5b24d0
    void SetColors(int a, int b, int c, int d);                 // 0x5b2500
    void SetTexture(GTexture *t);                               // 0x5b2530
    void SetTexture2(GTexture *t);                              // 0x5b2540
    void Set14(int v);                                          // 0x5b2550
    void SetMode(DWORD mode);                                   // 0x5b2560
    void SetBlend(DWORD blend);                                 // 0x5b2570
    void SetAlpha(int a, int b);                                // 0x5b2630
    int Select(DWORD flags);                                    // 0x5b2d80
    static void DestroyAll();                                   // 0x5b23e0
    static int IsValid(GMaterial *m);                           // 0x5b2440
    static void SetFilter(int f);                               // 0x5b27d0
};

// The settings of the device (0xe96798).
struct GHWCONFIG {
    float gamma[2];             // +0x00
    int texLimitA;              // +0x08
    int texLimitB;              // +0x0c
    int m_10;
    int filter;                 // +0x14
};

// The hardware: Direct3D 8 and its device (gdevice.cpp's g_Ghw, 0xe9e560).
class GHW {
public:
    IDirect3D8 *m_pD3D;             // +0x000
    IDirect3DDevice8 *m_pDevice;    // +0x004
    int m_Width;                    // +0x008
    int m_Height;                   // +0x00c
    int m_10[4];
    int m_Bpp;                      // +0x020
    char m_24[0x58 - 0x24];
    unsigned m_NumAdapters;         // +0x058
    char m_5c[0xb4 - 0x5c];
    int m_bStencil;                 // +0x0b4
    int m_bColor32;                 // +0x0b8
    char m_bc[0xf8 - 0xbc];
    int m_InClear;                  // +0x0f8
    int m_ClearColor;               // +0x0fc
    int m_bReady;                   // +0x100
    char m_104[0x148 - 0x104];
    int m_Dirty;                    // +0x148
    int m_Frames;                   // +0x14c

    int Create();                                               // 0x5afcd0
    int Release();                                              // 0x5aff60
    unsigned GetAdapterCount();                                 // 0x5aff80
    const char *GetAdapterName(unsigned n);                     // 0x5aff90
    int GetAdapterInfo(unsigned n, void *info);                 // 0x5affe0
    int Init(int a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);                       // 0x5b0050
    int Reset();                                                // 0x5b06d0
    void Shutdown();                                            // 0x5b0750
    void Log(const char *msg);                                  // 0x5b0780
    void SetGamma(GHWCONFIG *cfg);                              // 0x5b1730
    void Flush();                                               // 0x5b1750
    int GetModes(int a, int b, int c, int d);                   // 0x5b1180
    void GetCaps(void *caps, int n);                            // 0x5b13e0
};

extern GHW g_Ghw;                                               // 0xe9e560

// The interface of the library has C++ linkage: the functions that
// create objects with `new` have unwind state for it, which a function
// with C linkage does not have.

// gimage.cpp: the functions of the game's C files (C linkage). Each one
// keeps its caller's return address for the error report.
extern "C" {
int GImage_CreateTexture(GImage *img, void *data, int width, int height,
                         int format, DWORD flags);              // 0x5ace40
void GImage_Draw(GImage *img, int *rect, GColor color);         // 0x5ace80
void GImage_DrawScaled(GImage *img, int *rect, unsigned long color, int frame); // 0x5aceb0
void GImage_DrawFrame(GImage *img, int *rect, unsigned long color, int frame);  // 0x5acef0
int GImage_CreateFrames(GImage *img, void *data, int width, int height,
                        int frameHeight, int format, DWORD flags); // 0x5acf30
}

// gimage.cpp, gfont.cpp, gobject.cpp
void GImage_SetGamma(float gamma);                              // 0x5ab270
void GImage_DestroyAll();                                       // 0x5abd10
void GFont_DestroyAll();                                        // 0x5ace10
void GObject_Report();                                          // 0x5b8960

// glib.cpp
int Ghw_Init(int a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);                       // 0x5a8a70
void Ghw_Shutdown();                                            // 0x5a8f80
int Ghw_Reset(int bpp, int width, int height);                  // 0x5a8fc0
void Ghw_SetGamma(GHWCONFIG *cfg);                              // 0x5a9210
void Ghw_GetViewport(RECT *r);                                  // 0x5a9220
int Ghw_GetStat(int which);                                     // 0x5a9280
GMaterial *Ghw_GetMaterial(int which);                          // 0x5a92e0
int Ghw_DestroyAllObjects();                                    // 0x5a9370
int Ghw_TestDevice();                                           // 0x5a9410
int Ghw_BeginScene();                                           // 0x5a9690
int Ghw_EndScene();                                             // 0x5a96e0
int Ghw_Present();                                              // 0x5a9760
int Ghw_SetPresentWindow(HWND hwnd);                            // 0x5a97b0
GTexture *Ghw_LoadTexture(const char *name, int unused, DWORD flags);  // 0x5a97f0
GTexture *Ghw_LoadTextureFromMemory(const char *name, void *data, int size,
                                    int unused, DWORD flags);   // 0x5a9870
GTexture *Ghw_CreateTexture(const char *name, int format, int width, int height,
                            int unused, DWORD flags);           // 0x5a9940
GTexture *Ghw_CreateTarget(const char *name, int format, int levels, int width,
                           int height, int unused, DWORD flags); // 0x5a99d0
int Ghw_SetTextureLod(GTexture *t, int lod);                    // 0x5a9a70
int Ghw_DestroyTexture(GTexture *t);                            // 0x5a9a90
GMaterial *Ghw_CreateMaterial(GTexture *t, DWORD blend);        // 0x5a9ad0
GMaterial *Ghw_CreateMaterial2(GTexture *t, GTexture *t2, int a, int b); // 0x5a9b60
GMaterial *Ghw_CreateColorMaterial(int c1, int c2, int a, int b); // 0x5a9c00
int Ghw_SelectMaterial(GMaterial *m, DWORD flags);              // 0x5a9ca0
int Ghw_DestroyMaterial(GMaterial *m);                          // 0x5a9cc0
void Ghw_SetBackColor(int c);                                   // 0x5a9d00
void Ghw_SetClearColor(int c);                                  // 0x5a9d10
void Ghw_SetColor(int c);                                       // 0x5a9d20
void Ghw_Set83c(int v);                                         // 0x5a9d30
void Ghw_SetClearZ(float z);                                    // 0x5a9d40
void Ghw_SetZ(float z);                                         // 0x5a9d50
void Ghw_SetAlphaRef(DWORD ref);                                // 0x5a9d60
GMaterial *Ghw_SetUserMaterial(GMaterial *m);                   // 0x5a9dc0
void Ghw_Clear(RECT *r, int flags);                             // 0x5a9dd0
int Ghw_MoveTo(POINT *p);                                       // 0x5a9e90
int Ghw_MoveToXY(int x, int y);                                 // 0x5a9eb0
int Ghw_Line(POINT *from, POINT *to);                           // 0x5a9ed0
void Ghw_LineXY(int x0, int y0, int x1, int y1);                // 0x5aa040
void Ghw_LineTo(POINT *to);                                     // 0x5aa080
void Ghw_LineToXY(int x, int y);                                // 0x5aa0a0
int Ghw_DrawPrimitive(D3DPRIMITIVETYPE type, GVERTEX *v, unsigned count);  // 0x5aa0d0
int Ghw_DrawIndexed(D3DPRIMITIVETYPE type, GVERTEX *v, unsigned nverts,
                    WORD *idx, unsigned nidx);                  // 0x5aa320
int Ghw_DrawRect(const float *uv, const float *pos);            // 0x5aa550

// gsnap.cpp
int Ghw_Snapshot(void *ctx, DWORD *dst, int count);             // 0x5aa7e0
void Ghw_Draw2D(int a, int b, int c);                           // 0x5aabd0
void Ghw_SetBlendMode(DWORD mode);                              // 0x5aabf0
void Ghw_SetFog(float start, float end, int linear);           // 0x5aadf0
IDirect3DDevice8 *Ghw_GetDevice();                              // 0x5aaf80
int Ghw_SetStageOverride(int stage, int value);                 // 0x5aaf90
void Ghw_SetE9e6b4(int v);                                      // 0x5aafd0
void GMaterial_Draw2D(int a, int b, int c);                     // 0x5b2bd0

// gversion.cpp: the table of the interface that the game gets.
#define GHW_VERSION 3
struct GHWAPI {
    void *fn[0x31];             // the functions above, see Ghw_GetInterface
};

void Ghw_Log(const char *msg);                                  // 0x5aaff0
void Ghw_GetInterface(GHWAPI *api, int version);                // 0x5ab000
int Ghw_Startup();                                              // 0x5ab1a0
int Ghw_Release();                                              // 0x5ab1c0
unsigned Ghw_GetAdapterCount();                                 // 0x5ab1d0
const char *Ghw_GetAdapterName(unsigned n);                     // 0x5ab1e0
int Ghw_GetAdapterInfo(unsigned n, void *info);                 // 0x5ab1f0
int Ghw_GetCaps(int n, void *caps);                             // 0x5ab210
int Ghw_GetModes(int a, int b, int c, int d);                   // 0x5ab230
void Ghw_SetE9eeb8(int a, int b);                               // 0x5ab250
void Ghw_Idle();                                                // (folded into 0x5382e0)
int Ghw_Zero();                                                 // (folded into 0x44dbe0)

#endif
