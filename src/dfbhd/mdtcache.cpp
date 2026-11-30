// mdtcache.cpp -- the cache of the .mdt model files and the drawing of
// the model meshes (GSys). Reconstructed for dfsrc from dfbhd.exe
// (0x4fcbd0..0x5009c0). The name of the file is ours.

#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include "render1.h"

// The initialiser 0x4fcbd0 is only `ret` (a class with an empty
// constructor; not known yet).
struct MDTUNKNOWN {
    int unknown00;
    MDTUNKNOWN() {}
};
MDTUNKNOWN g_MdtUnknown;                                     // (0x4fcbd0)

int g_Unknownb807b8;                                         // 0xb807b8
int g_Unknownb7a03c;                                         // 0xb7a03c
char g_Unknownbe96e0[0x100];                                 // 0xbe96e0
int g_Unknownb7fefc;                                         // 0xb7fefc
RECT g_GClip;                                                // 0xbe8bb0
int g_Unknownbe8b70[16];                                     // 0xbe8b70

extern int g_Unknownb807bc;                                  // 0xb807bc (texcache.cpp)
int g_Wireframe;                                             // 0xbea810

// 0x4fcbe0
void ResetUnknownb807b8(void)
{
    g_Unknownb807b8 = 0;
}

// 0x4fd440
void SetUnknownb7a03c(int v)
{
    g_Unknownb7a03c = v;
    Ghw_SetE9e6b4(v);
}

// 0x4fd840
void *GetUnknownbe96e0(void)
{
    return g_Unknownbe96e0;
}

// 0x4fedb0
void SetUnknownb7fefc(int v)
{
    g_Unknownb7fefc = v;
}

int g_Toggle64b504 = 1;                                      // 0x64b504
int g_Toggle64b508 = 1;                                      // 0x64b508

// 0x500980
void Toggle64b504(void)
{
    g_Toggle64b504 = !g_Toggle64b504;
}

// 0x5009a0
void Toggle64b508(void)
{
    g_Toggle64b508 = !g_Toggle64b508;
}

// 0x4ffb20
void DrawModels(int a, int b)
{
    IDirect3DDevice8 *dev = Ghw_GetDevice();
    DWORD fill;

    if (!g_Toggle64b508)
        return;
    if (g_Wireframe) {
        dev->GetRenderState(D3DRS_FILLMODE, &fill);
        dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
    }
    g_Unknownb807bc = timeGetTime();
    Unknown4ff0c0(a, b, 0, 0);
    Unknown4fd330();
    if (g_Wireframe)
        dev->SetRenderState(D3DRS_FILLMODE, fill);
}

// 0x4ffba0
void DrawModels2(int a, int b)
{
    if (g_Toggle64b504) {
        g_Unknownb807bc = timeGetTime();
        Unknown4ffd60(a, b, 0, 0);
        Unknown4fd330();
    }
}
