// gsys.cpp -- GSys, the state of the model renderer: the path of the
// textures, the stack of the states (GSTATE, render1.h), the flags of the
// card, the textures of GSys, the clip counts and the cube map.
// The game's file (src/dfbhd/gsys.cpp) in an older version, of which the
// object editor links the functions below (/OPT:REF).
// Reconstructed for dfsrc from df4oed.exe (0x416fb0..0x417420). The name
// of the file is ours.

#include <math.h>
#include <string.h>
#include <d3dx8math.h>
#include "render1.h"
#include "matcolor.h"

extern char g_TexturePath[0x100];                            // 0x4dfbd8 (texcache.cpp)
GSTATE g_GStates[256];                                       // 0x4dfe20 (0x5c00 bytes)
GSTATE *g_GState = g_GStates;                                // 0x4b8198
GSTATE g_GStateBase;                                         // 0x4e5a68, the first state of a frame
int g_GSysFlags;                                             // 0x4e6d28
GHWCAPS g_GSysCaps;                                          // 0x4e6b10
GTexture *g_ReflectRamp;                                     // 0x4e5ad4
extern GMaterial *g_ReflectMat;                              // 0x4e6b9c (texcache.cpp)
extern GTexture *g_GSysClip;                                 // 0x4e5ac8 (texcache.cpp)
extern GTexture *g_GSysGray;                                 // 0x4e6be8 (mdtcache.cpp)
extern GTexture *g_GSysPhong;                                // 0x4e5a64 (mdtcache.cpp)
extern RECT g_GClip;                                         // 0x4e6b00 (mdtcache.cpp)
RECT g_GClipSaved;                                           // 0x4e6ae4
int g_Unknownb7a040;                                         // 0x4e5acc, the count of g_Draws

// 0x416fb0: the path of the textures, with a '\' at its end.
void SetTexturePath(char *path)
{
    if (*path) {
        strcpy(g_TexturePath, path);
        if (path[strlen(path) - 1] != '\\')
            strcat(g_TexturePath, "\\");
    } else
        g_TexturePath[0] = 0;
}

// 0x417010
// dfbhd.exe 0x4f8f40 (this version only copies the state)
void PushGState(void)
{
    g_GState[1] = g_GState[0];
    g_GState++;
}

// 0x417040
// dfbhd.exe 0x4f8f80
void PopGState(void)
{
    if (g_GState > g_GStates)
        g_GState--;
}

// 0x417080
// dfbhd.exe 0x4f9060: the flags turn features of the card off.
void SetGSysFlags(int flags)
{
    g_GSysFlags = flags;
    Ghw_GetDeviceCaps(&g_GSysCaps);
    if (g_GSysFlags & 1)
        g_GSysCaps.rangeFog = 0;
    if (g_GSysFlags & 2)
        ((int *)&g_GSysCaps)[0x4c / 4] = 0;
    if (g_GSysFlags & 4)
        ((int *)&g_GSysCaps)[0x50 / 4] = 0;
    if (g_GSysFlags & 8)
        ((int *)&g_GSysCaps)[0x54 / 4] = 0;
}

// 0x4170d0: the grey texture of the stages on or off; the first state of
// the stack starts again from g_GStateBase.
void ToggleGSysGray(void)
{
    g_GStateBase.unknown20 = g_GStateBase.unknown20 ? 0 : (int)g_GSysGray;
    g_GStates[0] = g_GStateBase;
}

// 0x417110
// dfbhd.exe 0x4f92c0: the textures of GSys: the reflection ramp (64 x 8
// greys), the clip texture (4 x 4: alpha on every second pair of
// columns), the grey and the phong map (256 x 256: alpha, red, green and
// blue are the highlights 1, 4, 16 and 64 of the two coordinates). This
// version calls pow (not the intrinsic) and keeps the floats in memory
// (/Op); the alpha in the inner loop gives retail's hoisted code.
#pragma function(pow)
#pragma optimize("p", on)
void InitGSysTextures(void)
{
    DWORD *p, *q;
    int k, c, i, j, a, r, g, b;
    float f;

    p = new DWORD[0x200];
    q = p;
    for (k = 0; k < 8; k++) {
        for (c = 0; c < 0x40; c++)
            *q++ = c * 0x40404 + 0xff000000;
    }
    g_ReflectRamp = Ghw_CreateTexture("ReflectRamp", p, 0x40, 8, 0, 1);
    g_ReflectMat = Ghw_CreateMaterial(g_ReflectRamp, 0x606);
    delete p;
    p = new DWORD[0x10];
    for (i = 0; i < 0x10; i++)
        p[i] = (((BYTE)i & 2) ? 0xff000000 : 0) + 0x7f7f7f;
    g_GSysClip = Ghw_CreateTexture("GSysClip", p, 4, 4, 0, 0x140003);
    delete p;
    p = new DWORD[0x10];
    for (i = 0; i < 0x10; i++)
        p[i] = 0xff808080;
    g_GSysGray = Ghw_CreateTexture("GSysGray", p, 4, 4, 0, 0);
    delete p;
    p = new DWORD[0x10000];
    for (i = 0; i < 0x100; i++) {
        for (j = 0; j < 0x100; j++) {
            a = (int)(-255.0f * (i * 0.0039215689f)) << 8;
            f = j * 0.0039215689f;
            r = (int)(pow(f, 4.0) * 255.0);
            g = (int)(pow(f, 16.0) * 255.0);
            b = (int)(pow(f, 64.0) * -255.0);
            p[j * 0x100 + i] = ((((r - a) << 8) + g) << 8) - b;
        }
    }
    g_GSysPhong = Ghw_CreateTexture("gsys_phong", p, 0x100, 0x100, 2, 0x100001);
    delete p;
}
#pragma optimize("", on)

// 0x417360
// dfbhd.exe 0x4f9d20
void ResetBlendMode(void)
{
    Ghw_SetBlendMode(-1);
    Ghw_SetBlendMode(0);
}

// 0x417380
// dfbhd.exe 0x4f9d40
void SaveGClip(void)
{
    g_GClipSaved = g_GClip;
    memset(&g_GClip, 0, sizeof(g_GClip));
    g_Unknownb7a040 = 0;
}

// 0x4173d0
// dfbhd.exe 0x4f9df0
void GetGClip(int *x, int *y, int *z)
{
    *x = g_GClipSaved.left;
    *y = g_GClipSaved.top;
    *z = g_GClipSaved.bottom + g_GClipSaved.right;
}

// GEnvCube::LoadFile is only in this version (gtarget.cpp); glib.h is
// shared with the game and does not declare it.
class GEnvCubeFile : public GEnvCube {
public:
    int LoadFile(char *name);                                   // 0x47ed90 (gtarget.cpp)
};
extern "C" int file_Exists(char *name);                      // 0x486e20 (file.c)
GEnvCube *g_EnvCube1;                                        // 0x4e6b98

// 0x417400: the first cube from a file, if the file is there.
void LoadCubeMap(char *name)
{
    if (file_Exists(name))
        ((GEnvCubeFile *)g_EnvCube1)->LoadFile(name);
}
