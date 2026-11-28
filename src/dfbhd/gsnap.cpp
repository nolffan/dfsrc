// gsnap.cpp -- GLib2: the snapshot of the back buffer, the blend modes
// and the fog of the game's 2D and 3D drawing.
// Reconstructed for dfsrc from dfbhd.exe (0x5aa7e0..0x5aafe0).

#include <math.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

extern GFOG g_Fog;                  // 0xe96748 (glib.cpp)
extern GFOG g_Fog2;                 // 0xe96730
extern DWORD g_BlendMode;           // 0xe96820
extern DWORD g_BackColor;           // 0xe96848
extern int g_RangeFog;              // 0xe967e0
extern int g_TableFog;              // 0xe96814
extern int g_StageValue[];          // 0xe9e6b8 (gdevice.cpp)
extern int g_StageSet[];            // 0xe9eab8
extern int g_E9e6b4;                // 0xe9e6b4

// 0x5aa7e0: Ghw_Snapshot, todo.

// 0x5aabd0
void Ghw_Draw2D(int a, int b, int c)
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
        if (g_TableFog) {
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
        if (g_RangeFog) {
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
    g_StageValue[stage] = value;
    if (value == -1) {
        g_StageSet[stage] = 0;
        return 0;
    }
    g_StageSet[stage] = 1;
    return 0;
}

// 0x5aafd0
void Ghw_SetE9e6b4(int v)
{
    g_E9e6b4 = v;
}
