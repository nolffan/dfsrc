// tiles.cpp -- the terrain of the renderer: the start of the terrain of a
// map (the TIL files), the reset and the restore of its device objects with
// those of the other parts of the renderer, the view of the terrain; a
// doubly linked list of pointers (PtrList, ptrlist.h).
// Reconstructed for dfsrc from dfbhd.exe (0x542300..0x54b440).

#include "dfint.h"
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
#include "player.h"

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
void ResetSkyColors(void);                                    // 0x4f4ff0
void ScriptInit(void);                                    // 0x496b20
extern "C++" void Unknown4f50c0(void);                                    // 0x4f50c0
void ScriptFree(void);                                    // 0x4981b0
void InitShadowZTex(void);                                    // 0x5348e0
void InitShadowLight(void);                                    // 0x534810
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
extern "C++" void DrawSea(int a);                                   // 0x520c50
extern "C++" void UpdateShadows(int shadows);                             // 0x535810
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

extern int g_ShotFlags;                                      // 0x95b9e8
extern int g_EnvPos[3];                                      // 0x9fb13c
extern unsigned char g_9f2f0e;                               // 0x9f2f0e
#include "camera.h"                                     // g_CamMode .. g_CamHeight
extern int g_Unknowne90a0c;                                  // 0xe90a0c (polytrnmp.cpp)
extern "C" int g_EnvLocked;                                  // 0xe8ef38
extern "C" int g_SeaVisible;                                 // 0xe8ef40
extern "C" int g_SeaDrawn;                                   // 0xe8ef44
extern "C" int g_TerrainHi;                                  // 0xe907f0
extern "C" int g_TerrainLo;                                  // 0xe907f4
extern "C" int g_SeaForced;                                  // 0xe91914
#include "blk_detail.h"
extern "C" char g_Camera[];                                 // 0x715930 (VIEWCAM)
#define g_ViewCam (*(VIEWCAM *)g_Camera)

extern "C" {
void SetTerrainDetail(float detail, int a, int b, int c);    // 0x53f110 (polytrn2.cpp)
void SetTerrainColor(unsigned int c);                        // 0x53f180 (polytrn2.cpp)
void LoadProgressNow(void);                                  // 0x4b8f30
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void InitPolytrn(POLYTRN *pt);                               // 0x53f1b0 (polytrn2.cpp)
void InitTerrain(int water, int b);
}
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_IsHost;                                         // 0x9f2190
extern int g_9f2194;                                         // 0x9f2194
extern char g_9f1f62[];                                      // 0x9f1f62
// 0xe9191c, in the .bss of this file (not g_TerrainFlag 0x961634 of
// terrain.cpp): 1 when the colour of the terrain is not a grey.
extern "C" { int g_TerrainE9191c; }
extern "C" int g_TerrainE907f8[0x84];                        // 0xe907f8

// 0x542300: the start of the terrain of a level: its detail, its colour,
// the mode of its render targets, the water level (with the bit 31), the
// tile files and the sets of the map.
// near: retail sets the zero of the memset after the count, and stores the
// last 0 as an immediate.
void InitTerrain(int water, int b)
{
    int replay = g_Multiplayer && g_IsHost && !g_9f2194 ? 1 : 0;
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
    SetTerrainColor(g_Sky.unknown248);
    g_TerrainE9191c = b;
    if ((g_Sky.unknown248 & 0xc0c0c0) != 0xc0c0c0)
        g_TerrainE9191c = 1;
    Ghw_GetDeviceCaps(&caps);
    g_Sky.fogdistmax = caps.rangeFog ? 0x4000000 : 0x3000000;
    if (replay)
        g_Sky.fogdistmax = 0x4000000;
    if (water & 0x80000000)
        g_Sky.water = water & 0x7fffffff;
    if (g_ShadowDetail > 0)
        InitShadowLight();
    LoadProgressNow();
    strcpy(g_Polytrn.til2, g_9f1f62);
    SetExtension(g_Polytrn.til, "TIL");
    SetExtension(g_Polytrn.til2, "TIL");
    SetStreamKeys((struct RKEYS *)g_Polytrn.foliage);
    LoadProgressNow();
    InitPolytrn(&g_Polytrn);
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
    g_Lod.SetDist(g_Sky.loddist * (1.0f / 65536.0f));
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
    ResetSkyColors();
    ScriptInit();
    Unknown4f50c0();
    SetTerrainFog(g_Sky.fades[5].cur, g_Sky.fades[6].cur);
    SetStreamColors(g_Sky.fades[5].cur, g_Sky.fades[6].cur);
}

// 0x542640
void ResetTerrain(void)
{
    ResetTerrainMaps();
    if (g_ShadowDetail > 0)
        Nothing();
    ScriptFree();
    Nothing();
}

// 0x542660
void ResetTerrain2(void)
{
    ResetTerrainState();
    if (g_ShadowDetail > 0)
        InitShadowLight();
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
    v.farclip = (float)(g_Sky.fogdist >> 16);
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
    v.farclip = (float)(g_Sky.fogdist >> 16);
    v.unknown5c = 0;
    v.unknown60 = 0;
    v.unknown64 = 0;
    v.unknown68 = 1;
    v.unknown6c = 100;
    v.unknown70 = 0;
    DrawTerrainMain(&v);
    TerrainFn53f750(&lo, &hi);
    if (lo > g_Sky.water && hi > g_Sky.water)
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
    v.farclip = (float)(g_Sky.fogdist >> 16);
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
    v.farclip = (float)(g_Sky.fogdist >> 16);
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
    v.farclip = (float)(g_Sky.fogdist >> 16);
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
        DrawSea(a);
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
            g_EnvPos[2] = g_PlayerState.player->pos.x;
            g_EnvPos[1] = g_PlayerState.player->pos.y;
            g_EnvPos[0] = g_PlayerState.player->pos.z + 0x10000;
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
    int on = 1;
    OBJECT *saved;

    if (!g_ShadowDetail)
        on = 0;
    saved = g_CamTarget;
    g_CamTarget = 0;
    UpdateShadows(on);
    g_CamTarget = saved;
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
    if (g_PlayerState.unknown22c && !g_CamMode) {
        GColor c = g_Sky.fades[6].cur;
        ((unsigned char *)&c)[2] = (unsigned char)(int)(((unsigned char *)&g_Sky.fades[8].cur)[2] * 0.3984375f
            + ((unsigned char *)&c)[2] * 0.25f);
        ((unsigned char *)&c)[1] = (unsigned char)(int)(((unsigned char *)&g_Sky.fades[8].cur)[1] * 0.3984375f
            + ((unsigned char *)&c)[1] * 0.25f);
        ((unsigned char *)&c)[0] = (unsigned char)(int)(((unsigned char *)&g_Sky.fades[8].cur)[0] * 0.3984375f
            + ((unsigned char *)&c)[0] * 0.25f);
        SetTerrainFog(g_Sky.fades[5].cur, c);
        SetStreamColors(g_Sky.fades[5].cur, c);
    } else {
        SetTerrainFog(g_Sky.fades[5].cur, g_Sky.fades[6].cur);
        SetStreamColors(g_Sky.fades[5].cur, g_Sky.fades[6].cur);
    }
}
extern "C" {
void ScriptTick(void);                                    // 0x497f50
void Unknown4f56e0(void);                                    // 0x4f56e0
void UpdateLights(void);                                     // 0x50cdb0
void AddWeaponCrater(int x, int y, int kind);                // 0x53f8f0
void AddSizedCrater(int x, int y, int kind, int size);       // 0x53f9a0
void InvalidateTargets2(int *lo, int *hi);                   // 0x53fa20
int TerrainRayHit(VECTOR *a, VECTOR *b, VECTOR *hit);       // 0x53fa50 (polytrnmp.cpp)
int TerrainSight(VECTOR *a, VECTOR *b, VECTOR *hit);         // 0x53fcd0 (polytrnmp.cpp)
int TerrainRayMarch(VECTOR *a, VECTOR *b, VECTOR *hit);      // 0x5400a0 (polytrnmp.cpp)
void UpdateTerrainLights(void);
void MapCrater(int x, int y, int kind);
void MapMarkPoint(int x, int y, int a, int b);
int TerrainRay(VECTOR *a, VECTOR *dir, int len);
int TerrainFn543330(DFINT a, DFINT b);
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out);
int PointHidden(VECTOR *p, int h);
void ClearPair(int *a, int *b);
void TerrainFn543500(int a, int b, int c, float d);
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
    ScriptTick();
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
int TerrainFn543330(DFINT a, DFINT b)
{
    return TerrainRayMarch((VECTOR *)a, (VECTOR *)b, 0);
}

// 0x543350
void Unknown543350(PLACE *eye, VECTOR *in, VECTOR *out)
{
    TerrainRayHit((VECTOR *)eye, in, out);
}

// 0x543370: the terrain hides the point p (raised by h) from the camera:
// the point itself, then moved down and to the side by a fraction of h, then
// to the other side.
// The up part is a VECTOR (u): its three slots are under the other
// vectors, and VC6 keeps u.x in a register (its slot is not used). Three
// int locals take the home slot of p and one slot above the vectors.
int PointHidden(VECTOR *p, int h)
{
    VECTOR eye;
    VECTOR t;
    VECTOR u;
    int sx, sy, sz;

    eye = g_ViewCam.pos;
    t.x = p->x;
    t.y = p->y;
    t.z = p->z + h;
    if (TerrainSight(&eye, &t, 0))
        return 1;
    u.x = FixedMul(g_ViewCam.up[0], h);
    u.y = FixedMul(g_ViewCam.up[1], h);
    u.z = FixedMul(g_ViewCam.up[2], h);
    sx = FixedMul(g_ViewCam.side[0], h >> 1);
    sy = FixedMul(g_ViewCam.side[1], h >> 1);
    sz = FixedMul(g_ViewCam.side[2], h >> 1);
    t.x -= sx >> 6;
    t.y -= sy >> 6;
    t.z -= sz >> 6;
    t.x -= u.x >> 6;
    t.y -= u.y >> 6;
    t.z -= u.z >> 6;
    if (TerrainSight(&eye, &t, 0))
        return 1;
    t.x += u.x >> 5;
    t.y += u.y >> 5;
    t.z += u.z >> 5;
    return TerrainSight(&eye, &t, 0) != 0;
}

// 0x5434e0
void ClearPair(int *a, int *b)
{
    *a = 0;
    *b = 0;
}

// 0x543500
void TerrainFn543500(int a, int b, int c, float d)
{
    AddSplash(a, b, d);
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

// The header of a TGA file (0x12 bytes).
#pragma pack(push, 1)
struct TGAHEADER {
    unsigned char idlen;                        // +0x00
    unsigned char cmaptype;                     // +0x01
    unsigned char type;                         // +0x02, 1 mapped, 2 true colour, 3 grey, 10 RLE
    unsigned short cmapstart;                   // +0x03
    unsigned short cmaplen;                     // +0x05
    unsigned char cmapdepth;                    // +0x07
    short xorig;                                // +0x08
    short yorig;                                // +0x0a
    unsigned short width;                       // +0x0c
    unsigned short height;                      // +0x0e
    unsigned char bpp;                          // +0x10
    unsigned char desc;                         // +0x11
};
#pragma pack(pop)

// The size of a file, -1 when it does not open.
static inline int TgaFileSize(char *file)
{
    FILE *g;
    fpos_t pos;
    int n;

    g = fopen(file, "rb");
    if (!g)
        return -1;
    fseek(g, 0, SEEK_END);
#ifdef DFSRC_LINUX
    n = (int)ftell(g);        /* (fpos_t is a structure in glibc) */
#else
    fgetpos(g, &pos);
    n = (int)pos;
#endif
    fclose(g);
    return n;
}

// 0x5435f0: finds the TGA file name and reads it into 32-bit pixels (the
// rows from the top); a file that is not in the directory is read from the
// archives by its name without the path. size: only its size is found.
// The flip of the rows uses the height as the length of a row (a retail
// bug for a texture that is not square).
// near: all the instructions are retail's; two stack slots are exchanged.
// Retail has `f` at -0x8 and `n * 4` at -0x4 (first pair: `mov %esi,
// -0x8(%ebp)` after the fopen; ours `mov %esi,-0x4(%ebp)`). The count of
// an RLE packet is at -0x4 in the two. Tried: `n * 4` as a local or as an
// expression, the order of the declarations, other names for the two
// locals, the packet count as an int local, the read of the file as an
// inline function.
int FileFind::Find(char *file, int size)
{
    FILE *f;
    char *s;
    int n;
    int flen;
    unsigned char *buf;
    unsigned char *p;
    unsigned char *pal;
    int i;
    int j;
    int run;
    unsigned char c;
    unsigned int *row;
    unsigned int *row2;
    int y;
    int x;
    IMAGEFILE img;
    TGAHEADER hdr;

    f = fopen(file, "rb");
    if (!f) {
        img.data = 0;
        s = strrchr(file, '\\');
        if (!s)
            return 0;
        if (!LoadTGA(&img, s + 1)) {
            unknown10 = img.width;
            unknown14 = img.height;
            unknown00 = (char *)new int[img.width * img.height];
            memcpy(unknown00, img.data, unknown14 * unknown10 * 4);
            found = 2;
            FreeImage(&img);
            return 1;
        }
        return 0;
    }
    fread(&hdr, 0x12, 1, f);
    fseek(f, 0, SEEK_SET);
    unknown10 = hdr.width;
    unknown14 = hdr.height;
    strcpy(name, file);
    if (size) {
        fclose(f);
        found = 1;
        return 1;
    }
    n = unknown14 * unknown10;
    unknown00 = (char *)new int[n];
    memset(unknown00, 0, n * 4);
    strcpy(name, file);
    flen = TgaFileSize(file);
#ifdef DFSRC_MODERN
    // the decoders read as many bytes as the header asks for: at most 5
    // bytes for each pixel (an RLE packet of 4 bytes), the colour map
    // and the identification after the header. A short file then gives
    // zeros, not a read after the buffer.
    {
        int extra = n * 5 + hdr.cmaplen * 3 + 0x400;

        buf = new unsigned char[flen + extra];
        memset(buf + flen, 0, extra);
    }
#else
    buf = new unsigned char[flen];
#endif
    fread(buf, 1, flen, f);
    fclose(f);
    p = buf + hdr.idlen + 0x12;
    switch (hdr.type) {
    case 1:
        if (hdr.cmapdepth == 24) {
            pal = p;
            p += hdr.cmaplen * 3;
            for (i = 0; i < n; i++) {
                unknown00[i * 4] = pal[p[i] * 3];
                unknown00[i * 4 + 1] = pal[p[i] * 3 + 1];
                unknown00[i * 4 + 2] = pal[p[i] * 3 + 2];
                unknown00[i * 4 + 3] = (char)0xff;
            }
        }
        break;
    case 2:
        if (hdr.bpp == 24) {
            for (i = 0; i < n; i++) {
                unknown00[i * 4] = p[i * 3];
                unknown00[i * 4 + 1] = p[i * 3 + 1];
                unknown00[i * 4 + 2] = p[i * 3 + 2];
                unknown00[i * 4 + 3] = (char)0xff;
            }
        } else if (hdr.bpp == 32)
            memcpy(unknown00, p, n * 4);
        break;
    case 3:
        if (hdr.bpp == 8) {
            for (i = 0; i < n; i++) {
                unknown00[i * 4] = p[i];
                unknown00[i * 4 + 1] = p[i];
                unknown00[i * 4 + 2] = p[i];
                unknown00[i * 4 + 3] = (char)0xff;
            }
        }
        break;
    case 10:
        if (hdr.bpp == 24) {
            for (i = 0; i < n; ) {
                c = *p++;
                if (c & 0x80) {
                    c = (c & 0x7f) + 1;
                    for (j = 0; j < c; j++) {
                        if (i >= n)
                            break;
                        unknown00[i * 4] = p[0];
                        unknown00[i * 4 + 1] = p[1];
                        unknown00[i * 4 + 2] = p[2];
                        unknown00[i * 4 + 3] = (char)0xff;
                        i++;
                    }
                    p += 3;
                } else {
                    c = (c & 0x7f) + 1;
                    for (j = 0; j < c; j++) {
                        if (i >= n)
                            goto done;
                        unknown00[i * 4] = p[0];
                        unknown00[i * 4 + 1] = p[1];
                        unknown00[i * 4 + 2] = p[2];
                        unknown00[i * 4 + 3] = (char)0xff;
                        p += 3;
                        i++;
                    }
                }
            }
            break;
        }
        if (hdr.bpp == 32) {
            for (i = 0; i < n; ) {
                c = *p++;
                if (c & 0x80) {
                    c = (c & 0x7f) + 1;
                    for (j = 0; j < c; j++) {
                        if (i >= n)
                            break;
                        unknown00[i * 4] = p[0];
                        unknown00[i * 4 + 1] = p[1];
                        unknown00[i * 4 + 2] = p[2];
                        unknown00[i * 4 + 3] = p[3];
                        i++;
                    }
                    p += 4;
                } else {
                    c = (c & 0x7f) + 1;
                    for (j = 0; j < c; j++) {
                        if (i >= n)
                            goto done;
                        unknown00[i * 4] = p[0];
                        unknown00[i * 4 + 1] = p[1];
                        unknown00[i * 4 + 2] = p[2];
                        unknown00[i * 4 + 3] = p[3];
                        p += 4;
                        i++;
                    }
                }
            }
            break;
        }
    case 11:
        memset(unknown00, 0, n * 4);
        break;
    }
done:
    delete buf;
    for (y = 0; y < unknown14 >> 1; y++) {
        row = (unsigned int *)unknown00 + unknown10 * y;
#ifdef DFSRC_MODERN
        // a row has the width of the texture (retail: the height)
        row2 = (unsigned int *)unknown00 + (unknown14 - y - 1) * unknown10;
#else
        row2 = (unsigned int *)unknown00 + (unknown14 - y - 1) * unknown14;
#endif
        for (x = 0; x < unknown10; x++) {
            row[x] ^= row2[x];
            row2[x] ^= row[x];
            row[x] ^= row2[x];
        }
    }
    found = 2;
    return 1;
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
#ifdef DFSRC_MODERN
    // the blanks at the end; retail starts at end() - 1 also for an empty
    // text (RETAIL_BUGS.md)
    while (!s.empty() && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t'))
        s.erase(s.size() - 1);
#else
    for (i = s.end() - 1; i != s.end(); --i) {
        if (*i == ' ')
            s.erase(i);
        if (*i != '\t')
            break;
        s.erase(i);
    }
#endif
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
            list.get(buf, sizeof(buf), list.widen(','));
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
// near: retail has the destructor of each of the three strstream locals
// inline (`call strstream::~strstream; call basic_ios::~basic_ios`, first
// at 0x544a8e); ours has it inline for `rest` only and calls the vbase
// destructor for `entry` and `body`. All the other instructions are
// retail's. This is the inline budget. Tried: dead locals in a dead block
// (4 to 17 make the one of `entry` inline; 18 make the one of `body`
// inline also, but then the basic_ios constructor of each strstream is
// inline too, which retail does not have), empty inline calls after the
// scopes, an early return for the end of the file.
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
            entry.get(key, sizeof(key), entry.widen('='));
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

#pragma auto_inline(off)
// An empty method (folded into 0x5382e0 by the retail link).
void CLodEx::Nop() {}
#pragma auto_inline(on)
