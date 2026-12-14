// glib.h -- GLib2, NovaLogic's C++ library over Direct3D 8
// (0x5a89b0..0x5b8cd0 in dfbhd.exe; dfbhdmed.exe links the same library).
// Reconstructed for dfsrc. The game calls the functions `Ghw_*` (the
// library's log calls them "Ghw.DestroyAllObjects" and so on); the
// classes are the library's own.

#ifndef GLIB_H
#define GLIB_H

#include "dfint.h"
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include <stdio.h>
#include "gcolor.h"

// The pre-transformed vertex of the 2D functions (FVF 0x2c4: XYZRHW,
// DIFFUSE, SPECULAR, TEX2; 0x28 bytes).
#define GVERTEX_FVF 0x2c4

// The fields of a vertex. Retail's static arrays of vertices have no
// destructor (gtexture.cpp has no initialiser for its array), but its static
// local vertices have an empty one (vshaders.cpp): GVERTEX.
struct GVERTEXDATA {
    float x, y, z, rhw;
    DWORD diffuse;
    DWORD specular;
    float u0, v0;
    float u1, v1;
};

struct GVERTEX : GVERTEXDATA {
    ~GVERTEX() {}
};

// GColor (GLib2's colour) and CColor (the game's): gcolor.h.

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
// The memory counts (gversion.cpp) have C linkage: GEnvCube's
// constructor calls one and has no unwind state.
extern "C" void Ghw_StatSub(int which, int n);                  // 0x5abcb0
extern "C" void Ghw_StatAdd(int which, int n);                  // 0x5abce0

// A global of a class with an empty inline constructor: its initialiser
// is only `ret`. The classes of these globals are not known (glib.cpp,
// gversion.cpp, gpermute.cpp, gtexture.cpp).
struct GEMPTY {
    int unknown00;
    GEMPTY() {}
};

class GObject {
public:
    int m_Type;                 // +0x00: 1 GTexture, 2 GMaterial, ...
    int m_Id;                   // +0x04
    GObject(int type);          // 0x5b8900
    ~GObject();                 // 0x5b8940
};

class GTexture;
class GMaterial;

// One tile of a GImage: a texture of the largest size that the device
// allows, and the part of it that the image uses.
struct GIMAGETILE {
    unsigned texWidth;          // +0x00
    unsigned texHeight;         // +0x04
    unsigned width;             // +0x08
    unsigned height;            // +0x0c
    GTexture *tex;              // +0x10
    GMaterial *mat;             // +0x14
};

// A 2D image (gimage.cpp, type 3 of GObject): its pixels in tiles of
// textures, and its frames.
class GImage : public GObject {
public:
    int m_Created;              // +0x08
    unsigned m_Width;           // +0x0c
    unsigned m_Height;          // +0x10
    int m_FrameHeight;          // +0x14
    GIMAGETILE m_Tiles[32];     // +0x18
    unsigned m_TilesX;          // +0x318
    unsigned m_TilesY;          // +0x31c
    void *m_Creator;            // +0x320: the caller of the constructor
    void *m_Caller;             // +0x324: the caller of Create
    char m_Name[16];            // +0x328
    GImage *m_pNext;            // +0x338

    GImage();                                                   // 0x5abe90
    ~GImage();                                                  // 0x5abed0
    static bool IsValid(GImage *img);                           // 0x5abd60
    void Free();                                                // (inline)
    int Create(void *data, int width, int height, DWORD blend, DWORD flags);  // 0x5abfe0
    int CreateFrames(void *data, int width, int height, int frameHeight,
                     DWORD blend, DWORD flags);                 // 0x5ac390
    int Draw(int *rect, GColor color);                          // 0x5ac3c0
    int DrawFrame(int *rect, GColor color, int frame);          // 0x5ac5b0
    int DrawScaled(int *rect, GColor color, int frame);         // 0x5ac820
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
    int LockAll(unsigned *count, unsigned *start, void **data); // 0x5b1fb0: the rest of it
    int Unlock();                                               // 0x5b2070
    int Unlock(unsigned used);                                  // 0x5b20a0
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
    int LockAll(unsigned *count, unsigned *start, void **data); // 0x5b2270
    int Unlock();                                               // 0x5b2340
    int Unlock(unsigned used);                                  // 0x5b2370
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
    void SetLod(DFINT lod);                                       // 0x5b7b30
    void GetPixels(DWORD *dst, int level);                      // 0x5b8770
    void GetSize(int *width, int *height);                      // 0x5b8850
    DWORD *Reduce(DWORD *pix, DWORD flags);                     // 0x5b7d30
    void Create(int width, int height, void *data, DWORD flags); // 0x5b7e30
    void CreatePaletted(int width, int height, const BYTE *data, const RGBQUAD *palette, DWORD flags); // 0x5b7fe0
    void InitFromFile(const char *name, DWORD flags);           // 0x5b81b0
    void InitFromMemory(void *data, int size, DWORD flags);     // 0x5b8280
    static void ResetStats();                                   // 0x5b7980
    static void DestroyAll();                                   // 0x5b79c0
    static void SetLimits(int a, int b);                        // 0x5b7a00
    static int IsValid(GTexture *t);                            // 0x5b8870
    static GTexture *Find(const char *name);                    // 0x5b88a0
};

// A second kind of texture with its own list (gtexture.cpp, 0xecd618;
// memory count 10); the game deletes it (0x50c90c). Its name and its
// constructor are not known.
class GUserTexture : public GObject {
public:
    IUnknown *m_pTex;               // +0x08
    int m_0c[4];                    // +0x0c
    int m_Size;                     // +0x1c
    char m_20[0x6c - 0x20];
    GUserTexture *m_pNext;          // +0x6c
    ~GUserTexture();                                            // 0x5b78e0
};

// The vertex of the clipped 2D draws (0x20 bytes).
struct GCLIPVERTEX {
    float x, y, z, rhw;         // +0x00
    DWORD diffuse;              // +0x10
    DWORD specular;             // +0x14
    float u, v;                 // +0x18
};

void Ghw_SetClipRect(const RECT *r);                            // 0x5b6e30

// The texture stages of a material (gpermute.cpp keeps a table of the
// different ones): four colours, four stages of nine states and one
// value. The game gives this; GLib2 copies it into a GPERM.
struct GSTAGE {
    DWORD state[9];
};

struct GSTAGEDESC {
    DWORD color[4];             // +0x00
    GSTAGE stage0;              // +0x10
    GSTAGE stage1;              // +0x34
    GSTAGE stage2;              // +0x58
    GSTAGE stage3;              // +0x7c
    DWORD value;                // +0xa0
};

// The descriptor with two words of GLib2's own (0xac bytes).
struct GPERMDATA : GSTAGEDESC {
    DWORD m_a4;                 // +0xa4
    DWORD m_a8;                 // +0xa8
};

struct GPERM : GPERMDATA {
    GPERM(const GSTAGEDESC &d)
    {
        color[0] = d.color[0];
        color[1] = d.color[1];
        color[2] = d.color[2];
        color[3] = d.color[3];
        stage0 = d.stage0;
        stage1 = d.stage1;
        stage2 = d.stage2;
        stage3 = d.stage3;
        value = d.value;
        m_a4 = 0;
        m_a8 = 0;
    }
};

// One entry of gpermute.cpp's table of the different texture stages
// (0xe9f868, 1024 entries): the blend mode that made it (or -1 for a
// descriptor that the game gave) and the descriptor.
struct GPERMENTRY {
    DWORD key;                      // +0x00
    int m_04;                       // +0x04
    GPERMDATA perm;                 // +0x08
};

class GMaterial : public GObject {
public:
    DWORD m_Flags;                  // +0x08: 1 colours, 2 m_44, 4
    GTexture *m_pTex;               // +0x0c
    GTexture *m_pTex2;              // +0x10
    DFINT m_14;                       // +0x14
    DFDWORD m_Mode;                   // +0x18
    int m_Color[4];                 // +0x1c
    DWORD m_Blend;                  // +0x2c
    int m_Alpha;                    // +0x30
    GPERMENTRY *m_pPerm;            // +0x34
    int m_38;                       // +0x38
    BYTE m_StageA[4];               // +0x3c: see SetStages
    BYTE m_StageB[4];               // +0x40
    BYTE m_44[4];                   // +0x44
    GMaterial *m_pNext;             // +0x48

    GMaterial();                                                // 0x5b2470
    ~GMaterial();                                               // 0x5b24d0
    void SetColors(int a, int b, int c, int d);                 // 0x5b2500
    void SetTexture(GTexture *t);                               // 0x5b2530
    void SetTexture2(GTexture *t);                              // 0x5b2540
    void Set14(DFINT v);                                          // 0x5b2550
    void SetMode(DFDWORD mode);                                   // 0x5b2560
    void SetBlend(DWORD blend);                                 // 0x5b2570
    void SetAlpha(int a, int b);                                // 0x5b2630
    void SetPermutation(GPERM *perm, int pass);                // 0x5b2660
    void SetStage(int i, BYTE a, BYTE b);                       // 0x5b2720
    void SetStages(BYTE a, BYTE b);                             // 0x5b2740
    void ClearFlag4();                                          // 0x5b2770
    void Set44(BYTE *v);                                        // 0x5b2780
    void Set44(BYTE a, BYTE b, BYTE c, BYTE d);                 // 0x5b27a0
    int SetTextures();                                          // 0x5b27e0
    int SetLighting(DWORD flags);                               // 0x5b2a90
    int SetStageStates();                                       // 0x5b2b30
    int Select(DWORD flags);                                    // 0x5b2d80
    static void DestroyAll();                                   // 0x5b23e0
    static int IsValid(GMaterial *m);                           // 0x5b2440
    static void SetFilter(int f);                               // 0x5b27d0
};

// The capabilities of the device that GHW::GetCaps gives (0x84 bytes;
// glib.cpp keeps those of the current adapter in g_Caps, 0xe96798).
struct GHWCAPS {
    int m_00, m_04;             // +0x00: 1, 1
    unsigned maxTexWidth;       // +0x08
    unsigned maxTexHeight;      // +0x0c
    int maxAspect;              // +0x10
    int filter;                 // +0x14: the textures of one pass
    union {
        char m_18[0x48 - 0x18];
        struct {
            int stageOps;       // +0x18: DISABLE or SELECTARG2 (0 when GHW::m_64)
            int devCaps1000;    // +0x1c: DevCaps & 0x1000
            int m_20;           // +0x20: GHW::m_b0
            int cubeMap;        // +0x24
            int volumeMap;      // +0x28
            int m_2c;           // +0x2c: 1
            int win2k;          // +0x30
            int devCaps10;      // +0x34: DevCaps bit 10
            int devCaps13;      // +0x38: DevCaps bit 13
            int devCaps15;      // +0x3c: DevCaps bit 15
            int streams;        // +0x40
            int whql;           // +0x44
        };
    };
    int rangeFog;               // +0x48: DevCaps bit 16
    int vshaders;               // +0x4c
    int pshaders;               // +0x50
    int blend;                  // +0x54: 24 blend matrices and an index
    int m_58;                   // +0x58: !GHW::m_88
    int aaModes;                // +0x5c: bit n for n samples (and 2)
    int caps2Bit17;             // +0x60
    int m_64;                   // +0x64: !GHW::m_8c
    int m_68, m_6c, m_70, m_74, m_78; // +0x68: GHW::m_90, m_94, m_a0, m_a4, m_a8
    int tableFog;               // +0x7c
    int rasterBit20;            // +0x80
};

// The hardware: Direct3D 8 and its device (gdevice.cpp's g_Ghw, 0xe9e560).
// A permutation that the game forces for a blend (GHW::m_pForced):
// the override, colour and alpha modes in bits 8..11, 4..7, 0..3.
struct GFORCEDPERM {
    int m_0;                    // +0x00: 0 to use it
    int m_4;                    // +0x04
    DWORD blend;                // +0x08
    DWORD modes;                // +0x0c
};

class GHW {
public:
    IDirect3D8 *m_pD3D;             // +0x000
    IDirect3DDevice8 *m_pDevice;    // +0x004
    D3DPRESENT_PARAMETERS m_pp;     // +0x008: the window is +0x020
    int m_3c, m_40;                 // +0x03c
    GUID m_Guid;                    // +0x044: of the adapter
    int m_OS;                       // +0x054: 1 Windows 95, 2 98, 3 NT, 4 2000, 5 XP
    unsigned m_NumAdapters;         // +0x058
    unsigned m_Adapter;             // +0x05c
    int m_Whql;                     // +0x060: of adapter m_Adapter
    int m_NoStageOps;               // +0x064
    int m_68, m_6c, m_70, m_74;     // +0x068
    unsigned m_MaxTexSize;          // +0x078: 0 none
    struct GFORCEDPERM *m_pForced;  // +0x07c: the permutations to use (blend -1 ends it)
    float m_80, m_84;               // +0x080: 0.1, 0 for some NVIDIA drivers
    int m_88, m_8c, m_90, m_94;     // +0x088: GetCaps
    int m_b16Bit;                   // +0x098: 16-bit textures
    int m_TexOption;                // +0x09c: GTexture::InitFromMemory takes another way when set
    int m_a0, m_a4, m_a8;           // +0x0a0: GetCaps
    int m_ForceStates;              // +0x0ac: set the render states also when they seem set
    int m_b0;                       // +0x0b0
    int m_bStencil;                 // +0x0b4
    int m_bColor32;                 // +0x0b8
    struct GMODEFIX *m_pModeFix;    // +0x0bc: the display modes of some NVIDIA cards
    int m_c0, m_c4, m_c8, m_cc, m_d0; // +0x0c0: from the flags of Select
    int m_TexClamp[4];              // +0x0d4: of the textures of the stages
    int m_TexFlag1[4];              // +0x0e4
    int m_f4;                       // +0x0f4
    int m_InClear;                  // +0x0f8
    int m_ClearColor;               // +0x0fc
    int m_bReady;                   // +0x100
    char m_104[0x148 - 0x104];
    int m_Dirty;                    // +0x148
    int m_Frames;                   // +0x14c
    int m_150;                      // +0x150
    int m_154;                      // +0x154: Ghw_SetE9e6b4
    int m_OverrideVal[0x100];       // +0x158: Ghw_SetStageOverride
    int m_Override[0x100];          // +0x558
    void (*m_pfnLost)();            // +0x958: before a reset
    void (*m_pfnRestored)();        // +0x95c: after it

    GHW() { memset(this, 0, sizeof(*this)); }
    ~GHW() {}

    int Create();                                               // 0x5afcd0
    int Release();                                              // 0x5aff60
    unsigned GetAdapterCount();                                 // 0x5aff80
    const char *GetAdapterName(unsigned n);                     // 0x5aff90
    int GetAdapterInfo(unsigned n, void *guid);                 // 0x5affe0
    int Init(DFINT a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);                       // 0x5b0050
    void Restore();                                             // 0x5b06b0
    int Reset();                                                // 0x5b06d0
    int Shutdown();                                             // 0x5b0750
    int Log(const char *msg);                                   // 0x5b0780
    int GetTexOption();                                         // 0x5b09a0
    int SetWorkarounds();                                       // 0x5b09b0
    void LogSysInfo(FILE *f);                                   // 0x5af3b0
    void GetCurrentCaps(GHWCAPS *caps);                         // 0x5b1730: of adapter m_Adapter
    int Flush();                                                // 0x5b1750
    int ValidateDisplayMode(unsigned adapter, int width, int height,
                            int mode);                          // 0x5b1180
    int GetCaps(GHWCAPS *caps, unsigned adapter);               // 0x5b13e0
    void CheckAAModes(int *modes);                              // inline in GetCaps
};

unsigned GetCpuSpeed();                                         // 0x5af1a0 (gsysinfo.cpp)

// A texture that the device draws into (gtarget.cpp, type 5 of
// GObject, list 0xecd090), with a depth surface when m_bDepth.
class GTarget : public GObject {
public:
    IDirect3DTexture8 *m_pTex;      // +0x08
    int m_Width;                    // +0x0c
    int m_Height;                   // +0x10
    int m_14, m_18, m_1c, m_20, m_24; // +0x14
    IDirect3DSurface8 *m_pDepth;    // +0x28
    D3DVIEWPORT8 m_Viewport;        // +0x2c: the one before Select
    IDirect3DSurface8 *m_pOldRT;    // +0x44
    IDirect3DSurface8 *m_pOldDS;    // +0x48
    int m_bDepth;                   // +0x4c
    GTarget *m_pNext;               // +0x50

    GTarget(int width, int height, int depth) : GObject(5)
    {
        m_14 = 0;
        m_18 = 0;
        m_1c = 0;
        m_20 = 0;
        m_24 = 0;
        m_Width = width;
        m_Height = height;
        m_bDepth = depth;
        m_pTex = 0;
        m_pDepth = 0;
        m_pOldRT = 0;
        m_pOldDS = 0;
        Ghw_StatAdd(5, (depth ? 2 : 1) * width * height * 4);
        m_pNext = s_List;
        s_List = this;
    }
    ~GTarget();                                                 // 0x5b5060
    int Create();                                               // 0x5b5180
    int Select(DWORD color, float z);                           // 0x5b5330
    int GetSnapshot(RECT *rect, DWORD *out, int count, int mode); // 0x5b5500
    static void LoseAll();                                      // 0x5b5120
    static void RestoreAll();                                   // 0x5b5160
    static GTarget *s_List;                                     // 0xecd090
};

// A cube texture that the device draws into (gtarget.cpp, type 4 of
// GObject, list 0xecd098).
class GEnvCube : public GObject {
public:
    IDirect3DCubeTexture8 *m_pCube; // +0x08
    int m_Size;                     // +0x0c
    int m_Size2;                    // +0x10
    int m_14, m_18;                 // +0x14
    int m_Mem;                      // +0x1c: its bytes
    int m_20, m_24;                 // +0x20
    IDirect3DSurface8 *m_pDepth;    // +0x28
    int m_Bits;                     // +0x2c: 16 or 32
    int m_30;                       // +0x30
    int m_34;                       // +0x34
    GEnvCube *m_pNext;              // +0x38

    GEnvCube(int size, int unused, int bits);                   // 0x5b5a80
    ~GEnvCube();                                                // 0x5b5af0
    int Create();                                               // 0x5b5c20
    void Fill();                                                // 0x5b5ce0
    void FillLights(void *lights, int n, int unused);           // 0x5b6230
    void Render(float x, float y, float z, void (*face)(int, int, int)); // 0x5b6880
    static void LoseAll();                                      // 0x5b5bb0
    static void RestoreAll();                                   // 0x5b5bf0
};

// gtarget.cpp: the functions of the game (C linkage).
extern "C" {
GTarget *GTarget_New(int width, int height);                    // 0x5b5850
GTarget *GTarget_NewDepth(int width, int height, int depth);    // 0x5b58e0
int GTarget_Delete(GTarget *t);                                 // 0x5b5980
int GTarget_Select(GTarget *t, DWORD color, float z);          // 0x5b59b0
int GTarget_End(GTarget *t);                                    // 0x5b59d0
void GTarget_SetTexture(GTarget *t, int stage);                 // 0x5b5a50
void Ghw_SaveTarget(void);                                      // 0x5b5280
void Ghw_RestoreTarget(void);                                   // 0x5b52c0
}

extern GHW g_Ghw;                                               // 0xe9e560

// The interface of the library has C++ linkage: the functions that
// create objects with `new` have unwind state for it, which a function
// with C linkage does not have.

// The state of a text that GFont draws: the styles that the tags of the
// text (<b>, <u>, <i>, <c...>, <t...>; <-x> turns x off) change.
struct GTEXTSTATE {
    BYTE bold;                  // +0x00: <b>, flag 0x10
    BYTE underline;             // +0x01: <u>, flag 0x40
    BYTE italic;                // +0x02: <i>, flag 0x20
    BYTE raw;                   // +0x03: flag 0x100: no tags
    DWORD color;                // +0x04: <cRRGGBB>
    DWORD baseColor;            // +0x08: <co> goes back to it
    int tab;                    // +0x0c: <tN>
};

// One character of a font: its page and its place on that page.
struct GGLYPH {
    int page;                   // +0x00
    float u0, v0, u1, v1;       // +0x04
};

// The header of a font file ("FNT0"); the glyphs follow it, then the
// pages of 256x256 32-bit pixels.
struct GFONTFILE {
    DWORD magic;                // +0x00: "FNT0"
    unsigned size;              // +0x04
    int numPages;               // +0x08
    int spacing;                // +0x0c
    int m_10[4];                // +0x10
    GGLYPH glyphs[0xe0];        // +0x20: the characters 0x20..0xff
};

// A font (gfont.cpp, type 6 of GObject): the characters 0x20..0xff drawn
// with GDI into pages of textures.
class GFont : public GObject {
public:
    char m_Name[0x50];          // +0x008
    unsigned m_Size;            // +0x058
    DWORD m_Flags;              // +0x05c
    GTexture *m_Tex[16];        // +0x060
    GMaterial *m_Mat[16];       // +0x0a0
    DWORD *m_Pixels[16];        // +0x0e0: flag 0x100 (malloc)
    DWORD *m_Copy[16];          // +0x120: when m_KeepCopy (new)
    int m_NumPages;             // +0x160
    int m_Spacing;              // +0x164
    int m_Tab;                  // +0x168
    GGLYPH m_Glyphs[0xe0];      // +0x16c
    float m_Scale;              // +0x12ec
    int m_KeepCopy;             // +0x12f0
    DWORD *m_Buf;               // +0x12f4: the target of the software draw
    int m_Pitch;                // +0x12f8
    DWORD m_LastColor;          // +0x12fc: the colour at the end of the last draw
    GTEXTSTATE m_State;         // +0x1300: the state at the end of the last draw
    GFont *m_pNext;             // +0x1310

    GFont();                                                    // 0x5acf70
    ~GFont();                                                   // 0x5acfb0
    int Load(GFONTFILE *data);                                  // 0x5acff0
    void Filter(DWORD *pix);                                    // 0x5ad320
    int Create(const char *name, int height, DWORD flags);     // 0x5ad4a0
    int Free();                                                 // 0x5ad9b0
    static void RestoreAll();                                   // 0x5ada40
    int SetTab(int tab);                                        // 0x5ada60
    int GetCharSize(unsigned char c, int *size);                // 0x5ada90
    int GetTextSize(const unsigned char *text, int *size, GTEXTSTATE *state); // 0x5adb60
    bool ParseTag(const unsigned char *text, int *pos, GTEXTSTATE *state);   // 0x5add50
    int Draw(float x, float y, DWORD color, const unsigned char *text, float sx,
              float sy, DWORD flags, float z, GTEXTSTATE *state); // 0x5adfc0
    int DrawSoft(float x, float y, DWORD color, const unsigned char *text,
                 DWORD flags, GTEXTSTATE *state);               // 0x5aea60
    void BlendGlyph(int x, int y, DWORD color, GGLYPH *g);     // 0x5aee60: software draw
    // (an older name of DrawSoft: no file calls it; kept because
    // DrawTeamLine 0x51a010 depends on the number of declarations)
    int Unknown5aea60(float x, float y, DWORD color, const unsigned char *text,
                      DWORD flags, GTEXTSTATE *state);
    void Restore() {}
};

// gimage.cpp: the functions of the game's C files (C linkage). Each one
// keeps its caller's return address for the error report.
extern "C" {
GImage *GImage_New(void);                                       // 0x5acd30
int GImage_SetName(GImage *img, const char *name);              // 0x5acda0: does nothing
int GImage_Delete(GImage *img);                                 // 0x5acdc0
int GImage_CreateTexture(GImage *img, void *data, int width, int height,
                         int format, DWORD flags);              // 0x5ace40
void GImage_Draw(GImage *img, int *rect, unsigned long color);  // 0x5ace80
void GImage_DrawScaled(GImage *img, int *rect, unsigned long color, int frame); // 0x5aceb0
void GImage_DrawFrame(GImage *img, int *rect, unsigned long color, int frame);  // 0x5acef0
int GImage_CreateFrames(GImage *img, void *data, int width, int height,
                        int frameHeight, int format, DWORD flags); // 0x5acf30
}

// gfont.cpp: the functions of the game (font.c and others; C linkage).
extern "C" {
GFont *GFont_New(void);                                         // 0x5af020
int GFont_Delete(GFont *f);                                     // 0x5af080
int GFont_Load(GFont *f, GFONTFILE *data);                      // 0x5af0a0
int GFont_Draw(GFont *f, float x, float y, DWORD color, const unsigned char *text,
                float sx, float sy, DWORD flags);               // 0x5af0b0
int GFont_Measure(GFont *f, const unsigned char *text, int *size,
                      GTEXTSTATE *state);                       // 0x5af0f0
int GFont_CharSize(GFont *f, unsigned char c, int *size);    // 0x5af110
int GFont_SetTab(GFont *f, int tab);                            // 0x5af130
int GFont_Free(GFont *f);                                       // 0x5af160
}

// gimage.cpp, gfont.cpp, gobject.cpp
void GImage_Report();                                           // 0x5abd10
int GImage_DestroyAll();                                        // 0x5ace10
void GObject_Report();                                          // 0x5b8960

// glib.cpp
int Ghw_Init(DFINT a, HWND hwnd, int b, int width, int height, int c,
             int windowed, int d, int e);                       // 0x5a8a70
void Ghw_Shutdown();                                            // 0x5a8f80
int Ghw_Reset(HWND hwnd, int width, int height);                  // 0x5a8fc0
void Ghw_GetDeviceCaps(GHWCAPS *caps);                          // 0x5a9210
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
GTexture *Ghw_CreateTexture(const char *name, void *data, int width, int height,
                            int unused, DWORD flags);           // 0x5a9940
GTexture *Ghw_CreatePalettedTexture(const char *name, void *data, void *palette, int width,
                                      int height, int unused, DWORD flags); // 0x5a99d0: P8 pixels and an RGBQUAD palette
int Ghw_SetTextureLod(GTexture *t, int lod);                    // 0x5a9a70
int Ghw_DestroyTexture(GTexture *t);                            // 0x5a9a90
GMaterial *Ghw_CreateMaterial(GTexture *t, DWORD blend);        // 0x5a9ad0
GMaterial *Ghw_CreateMaterial2(GTexture *t, GTexture *t2, int a, int b); // 0x5a9b60
GMaterial *Ghw_CreateColorMaterial(int c1, int c2, int a, int b); // 0x5a9c00
int Ghw_SelectMaterial(GMaterial *m, DWORD flags);              // 0x5a9ca0
int Ghw_DestroyMaterial(GMaterial *m);                          // 0x5a9cc0
void Ghw_SetBackColor(GColor c);                                // 0x5a9d00
void Ghw_SetClearColor(GColor c);                               // 0x5a9d10
void Ghw_SetColor(GColor c);                                    // 0x5a9d20
void Ghw_Set83c(GColor v);                                      // 0x5a9d30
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
int Ghw_Snapshot(RECT *rect, DWORD *out, int count, int mode);  // 0x5aa7e0
void Ghw_Draw2D(int a, int b, DFINT c);                           // 0x5aabd0
void Ghw_SetBlendMode(DWORD mode);                              // 0x5aabf0
void Ghw_SetFog(float start, float end, int linear);           // 0x5aadf0
IDirect3DDevice8 *Ghw_GetDevice();                              // 0x5aaf80
int Ghw_SetStageOverride(int stage, int value);                 // 0x5aaf90
void Ghw_SetE9e6b4(int v);                                      // 0x5aafd0
void GMaterial_Draw2D(int stage, int mode, DFINT matrix);          // 0x5b2bd0

// gpermute.cpp
void GMaterial_ResetStates();                                   // 0x5b3090

// gversion.cpp: the table of the interface that the game gets.
#define GHW_VERSION 3
struct GHWAPI {
    void *fn[0x31];             // the functions above, see Ghw_GetInterface
};

void Ghw_Log(const char *msg);                                  // 0x5aaff0
// The game's C files (menures.c) call it: C linkage.
extern "C" void Ghw_GetInterface(GHWAPI *api, int version);     // 0x5ab000
int Ghw_Startup();                                              // 0x5ab1a0
int Ghw_Release();                                              // 0x5ab1c0
unsigned Ghw_GetAdapterCount();                                 // 0x5ab1d0
const char *Ghw_GetAdapterName(unsigned n);                     // 0x5ab1e0
int Ghw_GetAdapterInfo(unsigned n, void *info);                 // 0x5ab1f0
int Ghw_GetCaps(int n, void *caps);                             // 0x5ab210
int Ghw_GetModes(int a, int b, int c, int d);                   // 0x5ab230
void Ghw_SetE9eeb8(DFINT a, DFINT b);                               // 0x5ab250
void Ghw_SetGammaRamp(float gamma);                             // 0x5ab270
GTexture *Ghw_FindTexture(const char *name);                    // 0x5ab370
GMaterial *Ghw_NewMaterial(GTexture *t, DWORD blend);           // 0x5ab380
GMaterial *Ghw_NewMaterial2(GTexture *t, GTexture *t2, int a, int b); // 0x5ab420
GMaterial *Ghw_NewColorMaterial(int c, DWORD blend);            // 0x5ab4d0
GMaterial *Ghw_NewColorMaterial2(int c1, int c2, int a, int b); // 0x5ab570
GMaterial *Ghw_NewStageMaterial(GTexture *t, GSTAGEDESC *desc, int pass); // 0x5ab620
GMaterial *Ghw_NewStageMaterial2(GTexture *t, GTexture *t2, GSTAGEDESC *desc,
                                 int pass);                     // 0x5ab760
GMaterial *Ghw_NewStageMaterial4(GTexture *t, GTexture *t2, DFINT v14, DFDWORD mode,
                                 GSTAGEDESC *desc, DWORD value, int pass); // 0x5ab8b0
GMaterial *Ghw_NewStageMaterial3(GTexture *t, GTexture *t2, GSTAGEDESC *desc,
                                 DWORD value, int pass);        // 0x5aba40
GMaterial *Ghw_NewColorStageMaterial(int c1, int c2, int c3, int c4,
                                     GPERM *perm, int pass);    // 0x5abba0
int Ghw_GetTextureSize(GTexture *t, int *width, int *height);  // 0x5abc50
int Ghw_GetTexturePixels(GTexture *t, DWORD *dst, int level);  // 0x5abc80
void Ghw_Idle();                                                // (folded into 0x5382e0)
int Ghw_Zero();                                                 // (folded into 0x44dbe0)

#endif
