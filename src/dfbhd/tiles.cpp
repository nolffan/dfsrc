// tiles.cpp -- the terrain of the renderer: the start of the terrain of a
// map (the TIL files), the reset and the restore of its device objects with
// those of the other parts of the renderer, the view of the terrain; a
// doubly linked list of pointers (PtrList, ptrlist.h).
// Reconstructed for dfsrc from dfbhd.exe (0x542300..0x54b440).

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <iostream>
#include "pdef.h"
// render.h declares SetStreamColors (0x5379f0, rstream2.cpp) with a CColor
// ambient colour. The callers here show a GColor (no copy constructor):
// the copy of a local is `mov; push` (DrawWorldTerrain 0x543110). The
// declaration below replaces that of render.h.
#define SetStreamColors SetStreamColors_render
#include "render.h"
#undef SetStreamColors
#include "render1.h"
#include "ptrlist.h"
#include "terrain.h"
#include "filefind.h"

// The empty method of CLod that the renderer calls (the link folded it
// into 0x5382e0).
class CLodEx : public CLod {
public:
    void Nop();                                                  // 0x5382e0
};

extern "C" {
void LoadTerrainPart(int part);
void RestoreTerrain(void);
void CreateTerrainTargets(void);
void FreeTerrain(void);
void ReleaseTerrain(void);
void FreeTerrainTargets(void);
void SetTerrainColors(void);
void ResetTerrain(void);
void ResetTerrain2(void);
void DrawTerrainView(void);
void Unknown4f4ff0(void);                                    // 0x4f4ff0
void Unknown496b20(void);                                    // 0x496b20
void Unknown4f50c0(void);                                    // 0x4f50c0
void Unknown4981b0(void);                                    // 0x4981b0
void InitShadowZTex(void);                                    // 0x5348e0
void Unknown534810(void);                                    // 0x534810
}

extern "C" {
void SetStreamColors(CColor fog, GColor ambient);            // 0x5379f0
void DrawTerrainMain(TERRAINVIEW *v);                       // 0x53ae80
void TerrainFn53f720(TERRAINVIEW *v);                        // 0x53f720
void TerrainFn53f750(int *lo, int *hi);                      // 0x53f750
void TerrainFn53f790(TERRAINVIEW *v);                        // 0x53f790
void SetViewMatrix(D3DXMATRIX *m, float fov);                // 0x4fbcc0
void SetViewMatrixAt(D3DXMATRIX *m, float fov, int a, int b); // 0x4fbed0
void SetObjectLight(void);                                   // 0x5244a0 (render.cpp)
void Unknown520c50(int a);                                   // 0x520c50
void Unknown535810(int shadows);                             // 0x535810
void RenderCubeMap(float x, float y, float z, void (*face)(int, int, int)); // 0x4f9b00
void RenderEnvFace(int unused, int face, int size);          // 0x4b6cd0
void DrawTerrainScene(void);
void DrawTerrainZoom(int zoom);
void DrawTerrainLit(int zoom);
void DrawTerrainLit2(void);
void DrawTerrainLitAt(int a, int b);
void DrawTerrainLitAt2(int a, int b);
void DrawTerrainNear(void);
void DrawTerrainLitNear(void);
void DrawLodView(void);
void DrawLodViewAt(int unused, int a, int b);
void SetSeaView(int a, int forced);
void UpdateEnvMap(void);
void DrawShadowPass(void);
void DrawWorldTerrain(void);
}

extern "C" int g_WaterLevel;                                 // 0xb63374
extern "C" int g_SkyColor;                                   // 0xb63504
extern "C" int g_ShotFlags;                                  // 0x95b9e8
extern "C" OBJECT *g_Player;                                 // 0x96c290
extern int g_EnvPos[3];                                      // 0x9fb13c
extern unsigned char g_9f2f0e;                               // 0x9f2f0e
extern "C" int g_Unknown96c4bc;                              // 0x96c4bc
extern "C" int g_Unknown7f2dd0;                              // 0x7f2dd0
extern "C" int g_Unknown7f2dd4;                              // 0x7f2dd4
extern "C" int g_Unknowne90a0c;                              // 0xe90a0c
extern "C" int g_EnvLocked;                                  // 0xe8ef38
extern "C" int g_SeaVisible;                                 // 0xe8ef40
extern "C" int g_SeaDrawn;                                   // 0xe8ef44
extern "C" int g_TerrainHi;                                  // 0xe907f0
extern "C" int g_TerrainLo;                                  // 0xe907f4
extern "C" int g_SeaForced;                                  // 0xe91914
extern int g_ShadowDetail;                                   // 0x9f20c4
extern "C" int g_LodDist;                                    // 0xb635a8
extern "C" int g_FogColor;                                   // 0xb63474
extern "C" unsigned long g_b634a4;                            // 0xb634a4
extern "C" int g_FarClip;                                    // 0xb63584
extern "C" char g_Camera[];                                 // 0x715930 (VIEWCAM)
#define g_ViewCam (*(VIEWCAM *)g_Camera)

extern "C" {
void SetTerrainDetail(float detail, int a, int b, int c);    // 0x53f110 (polytrn2.cpp)
void SetTerrainColor(unsigned int c);                        // 0x53f180 (polytrn2.cpp)
void LoadProgressNow(void);                                  // 0x4b8f30
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void LoadTerrainSets(void *settings);                        // 0x53f1b0 (polytrn2.cpp)
void InitTerrain(int water, int b);
}
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern int g_TerrainHigh;                                    // 0x9f20d0
extern int g_Unknown9f20b4;                                  // 0x9f20b4
extern char g_9f1f62[];                                      // 0x9f1f62
extern "C" unsigned int g_SkyTerrainColor;                   // 0xb63568 (g_Sky +0x248)
extern "C" int g_SkyTerrainMode;                             // 0xb635b8 (g_Sky +0x298)
extern "C" int g_TerrainFlag;                                // 0xe9191c
extern "C" int g_TerrainE907f8[0x84];                        // 0xe907f8

// 0x542300: the start of the terrain of a level: its detail, its colour,
// the mode of its render targets, the water level (with the bit 31), the
// tile files and the sets of the map.
// near: retail sets the zero of the memset after the count, and stores the
// last 0 as an immediate.
void InitTerrain(int water, int b)
{
    int replay = g_Multiplayer && g_Replay && !g_9f2194 ? 1 : 0;
    int mode;
    GHWCAPS caps;

    if (g_TerrainHigh) {
        switch (g_Unknown9f20b4) {
        case 0:
            mode = 1;
            break;
        case 1:
            mode = 1;
            break;
        case 2:
            mode = 2;
            break;
        case 3:
            mode = 2;
            break;
        default:
            mode = 1;
            break;
        }
    } else
        mode = 0;
    SetTerrainDetail((g_Unknown9f20b4 + 1) * 0.33f, g_Unknown9f20b4 >= 2, g_ShadowDetail, mode);
    SetTerrainColor(g_SkyTerrainColor);
    g_TerrainFlag = b;
    if ((g_SkyTerrainColor & 0xc0c0c0) != 0xc0c0c0)
        g_TerrainFlag = 1;
    Ghw_GetDeviceCaps(&caps);
    g_SkyTerrainMode = caps.rangeFog ? 0x4000000 : 0x3000000;
    if (replay)
        g_SkyTerrainMode = 0x4000000;
    if (water & 0x80000000)
        g_WaterLevel = water & 0x7fffffff;
    if (g_ShadowDetail > 0)
        Unknown534810();
    LoadProgressNow();
    strcpy(g_Polytrn.til2, g_9f1f62);
    SetExtension(g_Polytrn.til, "TIL");
    SetExtension(g_Polytrn.til2, "TIL");
    SetStreamKeys((struct RKEYS *)g_Polytrn.unknown1044);
    LoadProgressNow();
    LoadTerrainSets(&g_Polytrn);
    LoadProgressNow();
    g_Unknowne90a0c = 0;
    memset(g_TerrainE907f8, 0, sizeof(g_TerrainE907f8));
}

// 0x5424b0
void LoadTerrainPart(int part)
{
    switch (part) {
    case 0:
        LoadTerrainTextures();
        return;
    case 1:
        if (g_ShadowDetail > 0)
            InitShadowZTex();
        return;
    case 2:
        g_Lod.LoadTextures();
        return;
    case 3:
        InitLights();
        return;
    case 4:
        LoadTerrainMaps();
        return;
    }
}

// 0x542510
void RestoreTerrain(void)
{
    RestoreTerrainStates();
    if (g_ShadowDetail > 0)
        RestoreShadowStates();
    g_Lod.Restore();
    g_Lod.SetDist(g_LodDist * (1.0f / 65536.0f));
}

// 0x542550
void CreateTerrainTargets(void)
{
    CreateTerrainBuffers();
    if (g_ShadowDetail > 0)
        CreateShadowTargets();
    ((CLodEx *)&g_Lod)->Nop();
}

// 0x542570
void FreeTerrain(void)
{
    FreeLights();
    g_Lod.FreeTextures();
    if (g_ShadowDetail > 0)
        Nothing();
    FreeTerrainTextures();
}

// 0x5425a0
void ReleaseTerrain(void)
{
    g_Lod.Release();
    if (g_ShadowDetail > 0)
        ReleaseShadowBuffers();
    ReleaseTerrainBuffers();
}

// 0x5425c0
void FreeTerrainTargets(void)
{
    ((CLodEx *)&g_Lod)->Nop();
    if (g_ShadowDetail > 0)
        FreeShadowTargets();
    FreeTerrainBuffers();
}

// 0x5425e0
void SetTerrainColors(void)
{
    Unknown4f4ff0();
    Unknown496b20();
    Unknown4f50c0();
    SetTerrainFog(g_FogColor, g_b634a4);
    SetStreamColors(g_FogColor, g_b634a4);
}

// 0x542640
void ResetTerrain(void)
{
    ResetTerrainMaps();
    if (g_ShadowDetail > 0)
        Nothing();
    Unknown4981b0();
    Nothing();
}

// 0x542660
void ResetTerrain2(void)
{
    ResetTerrainState();
    if (g_ShadowDetail > 0)
        Unknown534810();
    ResetLights();
}

// 0x542680
void DrawTerrainView(void)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.unknown54 = 1.0f;
    v.farclip = (float)(g_FarClip >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    DrawTerrain(&v);
}

// 0x542720: the terrain from the camera; is the sea visible (the eye or
// the far point under the level of the water)?
void DrawTerrainScene(void)
{
    float x, y, z;
    TERRAINVIEW v;
    int lo, hi;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.unknown54 = 1.0f;
    v.farclip = (float)(g_FarClip >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    DrawTerrainMain(&v);
    TerrainFn53f750(&lo, &hi);
    if (lo > g_WaterLevel && hi > g_WaterLevel)
        g_SeaVisible = 0;
    else
        g_SeaVisible = 1;
    if (g_SeaForced)
        g_SeaVisible = 1;
    g_TerrainLo = lo;
    g_TerrainHi = hi;
}

// 0x542800
void DrawTerrainZoom(int zoom)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 1.0f;
    if (zoom)
        v.unknown54 = 1.33f;
    v.farclip = (float)(g_FarClip >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    TerrainFn53f720(&v);
}

// 0x5428b0
void DrawTerrainLit(int zoom)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrix(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f));
    SetObjectLight();
    Ghw_SetBlendMode(0);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 1.0f;
    if (zoom)
        v.unknown54 = 1.66f;
    v.farclip = 0.0f;
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    TerrainFn53f790(&v);
    if (g_ShadowDetail > 0)
        DrawShadows();
}

// 0x5429d0
void DrawTerrainLit2(void)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrix(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f));
    SetObjectLight();
    Ghw_SetBlendMode(0);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 1.0f;
    v.farclip = 0.0f;
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 1;
    TerrainFn53f790(&v);
    if (g_ShadowDetail > 0)
        DrawShadows();
}

// 0x542af0
void DrawTerrainLitAt(int a, int b)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrixAt(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f), a, b);
    SetObjectLight();
    Ghw_SetBlendMode(0);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 1.0f;
    v.farclip = 0;
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    TerrainFn53f790(&v);
    if (g_ShadowDetail > 0)
        DrawShadows();
}

// 0x542c00
void DrawTerrainLitAt2(int a, int b)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrixAt(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f), a, b);
    SetObjectLight();
    Ghw_SetBlendMode(0);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 1.0f;
    v.farclip = 0.0f;
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 1;
    TerrainFn53f790(&v);
    if (g_ShadowDetail > 0)
        DrawShadows();
}

// 0x542d20
void DrawTerrainNear(void)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 0.1f;
    v.farclip = (float)(g_FarClip >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 0;
    v.unknown6c = 100;
    v.unknown70 = 0;
    TerrainFn53f720(&v);
}

// 0x542dc0
void DrawTerrainLitNear(void)
{
    float x, y, z;
    TERRAINVIEW v;

    x = (float)-g_ViewCam.pos.y * (1.0f / 65536.0f);
    y = (float)g_ViewCam.pos.z * (1.0f / 65536.0f);
    z = (float)g_ViewCam.pos.x * (1.0f / 65536.0f);
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrix(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f));
    SetObjectLight();
    Ghw_SetBlendMode(0);
    v.matrix = g_ViewCam.matrix;
    v.eye.x = x;
    v.eye.y = y;
    v.eye.z = z;
    v.fov = (float)g_ViewCam.fov * (1.0f / 65536.0f);
    v.unknown54 = 0.1f;
    v.farclip = (float)(g_FarClip >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 0;
    v.unknown6c = 100;
    v.unknown70 = 0;
    TerrainFn53f790(&v);
}

// 0x542ec0
void DrawLodView(void)
{
    Unknown4fd330();
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrix(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f));
    DrawLod();
}

// 0x542f10
void DrawLodViewAt(int unused, int a, int b)
{
    Unknown4fd330();
    SetViewport3D(g_ViewCam.x0, g_ViewCam.y0, g_ViewCam.x1 - g_ViewCam.x0 + 1,
                  g_ViewCam.y1 - g_ViewCam.y0 + 1);
    SetViewMatrixAt(&g_ViewCam.matrix, (float)g_ViewCam.fov * (1.0f / 65536.0f), a, b);
    DrawLod();
}

// 0x542f70
void SetSeaView(int a, int forced)
{
    if (g_SeaVisible) {
        Unknown520c50(a);
        g_SeaDrawn = 1;
        g_SeaForced = forced;
    } else
        g_SeaForced = forced;
}

// 0x542fb0: the faces of the cube map of the environment, from above the
// player.
void UpdateEnvMap(void)
{
    float x, y, z;
    GHWCAPS caps;
    int n, i, gz;

    Ghw_GetDeviceCaps(&caps);
    if (!caps.rangeFog || !*(int *)&caps.m_18[0x24 - 0x18])
        return;
    n = 0;
    if (g_ShotFlags || g_Unknowne90a0c <= 6)
        n = 6;
    for (i = n; i > 0; i--) {
        if (!g_EnvLocked) {
            g_EnvPos[2] = g_Player->pos.x;
            g_EnvPos[1] = g_Player->pos.y;
            g_EnvPos[0] = g_Player->pos.z + 0x10000;
            gz = GroundZ(g_EnvPos[2], g_EnvPos[1]) + 0xa0000;
            if (g_EnvPos[0] < gz)
                g_EnvPos[0] = gz;
        }
        x = (float)-g_EnvPos[1] * (1.0f / 65536.0f);
        y = (float)g_EnvPos[0] * (1.0f / 65536.0f);
        z = (float)g_EnvPos[2] * (1.0f / 65536.0f);
        SetLightsOff(1);
        RenderCubeMap(x, y, z, RenderEnvFace);
        SetLightsOff(g_9f2f0e);
    }
    g_Unknowne90a0c += n;
}

// 0x5430d0
void DrawShadowPass(void)
{
    int on = 1, saved;

    if (!g_ShadowDetail)
        on = 0;
    saved = g_Unknown7f2dd4;
    g_Unknown7f2dd4 = 0;
    Unknown535810(on);
    g_Unknown7f2dd4 = saved;
}

// 0x543110
void DrawWorldTerrain(void)
{
    SetLightsOff(g_9f2f0e);
    DrawShadowPass();
    g_SeaDrawn = 0;
    DrawTerrainScene();
    if (g_SeaVisible)
        DrawOcean();
    UpdateEnvMap();
    ((CLodEx *)&g_Lod)->Nop();
    if (g_Unknown96c4bc && !g_Unknown7f2dd0) {
        GColor c = g_b634a4;
        ((unsigned char *)&c)[2] = (unsigned char)(int)(((unsigned char *)&g_SkyColor)[2] * 0.3984375f
            + ((unsigned char *)&c)[2] * 0.25f);
        ((unsigned char *)&c)[1] = (unsigned char)(int)(((unsigned char *)&g_SkyColor)[1] * 0.3984375f
            + ((unsigned char *)&c)[1] * 0.25f);
        ((unsigned char *)&c)[0] = (unsigned char)(int)(((unsigned char *)&g_SkyColor)[0] * 0.3984375f
            + ((unsigned char *)&c)[0] * 0.25f);
        SetTerrainFog(g_FogColor, c);
        SetStreamColors(g_FogColor, c);
    } else {
        SetTerrainFog(g_FogColor, g_b634a4);
        SetStreamColors(g_FogColor, g_b634a4);
    }
}
extern "C" {
void Unknown497f50(void);                                    // 0x497f50
void Unknown4f56e0(void);                                    // 0x4f56e0
void UpdateLights(void);                                     // 0x50cdb0
void AddWeaponCrater(int x, int y, int kind);                // 0x53f8f0
void AddSizedCrater(int x, int y, int kind, int size);       // 0x53f9a0
void InvalidateTargets2(int *lo, int *hi);                   // 0x53fa20
int TerrainRayHit(VECTOR *a, VECTOR *b, VECTOR *hit);       // 0x53fa50 (polytrnmp.cpp)
int TerrainSight(VECTOR *a, VECTOR *b, int flags);           // 0x53fcd0
int Unknown5400a0(int a, int b, int c);                      // 0x5400a0
void Unknown4ebc70(int a, int b, int c);                     // 0x4ebc70
void UpdateTerrainLights(void);
void MapCrater(int x, int y, int kind);
void MapMarkPoint(int x, int y, int a, int b);
int TerrainRay(VECTOR *a, VECTOR *dir, int len);
int TerrainFn543330(int a, int b);
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out);
int PointHidden(VECTOR *p, int h);
void ClearPair(int *a, int *b);
void TerrainFn543500(int a, int b, int c, int d);
void MapUpdateBox(VECTOR *lo, VECTOR *hi);
void SetLodDist(int d);
}

// The clock of the client: fields of g_Clock (neticon.cpp).
struct CLIENTCLOCK;
extern CLIENTCLOCK g_Clock;                                  // 0x7c72b8
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0
extern "C" char g_NoText[];                                  // 0x71e014

// 0x5432c0
void UpdateTerrainLights(void)
{
    Unknown497f50();
    Unknown4f56e0();
    if (!g_Unknown7c72c0)
        UpdateLights();
}

// 0x5432e0
void MapCrater(int x, int y, int kind)
{
    AddWeaponCrater(x, y, kind);
}

// 0x543300
void MapMarkPoint(int x, int y, int a, int b)
{
    AddSizedCrater(x, y, a, b);
}

// 0x543320
int TerrainRay(VECTOR *a, VECTOR *dir, int len)
{
    return 1;
}

// 0x543330
int TerrainFn543330(int a, int b)
{
    return Unknown5400a0(a, b, 0);
}

// 0x543350
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out)
{
    TerrainRayHit((VECTOR *)eye, in, out);
}

// 0x543370: the terrain hides the point p (raised by h) from the camera:
// the point itself, then moved down and to the side by a fraction of h, then
// to the other side.
// near: the stack slots (retail has three scalar slots under the vectors;
// this puts one above them and one in the home slot of p).
int PointHidden(VECTOR *p, int h)
{
    VECTOR eye;
    VECTOR t;
    int ux, uy, uz;
    int sx, sy, sz;

    eye = g_ViewCam.pos;
    t.x = p->x;
    t.y = p->y;
    t.z = p->z + h;
    if (TerrainSight(&eye, &t, 0))
        return 1;
    ux = FixedMul(g_ViewCam.up[0], h);
    uy = FixedMul(g_ViewCam.up[1], h);
    uz = FixedMul(g_ViewCam.up[2], h);
    sx = FixedMul(g_ViewCam.side[0], h >> 1);
    sy = FixedMul(g_ViewCam.side[1], h >> 1);
    sz = FixedMul(g_ViewCam.side[2], h >> 1);
    t.x -= sx >> 6;
    t.y -= sy >> 6;
    t.z -= sz >> 6;
    t.x -= ux >> 6;
    t.y -= uy >> 6;
    t.z -= uz >> 6;
    if (TerrainSight(&eye, &t, 0))
        return 1;
    t.x += ux >> 5;
    t.y += uy >> 5;
    t.z += uz >> 5;
    return TerrainSight(&eye, &t, 0) != 0;
}

// 0x5434e0
void ClearPair(int *a, int *b)
{
    *a = 0;
    *b = 0;
}

// 0x543500
void TerrainFn543500(int a, int b, int c, int d)
{
    Unknown4ebc70(a, b, d);
}

// 0x543520
void MapUpdateBox(VECTOR *lo, VECTOR *hi)
{
    InvalidateTargets2((int *)lo, (int *)hi);
}

// 0x543540
void SetLodDist(int d)
{
    g_Lod.SetDist(d * (1.0f / 65536.0f));
}

// 0x543560
FileFind::FileFind()
{
    unknown00 = 0;
    found = 0;
    strcpy(name, g_NoText);
    unknown118 = new char;
    unknown04 = 0;
    unknown08 = 0;
}

// 0x5435c0
FileFind::~FileFind()
{
    if (unknown00)
        delete unknown00;
    if (unknown118)
        delete unknown118;
}

// 0x543b70
char *FileFind::Lock()
{
    unknown04 = 1;
    return unknown00;
}

// 0x543b80
void FileFind::Unlock()
{
    unknown04 = 0;
}

// 0x543b90
int FileFind::Get(FINDINFO *f)
{
    f->found = found;
    strcpy(f->name, name);
    f->unknown04 = unknown10;
    f->unknown08 = unknown14;
    return found != 0;
}

// The parser of the particle definition files (pdef.h).

// 0x543de0
std::string TrimString(const std::string &in)
{
    std::string s(in);
    std::string::iterator i;
    while ((i = s.begin()) != s.end() && *i == ' ')
        s.erase(i);
    for (i = s.end() - 1; i != s.end(); --i) {
        if (*i == ' ')
            s.erase(i);
        if (*i != '\t')
            break;
        s.erase(i);
    }
    return s;
}

// 0x543fc0
PDEFVALUE::PDEFVALUE(std::string s)
{
    text = s;
    sscanf(text.c_str(), "%f", &f);
    sscanf(text.c_str(), "%d", &i);
}

// 0x544090
// near: the loops of SkipToValue (pdef.h): retail jumps back to the
// start of the loop, our compilers copy its first test to the end (the
// loop of FindNodePath 0x408927, docs/DFBHD.md).
PDEFSECTION::PDEFSECTION(std::string n, std::istream &in)
{
    char q;

    name = TrimString(n);
    while (!in.eof()) {
        std::strstream list;
        std::strstream quoted;
        in.get(*list.rdbuf(), in.widen('"'));
        if (in.peek() == '"') {
            in.read(&q, 1);
            in.get(*quoted.rdbuf(), in.widen('"'));
        }
        SkipToValue(list);
        while (!list.eof()) {
            char buf[0x200] = {0};
            list.getline(buf, sizeof(buf), list.widen(','));
            PDEFVALUE v(TrimString(std::string(buf)));
            values.push_back(v);
            SkipToValue(list);
        }
        if (quoted.pcount() > 0) {
            char text[0x400] = {0};
            text[0] = '"';
            quoted.read(text + 1, quoted.pcount());
            text[quoted.pcount() + 1] = '"';
            PDEFVALUE v(text);
            values.push_back(v);
            in.read(&q, 1);
        }
        SkipToValue(in);
    }
}

// 0x5445b0
// near: as PDEFSECTION::PDEFSECTION.
PDEFGROUP::PDEFGROUP(std::string n, std::istream &in)
{
    name = TrimString(n);
    if (!in.eof()) {
        char c = ' ';
        while (c != '{' && !in.eof())
            in.read(&c, 1);
        std::strstream body;
        in.get(*body.rdbuf(), in.widen('}'));
        in.read(&c, 1);
        while (!body.eof()) {
            SkipToValue(body);
            std::strstream entry;
            body.get(*entry.rdbuf(), body.widen(';'));
            char key[0x200] = {0};
            entry.getline(key, sizeof(key), entry.widen('='));
            std::strstream rest;
            entry.read(&c, 1);
            entry.get(*rest.rdbuf());
            PDEFSECTION sec(key, rest);
            sections[sec.name] = sec;
            body.read(&c, 1);
            SkipToValue(body);
        }
    }
}

// 0x544be0
PDEFFILE::PDEFFILE(std::istream &in)
{
    while (!in.eof()) {
        char c = ' ';
        while (c != '[' && !in.eof())
            in.read(&c, 1);
        if (c != '[')
            break;
        char name[0x400];
        in.get(name, sizeof(name), ']');
        in.read(&c, 1);
        PDEFGROUP g(name, in);
        groups.push_back(g);
    }
}

// Not in the game: a function that writes the values of a section. The
// link removed it (nothing calls it), but it instantiated the number
// output of the streams (num_put, numpunct) here, and the C++ library's
// locale (0x5d6621, 0x5d66d7) uses these copies (0x549c70..0x54b3e0).
void PdefWriteValue(std::ostream &os, PDEFVALUE *v)
{
    // The copy of ostream::flush (0x544fd0) that the C++ library calls
    // (0x5d4607): this reference emits it.
    std::ostream &(std::ostream::*flush)() = &std::ostream::flush;

    os << v->i << v->f;
    (os.*flush)();
}

// 0x543bf0
PtrList::PtrList()
{
    PtrNode *t;

    head.sentinel = 1;
    head.data = 0;
    head.list = this;
    t = &tail;
    t->sentinel = 1;
    t->data = 0;
    t->next = 0;
    t->list = this;
    count = 0;
    cur = (PtrNode *)this;
    head.next = &tail;
    tail.prev = &head;
}

// 0x543c20
void PtrList::RemoveAll()
{
    PtrNode *n;

    while ((n = head.next) != &tail) {
        if (n->prev)
            n->prev->next = n->next;
        if (n->next)
            n->next->prev = n->prev;
        delete n;
    }
    count = 0;
    cur = 0;
}

// 0x543c80
PtrNode *PtrList::Insert(void *data, PtrNode *before)
{
    PtrNode *n;

    if (!count || !before)
        before = &tail;
    n = new PtrNode;
    if (n) {
        n->sentinel = 0;
        n->data = data;
        n->next = before;
        n->list = this;
        if (before) {
            if (before->prev)
                before->prev->next = n;
            n->prev = n->next->prev;
            n->next->prev = n;
        }
    } else
        n = 0;
    if (!cur)
        cur = n;
    count++;
    return n;
}

// 0x543cf0
PtrNode *PtrList::AddTail(void *data)
{
    return Insert(data, &tail);
}

// 0x543d10
void *PtrList::Remove(PtrNode *node)
{
    void *data = node->data;

    if (node->prev)
        node->prev->next = node->next;
    if (node->next)
        node->next->prev = node->prev;
    delete node;
    count--;
    if (cur == node)
        cur = 0;
    return data;
}

// 0x543d60
int PtrList::Count()
{
    return count;
}

// 0x543d70
PtrNode *PtrList::GetNode(int i)
{
    PtrNode *n;

    if (i >= count)
        return 0;
    n = head.next;
    for (; i > 0; i--)
        n = n->next;
    return n;
}

// 0x543da0
PtrNode *PtrList::Find(void *data)
{
    PtrNode *n;

    if (!count)
        return 0;
    for (n = head.next; n != &tail; n = n->next)
        if (n->data == data)
            break;
    return n->data == data ? n : 0;
}
