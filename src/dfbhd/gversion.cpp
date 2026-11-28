// gversion.cpp -- the interface of GLib2 for the game: a table of the
// functions of version 3, and small wrappers of the hardware object.
// Reconstructed for dfsrc from dfbhd.exe (0x5aafe0..0x5ab270).

#include <windows.h>
#include <d3d8.h>
#include "glib.h"

extern int g_E9eeb8[2];             // 0xe9eeb8 (gdevice.cpp)

// 0x5aaff0
void Ghw_Log(const char *msg)
{
    g_Ghw.Log(msg);
}

// 0x5ab000. The game asks for version 3; another version only shows a
// message box.
void Ghw_GetInterface(GHWAPI *api, int version)
{
    if (version == GHW_VERSION) {
        api->fn[0x00] = (void *)Ghw_Init;
        api->fn[0x01] = (void *)Ghw_Zero;
        api->fn[0x02] = (void *)Ghw_Shutdown;
        api->fn[0x03] = (void *)Ghw_Reset;
        api->fn[0x04] = (void *)Ghw_SetGamma;
        api->fn[0x05] = (void *)Ghw_GetViewport;
        api->fn[0x06] = (void *)Ghw_GetStat;
        api->fn[0x07] = (void *)Ghw_GetMaterial;
        api->fn[0x08] = (void *)Ghw_DestroyAllObjects;
        api->fn[0x09] = (void *)Ghw_TestDevice;
        api->fn[0x0a] = (void *)Ghw_BeginScene;
        api->fn[0x0b] = (void *)Ghw_EndScene;
        api->fn[0x0c] = (void *)Ghw_Present;
        api->fn[0x0e] = (void *)Ghw_SetPresentWindow;
        api->fn[0x0f] = (void *)Ghw_LoadTexture;
        api->fn[0x10] = (void *)Ghw_CreateTexture;
        api->fn[0x11] = (void *)Ghw_LoadTextureFromMemory;
        api->fn[0x12] = (void *)Ghw_CreateTarget;
        api->fn[0x13] = (void *)Ghw_SetTextureLod;
        api->fn[0x14] = (void *)Ghw_DestroyTexture;
        api->fn[0x15] = (void *)Ghw_CreateMaterial;
        api->fn[0x17] = (void *)Ghw_CreateMaterial2;
        api->fn[0x19] = (void *)Ghw_SelectMaterial;
        api->fn[0x1a] = (void *)Ghw_DestroyMaterial;
        api->fn[0x1b] = (void *)Ghw_SetBackColor;
        api->fn[0x1c] = (void *)Ghw_SetClearColor;
        api->fn[0x1d] = (void *)Ghw_SetColor;
        api->fn[0x1e] = (void *)Ghw_Set83c;
        api->fn[0x1f] = (void *)Ghw_SetClearZ;
        api->fn[0x20] = (void *)Ghw_SetZ;
        api->fn[0x21] = (void *)Ghw_SetAlphaRef;
        api->fn[0x22] = (void *)Ghw_SetUserMaterial;
        api->fn[0x23] = (void *)Ghw_Clear;
        api->fn[0x24] = (void *)Ghw_MoveTo;
        api->fn[0x25] = (void *)Ghw_MoveToXY;
        api->fn[0x26] = (void *)Ghw_Line;
        api->fn[0x27] = (void *)Ghw_LineXY;
        api->fn[0x28] = (void *)Ghw_LineTo;
        api->fn[0x29] = (void *)Ghw_LineToXY;
        api->fn[0x2a] = (void *)Ghw_DrawPrimitive;
        api->fn[0x2b] = (void *)Ghw_DrawIndexed;
        api->fn[0x2c] = (void *)Ghw_DrawRect;
        api->fn[0x2d] = (void *)Ghw_Snapshot;
        api->fn[0x2e] = (void *)Ghw_Draw2D;
        api->fn[0x2f] = (void *)Ghw_SetBlendMode;
        api->fn[0x30] = (void *)Ghw_SetFog;
        return;
    }
    MessageBox(0, "Mismatched GLib version!", "GLib2", 0);
}

// 0x5ab1a0
int Ghw_Startup()
{
    int r;

    r = g_Ghw.Create();
    Ghw_Idle();
    return r;
}

// 0x5ab1c0
int Ghw_Release()
{
    return g_Ghw.Release();
}

// 0x5ab1d0
unsigned Ghw_GetAdapterCount()
{
    return g_Ghw.GetAdapterCount();
}

// 0x5ab1e0
const char *Ghw_GetAdapterName(unsigned n)
{
    return g_Ghw.GetAdapterName(n);
}

// 0x5ab1f0
int Ghw_GetAdapterInfo(unsigned n, void *info)
{
    return g_Ghw.GetAdapterInfo(n, info);
}

// 0x5ab210
int Ghw_GetCaps(int n, void *caps)
{
    if (!caps)
        return -1;
    g_Ghw.GetCaps(caps, n);
    return 0;
}

// 0x5ab230
int Ghw_GetModes(int a, int b, int c, int d)
{
    return g_Ghw.GetModes(a, b, c, d);
}

// 0x5ab250
void Ghw_SetE9eeb8(int a, int b)
{
    g_E9eeb8[0] = a;
    g_E9eeb8[1] = b;
}
