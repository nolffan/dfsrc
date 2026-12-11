// gsnap.cpp -- GLib2: the snapshot of the back buffer, the blend modes
// and the fog of the game's 2D and 3D drawing.
// Reconstructed for dfsrc from dfbhdmed.exe (0x483a80..0x484240): the
// editor's copy, made from the game's file (dfbhd.exe 0x5aa7e0..0x5aafe0).

#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include "../dfbhd/glib.h"

// The addresses are those of the editor (g_Ghw is at 0x5f9ff0).
extern GFOG g_Fog;                  // 0x5c4a28 (glib.cpp)
extern GFOG g_Fog2;                 // 0x5c4a10
extern DWORD g_BlendMode;           // 0x5c4b00
extern DWORD g_BackColor;           // 0x5c4b28
extern GHWCAPS g_Caps;              // 0x5c4a78 (glib.cpp)
extern D3DGAMMARAMP g_GammaRamp;    // 0x5c2b90 (glib.cpp)

// The pixels of the snapshot go through the gamma ramp of the device.
#define SNAP565(c) ((((c & 0xffe0) + (c >> 6 & 0x18)) << 5 & 0xff00) \
                    + (((c & 0xf800) + (c >> 5 & 0x700)) << 8 & 0xff0000) \
                    + ((c * 8 + (c >> 2 & 7)) & 0xff))
#define SNAP555(c) ((((c & 0xffe0) + (c >> 5 & 0x1c)) << 6 & 0xff00) \
                    + (((c & 0x7ffc00) + (c >> 5 & 0x380)) << 9 & 0xff0000) \
                    + ((c * 8 + (c >> 2 & 7)) & 0xff))
#define SNAP565R(c) (((c & 0xfffff800) + (c >> 5 & 0x700)) << 8)
#define SNAP565G(c) (((c & 0xffffffe0) + (c >> 6 & 0x18)) << 5)
#define SNAP565B(c) (c * 8 + (c >> 2 & 7))
#define SNAP555R(c) (((c & 0x7ffc00) + (c >> 5 & 0x380)) << 9)
#define SNAP555G(c) (((c & 0xffffffe0) + (c >> 5 & 0x1c)) << 6)
#define SNAP555B(c) (c * 8 + (c >> 2 & 7))
#define SNAPGAMMA3(r, g, b) (((g_GammaRamp.red[(r) >> 16 & 0xff] & 0xff00) << 8) \
                      + (g_GammaRamp.green[(g) >> 8 & 0xff] & 0xff00) \
                      + (g_GammaRamp.blue[(b) & 0xff] >> 8))
#define SNAPGAMMA(p) (((g_GammaRamp.red[(p) >> 16 & 0xff] & 0xff00) << 8) \
                      + (g_GammaRamp.green[(p) >> 8 & 0xff] & 0xff00) \
                      + (g_GammaRamp.blue[(p) & 0xff] >> 8))

// 0x483a80. Copies the pixels of the render target (of rect, or of the
// viewport) to out in 32 bits through the gamma ramp, at most count
// pixels, through a surface in system memory. Only mode 1 converts the
// pixels. The game calls it ReadScreen. The editor's version tests the
// format of the back buffer (not that of the render target) and finds
// the three entries of the gamma ramp from three parts of the pixel.
// near: retail computes the index of red as ((c & ~0x7ff) + (c >> 5 &
// 0x700)) << 8 >> 16 & 0xff in full; ours folds the shifts (the two
// 16-bit loops), and the zero extension of c is in another place.
int Ghw_Snapshot(RECT *rect, DWORD *out, int count, int mode)
{
    IDirect3DSurface8 *sys;
    IDirect3DSurface8 *surf;
    int w;
    DWORD *row;
    D3DLOCKED_RECT lr;
    D3DVIEWPORT8 vp;
    D3DSURFACE_DESC desc;
    int h;
    int n;

    if (!out)
        return -1;
    if (!count)
        return -1;
    g_Ghw.Log("Taking Snapshot\n");
    surf = 0;
    sys = 0;
    g_Ghw.m_pDevice->GetRenderTarget(&surf);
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
        if (g_Ghw.m_pDevice->GetViewport(&vp) < 0)
            goto done;
        w = vp.Width;
        h = vp.Height;
    }
    if (mode == 1) {
        if (g_Ghw.m_pp.BackBufferFormat == D3DFMT_X1R5G5B5 || g_Ghw.m_pp.BackBufferFormat == D3DFMT_A1R5G5B5) {
            int y;

            for (y = h; y > 0; y--) {
                unsigned short *src = (unsigned short *)row;
                int x;

                for (x = w; x > 0; x--) {
                    DWORD c = *src++;

                    *out++ = SNAPGAMMA3(SNAP555R(c), SNAP555G(c), SNAP555B(c));
                    if (!--n)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        } else if (g_Ghw.m_pp.BackBufferFormat == D3DFMT_R5G6B5) {
            int y;

            for (y = h; y > 0; y--) {
                unsigned short *src = (unsigned short *)row;
                int x;

                for (x = w; x > 0; x--) {
                    DWORD c = *src++;

                    *out++ = SNAPGAMMA3(SNAP565R(c), SNAP565G(c), SNAP565B(c));
                    if (!--n)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        } else if (g_Ghw.m_pp.BackBufferFormat == D3DFMT_X8R8G8B8 || g_Ghw.m_pp.BackBufferFormat == D3DFMT_A8R8G8B8) {
            int y;

            for (y = h; y > 0; y--) {
                DWORD *src = row;
                int x;

                for (x = w; x > 0; x--) {
                    DWORD p = *src++;

                    *out++ = SNAPGAMMA(p);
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

// 0x483e70
void Ghw_Draw2D(int a, int b, int c)
{
    GMaterial_Draw2D(a, b, c);
}

// 0x483e90. The modes 0..3 use g_Fog, 4..7 g_Fog2, 8..11 no fog; the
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

// 0x484090. start == end turns the fog off (linear from 1000 to 1001).
// Else linear (from start to end), or exponential with the density
// ln 64 / end. The function table has a false start at 0x4841a9 (the
// linear branch).
// near: as in the game: retail keeps ln 64 in the slot of `start` (ours
// puts the density there) and has the other register for the constant
// 3 in the first branch.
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

// 0x484220
IDirect3DDevice8 *Ghw_GetDevice()
{
    return g_Ghw.m_pDevice;
}

// 0x484230: an empty function (the game has Ghw_SetStageOverride and
// Ghw_SetE9e6b4 here; the editor does not have them).
void Ghw_Unknown484230()
{
}

// Not in dfbhdmed.exe (the link of the editor does not keep it). stage
// 1..6; -1 removes the override.
int Ghw_SetStageOverride(int stage, int value)
{
    if (stage <= 0 || stage > 6)
        return -1;
    g_Ghw.m_OverrideVal[stage] = value;
    if (value == -1) {
        g_Ghw.m_Override[stage] = 0;
        return 0;
    }
    g_Ghw.m_Override[stage] = 1;
    return 0;
}

// Not in dfbhdmed.exe (the link of the editor does not keep it).
void Ghw_SetE9e6b4(int v)
{
    g_Ghw.m_154 = v;
}
