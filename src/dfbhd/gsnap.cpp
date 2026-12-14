// gsnap.cpp -- GLib2: the snapshot of the back buffer, the blend modes
// and the fog of the game's 2D and 3D drawing.
// Reconstructed for dfsrc from dfbhd.exe (0x5aa7e0..0x5aafe0).

#ifdef DFSRC_LINUX
/* On Linux C++ names of globals are not decorated with their type:
 * this file's global of this name is another than the other files'
 * (retail has two), so it has a name of its own (docs/PORTING.md). */
#define g_BlendMode g_BlendMode_e96820
#endif
#include "dfint.h"
#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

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

// 0x5aa7e0. Copies the pixels of the render target (of rect, or of the
// viewport) to out in 32 bits through the gamma ramp, at most count
// pixels, through a surface in system memory. Only mode 1 converts the
// pixels. The game calls it ReadScreen. It tests the format of the back
// buffer (not that of the render target) and finds the three entries of
// the gamma ramp from three parts of the pixel (as the editor's copy,
// dfbhdmed 0x483a80). The loop counters are locals of the function (not
// of each loop): then VC6 puts them in the stack slots of the
// parameters, as retail does.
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
    int y;
    int x;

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
            for (y = h; y > 0; y--) {
                unsigned short *src = (unsigned short *)row;
                for (x = w; x > 0; x--) {
                    unsigned short c = *src++;

                    *out++ = SNAPGAMMA3(SNAP555R(c), SNAP555G(c), SNAP555B(c));
                    if (!--count)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        } else if (g_Ghw.m_pp.BackBufferFormat == D3DFMT_R5G6B5) {
            for (y = h; y > 0; y--) {
                unsigned short *src = (unsigned short *)row;
                for (x = w; x > 0; x--) {
                    unsigned short c = *src++;

                    *out++ = SNAPGAMMA3(SNAP565R(c), SNAP565G(c), SNAP565B(c));
                    if (!--count)
                        goto done;
                }
                row += lr.Pitch >> 2;
            }
        } else if (g_Ghw.m_pp.BackBufferFormat == D3DFMT_X8R8G8B8 || g_Ghw.m_pp.BackBufferFormat == D3DFMT_A8R8G8B8) {
            for (y = h; y > 0; y--) {
                DWORD *src = row;
                for (x = w; x > 0; x--) {
                    DWORD p = *src;

                    *out++ = SNAPGAMMA(p);
                    src++;
                    if (!--count)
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

// 0x5aabd0
void Ghw_Draw2D(int a, int b, DFINT c)
{
    GMaterial_Draw2D(a, b, c);
}

// 0x5aabf0. The modes 0..3 use g_Fog, 4..7 g_Fog2, 8..11 no fog; the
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

// 0x5aadf0. start == end turns the fog off (linear from 1000 to 1001).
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

// 0x5aaf80
IDirect3DDevice8 *Ghw_GetDevice()
{
    return g_Ghw.m_pDevice;
}

// 0x5aaf90. stage 1..6; -1 removes the override.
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

// 0x5aafd0
void Ghw_SetE9e6b4(int v)
{
    g_Ghw.m_154 = v;
}
