// gversion.cpp -- the interface of GLib2 for the game: a table of the
// functions of version 3, small wrappers of the hardware object, the
// gamma ramp, the materials with texture stages and the memory counts.
// Reconstructed for dfsrc from dfbhd.exe (0x5aafe0..0x5abd10; the
// editor dfbhdmed.exe has 0x5ab270, 0x5abcb0 and 0x5abce0 directly after
// its copy of Ghw_Startup, and its "Setting Gamma" directly after
// "GLib2", while GImage is in another place there).

#include "dfint.h"
#include <math.h>
#include <stdio.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

extern float g_Gamma;               // 0x65bc48 (glib.cpp)
extern D3DGAMMARAMP g_GammaRamp;    // 0xe948b0 (glib.cpp)
extern int g_Stat[10];              // 0xe94eb0 (glib.cpp)

GEMPTY g_GVersionUnknown;           // (0x5aafe0): its initialiser is only `ret`

// 0x5aaff0
void Ghw_Log(const char *msg)
{
    g_Ghw.Log(msg);
}

// 0x5ab000. The game asks for version 3; another version only shows a
// message box. C linkage: menures.c calls it.
extern "C" void Ghw_GetInterface(GHWAPI *api, int version)
{
    if (version == GHW_VERSION) {
        api->fn[0x00] = (void *)Ghw_Init;
        api->fn[0x01] = (void *)Ghw_Zero;
        api->fn[0x02] = (void *)Ghw_Shutdown;
        api->fn[0x03] = (void *)Ghw_Reset;
        api->fn[0x04] = (void *)Ghw_GetDeviceCaps;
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
        api->fn[0x12] = (void *)Ghw_CreatePalettedTexture;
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
    g_Ghw.GetCaps((GHWCAPS *)caps, n);
    return 0;
}

// 0x5ab230
int Ghw_GetModes(int a, int b, int c, int d)
{
    return g_Ghw.ValidateDisplayMode(a, b, c, d);
}

// 0x5ab250
void Ghw_SetE9eeb8(DFINT a, DFINT b)
{
    g_Ghw.m_pfnLost = (void (*)())a;
    g_Ghw.m_pfnRestored = (void (*)())b;
}

// 0x5ab270. The ramp is i^gamma, scaled so that its largest value is
// the value 0xffff; the three colours are the same.
void Ghw_SetGammaRamp(float gamma)
{
    float max;
    int i;
    char buf[256];
    float ramp[256];

    max = 0.0f;
    g_Gamma = gamma;
    sprintf(buf, "Setting Gamma to %f\n", gamma);
    g_Ghw.Log(buf);
    for (i = 0; i < 256; i++) {
        ramp[i] = (float)pow((double)i, gamma);
        if (ramp[i] > max)
            max = ramp[i];
    }
    max = 65535.0f / max;
    for (i = 0; i < 256; i++) {
        int v = (int)(max * ramp[i]);
        if (v > 0xffff)
            v = 0xffff;
        g_GammaRamp.red[i] = v;
        g_GammaRamp.green[i] = v;
        g_GammaRamp.blue[i] = v;
    }
    g_Ghw.m_pDevice->SetGammaRamp(0, &g_GammaRamp);
}

// 0x5ab370
GTexture *Ghw_FindTexture(const char *name)
{
    return GTexture::Find(name);
}

// 0x5ab380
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

// 0x5ab420
GMaterial *Ghw_NewMaterial2(GTexture *t, GTexture *t2, int a, int b)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    m = new GMaterial;
    m->SetTexture(t);
    m->SetTexture2(t2);
    m->SetAlpha(a, b);
    m->SetStages(1, 0);
    return m;
}

// 0x5ab4d0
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

// 0x5ab570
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

// 0x5ab620
GMaterial *Ghw_NewStageMaterial(GTexture *t, GSTAGEDESC *desc, int pass)
{
    GMaterial *m;

    if (!g_Ghw.m_pDevice)
        return 0;
    GPERM perm(*desc);
    m = new GMaterial;
    if (t)
        m->SetTexture(t);
    m->SetPermutation(&perm, pass);
    m->SetStages(1, 0);
    return m;
}

// 0x5ab760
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

// 0x5ab8b0
GMaterial *Ghw_NewStageMaterial4(GTexture *t, GTexture *t2, DFINT v14, DFDWORD mode,
                                 GSTAGEDESC *desc, DWORD value, int pass)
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
    if (v14)
        m->Set14(v14);
    if (mode)
        m->SetMode(mode);
    perm.m_a4 = value;
    m->SetPermutation(&perm, pass);
    m->SetStages(1, 0);
    return m;
}

// 0x5aba40
GMaterial *Ghw_NewStageMaterial3(GTexture *t, GTexture *t2, GSTAGEDESC *desc,
                                 DWORD value, int pass)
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
    perm.m_a4 = value;
    m->SetPermutation(&perm, pass);
    m->SetStages(1, 0);
    return m;
}

// 0x5abba0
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

// 0x5abc50
int Ghw_GetTextureSize(GTexture *t, int *width, int *height)
{
    if (!GTexture::IsValid(t))
        return 0xffff0101;
    t->GetSize(width, height);
    return 0;
}

// 0x5abc80
int Ghw_GetTexturePixels(GTexture *t, DWORD *dst, int level)
{
    if (!GTexture::IsValid(t))
        return 0xffff0101;
    t->GetPixels(dst, level);
    return 0;
}

// 0x5abcb0. The counts of the memory of each kind (1..9).
void Ghw_StatSub(int which, int n)
{
    if (which >= 1 && which <= 9)
        g_Stat[which] -= n;
}

// 0x5abce0
void Ghw_StatAdd(int which, int n)
{
    if (which >= 1 && which <= 9)
        g_Stat[which] += n;
}
